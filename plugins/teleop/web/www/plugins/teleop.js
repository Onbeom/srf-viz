import { button, buttonRow, row } from './util.js';

// 바퀴 로봇: 앞뒤 (linear.x) · 회전 (angular.z). 드론 (teleop_drone.js) 은 같은 패널에 옆 (linear.y) · 위아래 (linear.z) 를 더한다
export function init(host) { buildTeleop(host, 'Teleop', false); }

export function buildTeleop(host, title, drone) {
  // 로봇 여럿: 체크한 로봇들에게 동시에 보낸다 (아무도 안 고르면 아무것도 안 나간다). 로봇 한 대 ws 는 목록이 숨고 지금까지처럼
  const body = host.addPanel(title, { allRobots: true });
  const robotList = document.createElement('div');
  const target = document.createElement('div');
  target.className = 'muted';
  body.append(robotList, target);
  const checked = new Set();  // 꼬리표 "이름(id)"
  let listSignature = '';
  const applyTargets = () => {
    const next = (host.robots?.() ?? []).length < 2 ? null : [...checked];
    // 같으면 그대로: setTeleopTargets 는 바꿀 때마다 이전 대상에 정지를 보낸다 (1초마다 부르면 주행이 끊긴다)
    if (JSON.stringify(next) !== JSON.stringify(host.getTeleopTargets())) host.setTeleopTargets(next);
  };
  const showTarget = () => {
    const robots = host.robots?.() ?? [];
    const many = robots.length > 1;
    for (const origin of [...checked]) if (!robots.some((robot) => robot.origin === origin)) checked.delete(origin);
    robotList.hidden = target.hidden = allStop.hidden = !many;
    const signature = robots.map((robot) => robot.origin + robot.label).join('|') + '#' + [...checked].join(',');
    if (signature !== listSignature) {
      listSignature = signature;
      robotList.replaceChildren(...robots.map((robot) => {
        const label = document.createElement('label');
        label.className = 'field';
        label.style.justifyContent = 'flex-start';
        label.style.gap = '8px';
        const box = document.createElement('input');
        box.type = 'checkbox';
        box.checked = checked.has(robot.origin);
        box.addEventListener('change', () => {
          release();  // 대상이 바뀌면 몰던 것을 먼저 세운다
          if (box.checked) checked.add(robot.origin); else checked.delete(robot.origin);
          applyTargets();
          showTarget();
        });
        label.append(box, document.createTextNode(robot.label));
        return label;
      }));
    }
    target.textContent = checked.size
      ? `→ ${[...checked].map((origin) => host.robotLabel(origin)).join(', ')} 에게 동시에 보낸다`
      : '몰 로봇을 체크하세요 (여럿 = 동시에) — 고를 때까지 버튼 · 키보드가 아무 명령도 안 보낸다';
    target.style.color = checked.size ? '' : '#f0b04a';
  };
  const speed = row(body, 'speed');
  const linearInput = document.createElement('input');
  linearInput.type = 'range';
  linearInput.min = '0.05';
  linearInput.max = drone ? '1.00' : '0.30';  // 드론은 1.0 m/s 까지 (터틀봇 한계 0.30)
  linearInput.step = '0.01';
  linearInput.value = '0.18';
  const angularInput = document.createElement('input');
  angularInput.type = 'range';
  angularInput.min = '0.3';
  angularInput.max = '1.8';
  angularInput.step = '0.05';
  angularInput.value = '0.8';
  const linearValue = document.createElement('span');
  const angularValue = document.createElement('span');
  linearValue.className = 'muted';
  angularValue.className = 'muted';
  linearInput.style.width = '100%';
  angularInput.style.width = '100%';
  speed.style.display = 'grid';
  speed.style.gridTemplateColumns = 'minmax(0, 1fr) 62px';
  speed.style.gap = '4px';
  speed.replaceChildren(linearInput, linearValue, angularInput, angularValue);
  const syncSpeed = () => {
    const linear = Number(linearInput.value);
    const angular = Number(angularInput.value);
    linearValue.textContent = `${linear.toFixed(2)} m/s`;
    angularValue.textContent = `${angular.toFixed(2)} rad/s`;
    host.setTeleopSpeed(linear, angular);
  };
  host.onTeleopSpeed?.((linear, angular) => {  // 키보드 Q/Z
    linearInput.value = String(linear);
    angularInput.value = String(angular);
    linearValue.textContent = `${linear.toFixed(2)} m/s`;
    angularValue.textContent = `${angular.toFixed(2)} rad/s`;
  });
  linearInput.addEventListener('input', syncSpeed);
  angularInput.addEventListener('input', syncSpeed);
  syncSpeed();

  const buttons = buttonRow(body);
  let timer = null;
  let linear = 0;
  let angular = 0;
  let lateral = 0;
  let vertical = 0;

  function send() { host.sendTwist('cmd_vel_teleop', linear, angular, lateral, vertical); }
  function start(nextLinear, nextAngular, nextLateral = 0, nextVertical = 0) {
    linear = nextLinear;
    angular = nextAngular;
    lateral = nextLateral;
    vertical = nextVertical;
    if (timer) clearInterval(timer);
    send();
    timer = setInterval(send, 50);
  }
  function stop() {
    if (timer) clearInterval(timer);
    timer = null;
    linear = 0;
    angular = 0;
    lateral = 0;
    vertical = 0;
    host.sendTwist('cmd_vel_teleop', 0, 0);
  }
  // 누르고 있던 게 아니면 0 을 보내지 않는다: 아무 데나 클릭할 때마다 teleop(twist_mux 우선순위 100) 0 이 나가 주행이 0.5 s 씩 멈췄다
  function release() { if (timer) stop(); }

  const forward = button(buttons, '↑', () => {});
  const left = button(buttons, '←', () => {});
  const stopButton = button(buttons, 'STOP', stop, 'danger');
  const right = button(buttons, '→', () => {});
  const back = button(buttons, '↓', () => {});
  const layout = document.createElement('div');
  layout.className = 'btn-row';
  layout.append(left, stopButton, right);
  forward.remove();
  back.remove();
  body.append(forward, layout, back);

  function bind(node, linearValue, angularValue, lateralValue = () => 0, verticalValue = () => 0) {
    node.addEventListener('pointerdown', (event) => {
      event.preventDefault();
      node.setPointerCapture(event.pointerId);
      start(linearValue(), angularValue(), lateralValue(), verticalValue());
    });
    node.addEventListener('pointerup', release);
    node.addEventListener('pointercancel', release);
    node.addEventListener('pointerleave', (event) => {
      if (event.buttons === 0) release();
    });
  }

  bind(forward, () => Number(linearInput.value), () => 0);
  bind(back, () => -Number(linearInput.value) * 0.65, () => 0);
  bind(left, () => 0, () => Number(angularInput.value));
  bind(right, () => 0, () => -Number(angularInput.value));
  if (drone) {
    // 옆 (U/O) · 위아래 (I/K): 키보드와 같은 글자를 버튼에 적는다
    const extra = document.createElement('div');
    extra.className = 'btn-row';
    const strafeLeft = button(extra, '⇠ 옆 (U)', () => {});
    const up = button(extra, '⇡ 위 (I)', () => {});
    const down = button(extra, '⇣ 아래 (K)', () => {});
    const strafeRight = button(extra, '옆 ⇢ (O)', () => {});
    body.append(extra);
    const speed = () => Number(linearInput.value);
    bind(strafeLeft, () => 0, () => 0, speed, () => 0);
    bind(strafeRight, () => 0, () => 0, () => -speed(), () => 0);
    bind(up, () => 0, () => 0, () => 0, speed);
    bind(down, () => 0, () => 0, () => 0, () => -speed());
  }

  // 전체 정지: 고른 로봇과 상관없이 붙은 모든 로봇을 세운다 (로봇 여럿일 때만 보인다)
  const allStop = button(buttonRow(body), '전체 정지 (붙은 모든 로봇)', () => {
    const keep = host.getTeleopTargets();
    host.setTeleopTargets((host.robots?.() ?? []).map((robot) => robot.origin));
    host.sendTwist('cmd_vel_teleop', 0, 0);
    host.setTeleopTargets(keep);
  }, 'danger');
  // 다른 곳에서 로봇을 고르면 (패널 "로봇" · 화면 안 이름) 그 로봇을 체크에 더한다 — 고른 로봇을 바로 몰 수 있게
  const addFocus = () => { const focus = host.focusRobot?.(); if (focus && !checked.has(focus)) { checked.add(focus); applyTargets(); } };
  window.addEventListener('robot-focus', () => { addFocus(); showTarget(); });
  setInterval(() => { applyTargets(); showTarget(); }, 1000);
  addFocus();
  applyTargets();
  showTarget();

  // 포인터 업이 버튼 밖에서 발생해도 반드시 정지한다. (버튼이 눌린 채
  // timer가 계속 도는 것을 막는 안전장치)
  window.addEventListener('pointerup', release, true);
  window.addEventListener('pointercancel', release, true);
  window.addEventListener('blur', release);
  document.addEventListener('visibilitychange', () => {
    if (document.hidden) release();
  });
}
