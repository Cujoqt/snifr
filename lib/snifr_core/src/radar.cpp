#include "radar.h"
#include <math.h>
namespace snifr {
static const double DEG = M_PI / 180;

void Direction::add(float h, int rssi) {
  float w = fmodf(h, 360); if (w < 0) w += 360;
  double c = cos(w * DEG), s = sin(w * DEG);
  n_++; c_ += c; s_ += s; cc_ += c * c; ss_ += s * s; cs_ += c * s; r_ += rssi; rc_ += rssi * c; rs_ += rssi * s; rr_ += (double)rssi * rssi;
  sectors_ |= 1u << ((int)(w / 45) & 7);
  if (rssi > best_) { best_ = rssi; bestAt_ = w; }
}

// Fits one smooth wave, strength = m + a cos(h) + b sin(h), to every reading. Its top is the direction,
// opposite the dip. Using all readings copes with noise better than taking the single weakest one.
Side Direction::solve(float& angle) const {
  int covered = 0;
  for (int i = 0; i < 8; i++) covered += sectors_ >> i & 1;
  if (n_ < 8 || covered < 6) return Side::TooFew;
  double n = n_, cc = cc_ - c_ * c_ / n, ss = ss_ - s_ * s_ / n, cs = cs_ - c_ * s_ / n;
  double rc = rc_ - r_ * c_ / n, rs = rs_ - r_ * s_ / n, det = cc * ss - cs * cs;
  if (det < 1e-3) return Side::TooFew;
  double a = (rc * ss - rs * cs) / det, b = (rs * cc - rc * cs) / det;
  double left = rr_ - r_ * r_ / n - a * rc - b * rs;                    // what the wave doesn't explain
  double amp = sqrt(a * a + b * b), noise = sqrt(fmax(left, 0) / (n - 3) * 2 / n);
  if (amp < 1.5 || amp < 2.5 * noise) return Side::Unclear;
  double at = atan2(b, a) / DEG;
  angle = (float)(at < 0 ? at + 360 : at);
  return Side::Found;
}

const char* sideName(float a) {
  static const char* N[8] = {"ahead", "ahead, to the right", "to your right", "behind, to the right", "behind you", "behind, to the left", "to your left", "ahead, to the left"};
  return N[(int)(fmodf(a + 22.5f, 360) / 45) & 7];
}

void TurnMeter::update(const float a[3], const float g[3], uint32_t now) {
  if (first_) { first_ = false; last_ = window_ = now; n_ = 0; }
  float dt = (now - last_) / 1000.0f;
  last_ = now;
  if (turning_) {
    float len = sqrtf(a[0] * a[0] + a[1] * a[1] + a[2] * a[2]);
    if (len > 0.3f && dt < 0.5f) {
      float up = 0;
      for (int i = 0; i < 3; i++) up += (g[i] - bias_[i]) * a[i] / len;
      heading_ -= up * dt;  // the gyro counts left turns as positive
    }
    n_ = 0; window_ = now;
    return;
  }
  // While Snifr is held still for a second, learn the gyro's own small error.
  for (int i = 0; i < 3; i++) {
    if (!n_) { lo_[i] = hi_[i] = g[i]; sum_[i] = 0; }
    if (g[i] < lo_[i]) lo_[i] = g[i];
    if (g[i] > hi_[i]) hi_[i] = g[i];
    sum_[i] += g[i];
  }
  n_++;
  if (now - window_ < 1000) return;
  bool still = true;
  for (int i = 0; i < 3; i++) still = still && hi_[i] - lo_[i] < 2.0f && fabsf(sum_[i] / n_) < 15;
  if (still) for (int i = 0; i < 3; i++) bias_[i] = sum_[i] / n_;
  n_ = 0; window_ = now;
}
}  // namespace snifr
