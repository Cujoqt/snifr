#pragma once
namespace snifr {
// Charge left in one lithium-ion cell from its voltage. -1 if no sensible battery is there.
inline int batteryPercent(int mv) {
  static const int T[][2] = {{3000, 0}, {3450, 5}, {3680, 10}, {3740, 20}, {3770, 30}, {3790, 40}, {3820, 50}, {3870, 60}, {3920, 70}, {3980, 80}, {4060, 90}, {4180, 100}};
  if (mv < 2500 || mv > 4500) return -1;
  if (mv <= T[0][0]) return 0;
  for (int i = 1; i < 12; i++) if (mv < T[i][0]) return T[i - 1][1] + (mv - T[i - 1][0]) * (T[i][1] - T[i - 1][1]) / (T[i][0] - T[i - 1][0]);
  return 100;
}
}  // namespace snifr
