#include "EffectsManager.h"

#include <cmath>
#include <cstring>

#include "Cie1931.h"
#include "IEffectsObserver.h"
#include "LedPanel.h"
#include "PlatformHal.h"

namespace {
constexpr float kPi = 3.14159265f;
constexpr float kTwoPi = 6.28318530f;

// Short decorative effect durations (non-intrusive visual decorations).
constexpr uint32_t kAmbientFrameMs = 30;
constexpr uint32_t kCloudsStaggerMs = 1500;
constexpr uint32_t kCloudsShelfDurationMs = 9000;
constexpr uint32_t kCloudsTotalMs =
    (cfg::kPanelCount - 1) * kCloudsStaggerMs + kCloudsShelfDurationMs;  // 15s
constexpr uint32_t kShimmerTotalMs = 18000;                              // 18s
constexpr uint32_t kCandleTotalMs = 20000;                               // 20s
constexpr uint32_t kStormTotalMs = 14000;                                // 14s

// Non-destructive notification pulse timing (2 pulses = 4 phases x 220 ms).
constexpr uint32_t kNotifyPhaseMs = 220;
constexpr uint8_t kNotifyPhaseCount = 4;

inline float smoothstep01(float t) {
  if (t <= 0.0f) return 0.0f;
  if (t >= 1.0f) return 1.0f;
  return t * t * (3.0f - 2.0f * t);
}

inline float trapezoidEnvelope(uint32_t elapsedMs, uint32_t totalMs,
                               uint32_t rampMs) {
  if (elapsedMs < rampMs) {
    return smoothstep01(static_cast<float>(elapsedMs) /
                        static_cast<float>(rampMs));
  }
  if (elapsedMs + rampMs > totalMs) {
    return smoothstep01(static_cast<float>(totalMs - elapsedMs) /
                        static_cast<float>(rampMs));
  }
  return 1.0f;
}

inline float lightningPulse(float dtMs) {
  if (dtMs < 0.0f || dtMs > 500.0f) return 0.0f;
  // Double-flash: main strike + weaker secondary flicker 150 ms later.
  float primary = std::exp(-dtMs / 85.0f);
  float secondary =
      (dtMs >= 150.0f) ? 0.65f * std::exp(-(dtMs - 150.0f) / 70.0f) : 0.0f;
  float combined = primary + secondary;
  return (combined > 1.0f) ? 1.0f : combined;
}

constexpr EffectKind kAutoRotationPool[] = {
    EffectKind::Breathing, EffectKind::Clouds, EffectKind::Shimmer,
    EffectKind::Candle,    EffectKind::Storm,
};
constexpr uint8_t kAutoRotationCount =
    static_cast<uint8_t>(sizeof(kAutoRotationPool) / sizeof(kAutoRotationPool[0]));

}  // namespace

const char* effectKindName(EffectKind kind) {
  switch (kind) {
    case EffectKind::Breathing:
      return "breathing";
    case EffectKind::Clouds:
      return "clouds";
    case EffectKind::Shimmer:
      return "shimmer";
    case EffectKind::Candle:
      return "candle";
    case EffectKind::Storm:
      return "storm";
    case EffectKind::Glitch:
      return "glitch";
    case EffectKind::None:
    default:
      return "none";
  }
}

bool parseEffectKind(const char* name, EffectKind& out) {
  if (name == nullptr) return false;
  if (std::strcmp(name, "none") == 0 || std::strcmp(name, "off") == 0 ||
      std::strcmp(name, "OFF") == 0) {
    out = EffectKind::None;
    return true;
  }
  if (std::strcmp(name, "breathing") == 0) {
    out = EffectKind::Breathing;
    return true;
  }
  if (std::strcmp(name, "clouds") == 0) {
    out = EffectKind::Clouds;
    return true;
  }
  if (std::strcmp(name, "shimmer") == 0) {
    out = EffectKind::Shimmer;
    return true;
  }
  if (std::strcmp(name, "candle") == 0) {
    out = EffectKind::Candle;
    return true;
  }
  if (std::strcmp(name, "storm") == 0) {
    out = EffectKind::Storm;
    return true;
  }
  if (std::strcmp(name, "glitch") == 0) {
    out = EffectKind::Glitch;
    return true;
  }
  return false;
}

void EffectsManager::begin(LedPanel* panels, uint8_t panelCount,
                           IEffectsObserver* observer) {
  _panels = panels;
  _panelCount =
      (panelCount > cfg::kPanelCount) ? cfg::kPanelCount : panelCount;
  _observer = observer;

  _sunriseActive = false;
  _sunriseStartMs = 0;
  _sunriseDurationMs = 0;
  _sunriseLastStepMs = 0;

  _sunsetActive = false;
  _sunsetStartMs = 0;
  _sunsetDurationMs = 0;
  _sunsetLastStepMs = 0;

  _nightlightActive = false;

  for (uint8_t i = 0; i < cfg::kPanelCount; ++i) {
    _sunriseTargetPercent[i] = 0.0f;
    _sunrisePanelActive[i] = false;
    _sunsetStartPercent[i] = 0.0f;
    _sunsetPanelActive[i] = false;
    _pending[i] = PendingPanelAction{};
  }

  _breathing = BreathingWave{};
  _ambient = AmbientEffect{};
  _lastAutoEffect = EffectKind::None;
  resetAutoEffectSchedule();

  _glitch = Glitch{};
  scheduleNextGlitch();

  _notify = NotifyPulse{};
}

EffectKind EffectsManager::activeEffect() const {
  if (_breathing.active) return EffectKind::Breathing;
  if (_ambient.kind != EffectKind::None) return _ambient.kind;
  if (_glitch.active) return EffectKind::Glitch;
  return EffectKind::None;
}

bool EffectsManager::isPanelUnderOverrideableMode(uint8_t panelIndex) const {
  if (panelIndex >= _panelCount) return false;
  if (_sunriseActive && _sunrisePanelActive[panelIndex]) return true;
  if (_sunsetActive && _sunsetPanelActive[panelIndex]) return true;
  if (_nightlightActive) return true;
  return false;
}

bool EffectsManager::anyPanelUnderOverrideableMode() const {
  if (_nightlightActive) return true;
  if (_sunriseActive && anySunrisePanelActive()) return true;
  if (_sunsetActive && anySunsetPanelActive()) return true;
  return false;
}

void EffectsManager::update() {
  if (_panels == nullptr) return;

  updateNotify();
  updateSunrise();
  updateSunset();
  updateCascades();

  if (_ambient.kind == EffectKind::None && !_breathing.active &&
      hal::nowMs() - _autoEffectLastMs >= _autoEffectIntervalMs) {
    startRandomAutoEffect();
  }

  updateBreathingWave();
  updateAmbientEffect();
  updateGlitch();
}

void EffectsManager::onManualOverride() {
  cancelNotify();
  cancelTransientEffects();
  cancelAllCascades();

  bool notifyStatus = false;
  if (cancelSunriseSilent()) {
    if (_observer != nullptr) _observer->onSunriseStateChanged();
    notifyStatus = true;
  }
  if (cancelSunsetSilent()) {
    if (_observer != nullptr) _observer->onSunsetStateChanged();
    notifyStatus = true;
  }
  if (cancelNightlightSilent()) {
    if (_observer != nullptr) _observer->onNightlightStateChanged();
    notifyStatus = true;
  }
  if (notifyStatus && _observer != nullptr) {
    _observer->onStatusChanged();
  }
}

void EffectsManager::onManualOverrideForPanel(uint8_t panelIndex) {
  cancelNotify();
  cancelTransientEffects();
  if (panelIndex < _panelCount) {
    _pending[panelIndex].active = false;
  }

  bool notifyStatus = false;
  if (cancelSunrisePanelSilent(panelIndex)) {
    if (_observer != nullptr) _observer->onSunriseStateChanged();
    notifyStatus = true;
  }
  if (cancelSunsetPanelSilent(panelIndex)) {
    if (_observer != nullptr) _observer->onSunsetStateChanged();
    notifyStatus = true;
  }
  if (cancelNightlightSilent()) {
    if (_observer != nullptr) _observer->onNightlightStateChanged();
    notifyStatus = true;
  }
  if (notifyStatus && _observer != nullptr) {
    _observer->onStatusChanged();
  }
}

// ---------------------------------------------------------------------------
// Sunrise (symmetric 2-hour NVS-based ramp from 0% to saved panel setpoints)
// ---------------------------------------------------------------------------
bool EffectsManager::startSunrise() {
  if (_panels == nullptr || _panelCount == 0 || _sunriseActive ||
      _sunsetActive || _nightlightActive) {
    return false;
  }

  // Allowed only from a completely dark shelf.
  for (uint8_t i = 0; i < _panelCount; ++i) {
    if (_panels[i].isOn() || _panels[i].isFading()) {
      FLOWERS_LOGLN("EFFECTS: sunrise rejected, panels are not off");
      return false;
    }
  }

  cancelNotify();
  cancelAllCascades();
  cancelTransientEffects();

  _sunriseActive = true;
  _sunriseStartMs = hal::nowMs();
  _sunriseDurationMs = config.sunriseDurationMs();
  _sunriseLastStepMs = _sunriseStartMs;

  // NVS setpoints stay the single source of truth: never overwritten to 100%.
  for (uint8_t i = 0; i < _panelCount; ++i) {
    _sunrisePanelActive[i] = true;
    _sunriseTargetPercent[i] = _panels[i].brightnessPercent();
    _panels[i].setEffectPercent(0.0f, true);
    if (_observer != nullptr) {
      _observer->onPanelStateChanged(_panels[i]);
    }
  }

  FLOWERS_LOGF("EFFECTS: sunrise started, %u min\n",
               static_cast<unsigned>(config.sunriseMinutes()));
  if (_observer != nullptr) {
    _observer->onGroupStatesMayHaveChanged();
    _observer->onSunriseStateChanged();
    _observer->onStatusChanged();
  }
  return true;
}

void EffectsManager::stopSunrise() {
  if (!_sunriseActive) return;

  cancelNotify();
  cancelTransientEffects();
  cancelSunriseSilent();
  FLOWERS_LOGLN("EFFECTS: sunrise stopped");

  for (uint8_t i = 0; i < _panelCount; ++i) {
    _panels[i].setOn(false, config.fadeTimeSec());
    if (_observer != nullptr) {
      _observer->onPanelStateChanged(_panels[i]);
    }
  }

  if (_observer != nullptr) {
    _observer->onGroupStatesMayHaveChanged();
    _observer->onSunriseStateChanged();
    _observer->onStatusChanged();
  }
}

void EffectsManager::updateSunrise() {
  if (!_sunriseActive) return;

  if (!anySunrisePanelActive()) {
    if (cancelSunriseSilent() && _observer != nullptr) {
      _observer->onSunriseStateChanged();
      _observer->onStatusChanged();
    }
    return;
  }

  const uint32_t now = hal::nowMs();
  const uint32_t elapsed = now - _sunriseStartMs;

  if (elapsed >= _sunriseDurationMs) {
    finishSunrise();
    return;
  }

  if (now - _sunriseLastStepMs < cfg::kSunStepMs) return;
  _sunriseLastStepMs = now;

  const float progress =
      static_cast<float>(elapsed) / static_cast<float>(_sunriseDurationMs);
  for (uint8_t i = 0; i < _panelCount; ++i) {
    if (!_sunrisePanelActive[i]) continue;
    _panels[i].setEffectPercent(_sunriseTargetPercent[i] * progress, true);
  }
}

void EffectsManager::finishSunrise() {
  if (!_sunriseActive) return;

  for (uint8_t i = 0; i < _panelCount; ++i) {
    if (!_sunrisePanelActive[i]) continue;
    _panels[i].setEffectPercent(_sunriseTargetPercent[i], true);
    _sunrisePanelActive[i] = false;
  }

  _sunriseActive = false;
  FLOWERS_LOGLN("EFFECTS: sunrise complete");
  if (_observer != nullptr) {
    _observer->onSunriseStateChanged();
    _observer->onStatusChanged();
  }
}

bool EffectsManager::cancelSunriseSilent() {
  if (!_sunriseActive) return false;
  _sunriseActive = false;
  for (bool& active : _sunrisePanelActive) active = false;
  return true;
}

bool EffectsManager::cancelSunrisePanelSilent(uint8_t panelIndex) {
  if (!_sunriseActive || panelIndex >= _panelCount ||
      !_sunrisePanelActive[panelIndex]) {
    return false;
  }
  _sunrisePanelActive[panelIndex] = false;
  if (!anySunrisePanelActive()) {
    _sunriseActive = false;
    FLOWERS_LOGLN("EFFECTS: sunrise stopped, no active panels left");
    return true;
  }
  return false;
}

bool EffectsManager::anySunrisePanelActive() const {
  for (uint8_t i = 0; i < _panelCount; ++i) {
    if (_sunrisePanelActive[i]) return true;
  }
  return false;
}

// ---------------------------------------------------------------------------
// Sunset (2-hour NVS-preserving fade from current perceived level to 0%)
// ---------------------------------------------------------------------------
bool EffectsManager::startSunset() {
  if (_panels == nullptr || _panelCount == 0 || _sunsetActive ||
      _sunriseActive) {
    return false;
  }

  uint8_t activeCount = 0;
  for (uint8_t i = 0; i < _panelCount; ++i) {
    if (_panels[i].isOn()) ++activeCount;
  }
  if (activeCount == 0) {
    FLOWERS_LOGLN("EFFECTS: sunset rejected, no panels are on");
    return false;
  }

  cancelNotify();
  cancelAllCascades();
  cancelTransientEffects();
  const bool leftNightlight = cancelNightlightSilent();

  _sunsetActive = true;
  _sunsetStartMs = hal::nowMs();
  _sunsetDurationMs = config.sunsetDurationMs();
  _sunsetLastStepMs = _sunsetStartMs;

  for (uint8_t i = 0; i < _panelCount; ++i) {
    const bool active = _panels[i].isOn();
    _sunsetPanelActive[i] = active;
    if (active) {
      // Fade from the actual current perceived level to prevent an abrupt
      // flash if sunset starts during a fade or breathing dip.
      const float current = _panels[i].currentPercent();
      _sunsetStartPercent[i] =
          (current > 0.5f) ? current : _panels[i].brightnessPercent();
      _panels[i].setEffectPercent(_sunsetStartPercent[i], true);
    } else {
      _sunsetStartPercent[i] = 0.0f;
    }
  }

  FLOWERS_LOGF("EFFECTS: sunset started, %u panel(s), %u min\n",
               static_cast<unsigned>(activeCount),
               static_cast<unsigned>(config.sunsetMinutes()));
  if (_observer != nullptr) {
    if (leftNightlight) _observer->onNightlightStateChanged();
    _observer->onSunsetStateChanged();
    _observer->onStatusChanged();
  }
  return true;
}

void EffectsManager::stopSunset() {
  // Without an active sunset this remains a full-shelf OFF (kept by user
  // request: convenient for turning everything off early before sleep).
  if (!_sunsetActive) {
    setFullLight(false);
    return;
  }

  cancelNotify();
  cancelAllCascades();
  cancelTransientEffects();
  cancelSunsetSilent();

  uint8_t all[cfg::kPanelCount];
  for (uint8_t i = 0; i < _panelCount; ++i) all[i] = i;
  turnPanelsOffQuick(all, _panelCount);

  if (_observer != nullptr) {
    _observer->onSunsetStateChanged();
    _observer->onGroupStatesMayHaveChanged();
    _observer->onStatusChanged();
  }
}

void EffectsManager::updateSunset() {
  if (!_sunsetActive) return;

  if (!anySunsetPanelActive()) {
    if (cancelSunsetSilent() && _observer != nullptr) {
      _observer->onSunsetStateChanged();
      _observer->onStatusChanged();
    }
    return;
  }

  const uint32_t now = hal::nowMs();
  const uint32_t elapsed = now - _sunsetStartMs;

  if (elapsed >= _sunsetDurationMs) {
    finishSunset();
    return;
  }

  if (now - _sunsetLastStepMs < cfg::kSunStepMs) return;
  _sunsetLastStepMs = now;

  const float progress =
      static_cast<float>(elapsed) / static_cast<float>(_sunsetDurationMs);
  for (uint8_t i = 0; i < _panelCount; ++i) {
    if (!_sunsetPanelActive[i]) continue;
    _panels[i].setEffectPercent(_sunsetStartPercent[i] * (1.0f - progress),
                                true);
  }
}

void EffectsManager::finishSunset() {
  if (!_sunsetActive) return;

  for (uint8_t i = 0; i < _panelCount; ++i) {
    if (!_sunsetPanelActive[i]) continue;
    _panels[i].finishEffectOff();
    _sunsetPanelActive[i] = false;
    if (_observer != nullptr) {
      _observer->onPanelStateChanged(_panels[i]);
    }
  }

  _sunsetActive = false;
  FLOWERS_LOGLN("EFFECTS: sunset complete, panels off");
  if (_observer != nullptr) {
    _observer->onSunsetStateChanged();
    _observer->onGroupStatesMayHaveChanged();
    _observer->onStatusChanged();
  }
}

bool EffectsManager::cancelSunsetSilent() {
  if (!_sunsetActive) return false;
  _sunsetActive = false;
  for (bool& active : _sunsetPanelActive) active = false;
  FLOWERS_LOGLN("EFFECTS: sunset cancelled");
  return true;
}

bool EffectsManager::cancelSunsetPanelSilent(uint8_t panelIndex) {
  if (!_sunsetActive || panelIndex >= _panelCount ||
      !_sunsetPanelActive[panelIndex]) {
    return false;
  }
  _sunsetPanelActive[panelIndex] = false;
  if (!anySunsetPanelActive()) {
    _sunsetActive = false;
    FLOWERS_LOGLN("EFFECTS: sunset stopped, no active panels left");
    return true;
  }
  return false;
}

bool EffectsManager::anySunsetPanelActive() const {
  for (uint8_t i = 0; i < _panelCount; ++i) {
    if (_sunsetPanelActive[i]) return true;
  }
  return false;
}

// ---------------------------------------------------------------------------
// Nightlight (soft bedroom glow without touching NVS setpoints)
// ---------------------------------------------------------------------------
bool EffectsManager::startNightlight() {
  if (_panels == nullptr || _panelCount == 0 || _nightlightActive ||
      _sunriseActive || _sunsetActive) {
    return false;
  }

  cancelNotify();
  cancelAllCascades();
  cancelTransientEffects();

  _nightlightActive = true;
  for (uint8_t i = 0; i < _panelCount; ++i) {
    _panels[i].fadeEffectTo(cfg::kNightlightPercent, config.fadeTimeSec(), true);
    if (_observer != nullptr) {
      _observer->onPanelStateChanged(_panels[i]);
    }
  }

  FLOWERS_LOGLN("EFFECTS: nightlight started");
  if (_observer != nullptr) {
    _observer->onGroupStatesMayHaveChanged();
    _observer->onNightlightStateChanged();
    _observer->onStatusChanged();
  }
  return true;
}

void EffectsManager::stopNightlight() {
  if (!_nightlightActive) return;

  _nightlightActive = false;
  for (uint8_t i = 0; i < _panelCount; ++i) {
    _panels[i].setOn(false, config.fadeTimeSec());
    if (_observer != nullptr) {
      _observer->onPanelStateChanged(_panels[i]);
    }
  }

  FLOWERS_LOGLN("EFFECTS: nightlight stopped");
  if (_observer != nullptr) {
    _observer->onGroupStatesMayHaveChanged();
    _observer->onNightlightStateChanged();
    _observer->onStatusChanged();
  }
}

bool EffectsManager::cancelNightlightSilent() {
  if (!_nightlightActive) return false;
  _nightlightActive = false;
  FLOWERS_LOGLN("EFFECTS: nightlight cancelled");
  return true;
}

// ---------------------------------------------------------------------------
// Group commands (full / top / bottom) with per-panel cascades & anti-echo
// ---------------------------------------------------------------------------
void EffectsManager::turnPanelsOffQuick(const uint8_t* indices, uint8_t count) {
  for (uint8_t k = 0; k < count; ++k) {
    const uint8_t i = indices[k];
    if (i >= _panelCount) continue;
    _pending[i].active = false;
    _panels[i].setOn(false, cfg::kSunsetQuickOffSec);
    if (_observer != nullptr) {
      _observer->onPanelStateChanged(_panels[i]);
    }
  }
}

void EffectsManager::setFullLight(bool on) {
  if (_panels == nullptr || _panelCount == 0) return;

  uint8_t sequence[cfg::kPanelCount];
  for (uint8_t i = 0; i < _panelCount; ++i) {
    sequence[i] = on ? i : static_cast<uint8_t>(_panelCount - 1 - i);
  }

  const bool hadSunrise = _sunriseActive;
  const bool hadSunset = _sunsetActive;
  const bool hadNightlight = _nightlightActive;

  // Anti-echo: if no special mode is active and every shelf already matches,
  // ignore the duplicate command without disrupting transient effects.
  if (!hadSunrise && !hadSunset && !hadNightlight &&
      groupMatchesTarget(sequence, _panelCount, on)) {
    return;
  }

  cancelNotify();
  cancelTransientEffects();

  const bool leftSunrise = cancelSunriseSilent();
  const bool leftSunset = cancelSunsetSilent();
  const bool leftNightlight = cancelNightlightSilent();

  if (!on && (hadSunset || hadSunrise)) {
    cancelAllCascades();
    uint8_t all[cfg::kPanelCount];
    for (uint8_t i = 0; i < _panelCount; ++i) all[i] = i;
    turnPanelsOffQuick(all, _panelCount);
    if (_observer != nullptr) {
      if (leftSunrise) _observer->onSunriseStateChanged();
      if (leftSunset) _observer->onSunsetStateChanged();
      if (leftNightlight) _observer->onNightlightStateChanged();
      _observer->onGroupStatesMayHaveChanged();
      _observer->onStatusChanged();
    }
    return;
  }

  if (_observer != nullptr) {
    if (leftSunrise) _observer->onSunriseStateChanged();
    if (leftSunset) _observer->onSunsetStateChanged();
    if (leftNightlight) _observer->onNightlightStateChanged();
  }

  scheduleCascade(sequence, _panelCount, on);
  if ((leftSunrise || leftSunset || leftNightlight) && _observer != nullptr) {
    _observer->onStatusChanged();
  }
}

void EffectsManager::setTopLight(bool on) {
  if (_panels == nullptr || _panelCount <= 2) return;

  uint8_t sequence[cfg::kPanelCount];
  uint8_t count = 0;
  if (on) {
    for (uint8_t i = 2; i < _panelCount; ++i) sequence[count++] = i;
  } else {
    for (uint8_t i = _panelCount; i > 2; --i) {
      sequence[count++] = static_cast<uint8_t>(i - 1);
    }
  }

  bool topInSunMode = false;
  for (uint8_t i = 2; i < _panelCount; ++i) {
    if ((_sunriseActive && _sunrisePanelActive[i]) ||
        (_sunsetActive && _sunsetPanelActive[i])) {
      topInSunMode = true;
      break;
    }
  }

  if (!topInSunMode && !_nightlightActive &&
      groupMatchesTarget(sequence, count, on)) {
    return;
  }

  cancelNotify();
  cancelTransientEffects();

  bool sunriseEnded = false;
  bool sunsetEnded = false;
  for (uint8_t i = 2; i < _panelCount; ++i) {
    if (cancelSunrisePanelSilent(i)) sunriseEnded = true;
    if (cancelSunsetPanelSilent(i)) sunsetEnded = true;
  }
  const bool leftNightlight = cancelNightlightSilent();

  if (topInSunMode && !on) {
    turnPanelsOffQuick(sequence, count);
    if (_observer != nullptr) {
      if (sunriseEnded) _observer->onSunriseStateChanged();
      if (sunsetEnded) _observer->onSunsetStateChanged();
      if (leftNightlight) _observer->onNightlightStateChanged();
      _observer->onGroupStatesMayHaveChanged();
      _observer->onStatusChanged();
    }
    return;
  }

  if (_observer != nullptr) {
    if (sunriseEnded) _observer->onSunriseStateChanged();
    if (sunsetEnded) _observer->onSunsetStateChanged();
    if (leftNightlight) _observer->onNightlightStateChanged();
  }

  scheduleCascade(sequence, count, on);
  if ((sunriseEnded || sunsetEnded || leftNightlight) && _observer != nullptr) {
    _observer->onStatusChanged();
  }
}

void EffectsManager::setBottomLight(bool on) {
  if (_panels == nullptr || _panelCount == 0) return;

  const uint8_t bottomCount = (_panelCount < 2) ? _panelCount : 2;
  uint8_t sequence[cfg::kPanelCount];
  uint8_t count = 0;
  if (on) {
    for (uint8_t i = 0; i < bottomCount; ++i) sequence[count++] = i;
  } else {
    for (uint8_t i = bottomCount; i > 0; --i) {
      sequence[count++] = static_cast<uint8_t>(i - 1);
    }
  }

  bool bottomInSunMode = false;
  for (uint8_t i = 0; i < bottomCount; ++i) {
    if ((_sunriseActive && _sunrisePanelActive[i]) ||
        (_sunsetActive && _sunsetPanelActive[i])) {
      bottomInSunMode = true;
      break;
    }
  }

  if (!bottomInSunMode && !_nightlightActive &&
      groupMatchesTarget(sequence, count, on)) {
    return;
  }

  cancelNotify();
  cancelTransientEffects();

  bool sunriseEnded = false;
  bool sunsetEnded = false;
  for (uint8_t i = 0; i < bottomCount; ++i) {
    if (cancelSunrisePanelSilent(i)) sunriseEnded = true;
    if (cancelSunsetPanelSilent(i)) sunsetEnded = true;
  }
  const bool leftNightlight = cancelNightlightSilent();

  if (bottomInSunMode && !on) {
    turnPanelsOffQuick(sequence, count);
    if (_observer != nullptr) {
      if (sunriseEnded) _observer->onSunriseStateChanged();
      if (sunsetEnded) _observer->onSunsetStateChanged();
      if (leftNightlight) _observer->onNightlightStateChanged();
      _observer->onGroupStatesMayHaveChanged();
      _observer->onStatusChanged();
    }
    return;
  }

  if (_observer != nullptr) {
    if (sunriseEnded) _observer->onSunriseStateChanged();
    if (sunsetEnded) _observer->onSunsetStateChanged();
    if (leftNightlight) _observer->onNightlightStateChanged();
  }

  scheduleCascade(sequence, count, on);
  if ((sunriseEnded || sunsetEnded || leftNightlight) && _observer != nullptr) {
    _observer->onStatusChanged();
  }
}

void EffectsManager::scheduleCascade(const uint8_t* sequence, uint8_t count,
                                     bool turnOn) {
  if (_panels == nullptr || sequence == nullptr || count == 0) return;

  const uint32_t now = hal::nowMs();
  const uint32_t intervalMs =
      static_cast<uint32_t>(std::lroundf(config.waveIntervalSec() * 1000.0f));

  for (uint8_t step = 0; step < count; ++step) {
    const uint8_t idx = sequence[step];
    if (idx >= _panelCount) continue;

    if (step == 0 || intervalMs == 0) {
      _pending[idx].active = false;
      _panels[idx].setOn(turnOn, config.fadeTimeSec());
      if (_observer != nullptr) {
        _observer->onPanelStateChanged(_panels[idx]);
      }
    } else {
      _pending[idx].active = true;
      _pending[idx].turnOn = turnOn;
      _pending[idx].executeAtMs = now + step * intervalMs;
    }
  }

  if (_observer != nullptr) {
    _observer->onGroupStatesMayHaveChanged();
  }
}

void EffectsManager::updateCascades() {
  const uint32_t now = hal::nowMs();
  bool anyExecuted = false;

  for (uint8_t i = 0; i < _panelCount; ++i) {
    if (!_pending[i].active) continue;
    if (static_cast<int32_t>(now - _pending[i].executeAtMs) < 0) continue;

    _pending[i].active = false;
    _panels[i].setOn(_pending[i].turnOn, config.fadeTimeSec());
    anyExecuted = true;
    if (_observer != nullptr) {
      _observer->onPanelStateChanged(_panels[i]);
    }
  }

  if (anyExecuted && _observer != nullptr) {
    _observer->onGroupStatesMayHaveChanged();
  }
}

void EffectsManager::cancelAllCascades() {
  for (uint8_t i = 0; i < cfg::kPanelCount; ++i) {
    _pending[i].active = false;
  }
}

bool EffectsManager::anyCascadeActive() const {
  for (uint8_t i = 0; i < _panelCount; ++i) {
    if (_pending[i].active) return true;
  }
  return false;
}

bool EffectsManager::groupMatchesTarget(const uint8_t* sequence, uint8_t count,
                                        bool turnOn) const {
  for (uint8_t k = 0; k < count; ++k) {
    const uint8_t idx = sequence[k];
    if (idx >= _panelCount) continue;
    if (_pending[idx].active && _pending[idx].turnOn != turnOn) return false;
    if (!_pending[idx].active && _panels[idx].isOn() != turnOn) return false;
  }
  return true;
}

// ---------------------------------------------------------------------------
// Unified short decorative effects & randomized auto-rotation
// ---------------------------------------------------------------------------
bool EffectsManager::startEffect(EffectKind kind) {
  if (_panels == nullptr || _panelCount == 0) return false;

  if (kind == EffectKind::None) {
    stopActiveEffect();
    return true;
  }

  if (_sunriseActive || _sunsetActive || _nightlightActive ||
      anyCascadeActive()) {
    return false;
  }

  // Stop any currently running short effect before starting the requested one.
  cancelTransientEffects();

  switch (kind) {
    case EffectKind::Breathing:
      return startBreathingWaveInternal(false);
    case EffectKind::Clouds:
    case EffectKind::Shimmer:
    case EffectKind::Candle:
    case EffectKind::Storm:
      return startAmbientEffect(kind, false);
    case EffectKind::Glitch:
      return triggerGlitchNow();
    case EffectKind::None:
    default:
      return false;
  }
}

void EffectsManager::stopActiveEffect() { cancelTransientEffects(); }

bool EffectsManager::startBreathingWave() {
  return startBreathingWaveInternal(true);
}

void EffectsManager::stopBreathingWave() {
  if (_breathing.active) {
    cancelBreathingWave();
  } else if (_ambient.kind != EffectKind::None) {
    finishAmbientEffect(true);
  }
}

bool EffectsManager::startBreathingWaveInternal(bool requireAllOn) {
  if (_panels == nullptr || _panelCount == 0 || _breathing.active ||
      _ambient.kind != EffectKind::None || _sunriseActive || _sunsetActive ||
      _nightlightActive || anyCascadeActive() || _glitch.active ||
      _notify.active) {
    return false;
  }

  uint8_t lit[cfg::kPanelCount];
  uint8_t litCount = 0;
  for (uint8_t i = 0; i < _panelCount; ++i) {
    if (_panels[i].isOn()) {
      lit[litCount++] = i;
    } else if (requireAllOn) {
      return false;
    }
  }
  if (litCount == 0) return false;

  const bool up = hal::randomRange(0, 2) != 0;
  _breathing.count = litCount;
  _breathing.index = 0;
  for (uint8_t i = 0; i < litCount; ++i) {
    _breathing.sequence[i] = up ? lit[i] : lit[litCount - 1 - i];
  }
  _breathing.active = true;
  _breathing.lastStepMs = hal::nowMs();
  resetAutoEffectSchedule();

  if (_observer != nullptr) {
    _observer->onStartWaveStateChanged();
    _observer->onEffectStateChanged();
  }
  FLOWERS_LOGLN("EFFECTS: breathing wave started");

  stepBreathingWave();
  return _breathing.active;
}

void EffectsManager::stepBreathingWave() {
  if (!_breathing.active || _breathing.index >= _breathing.count) return;

  const uint8_t panelIndex = _breathing.sequence[_breathing.index++];
  if (panelIndex >= _panelCount || !_panels[panelIndex].isOn() ||
      !_panels[panelIndex].startBreathing(cfg::kBreathHalfDurationSec)) {
    cancelBreathingWave();
    return;
  }

  _breathing.lastStepMs = hal::nowMs();
}

void EffectsManager::updateBreathingWave() {
  if (!_breathing.active) return;

  if (_sunriseActive || _sunsetActive || _nightlightActive ||
      anyCascadeActive()) {
    cancelBreathingWave();
    return;
  }

  for (uint8_t i = 0; i < _breathing.count; ++i) {
    if (!_panels[_breathing.sequence[i]].isOn()) {
      cancelBreathingWave();
      return;
    }
  }

  if (_breathing.index < _breathing.count) {
    const uint32_t intervalMs =
        static_cast<uint32_t>(std::lroundf(config.waveIntervalSec() * 1000.0f));
    if (hal::nowMs() - _breathing.lastStepMs >= intervalMs) {
      stepBreathingWave();
    }
    return;
  }

  for (uint8_t i = 0; i < _panelCount; ++i) {
    if (_panels[i].isBreathing()) return;
  }

  finishBreathingWave();
}

void EffectsManager::finishBreathingWave() {
  if (!_breathing.active) return;

  _breathing.active = false;
  _breathing.index = 0;
  _breathing.count = 0;
  resetAutoEffectSchedule();

  if (_observer != nullptr) {
    _observer->onStartWaveStateChanged();
    _observer->onEffectStateChanged();
  }
  FLOWERS_LOGLN("EFFECTS: breathing wave finished");
}

void EffectsManager::cancelBreathingWave() {
  if (!_breathing.active) return;

  _breathing.active = false;
  _breathing.index = 0;
  _breathing.count = 0;
  for (uint8_t i = 0; i < _panelCount; ++i) {
    _panels[i].cancelBreathing();
  }
  resetAutoEffectSchedule();

  if (_observer != nullptr) {
    _observer->onStartWaveStateChanged();
    _observer->onEffectStateChanged();
  }
  FLOWERS_LOGLN("EFFECTS: breathing wave cancelled");
}

bool EffectsManager::startAmbientEffect(EffectKind kind, bool requireAllOn) {
  if (_panels == nullptr || _panelCount == 0 ||
      _ambient.kind != EffectKind::None || _breathing.active ||
      _sunriseActive || _sunsetActive || _nightlightActive ||
      anyCascadeActive() || _glitch.active || _notify.active) {
    return false;
  }

  uint8_t litCount = 0;
  for (uint8_t i = 0; i < _panelCount; ++i) {
    if (_panels[i].isOn() && !_panels[i].isFading()) {
      _ambient.panelActive[i] = true;
      _ambient.basePercent[i] = _panels[i].brightnessPercent();
      ++litCount;
    } else {
      if (requireAllOn) return false;
      _ambient.panelActive[i] = false;
      _ambient.basePercent[i] = 0.0f;
    }
  }
  if (litCount == 0) return false;

  uint32_t durationMs = kCloudsTotalMs;
  switch (kind) {
    case EffectKind::Clouds:
      durationMs = kCloudsTotalMs;
      break;
    case EffectKind::Shimmer:
      durationMs = kShimmerTotalMs;
      break;
    case EffectKind::Candle:
      durationMs = kCandleTotalMs;
      break;
    case EffectKind::Storm:
      durationMs = kStormTotalMs;
      break;
    default:
      return false;
  }

  const uint32_t now = hal::nowMs();
  _ambient.kind = kind;
  _ambient.startMs = now;
  _ambient.durationMs = durationMs;
  _ambient.lastFrameMs = now - kAmbientFrameMs;
  resetAutoEffectSchedule();

  FLOWERS_LOGF("EFFECTS: ambient '%s' started (%lu ms)\n", effectKindName(kind),
               static_cast<unsigned long>(durationMs));
  if (_observer != nullptr) {
    _observer->onEffectStateChanged();
  }
  return true;
}

void EffectsManager::updateAmbientEffect() {
  if (_ambient.kind == EffectKind::None) return;

  if (_sunriseActive || _sunsetActive || _nightlightActive ||
      anyCascadeActive()) {
    finishAmbientEffect(false);
    return;
  }

  const uint32_t now = hal::nowMs();
  const uint32_t elapsed = now - _ambient.startMs;

  if (elapsed >= _ambient.durationMs) {
    finishAmbientEffect(false);
    return;
  }

  if (now - _ambient.lastFrameMs < kAmbientFrameMs) return;
  _ambient.lastFrameMs = now;

  const float tSec = static_cast<float>(elapsed) / 1000.0f;

  for (uint8_t i = 0; i < _panelCount; ++i) {
    if (!_ambient.panelActive[i]) continue;
    if (!_panels[i].isOn()) {
      _ambient.panelActive[i] = false;
      continue;
    }

    const float base = _ambient.basePercent[i];
    float outPercent = base;

    switch (_ambient.kind) {
      case EffectKind::Clouds: {
        // Cloud shadow rolls top-to-bottom (shelf 5 -> shelf 1).
        const uint32_t startOffset =
            static_cast<uint32_t>(_panelCount - 1 - i) * kCloudsStaggerMs;
        if (elapsed >= startOffset &&
            elapsed <= startOffset + kCloudsShelfDurationMs) {
          const float u = static_cast<float>(elapsed - startOffset) /
                          static_cast<float>(kCloudsShelfDurationMs);
          const float dip = 0.5f * (1.0f - std::cos(kTwoPi * u));
          outPercent = base * (1.0f - 0.35f * dip);
        }
        break;
      }

      case EffectKind::Shimmer: {
        const float env =
            trapezoidEnvelope(elapsed, _ambient.durationMs, 3000u);
        const float phase =
            (kTwoPi * tSec / 4.5f) -
            (static_cast<float>(i) * kTwoPi / static_cast<float>(_panelCount));
        outPercent = base * (1.0f + 0.22f * env * std::sin(phase));
        break;
      }

      case EffectKind::Candle: {
        const float env =
            trapezoidEnvelope(elapsed, _ambient.durationMs, 2000u);
        const float fi = static_cast<float>(i);
        const float wave =
            0.50f * std::sin(tSec * 2.1f + fi * 1.7f) +
            0.30f * std::sin(tSec * 4.7f + fi * 3.1f) +
            0.20f * std::sin(tSec * 8.3f + fi * 0.9f);
        outPercent = base * (1.0f + 0.16f * env * wave);
        break;
      }

      case EffectKind::Storm: {
        const float skyEnv =
            trapezoidEnvelope(elapsed, _ambient.durationMs, 2000u);
        const float skyLevel = base * (1.0f - 0.25f * skyEnv);

        // Three distant lightning strikes rolling from upper shelves downward.
        static constexpr float kStrikeMs[3] = {2800.0f, 6200.0f, 9600.0f};
        const float topDistance =
            static_cast<float>(_panelCount - 1 - i);  // 0 at top shelf
        const float shelfWeight = (i >= 2) ? 1.0f : 0.35f;

        float flash = 0.0f;
        for (float strikeTime : kStrikeMs) {
          const float dt =
              static_cast<float>(elapsed) - (strikeTime + topDistance * 45.0f);
          const float p = lightningPulse(dt);
          if (p > flash) flash = p;
        }
        outPercent = skyLevel + (100.0f - skyLevel) * flash * shelfWeight;
        break;
      }

      default:
        break;
    }

    if (outPercent < 1.0f) outPercent = 1.0f;
    if (outPercent > 100.0f) outPercent = 100.0f;
    _panels[i].setEffectPercent(outPercent, true);
  }
}

void EffectsManager::finishAmbientEffect(bool restoreSmoothly) {
  if (_ambient.kind == EffectKind::None) return;

  const EffectKind finished = _ambient.kind;
  _ambient.kind = EffectKind::None;

  for (uint8_t i = 0; i < _panelCount; ++i) {
    if (!_ambient.panelActive[i]) continue;
    _ambient.panelActive[i] = false;
    if (_panels[i].isOn()) {
      if (restoreSmoothly) {
        _panels[i].setOn(true, config.fadeTimeSec());
      } else {
        _panels[i].setEffectPercent(_panels[i].brightnessPercent(), true);
      }
    }
  }

  resetAutoEffectSchedule();
  FLOWERS_LOGF("EFFECTS: ambient '%s' ended\n", effectKindName(finished));
  if (_observer != nullptr) {
    _observer->onEffectStateChanged();
  }
}

void EffectsManager::startRandomAutoEffect() {
  if (!config.breathingEnabled()) {
    resetAutoEffectSchedule();
    return;
  }

  if (_sunriseActive || _sunsetActive || _nightlightActive ||
      anyCascadeActive() || _glitch.active || _notify.active) {
    resetAutoEffectSchedule();
    return;
  }

  // Pick randomly from the 5 short decorative effects, avoiding repeating the
  // exact same effect twice in a row.
  EffectKind candidates[kAutoRotationCount];
  uint8_t count = 0;
  for (EffectKind kind : kAutoRotationPool) {
    if (kind != _lastAutoEffect) {
      candidates[count++] = kind;
    }
  }
  const EffectKind chosen =
      candidates[hal::randomRange(0, static_cast<long>(count))];

  bool started = false;
  if (chosen == EffectKind::Breathing) {
    started = startBreathingWaveInternal(true);
  } else {
    started = startAmbientEffect(chosen, true);
  }

  if (started) {
    _lastAutoEffect = chosen;
  } else {
    resetAutoEffectSchedule();
  }
}

// ---------------------------------------------------------------------------
// Glitch (periodic 3-4 min electrical flicker, independent of brightness)
// ---------------------------------------------------------------------------
bool EffectsManager::triggerGlitchNow() {
  if (_panels == nullptr || _panelCount == 0 || _glitch.active ||
      _sunriseActive || _sunsetActive || _nightlightActive ||
      anyCascadeActive() || _breathing.active ||
      _ambient.kind != EffectKind::None || _notify.active) {
    return false;
  }

  uint8_t candidates[cfg::kPanelCount];
  uint8_t count = 0;
  for (uint8_t i = 0; i < _panelCount; ++i) {
    if (_panels[i].isOn() && !_panels[i].isFading()) {
      candidates[count++] = i;
    }
  }
  if (count == 0) return false;

  const uint32_t now = hal::nowMs();
  const uint8_t panelIndex =
      candidates[hal::randomRange(0, static_cast<long>(count))];
  _glitch.active = true;
  _glitch.panelIndex = panelIndex;
  _glitch.originalDuty = _panels[panelIndex].currentDuty();
  _glitch.endMs =
      now + static_cast<uint32_t>(
                hal::randomRange(static_cast<long>(cfg::kGlitchMinDurationMs),
                                 static_cast<long>(cfg::kGlitchMaxDurationMs)));
  _glitch.nextFlickerMs = now;
  scheduleNextGlitch();

  if (_observer != nullptr) {
    _observer->onEffectStateChanged();
  }
  return true;
}

void EffectsManager::updateGlitch() {
  const uint32_t now = hal::nowMs();

  if (!_glitch.active) {
    if (now - _glitchLastMs < _glitchIntervalMs) return;
    scheduleNextGlitch();

    if (!config.glitchEnabled()) return;
    triggerGlitchNow();
    return;
  }

  // If the panel was turned off or started fading externally, stop glitch
  // WITHOUT writing stale originalDuty back to hardware.
  if (!_panels[_glitch.panelIndex].isOn() ||
      _panels[_glitch.panelIndex].isFading()) {
    cancelGlitch(false);
    return;
  }

  if (static_cast<int32_t>(now - _glitch.endMs) >= 0) {
    _panels[_glitch.panelIndex].setRawPwm(_glitch.originalDuty);
    _glitch.active = false;
    scheduleNextGlitch();
    if (_observer != nullptr) {
      _observer->onEffectStateChanged();
    }
    return;
  }

  if (static_cast<int32_t>(now - _glitch.nextFlickerMs) >= 0) {
    uint16_t duty = 0;
    if (hal::randomRange(0, 10) > 5) {
      duty = 0;
    } else {
      duty = static_cast<uint16_t>(_glitch.originalDuty /
                                   hal::randomRange(2, 5));
    }
    _panels[_glitch.panelIndex].setRawPwm(duty);
    _glitch.nextFlickerMs =
        now + static_cast<uint32_t>(hal::randomRange(30, 100));
  }
}

void EffectsManager::cancelGlitch(bool restorePwm) {
  if (!_glitch.active) return;

  if (restorePwm && _panels[_glitch.panelIndex].isOn()) {
    _panels[_glitch.panelIndex].setRawPwm(_glitch.originalDuty);
  }
  _glitch.active = false;
  scheduleNextGlitch();
  if (_observer != nullptr) {
    _observer->onEffectStateChanged();
  }
  FLOWERS_LOGLN("EFFECTS: glitch cancelled");
}

// ---------------------------------------------------------------------------
// Notify (non-destructive 2-pulse alert on 1 shelf or all shelves)
// ---------------------------------------------------------------------------
bool EffectsManager::triggerNotify(int8_t panelIndex) {
  if (_panels == nullptr || _panelCount == 0) return false;
  if (panelIndex >= static_cast<int8_t>(_panelCount)) return false;

  if (_notify.active) {
    cancelNotify();
  }
  if (_glitch.active) {
    cancelGlitch(true);
  }

  const uint16_t dimPulseDuty = cie1931::percentToDuty(25.0f);
  for (uint8_t i = 0; i < _panelCount; ++i) {
    const bool selected = (panelIndex < 0) || (panelIndex == static_cast<int8_t>(i));
    _notify.panelActive[i] = selected;
    if (!selected) continue;

    const uint16_t cur = _panels[i].currentDuty();
    _notify.savedDuty[i] = cur;
    _notify.pulseDuty[i] = (cur >= 200) ? static_cast<uint16_t>(cur / 5u) : dimPulseDuty;
    _panels[i].setRawPwm(_notify.pulseDuty[i]);
  }

  _notify.active = true;
  _notify.phase = 0;
  _notify.nextPhaseMs = hal::nowMs() + kNotifyPhaseMs;
  FLOWERS_LOGF("EFFECTS: notify pulse on panel %d\n", static_cast<int>(panelIndex + 1));
  return true;
}

void EffectsManager::updateNotify() {
  if (!_notify.active) return;

  const uint32_t now = hal::nowMs();
  if (static_cast<int32_t>(now - _notify.nextPhaseMs) < 0) return;

  ++_notify.phase;
  if (_notify.phase >= kNotifyPhaseCount) {
    for (uint8_t i = 0; i < _panelCount; ++i) {
      if (_notify.panelActive[i]) {
        _panels[i].setRawPwm(_panels[i].currentDuty());
        _notify.panelActive[i] = false;
      }
    }
    _notify.active = false;
    return;
  }

  const bool pulsed = (_notify.phase % 2) == 0;
  for (uint8_t i = 0; i < _panelCount; ++i) {
    if (!_notify.panelActive[i]) continue;
    _panels[i].setRawPwm(pulsed ? _notify.pulseDuty[i] : _panels[i].currentDuty());
  }
  _notify.nextPhaseMs = now + kNotifyPhaseMs;
}

void EffectsManager::cancelNotify() {
  if (!_notify.active) return;
  for (uint8_t i = 0; i < _panelCount; ++i) {
    if (_notify.panelActive[i]) {
      _panels[i].setRawPwm(_panels[i].currentDuty());
      _notify.panelActive[i] = false;
    }
  }
  _notify.active = false;
}

// ---------------------------------------------------------------------------
// Helpers
// ---------------------------------------------------------------------------
void EffectsManager::cancelTransientEffects() {
  cancelGlitch(true);
  cancelBreathingWave();
  finishAmbientEffect(true);
}

void EffectsManager::resetAutoEffectSchedule() {
  _autoEffectLastMs = hal::nowMs();
  _autoEffectIntervalMs =
      static_cast<uint32_t>(
          hal::randomRange(cfg::kBreathingMinSec, cfg::kBreathingMaxSec)) *
      1000UL;
}

void EffectsManager::scheduleNextGlitch() {
  _glitchLastMs = hal::nowMs();
  _glitchIntervalMs = static_cast<uint32_t>(
      hal::randomRange(static_cast<long>(cfg::kGlitchMinIntervalMs),
                       static_cast<long>(cfg::kGlitchMaxIntervalMs)));
}
