// 드론 teleop: 일반 teleop 패널 + 옆 (linear.y) · 위아래 (linear.z). 키보드는 W/A/S/D 에 U/O (옆) · I/K (위아래) 가 더해진다
import { buildTeleop } from './teleop.js';

export function init(host) {
  host.enableDroneKeys();
  buildTeleop(host, 'Teleop (drone)', true);
}
