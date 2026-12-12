#pragma once

#include <cstdint>

#include "Config.h"

// One shelf: an independent 12-bit LEDC channel with its own NVS-backed target
// brightness, continuous time-based CIE1931 fade state machine, breathing
// animation, effect overlay and raw-PWM hook (used by Glitch / Storm / Notify).
//
// Perceptual brightness L* is always converted through CIE1931 before reaching
// the LEDC peripheral.
class LedPanel {
 public:
  LedPanel() = default;

  // Attaches the pin to LEDC (4 kHz, 12 bit) and drives it low.
  bool begin(uint8_t pin, uint8_t id);

  // Advances the fade/breathing state machine. Must be called from loop().
  void update();

  // Turns the shelf on/off with a smooth fade. The panel keeps its own
  // brightness setpoint while off, so the next ON restores it.
  void setOn(bool on, float durationSec = -1.0f);

  // Sets the individual brightness setpoint (1..100 %). When the panel is on it
  // fades to the new value; when off it only remembers it.
  void setBrightnessPercent(float percent, float durationSec = -1.0f);

  // Fades to 0 % and immediately back to the panel's own brightness setpoint.
  // Returns false if the panel is off or already breathing.
  bool startBreathing(float durationSec = cfg::kBreathHalfDurationSec);

  // Cancels an active breathing animation and smoothly returns to setpoint.
  void cancelBreathing();

  // Direct duty cycle write, bypassing the fade state machine and without
  // changing _currentPercent / _currentDuty. Used by Glitch and its restore.
  void setRawPwm(uint16_t duty);

  // Drives visible perceived brightness L* directly (Sunrise, Sunset,
  // Nightlight, Clouds, Shimmer, Candle, Storm) while leaving the user's
  // brightness setpoint (_panelBrightnessPercent) untouched.
  void setEffectPercent(float percent, bool markOn = true);

  // Smoothly fades visible light to targetPercent without changing
  // _panelBrightnessPercent or logical ON state (used by Nightlight entry).
  void fadeEffectTo(float targetPercent, float durationSec, bool markOn = true);

  // Ends Sunrise/Sunset/Nightlight with the panel logically OFF while keeping
  // the user's brightness setpoint intact.
  void finishEffectOff();

  bool isOn() const { return _isOn; }
  bool isFading() const { return _fading; }
  bool isBreathing() const { return _breathing; }

  uint8_t id() const { return _id; }
  uint8_t pin() const { return _pin; }
  float brightnessPercent() const { return _panelBrightnessPercent; }
  float currentPercent() const { return _currentPercent; }
  uint16_t currentDuty() const { return _currentDuty; }

 private:
  void fadeTo(float targetPercent, float durationSec, bool smoothstep);
  void applyPercent(float percent, bool forceWrite = false);
  void writeDuty(uint16_t duty);

  uint8_t _pin = 0;
  uint8_t _id = 0;
#if !defined(ESP_ARDUINO_VERSION_MAJOR) || ESP_ARDUINO_VERSION_MAJOR < 3
  uint8_t _channel = 0;
#endif
  bool _initialized = false;

  bool _isOn = false;
  float _panelBrightnessPercent =
      static_cast<float>(cfg::kDefaultBrightnessPercent);

  float _currentPercent = 0.0f;
  uint16_t _currentDuty = 0;

  bool _fading = false;
  bool _smoothstep = true;
  float _fadeStartPercent = 0.0f;
  float _fadeTargetPercent = 0.0f;
  uint32_t _fadeStartMs = 0;
  uint32_t _fadeDurationMs = 0;
  uint32_t _lastFadeUpdateMs = 0;

  bool _breathing = false;
  bool _breathPhaseDown = false;
  float _breathDurationSec = cfg::kBreathHalfDurationSec;
};
