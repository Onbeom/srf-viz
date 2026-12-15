import { element } from './util.js';

// 진단 패널: 전체 상태(diagnostics_toplevel_state) + 항목 목록.
// diagnostic_aggregator 가 돌면 diagnostics_agg(그룹 · stale 표시)를, 없으면 diagnostics 를 이름별로 직접 모아 보여 준다.
// 항목을 누르면 값이 펼쳐진다 (노드면 발행 · 구독 · 서비스 · 액션 · 파라미터).
const LEVELS = ['OK', 'WARN', 'ERROR', 'STALE'];
const AGG_FRESH_MS = 5000;
const RAW_STALE_MS = 15000;

const levelColor = (level) =>
  level >= 3 ? 'var(--muted)' : level === 2 ? 'var(--bad)' : level === 1 ? 'var(--warn)' : 'var(--accent)';

export function init(host) {
  const body = host.addPanel('Diagnostics');
  const summary = element('div', 'diag-summary');
  const list = element('div');
  body.append(summary, list);

  // diagnostics 는 노드 · 드라이버마다 따로 오므로 status.name 별 최신 값을 합친다
  const raw = new Map();
  let aggregated = null;
  let aggregatedAt = 0;
  let toplevel = null;
  let toplevelAt = 0;
  const open = new Set();  // 다시 그려도 펼친 항목은 그대로

  function item(status, label, depth) {
    const details = element('details', 'diag');
    details.style.marginLeft = depth ? '14px' : '0';
    const key = status.name || label;
    details.open = open.has(key);
    details.addEventListener('toggle', () => (details.open ? open.add(key) : open.delete(key)));
    const title = element('summary', 'name', `${label} [${LEVELS[status.level] ?? status.level}]`);
    title.style.color = levelColor(status.level);
    details.append(title, element('div', 'msg', status.message || '-'));
    if (status.hardware_id) details.append(element('div', 'kv', `hardware_id: ${status.hardware_id}`));
    for (const entry of status.values || []) {
      details.append(element('div', 'kv', `${entry.key} = ${entry.value}`));
    }
    return details;
  }

  function render() {
    const now = Date.now();
    const useAgg = aggregated && now - aggregatedAt < AGG_FRESH_MS;
    const source = useAgg ? 'diagnostics_agg' : 'diagnostics (직접 모음)';
    if (toplevel && now - toplevelAt < AGG_FRESH_MS) {
      summary.textContent = `전체: ${LEVELS[toplevel.level] ?? toplevel.level} · ${source}`;
      summary.style.color = levelColor(toplevel.level);
    } else {
      summary.textContent = `전체 상태 없음 (diagnostic_aggregator 가 없다) · ${source}`;
      summary.style.color = 'var(--muted)';
    }
    list.replaceChildren();
    if (useAgg) {
      // "/<그룹>" 요약 다음에 "/<그룹>/<이름>" 항목들
      let group = '';
      for (const status of aggregated.status || []) {
        if (group && status.name.startsWith(group + '/')) {
          list.append(item(status, status.name.slice(group.length + 1), 1));
        } else {
          group = status.name;
          list.append(item(status, status.name.replace(/^\//, ''), 0));
        }
      }
    } else {
      const ordered = [...raw.entries()].sort(([a], [b]) => a.localeCompare(b));
      for (const [name, entry] of ordered) {
        const status = now - entry.at > RAW_STALE_MS ? { ...entry.status, level: 3 } : entry.status;
        list.append(item(status, name, 0));
      }
    }
    if (!list.children.length) list.append(element('div', 'muted', 'diagnostics 없음'));
  }

  host.onTopic('diagnostics', (message) => {
    for (const status of message.status || []) raw.set(status.name || '-', { status, at: Date.now() });
  });
  host.onTopic('diagnostics_agg', (message) => {
    aggregated = message;
    aggregatedAt = Date.now();
  });
  host.onTopic('diagnostics_toplevel_state', (status) => {
    toplevel = status;
    toplevelAt = Date.now();
  });

  // 메시지마다 다시 그리면 펼친 항목을 누르기 어렵다 → 1초마다
  setInterval(render, 1000);
  render();
}
