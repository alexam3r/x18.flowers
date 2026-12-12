#pragma once

#include <cmath>
#include <cstdint>

// CIE 1931 perceptual brightness conversion.
//
// Input is the perceived lightness L* in percent (0..100). The output is a
// 12-bit LEDC duty cycle (0..4095) for 4 kHz PWM.
//
//   Y = L* / 903.2963                 for L* <= 8   ((29/3)^3 = 24389/27)
//   Y = ((L* + 16) / 116)^3           for L* > 8
//   PWM = round(Y * 4095)
//
// Using the exact CIE 1931 slope 903.2963 keeps the piecewise curve strictly
// C1-continuous and monotonic at L* = 8.0 (Y = 0.00885645).
//
// Fading must interpolate L* (not the duty cycle) and call percentToDuty()
// for every step; otherwise low brightness levels jump visibly.
namespace cie1931 {

constexpr float kMinPercent = 0.0f;
constexpr float kMaxPercent = 100.0f;
constexpr uint16_t kMaxDuty = 4095;
constexpr float kLinearSlope = 903.2963f;     // (29 / 3)^3 = 24389 / 27
constexpr float kJunctionY = 0.0088564516f;   // (24 / 116)^3 = 8 / 903.2963

// Clamps to [0..100]. NaN and negative values map to 0.
inline float clampPercent(float percent) {
  if (!(percent > kMinPercent)) return kMinPercent;
  if (percent > kMaxPercent) return kMaxPercent;
  return percent;
}

// Perceived lightness L* [%] -> relative luminance Y [0..1].
inline float percentToLuminance(float percent) {
  const float lightness = clampPercent(percent);
  if (lightness <= 8.0f) {
    return lightness / kLinearSlope;
  }
  const float t = (lightness + 16.0f) / 116.0f;
  return t * t * t;
}

// Perceived lightness L* [%] -> 12-bit PWM duty.
inline uint16_t percentToDuty(float percent) {
  const float luminance = percentToLuminance(percent);
  long duty = std::lroundf(luminance * static_cast<float>(kMaxDuty));
  if (duty < 0) return 0;
  if (duty > kMaxDuty) return kMaxDuty;
  return static_cast<uint16_t>(duty);
}

// Inverse mapping, useful for diagnostics/tests. Quantisation means the
// round-trip is approximate.
inline float dutyToPercent(uint16_t duty) {
  if (duty == 0) return 0.0f;
  const float luminance = static_cast<float>(duty) / static_cast<float>(kMaxDuty);
  const float lightness =
      luminance <= kJunctionY ? luminance * kLinearSlope
                              : 116.0f * std::cbrtf(luminance) - 16.0f;
  return clampPercent(lightness);
}

}  // namespace cie1931
