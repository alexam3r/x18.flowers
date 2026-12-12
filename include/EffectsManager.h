#pragma once

#include <cstdint>

#include "Config.h"

class LedPanel;
class IEffectsObserver;

// Short visual decorative effects selectable from Home Assistant and
// auto-rotated every 8-10 minutes (except Glitch, which keeps its own 3-4 min
// schedule).
enum class EffectKind : uint8_t {
  None = 0,
  Breathing,
  Clouds,
  Shimmer,
  Candle,
  Storm,
  Glitch,
};

const char* effectKindName(EffectKind kind);
bool parseEffectKind(const char* name, EffectKind& out);

// Effects engine: per-panel cascade scheduler, symmetric NVS-based Sunrise and
// Sunset, Nightlight mode, randomized short decorative effects (Breathing,
// Clouds, Shimmer, Candle, Storm), Glitch generator and non-destructive Notify.
class EffectsManager {
 public:
  void begin(LedPanel* panels, uint8_t panelCount, IEffectsObserver* observer);

  // Called from loop(): advances sunrise, sunset, cascades, short effects,
  // glitch and notify pulses.
  void update();

  // Group commands from MQTT.
  void setFullLight(bool on);
  void setTopLight(bool on);
  void setBottomLight(bool on);

  // Sunrise: ramps all shelves from 0% to their NVS brightness setpoints over
  // config.sunriseMinutes() (default 2 h). Requires a dark shelf.
  bool startSunrise();
  void stopSunrise();

  // Sunset: ramps lit shelves linearly to 0% over config.sunsetMinutes()
  // (default 2 h). OFF cancels sunset and turns the shelf off.
  bool startSunset();
  void stopSunset();

  // Nightlight: soft bedroom glow (3% L*) without changing NVS setpoints.
  bool startNightlight();
  void stopNightlight();

  // Breathing wave (startWave topic: GO/ON starts, OFF cancels).
  bool startBreathingWave();
  void stopBreathingWave();

  // Unified effect control (effect topic / HA select).
  bool startEffect(EffectKind kind);
  void stopActiveEffect();

  // Non-destructive 2-pulse notification on one shelf (0..4) or all (-1).
  bool triggerNotify(int8_t panelIndex);

  // Manual overrides from MQTT commands.
  // Global override cancels cascades, transient effects, nightlight, sunrise
  // and sunset without turning panels off (so global brightness smoothly fades).
  void onManualOverride();
  // Per-panel override removes only panelIndex from cascades/sunrise/sunset/
  // nightlight and cancels transient effects.
  void onManualOverrideForPanel(uint8_t panelIndex);

  // Used by NetworkManager anti-echo: when a panel is visually driven by
  // Sunrise, Sunset or Nightlight, an ON or same-brightness command must still
  // pass through to restore the panel's setpoint.
  bool isPanelUnderOverrideableMode(uint8_t panelIndex) const;
  bool anyPanelUnderOverrideableMode() const;

  bool sunriseActive() const { return _sunriseActive; }
  bool sunsetActive() const { return _sunsetActive; }
  bool nightlightActive() const { return _nightlightActive; }
  bool breathingActive() const { return _breathing.active; }
  bool glitchActive() const { return _glitch.active; }
  bool notifyActive() const { return _notify.active; }
  EffectKind activeEffect() const;
  const char* activeEffectName() const { return effectKindName(activeEffect()); }

 private:
  struct PendingPanelAction {
    bool active = false;
    bool turnOn = false;
    uint32_t executeAtMs = 0;
  };

  struct BreathingWave {
    bool active = false;
    uint8_t sequence[cfg::kPanelCount] = {};
    uint8_t count = 0;
    uint8_t index = 0;
    uint32_t lastStepMs = 0;
  };

  struct AmbientEffect {
    EffectKind kind = EffectKind::None;
    uint32_t startMs = 0;
    uint32_t durationMs = 0;
    uint32_t lastFrameMs = 0;
    bool panelActive[cfg::kPanelCount] = {};
    float basePercent[cfg::kPanelCount] = {};
  };

  struct Glitch {
    bool active = false;
    uint8_t panelIndex = 0;
    uint32_t endMs = 0;
    uint32_t nextFlickerMs = 0;
    uint16_t originalDuty = 0;
  };

  struct NotifyPulse {
    bool active = false;
    bool panelActive[cfg::kPanelCount] = {};
    uint16_t savedDuty[cfg::kPanelCount] = {};
    uint16_t pulseDuty[cfg::kPanelCount] = {};
    uint8_t phase = 0;
    uint32_t nextPhaseMs = 0;
  };

  void scheduleCascade(const uint8_t* sequence, uint8_t count, bool turnOn);
  void updateCascades();
  void cancelAllCascades();
  bool anyCascadeActive() const;
  bool groupMatchesTarget(const uint8_t* sequence, uint8_t count,
                          bool turnOn) const;

  void updateSunrise();
  void finishSunrise();
  bool cancelSunriseSilent();
  bool cancelSunrisePanelSilent(uint8_t panelIndex);
  bool anySunrisePanelActive() const;

  void updateSunset();
  void finishSunset();
  bool cancelSunsetSilent();
  bool cancelSunsetPanelSilent(uint8_t panelIndex);
  bool anySunsetPanelActive() const;

  bool cancelNightlightSilent();
  void turnPanelsOffQuick(const uint8_t* indices, uint8_t count);

  bool startBreathingWaveInternal(bool requireAllOn);
  void stepBreathingWave();
  void updateBreathingWave();
  void finishBreathingWave();
  void cancelBreathingWave();

  bool startAmbientEffect(EffectKind kind, bool requireAllOn);
  void updateAmbientEffect();
  void finishAmbientEffect(bool restoreSmoothly);

  bool triggerGlitchNow();
  void updateGlitch();
  void cancelGlitch(bool restorePwm);

  void updateNotify();
  void cancelNotify();

  void startRandomAutoEffect();
  void cancelTransientEffects();
  void resetAutoEffectSchedule();
  void scheduleNextGlitch();

  LedPanel* _panels = nullptr;
  uint8_t _panelCount = 0;
  IEffectsObserver* _observer = nullptr;

  bool _sunriseActive = false;
  uint32_t _sunriseStartMs = 0;
  uint32_t _sunriseDurationMs = 0;
  uint32_t _sunriseLastStepMs = 0;
  float _sunriseTargetPercent[cfg::kPanelCount] = {};
  bool _sunrisePanelActive[cfg::kPanelCount] = {};

  bool _sunsetActive = false;
  uint32_t _sunsetStartMs = 0;
  uint32_t _sunsetDurationMs = 0;
  uint32_t _sunsetLastStepMs = 0;
  float _sunsetStartPercent[cfg::kPanelCount] = {};
  bool _sunsetPanelActive[cfg::kPanelCount] = {};

  bool _nightlightActive = false;

  PendingPanelAction _pending[cfg::kPanelCount];

  BreathingWave _breathing;
  AmbientEffect _ambient;
  EffectKind _lastAutoEffect = EffectKind::None;
  uint32_t _autoEffectLastMs = 0;
  uint32_t _autoEffectIntervalMs = 0;

  Glitch _glitch;
  uint32_t _glitchLastMs = 0;
  uint32_t _glitchIntervalMs = 0;

  NotifyPulse _notify;
};
