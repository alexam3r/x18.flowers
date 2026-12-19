#pragma once

#include <cstdint>

#include "Config.h"

class LedPanel;
class IEffectsObserver;

// Short visual decorative effects selectable from Home Assistant.
// Breathing and Candle rotate randomly every 8-10 minutes; Glitch keeps its
// own 3-4 minute schedule.
enum class EffectKind : uint8_t {
  None = 0,
  Breathing,
  Candle,
  Glitch,
};

const char* effectKindName(EffectKind kind);
bool parseEffectKind(const char* name, EffectKind& out);

// Effective transition state exposed for MQTT telemetry and Home Assistant.
struct TransitionStatus {
  const char* mode = "none";  // "none" | "sunrise" | "sunset"
  uint8_t progress = 0;       // 0..100
  uint16_t remainingMin = 0;  // ceil(remainingMs / 60000); 0 when mode == "none"
};

// Effects engine: per-panel cascade scheduler, symmetric NVS-based Sunrise and
// Sunset, Breathing wave with configurable dip floor (+/-5% jitter), Candle
// ambient flicker and Glitch generator.
class EffectsManager {
 public:
  void begin(LedPanel* panels, uint8_t panelCount, IEffectsObserver* observer);

  // Called from loop(): advances sunrise, sunset, cascades, breathing, candle
  // and glitch.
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

  // Breathing wave (startWave topic: GO/ON starts, OFF cancels).
  bool startBreathingWave();
  void stopBreathingWave();

  // Unified effect control (effect topic / HA select).
  bool startEffect(EffectKind kind);
  void stopActiveEffect();

  // Manual overrides from MQTT commands.
  void onManualOverride(bool notifyStatus = true);
  void onManualOverrideForPanel(uint8_t panelIndex, bool notifyStatus = true);

  // Used by NetworkManager anti-echo: when a panel is visually driven by
  // Sunrise or Sunset, an ON or same-brightness command must still pass through
  // to restore the panel's saved setpoint.
  bool isPanelUnderOverrideableMode(uint8_t panelIndex) const;
  bool anyPanelUnderOverrideableMode() const;

  bool sunriseActive() const { return _sunriseActive; }
  bool sunsetActive() const { return _sunsetActive; }
  bool transitionActive() const { return _sunriseActive || _sunsetActive; }
  TransitionStatus transitionStatus() const;
  uint8_t panelActualBrightness(uint8_t panelIndex) const;
  uint8_t overallActualBrightness() const;
  bool breathingActive() const { return _breathing.active; }
  bool glitchActive() const { return _glitch.active; }
  float lastBreathingFloorPercent() const { return _breathing.floorPercent; }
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
    float floorPercent = 0.0f;
  };

  struct CandleEffect {
    bool active = false;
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

  void setPanelsSimultaneous(const uint8_t* indices, uint8_t count,
                             bool turnOn);

  bool startBreathingWaveInternal(bool requireAllOn);
  void stepBreathingWave();
  void updateBreathingWave();
  void finishBreathingWave();
  void cancelBreathingWave();

  bool startCandleEffect(bool requireAllOn);
  void updateCandleEffect();
  void finishCandleEffect(bool restoreSmoothly);

  bool triggerGlitchNow();
  void updateGlitch();
  void cancelGlitch(bool restorePwm);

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

  PendingPanelAction _pending[cfg::kPanelCount];

  BreathingWave _breathing;
  CandleEffect _candle;
  uint32_t _autoEffectLastMs = 0;
  uint32_t _autoEffectIntervalMs = 0;

  Glitch _glitch;
  uint32_t _glitchLastMs = 0;
  uint32_t _glitchIntervalMs = 0;
};
