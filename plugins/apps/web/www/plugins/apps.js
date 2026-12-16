import { element } from './util.js';

// Apps 탭: 붙은 App 들의 트리 (부모 = 받은 쪽, 자식 = 거기 붙은 App) · 연결마다 왕복 지연 · 속도 · 큐 · 버림 · 1 분 추이.
// srf/apps 토픽 (App 마다 2 초마다 자기 소개) 로 갱신하고, App 을 누르면 apps/detail (= srf/apps/<id>) 로
// 내는 토픽 · 구독 · 서비스를 본다. 여러 App 이 같이 내는 토픽 · 주인이 둘 이상인 서비스는 ! (같은 App 을 두 번 띄운 실수).
const STALE_MS = 5000;    // 이만큼 안 들리면 끊김
const FORGET_MS = 60000;  // 이만큼 안 들리면 목록에서 뺀다
const HISTORY = 30;       // 연결마다 기록 (2 초 × 30 = 1 분)
const RTT_BAD_MS = 100;
const SHARED = new Set(['rosout', 'diagnostics', 'parameter_events', 'srf/apps']);  // 원래 App 마다 낸다

const STYLE = `
.apps-view { position: absolute; inset: 0; display: grid; grid-template-columns: minmax(0, 3fr) minmax(260px, 2fr); gap: 10px; padding: 48px 10px 10px; overflow: hidden; color: var(--text); }
.apps-view > div { overflow: auto; background: var(--panel); border: 1px solid var(--line); border-radius: 6px; padding: 8px 10px; }
.apps-summary { color: var(--muted); margin-bottom: 6px; }
.apps-row { display: flex; flex-wrap: wrap; justify-content: space-between; gap: 2px 10px; align-items: center; padding: 3px 4px; border-radius: 4px; cursor: pointer; font-family: ui-monospace, monospace; font-size: 12px; }
.apps-row:hover, .apps-row.selected { background: var(--line); }
.apps-row .name { white-space: pre; }
.apps-row .stats { display: flex; gap: 10px; align-items: center; white-space: nowrap; color: var(--muted); }
.apps-row.stale .name { color: var(--muted); text-decoration: line-through; }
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
  const view = host.addView({ id: 'apps', title: 'Apps' });
  const style = document.createElement('style');
  style.textContent = STYLE;
  document.head.append(style);
  const root = element('div', 'apps-view');
  const left = element('div');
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
  });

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

  function renderTree() {
    const now = Date.now();
    for (const [id, entry] of apps) if (now - entry.at > FORGET_MS) apps.delete(id);
    const children = new Map();  // 부모 id → [{ id, link (자식이 본 것) | unknown }]
    const hasParent = new Set();
    for (const { info } of apps.values()) {
      for (const link of info.links || []) {
        if (link.dir === 'out' && apps.has(link.id)) {
          if (!children.has(link.id)) children.set(link.id, []);
          children.get(link.id).push({ id: info.id, link });
          hasParent.add(info.id);
        } else if (link.dir === 'in' && !apps.has(link.id)) {
          // srf/apps 를 내지 않는 App (옛 버전 · srf CLI) — 부모가 본 연결로 보여 준다
          if (!children.has(info.id)) children.set(info.id, []);
          children.get(info.id).push({ unknown: link.app || '?', link, parent: info.id });
        }
      }
    }
    left.replaceChildren();
    const stale = [...apps.values()].filter((entry) => now - entry.at > STALE_MS).length;
    left.append(element('div', 'apps-summary', `App ${apps.size}개${stale ? ` · 끊김 ${stale}` : ''} · 부모 = 받은 쪽, ↑자식이 보냄 ↓자식이 받음`));
    if (!apps.size) left.append(element('div', 'apps-summary', 'srf/apps 를 아직 못 들었다 (2 초마다 온다 · 옛 srf-engine 은 내지 않는다)'));
    const shown = new Set();
    const draw = (node, depth, prefix, last) => {
      const row = element('div', 'apps-row');
      const branch = depth ? `${prefix}${last ? '└─ ' : '├─ '}` : '';
      if (node.unknown) {
        row.append(element('span', 'name', `${branch}${node.unknown} (srf/apps 없음)`), linkStats(node.link, ''));
        left.append(row);
        return;
      }
      const entry = apps.get(node.id);
      const again = shown.has(node.id);
      const listen = entry.info.listen ? `  :${entry.info.listen}` : '';
      row.append(element('span', 'name', `${branch}${short(entry.info)}${listen}${again ? '  (위)' : ''}`));
      if (node.link) row.append(linkStats(node.link, `${node.id}|${node.link.id}`));
      if (now - entry.at > STALE_MS) row.classList.add('stale');
      if (node.id === selected) row.classList.add('selected');
      row.addEventListener('click', () => select(node.id));
      left.append(row);
      if (again) return;
      shown.add(node.id);
      const kids = children.get(node.id) || [];
      kids.forEach((kid, index) => draw(kid, depth + 1, depth ? `${prefix}${last ? '   ' : '│  '}` : '', index === kids.length - 1));
    };
    const ids = [...apps.keys()].sort((a, b) => short(apps.get(a).info).localeCompare(short(apps.get(b).info)));
    for (const id of ids) if (!hasParent.has(id)) draw({ id }, 0, '', true);
    for (const id of ids) if (!shown.has(id)) draw({ id }, 0, '', true);  // 뿌리 없이 고리로만 이어진 App
  }

  // 누른 App 의 자세한 몫. ! 를 가리려면 다른 App 들 것도 필요하다 — 고를 때마다 모두 다시 받는다
  async function select(id) {
    selected = id;
    renderTree();
    detail.replaceChildren(element('div', 'apps-summary', '불러오는 중…'));
    await Promise.all([...apps.keys()].map((appId) => host.rpc('apps/detail', { id: appId })
      .then((json) => details.set(appId, json)).catch(() => details.delete(appId))));
    if (selected === id) renderDetail();
  }

  function renderDetail() {
    detail.replaceChildren();
    const info = details.get(selected);
    if (!info) {
      detail.append(element('div', 'apps-summary', selected ? '응답이 없다 (끊겼거나 옛 버전)' : 'App 을 누르면 토픽 · 서비스가 나온다'));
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

  setInterval(renderTree, 1000);  // 메시지마다 다시 그리면 누르기 어렵다
  renderTree();
  renderDetail();
}
