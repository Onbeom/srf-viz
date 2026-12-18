import { element } from './util.js';

// Apps 탭 (대시보드): srf/apps 를 낸 App 마다 카드 하나 — 이름 · id · 포트 · 붙는 곳 · 마지막 수신 · 연결마다 왕복 지연 · 속도 · 큐 · 버림 · 1 분 추이.
//   안 들리는 App 은 그 자리에 멈춘 채 흐려지다 사라진다.
// srf/apps 토픽 (App 마다 2 초마다 자기 소개) 로 갱신하고, App 을 누르면 apps/detail (= srf/apps/<id>) 로
// 내는 토픽 · 구독 · 서비스를 본다. 여러 App 이 같이 내는 토픽 · 주인이 둘 이상인 서비스는 ! (같은 App 을 두 번 띄운 실수).
const STALE_MS = 5000;    // 이만큼 안 들리면 끊김
const FORGET_MS = 60000;  // 이만큼 안 들리면 목록에서 뺀다
const HISTORY = 30;       // 연결마다 기록 (2 초 × 30 = 1 분)
const RTT_BAD_MS = 100;
const SHARED = new Set(['rosout', 'diagnostics', 'parameter_events', 'srf/apps']);  // 원래 App 마다 낸다

const STYLE = `
.apps-view { position: absolute; inset: 0; display: grid; grid-template-columns: minmax(0, 1fr); gap: 10px; padding: 48px 10px 10px; overflow: hidden; color: var(--text); }
.apps-view.with-detail { grid-template-columns: minmax(0, 3fr) minmax(260px, 2fr); }
.apps-view:not(.with-detail) > .apps-detail { display: none; }
.apps-view > div { overflow: auto; background: var(--panel); border: 1px solid var(--line); border-radius: 6px; padding: 8px 10px; }
.apps-summary { color: var(--muted); margin-bottom: 6px; }
.apps-grid { display: grid; grid-template-columns: repeat(auto-fill, minmax(340px, 1fr)); gap: 10px; }
.apps-card { background: var(--bg); border: 1px solid var(--line); border-radius: 6px; padding: 8px 10px; cursor: pointer; transition: opacity 0.8s, border-color 0.2s; font-size: 12px; }
.apps-card:hover, .apps-card.selected { border-color: var(--accent); }
.apps-card.stale { filter: grayscale(1); }
.apps-card .head { display: flex; align-items: baseline; gap: 6px; }
.apps-card .title { font-weight: 600; font-size: 13px; overflow-wrap: anywhere; }
.apps-card .id { color: var(--muted); font-family: ui-monospace, monospace; }
.apps-card .dot { width: 8px; height: 8px; border-radius: 50%; flex: none; align-self: center; }
.apps-card .dot.live { background: var(--accent); }
.apps-card .dot.gone { background: var(--muted); }
.apps-card .meta, .apps-card .heard { color: var(--muted); margin-top: 3px; }
.apps-card .links { margin-top: 6px; border-top: 1px solid var(--line); padding-top: 4px; font-family: ui-monospace, monospace; }
.apps-card .link { padding: 2px 0; }
.apps-card .stats { display: flex; flex-wrap: wrap; gap: 2px 8px; align-items: center; color: var(--muted); padding-left: 12px; }
.apps-bad { color: var(--bad) !important; }
.apps-detail h3 { margin: 10px 0 4px; font-size: 12px; color: var(--muted); font-weight: 600; }
.apps-detail .item { font-family: ui-monospace, monospace; font-size: 12px; padding: 1px 0; overflow-wrap: anywhere; }
.apps-detail .warn { color: var(--warn); }
`;

const human = (bytes) => {
  const units = ['B', 'K', 'M', 'G'];
  let value = Number(bytes) || 0;
  let unit = 0;
  while (value >= 1024 && unit < units.length - 1) { value /= 1024; unit += 1; }
  return unit ? `${value.toFixed(1)}${units[unit]}` : `${Math.round(value)}${units[unit]}`;
};
const ms = (value) => (value < 0 || value === undefined ? 'rtt -' : value < 10 ? `${value.toFixed(1)}ms` : `${Math.round(value)}ms`);
const short = (info) => `${info.app}#${String(info.id).slice(0, 6)}`;

// 최근 값들의 작은 선 그래프 (SVG)
function spark(values, color) {
  const svg = document.createElementNS('http://www.w3.org/2000/svg', 'svg');
  svg.setAttribute('width', '60');
  svg.setAttribute('height', '16');
  const points = values.filter((value) => value >= 0);
  if (points.length > 1) {
    const max = Math.max(...points, 1e-9);
    const line = document.createElementNS('http://www.w3.org/2000/svg', 'polyline');
    line.setAttribute('points', points.map((value, index) => `${(index / (points.length - 1)) * 58 + 1},${15 - (value / max) * 14}`).join(' '));
    line.setAttribute('fill', 'none');
    line.setAttribute('stroke', color);
    line.setAttribute('stroke-width', '1.2');
    svg.append(line);
  }
  return svg;
}

export function init(host) {
  const view = host.addView({ id: 'apps', title: 'Apps', robots: 'none' })  // 모든 App 을 함께 본다;
  const style = document.createElement('style');
  style.textContent = STYLE;
  document.head.append(style);
  const root = element('div', 'apps-view');
  const left = element('div');
  const summary = element('div', 'apps-summary');
  const grid = element('div', 'apps-grid');
  left.append(summary, grid);
  const detail = element('div', 'apps-detail');
  root.append(left, detail);
  view.panel.append(root);

  const apps = new Map();     // id → { info, at }
  const history = new Map();  // "자식|부모" (붙인 쪽 | 받은 쪽) → [{ rtt, tx, rx, dropped }]
  const details = new Map();  // id → srf/apps/<id> 응답
  let selected = null;

  host.onTopic('srf/apps', (message) => {
    let info;
    try { info = JSON.parse(message.data); } catch { return; }
    if (!info?.id) return;
    apps.set(info.id, { info, at: Date.now() });
    for (const link of info.links || []) {
      if (link.dir !== 'out') continue;  // 연결마다 붙인 쪽 기록 하나만
      const key = `${info.id}|${link.id}`;
      const list = history.get(key) || [];
      list.push({ rtt: link.rtt_ms, tx: link.tx_rate, rx: link.rx_rate, dropped: link.dropped });
      if (list.length > HISTORY) list.shift();
      history.set(key, list);
    }
  }, { allOrigins: true });  // 앱마다 자기 것을 낸다 — 보는 로봇과 상관없이 다 받는다

  function linkStats(link, key) {
    const stats = element('span', 'stats');
    const list = history.get(key) || [];
    const rtt = element('span', '', ms(link.rtt_ms));
    if (link.rtt_ms >= RTT_BAD_MS) rtt.classList.add('apps-bad');
    const dropping = list.length > 1 && list[list.length - 1].dropped > list[0].dropped;
    const dropped = element('span', dropping ? 'apps-bad' : '', `버림 ${link.dropped}`);
    stats.append(rtt, spark(list.map((entry) => entry.rtt), 'var(--warn)'),
                 element('span', '', `↑${human(link.tx_rate)}/s ↓${human(link.rx_rate)}/s`),
                 spark(list.map((entry) => entry.rx + entry.tx), 'var(--blue)'),
                 element('span', '', `큐 ${link.queued} (${human(link.queued_bytes)})`), dropped);
    return stats;
  }

  // 카드 하나 = App 하나 (srf/apps 를 들은 것). 안 들리면 그 자리에 멈춘 채 점점 흐려지다 FORGET_MS 에 사라진다
  const cardEls = new Map();  // id → 카드 요소 (다시 그려도 자리 · 누른 상태가 그대로)
  function renderCards() {
    const now = Date.now();
    for (const [id, entry] of apps) {
      if (now - entry.at > FORGET_MS) {
        apps.delete(id);
        cardEls.get(id)?.remove();
        cardEls.delete(id);
      }
    }
    const stale = [...apps.values()].filter((entry) => now - entry.at > STALE_MS).length;
    summary.textContent = apps.size
      ? `App ${apps.size}개${stale ? ` · 안 들림 ${stale}` : ''} · 2 초마다 srf/apps · ${STALE_MS / 1000} 초 안 들리면 멈춤 · ${FORGET_MS / 1000} 초에 사라짐`
      : 'srf/apps 를 아직 못 들었다 (2 초마다 온다 · 옛 srf-engine 은 내지 않는다)';
    const ids = [...apps.keys()].sort((a, b) => short(apps.get(a).info).localeCompare(short(apps.get(b).info)));
    for (const id of ids) {
      const { info, at } = apps.get(id);
      let card = cardEls.get(id);
      if (!card) {
        card = element('div', 'apps-card');
        card.addEventListener('click', () => select(id));
        cardEls.set(id, card);
      }
      grid.append(card);  // 정렬 순서대로 (이미 있으면 옮기기만)
      const age = now - at;
      const live = age <= STALE_MS;
      // 멈춘 뒤 흐려진다: 1 → 0.25 (FORGET_MS 에 사라진다)
      card.style.opacity = live ? '1' : String(Math.max(0.25, 1 - ((age - STALE_MS) / (FORGET_MS - STALE_MS)) * 0.75));
      card.classList.toggle('stale', !live);
      card.classList.toggle('selected', id === selected);
      const head = element('div', 'head');
      head.append(element('span', `dot ${live ? 'live' : 'gone'}`), element('span', 'title', info.app), element('span', 'id', `#${String(info.id).slice(0, 6)}`));
      const meta = element('div', 'meta', [
        info.listen ? `받음 :${info.listen}` : '받지 않음',
        info.servers?.length ? `붙는 곳 ${info.servers.join(', ')}` : '',
        info.token ? '토큰' : '토큰 없음',
        `v${info.protocol}`,
      ].filter(Boolean).join(' · '));
      const heard = element('div', live ? 'heard' : 'heard apps-bad',
        `마지막 수신 ${age < 1000 ? '방금' : `${(age / 1000).toFixed(age < 10000 ? 1 : 0)}초 전`} (${new Date(at).toLocaleTimeString()})`);
      const links = element('div', 'links');
      for (const link of info.links || []) {
        const other = apps.get(link.id)?.info;
        const line = element('div', 'link');
        line.append(element('span', 'peer', `${link.dir === 'out' ? '→' : '←'} ${other ? short(other) : `${link.app}#${String(link.id).slice(0, 6)}`}`));
        // 붙인 쪽 기록 (자식|부모) — 받은 쪽 카드도 같은 연결의 추이를 보여 준다
        line.append(linkStats(link, link.dir === 'out' ? `${id}|${link.id}` : `${link.id}|${id}`));
        links.append(line);
      }
      if (!(info.links || []).length) links.append(element('div', 'muted', '연결 없음'));
      card.replaceChildren(head, meta, heard, links);
    }
  }

  // 누른 App 의 자세한 몫. ! 를 가리려면 다른 App 들 것도 필요하다 — 고를 때마다 모두 다시 받는다
  async function select(id) {
    selected = selected === id ? null : id;  // 같은 카드를 다시 누르면 닫는다 — 카드만 넓게 (대시보드)
    root.classList.toggle('with-detail', selected !== null);
    renderCards();
    if (selected === null) return;
    detail.replaceChildren(element('div', 'apps-summary', '불러오는 중…'));
    await refreshDetail(id);
  }

  async function refreshDetail(id) {
    await Promise.all([...apps.keys()].map((appId) => host.rpc('apps/detail', { id: appId })
      .then((json) => details.set(appId, json)).catch(() => details.delete(appId))));
    if (selected === id) renderDetail();
  }

  function renderDetail() {
    detail.replaceChildren();
    const info = details.get(selected);
    if (!info) {
      detail.append(element('div', 'apps-summary', selected ? '응답이 없다 (끊겼거나 옛 버전)' : 'App 을 누르면 토픽 · 서비스가 나온다 (다시 누르면 닫힌다)'));
      return;
    }
    const others = [...details.entries()].filter(([id]) => id !== selected).map(([, json]) => json);
    detail.append(element('div', 'apps-summary', `${short(info)} · 프로토콜 ${info.protocol} · 토큰 ${info.token ? '있음' : '없음'}${info.servers?.length ? ` · 붙는 곳 ${info.servers.join(', ')}` : ''}`));
    const section = (title, items, mark) => {
      detail.append(element('h3', '', `${title} (${items.length})`));
      for (const name of items) {
        const who = mark(name);
        detail.append(element('div', who.length ? 'item warn' : 'item', who.length ? `! ${name}  — ${who.join(', ')} 도` : name));
      }
    };
    detail.append(element('h3', '', `연결 (${(info.links || []).length})`));
    for (const link of info.links || []) {
      detail.append(element('div', 'item', `${link.dir === 'out' ? '→' : '←'} ${link.app}#${String(link.id).slice(0, 6)}  ${link.endpoint}  ${ms(link.rtt_ms)}  ↑${human(link.tx_rate)}/s ↓${human(link.rx_rate)}/s  누적 ↑${human(link.tx_bytes)} ↓${human(link.rx_bytes)}  버림 ${link.dropped}`));
    }
    section('내는 토픽', info.publishes || [], (name) => SHARED.has(name) ? [] : others.filter((json) => json.publishes?.includes(name)).map(short));
    section('구독', info.subscribes || [], () => []);
    section('서비스', info.services || [], (name) => others.filter((json) => json.services?.includes(name)).map(short));
  }

  // 펼친 상세도 5 초마다 다시 받는다 (열려 있는 동안만)
  setInterval(() => { if (selected !== null) refreshDetail(selected); }, 5000);
  setInterval(renderCards, 1000);  // 메시지마다 다시 그리면 누르기 어렵다 · "몇 초 전" 이 흐른다
  renderCards();
  renderDetail();
}
