import { button, buttonRow, row } from './util.js';

// 앞뒤 (linear.x) · 회전 (angular.z) · 옆 (linear.y, U/O) · 위아래 (linear.z, I/K) — 바퀴 로봇은 옆 · 위아래를 무시하니 늘 둔다.
// 드론 (teleop_drone.js) 은 같은 패널에 속도 한계만 1.0 m/s 로 올린다
export function init(host) { buildTeleop(host, 'Teleop', false); }

export function buildTeleop(host, title, drone) {
  // 대상 모두에게 (헤더 왼쪽 대상 고르기 — 이 패널이 따로 고르지 않는다). 로봇 한 대 ws 는 지금까지처럼
  const body = host.addPanel(title, { route: 'targets' });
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
  {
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

  // 전체 정지: 대상과 상관없이 붙은 모든 로봇을 세운다 (로봇 여럿일 때만 보인다)
  const allStop = button(buttonRow(body), '전체 정지 (붙은 모든 로봇)', () => {
    host.sendTwist('cmd_vel_teleop', 0, 0, 0, 0, (host.robots?.() ?? []).map((robot) => robot.origin));
  }, 'danger');
  const syncAllStop = () => { allStop.hidden = (host.robots?.() ?? []).length < 2; };
  // 대상이 바뀌면 몰던 것을 먼저 세운다 (빠진 로봇은 host 가 세운다)
  window.addEventListener('robot-targets', () => { release(); syncAllStop(); });
  setInterval(syncAllStop, 1000);
  syncAllStop();

  // 포인터 업이 버튼 밖에서 발생해도 반드시 정지한다. (버튼이 눌린 채
  // timer가 계속 도는 것을 막는 안전장치)
  window.addEventListener('pointerup', release, true);
  window.addEventListener('pointercancel', release, true);
  window.addEventListener('blur', release);
  document.addEventListener('visibilitychange', () => {
    if (document.hidden) release();
  });
}
