#include "LedPanel.h"

#include <cmath>

#include "Cie1931.h"
#include "PlatformHal.h"

static_assert(cie1931::kMaxDuty == cfg::kPwmMaxDuty,
              "CIE1931 max duty must match the 12-bit PWM range");

namespace {
constexpr float kMinFadeSec = 0.1f;
constexpr float kMinBreathSec = 0.1f;
// Short interactive transitions get a gentle S-curve; long fades stay linear L*.
constexpr float kSmoothstepMaxSec = 10.0f;

inline float applySmoothstep(float t) { return t * t * (3.0f - 2.0f * t); }
}  // namespace

bool LedPanel::begin(uint8_t pin, uint8_t id) {
  if (_initialized) return true;

  _pin = pin;
  _id = id;
  const uint8_t channel = (id > 0) ? static_cast<uint8_t>(id - 1) : 0;
#if !defined(ESP_ARDUINO_VERSION_MAJOR) || ESP_ARDUINO_VERSION_MAJOR < 3
  _channel = channel;
#endif

  if (!hal::pwmAttach(_pin, channel, cfg::kPwmFreqHz, cfg::kPwmResolutionBits)) {
    FLOWERS_LOGF("PANEL %u: LEDC attach failed on GPIO %u\n",
                 static_cast<unsigned>(_id), static_cast<unsigned>(_pin));
    return false;
  }

  _isOn = false;
  _fading = false;
  _breathing = false;
  _currentPercent = 0.0f;
  _currentDuty = 0;
  _initialized = true;
  writeDuty(0);
  return true;
}

void LedPanel::setOn(bool on, float durationSec) {
  if (_breathing) cancelBreathing();
  _isOn = on;
  const float effectiveSec = (durationSec < 0.0f) ? config.fadeTimeSec() : durationSec;
  fadeTo(on ? _panelBrightnessPercent : 0.0f, effectiveSec,
         effectiveSec <= kSmoothstepMaxSec);
}

void LedPanel::setBrightnessPercent(float percent, float durationSec) {
  float requested = percent;
  if (!(requested >= static_cast<float>(cfg::kMinBrightnessPercent))) {
    requested = static_cast<float>(cfg::kMinBrightnessPercent);
  }
  if (requested > static_cast<float>(cfg::kMaxBrightnessPercent)) {
    requested = static_cast<float>(cfg::kMaxBrightnessPercent);
  }

  _panelBrightnessPercent = requested;

  if (!_isOn) return;

  if (_breathing) cancelBreathing();
  const float effectiveSec = (durationSec < 0.0f) ? config.fadeTimeSec() : durationSec;
  fadeTo(_panelBrightnessPercent, effectiveSec,
         effectiveSec <= kSmoothstepMaxSec);
}

bool LedPanel::startBreathing(float durationSec) {
  if (!_initialized || !_isOn || _breathing) return false;

  _breathing = true;
  _breathPhaseDown = true;
  _breathDurationSec = (durationSec < kMinBreathSec) ? kMinBreathSec : durationSec;

  fadeTo(0.0f, _breathDurationSec, true);
  return true;
}

void LedPanel::cancelBreathing() {
  if (!_breathing) return;
  _breathing = false;
  _breathPhaseDown = false;
  const float sec = config.fadeTimeSec();
  fadeTo(_isOn ? _panelBrightnessPercent : 0.0f, sec, sec <= kSmoothstepMaxSec);
}

void LedPanel::setRawPwm(uint16_t duty) {
  if (!_initialized) return;
  if (duty > cie1931::kMaxDuty) duty = cie1931::kMaxDuty;
  writeDuty(duty);
}

void LedPanel::setEffectPercent(float percent, bool markOn) {
  if (!_initialized) return;

  _fading = false;
  _breathing = false;
  if (markOn) {
    _isOn = true;
  }
  applyPercent(percent);
}

void LedPanel::fadeEffectTo(float targetPercent, float durationSec, bool markOn) {
  if (!_initialized) return;

  _breathing = false;
  if (markOn) {
    _isOn = true;
  }
  const float effectiveSec = (durationSec < 0.0f) ? config.fadeTimeSec() : durationSec;
  fadeTo(targetPercent, effectiveSec, effectiveSec <= kSmoothstepMaxSec);
}

void LedPanel::finishEffectOff() {
  if (!_initialized) return;

  _fading = false;
  _breathing = false;
  _isOn = false;
  _currentPercent = 0.0f;
  _currentDuty = 0;
  writeDuty(0);
}

void LedPanel::update() {
  if (!_initialized || !_fading) return;

  const uint32_t now = hal::nowMs();
  const uint32_t elapsed = now - _fadeStartMs;

  if (elapsed >= _fadeDurationMs) {
    _fading = false;
    applyPercent(_fadeTargetPercent, true);

    if (!_breathing) return;

    if (_breathPhaseDown) {
      // Bottom of the breath reached: climb back to this panel's own setpoint.
      _breathPhaseDown = false;
      fadeTo(_panelBrightnessPercent, _breathDurationSec, true);
    } else {
      _breathing = false;
    }
    return;
  }

  if (now - _lastFadeUpdateMs < cfg::kFadeUpdateIntervalMs) {
    return;
  }
  _lastFadeUpdateMs = now;

  float t = static_cast<float>(elapsed) / static_cast<float>(_fadeDurationMs);
  if (_smoothstep) {
    t = applySmoothstep(t);
  }
  applyPercent(_fadeStartPercent + (_fadeTargetPercent - _fadeStartPercent) * t);
}

void LedPanel::fadeTo(float targetPercent, float durationSec, bool smoothstep) {
  targetPercent = cie1931::clampPercent(targetPercent);

  if (durationSec < 0.0f) {
    durationSec = config.fadeTimeSec();
  }
  if (durationSec < kMinFadeSec) {
    durationSec = kMinFadeSec;
  }

  if (!_initialized) {
    _currentPercent = targetPercent;
    _fading = false;
    return;
  }

  if (!_breathing && fabsf(targetPercent - _currentPercent) <= 0.005f) {
    applyPercent(targetPercent, true);
    _fading = false;
    return;
  }

  const uint32_t durationMs =
      static_cast<uint32_t>(std::lroundf(durationSec * 1000.0f));
  const uint32_t now = hal::nowMs();

  _fadeStartPercent = _currentPercent;
  _fadeTargetPercent = targetPercent;
  _fadeStartMs = now;
  _fadeDurationMs = (durationMs < 1u) ? 1u : durationMs;
  _lastFadeUpdateMs = now;
  _smoothstep = smoothstep;
  _fading = true;
}

void LedPanel::applyPercent(float percent, bool forceWrite) {
  const float clamped = cie1931::clampPercent(percent);
  const uint16_t duty = cie1931::percentToDuty(clamped);
  _currentPercent = clamped;
  if (forceWrite || duty != _currentDuty) {
    _currentDuty = duty;
    writeDuty(_currentDuty);
  }
}

void LedPanel::writeDuty(uint16_t duty) {
#if defined(ESP_ARDUINO_VERSION_MAJOR) && ESP_ARDUINO_VERSION_MAJOR >= 3
  hal::pwmWrite(_pin, 0, duty);
#else
  hal::pwmWrite(_pin, _channel, duty);
#endif
}
