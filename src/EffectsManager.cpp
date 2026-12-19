#include "EffectsManager.h"

#include <cmath>
#include <cstring>

#include "IEffectsObserver.h"
#include "LedPanel.h"
#include "PlatformHal.h"

namespace {
constexpr uint32_t kCandleFrameMs = 30;
constexpr uint32_t kCandleTotalMs = 15000;  // 15 s decorative flicker
constexpr uint32_t kCandleRampMs = 1500;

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

float rollWaveFloorPercent() {
  const int base = static_cast<int>(config.waveMinPercent());
  const int jitter = static_cast<int>(cfg::kWaveMinJitterPercent);
  int low = base - jitter;
  int high = base + jitter;
  if (low < static_cast<int>(cfg::kWaveMinActualFloor)) {
    low = static_cast<int>(cfg::kWaveMinActualFloor);
  }
  if (high > static_cast<int>(cfg::kWaveMinActualCeil)) {
    high = static_cast<int>(cfg::kWaveMinActualCeil);
  }
  // randomRange is [min, max), so high + 1 makes the upper bound inclusive.
  return static_cast<float>(hal::randomRange(low, high + 1));
}

uint8_t roundActualPercent(float value) {
  if (!(value > 0.0f)) return 0;
  if (value < 1.0f) return 1;  // 0.1..0.9% rounds up to 1% so HA sees a lit shelf
  const long rounded = std::lroundf(value);
  if (rounded < 1) return 1;
  if (rounded > 100) return 100;
  return static_cast<uint8_t>(rounded);
}
}  // namespace

const char* effectKindName(EffectKind kind) {
  switch (kind) {
    case EffectKind::Breathing:
      return "breathing";
    case EffectKind::Candle:
      return "candle";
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
  if (std::strcmp(name, "candle") == 0) {
    out = EffectKind::Candle;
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

  for (uint8_t i = 0; i < cfg::kPanelCount; ++i) {
    _sunriseTargetPercent[i] = 0.0f;
    _sunrisePanelActive[i] = false;
    _sunsetStartPercent[i] = 0.0f;
    _sunsetPanelActive[i] = false;
    _pending[i] = PendingPanelAction{};
  }

  _breathing = BreathingWave{};
  _candle = CandleEffect{};
  resetAutoEffectSchedule();

  _glitch = Glitch{};
  scheduleNextGlitch();
}

EffectKind EffectsManager::activeEffect() const {
  if (_breathing.active) return EffectKind::Breathing;
  if (_candle.active) return EffectKind::Candle;
  if (_glitch.active) return EffectKind::Glitch;
  return EffectKind::None;
}

bool EffectsManager::isPanelUnderOverrideableMode(uint8_t panelIndex) const {
  if (panelIndex >= _panelCount) return false;
  if (_sunriseActive && _sunrisePanelActive[panelIndex]) return true;
  if (_sunsetActive && _sunsetPanelActive[panelIndex]) return true;
  return false;
}

bool EffectsManager::anyPanelUnderOverrideableMode() const {
  if (_sunriseActive && anySunrisePanelActive()) return true;
  if (_sunsetActive && anySunsetPanelActive()) return true;
  return false;
}

void EffectsManager::update() {
  if (_panels == nullptr) return;

  updateSunrise();
  updateSunset();
  updateCascades();

  if (!_candle.active && !_breathing.active &&
      hal::nowMs() - _autoEffectLastMs >= _autoEffectIntervalMs) {
    startRandomAutoEffect();
  }

  updateBreathingWave();
  updateCandleEffect();
  updateGlitch();
}

TransitionStatus EffectsManager::transitionStatus() const {
  TransitionStatus status;
  if (!_sunriseActive && !_sunsetActive) {
    return status;
  }

  const bool isSunrise = _sunriseActive;
  status.mode = isSunrise ? "sunrise" : "sunset";
  const uint32_t startMs = isSunrise ? _sunriseStartMs : _sunsetStartMs;
  const uint32_t durationMs =
      isSunrise ? _sunriseDurationMs : _sunsetDurationMs;
  const uint32_t elapsed = hal::nowMs() - startMs;

  if (durationMs == 0 || elapsed >= durationMs) {
    status.progress = 100;
    status.remainingMin = 0;
    return status;
  }

  const float ratio =
      static_cast<float>(elapsed) / static_cast<float>(durationMs);
  long progress = std::lroundf(ratio * 100.0f);
  if (progress < 0) progress = 0;
  if (progress > 100) progress = 100;
  status.progress = static_cast<uint8_t>(progress);

  const uint32_t remainingMs = durationMs - elapsed;
  status.remainingMin = static_cast<uint16_t>((remainingMs + 59999UL) / 60000UL);
  return status;
}

uint8_t EffectsManager::panelActualBrightness(uint8_t panelIndex) const {
  if (_panels == nullptr || panelIndex >= _panelCount ||
      !_panels[panelIndex].isOn()) {
    return 0;
  }

  if (_sunriseActive && _sunrisePanelActive[panelIndex]) {
    float progress = 1.0f;
    if (_sunriseDurationMs > 0) {
      const uint32_t elapsed = hal::nowMs() - _sunriseStartMs;
      progress = (elapsed >= _sunriseDurationMs)
                     ? 1.0f
                     : (static_cast<float>(elapsed) /
                        static_cast<float>(_sunriseDurationMs));
    }
    return roundActualPercent(_sunriseTargetPercent[panelIndex] * progress);
  }

  if (_sunsetActive && _sunsetPanelActive[panelIndex]) {
    float progress = 1.0f;
    if (_sunsetDurationMs > 0) {
      const uint32_t elapsed = hal::nowMs() - _sunsetStartMs;
      progress = (elapsed >= _sunsetDurationMs)
                     ? 1.0f
                     : (static_cast<float>(elapsed) /
                        static_cast<float>(_sunsetDurationMs));
    }
    return roundActualPercent(_sunsetStartPercent[panelIndex] *
                              (1.0f - progress));
  }

  // Steady ON, short fade, or decorative effects (breathing/candle/glitch):
  // report the base setpoint so effects never cause MQTT jumps or spam.
  return roundActualPercent(_panels[panelIndex].brightnessPercent());
}

uint8_t EffectsManager::overallActualBrightness() const {
  if (_panels == nullptr || _panelCount == 0) return 0;

  uint32_t sum = 0;
  uint8_t activeCount = 0;
  for (uint8_t i = 0; i < _panelCount; ++i) {
    if (!_panels[i].isOn()) continue;
    sum += panelActualBrightness(i);
    ++activeCount;
  }
  if (activeCount == 0) return 0;
  return static_cast<uint8_t>((sum + activeCount / 2u) / activeCount);
}

void EffectsManager::onManualOverride(bool notifyStatus) {
  cancelTransientEffects();
  cancelAllCascades();

  bool notifyStatusChanged = false;
  if (cancelSunriseSilent()) {
    if (_observer != nullptr) _observer->onSunriseStateChanged();
    notifyStatusChanged = true;
  }
  if (cancelSunsetSilent()) {
    if (_observer != nullptr) _observer->onSunsetStateChanged();
    notifyStatusChanged = true;
  }
  if (notifyStatus && notifyStatusChanged && _observer != nullptr) {
    _observer->onStatusChanged();
  }
}

void EffectsManager::onManualOverrideForPanel(uint8_t panelIndex,
                                              bool notifyStatus) {
  cancelTransientEffects();
  if (panelIndex < _panelCount) {
    _pending[panelIndex].active = false;
  }

  bool notifyStatusChanged = false;
  if (cancelSunrisePanelSilent(panelIndex)) {
    if (_observer != nullptr) _observer->onSunriseStateChanged();
    notifyStatusChanged = true;
  }
  if (cancelSunsetPanelSilent(panelIndex)) {
    if (_observer != nullptr) _observer->onSunsetStateChanged();
    notifyStatusChanged = true;
  }
  if (notifyStatus && notifyStatusChanged && _observer != nullptr) {
    _observer->onStatusChanged();
  }
}

// ---------------------------------------------------------------------------
// Sunrise (symmetric 2-hour NVS-based ramp from 0% to saved panel setpoints)
// ---------------------------------------------------------------------------
bool EffectsManager::startSunrise() {
  if (_panels == nullptr || _panelCount == 0 || _sunriseActive ||
      _sunsetActive) {
    return false;
  }

  for (uint8_t i = 0; i < _panelCount; ++i) {
    if (_panels[i].isOn() || _panels[i].isFading()) {
      FLOWERS_LOGLN("EFFECTS: sunrise rejected, panels are not off");
      return false;
    }
  }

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

  cancelAllCascades();
  cancelTransientEffects();

  _sunsetActive = true;
  _sunsetStartMs = hal::nowMs();
  _sunsetDurationMs = config.sunsetDurationMs();
  _sunsetLastStepMs = _sunsetStartMs;

  for (uint8_t i = 0; i < _panelCount; ++i) {
    const bool active = _panels[i].isOn();
    _sunsetPanelActive[i] = active;
    if (active) {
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
    _observer->onSunsetStateChanged();
    _observer->onStatusChanged();
  }
  return true;
}

void EffectsManager::stopSunset() {
  if (!_sunsetActive) {
    setFullLight(false);
    return;
  }

  cancelAllCascades();
  cancelTransientEffects();
  cancelSunsetSilent();

  uint8_t all[cfg::kPanelCount];
  for (uint8_t i = 0; i < _panelCount; ++i) all[i] = i;
  setPanelsSimultaneous(all, _panelCount, false);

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
// Group commands (full / top / bottom) with per-panel cascades & anti-echo
// ---------------------------------------------------------------------------
void EffectsManager::setPanelsSimultaneous(const uint8_t* indices,
                                           uint8_t count, bool turnOn) {
  for (uint8_t k = 0; k < count; ++k) {
    const uint8_t i = indices[k];
    if (i >= _panelCount) continue;
    _pending[i].active = false;
    _panels[i].setOn(turnOn, config.fadeTimeSec());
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

  if (!hadSunrise && !hadSunset &&
      groupMatchesTarget(sequence, _panelCount, on)) {
    return;
  }

  cancelTransientEffects();

  const bool leftSunrise = cancelSunriseSilent();
  const bool leftSunset = cancelSunsetSilent();

  if (hadSunset || hadSunrise) {
    // Exiting Sunrise/Sunset fades all shelves simultaneously over fadeTimeSec
    // (to 0% on OFF, or from current level to NVS setpoints on ON).
    cancelAllCascades();
    uint8_t all[cfg::kPanelCount];
    for (uint8_t i = 0; i < _panelCount; ++i) all[i] = i;
    setPanelsSimultaneous(all, _panelCount, on);
    if (_observer != nullptr) {
      if (leftSunrise) _observer->onSunriseStateChanged();
      if (leftSunset) _observer->onSunsetStateChanged();
      _observer->onGroupStatesMayHaveChanged();
      _observer->onStatusChanged();
    }
    return;
  }

  scheduleCascade(sequence, _panelCount, on);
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

  if (!topInSunMode && groupMatchesTarget(sequence, count, on)) {
    return;
  }

  cancelTransientEffects();

  bool sunriseEnded = false;
  bool sunsetEnded = false;
  for (uint8_t i = 2; i < _panelCount; ++i) {
    if (cancelSunrisePanelSilent(i)) sunriseEnded = true;
    if (cancelSunsetPanelSilent(i)) sunsetEnded = true;
  }

  if (topInSunMode) {
    setPanelsSimultaneous(sequence, count, on);
    if (_observer != nullptr) {
      if (sunriseEnded) _observer->onSunriseStateChanged();
      if (sunsetEnded) _observer->onSunsetStateChanged();
      _observer->onGroupStatesMayHaveChanged();
      _observer->onStatusChanged();
    }
    return;
  }

  scheduleCascade(sequence, count, on);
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

  if (!bottomInSunMode && groupMatchesTarget(sequence, count, on)) {
    return;
  }

  cancelTransientEffects();

  bool sunriseEnded = false;
  bool sunsetEnded = false;
  for (uint8_t i = 0; i < bottomCount; ++i) {
    if (cancelSunrisePanelSilent(i)) sunriseEnded = true;
    if (cancelSunsetPanelSilent(i)) sunsetEnded = true;
  }

  if (bottomInSunMode) {
    setPanelsSimultaneous(sequence, count, on);
    if (_observer != nullptr) {
      if (sunriseEnded) _observer->onSunriseStateChanged();
      if (sunsetEnded) _observer->onSunsetStateChanged();
      _observer->onGroupStatesMayHaveChanged();
      _observer->onStatusChanged();
    }
    return;
  }

  scheduleCascade(sequence, count, on);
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
    if (!anyCascadeActive()) {
      _observer->onStatusChanged();
    }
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
    if (!anyCascadeActive()) {
      _observer->onStatusChanged();
    }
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
// Effects: Breathing (with configurable floor +/-5%), Candle & Glitch
// ---------------------------------------------------------------------------
bool EffectsManager::startEffect(EffectKind kind) {
  if (_panels == nullptr || _panelCount == 0) return false;

  if (kind == EffectKind::None) {
    stopActiveEffect();
    return true;
  }

  if (_sunriseActive || _sunsetActive || anyCascadeActive()) {
    return false;
  }

  cancelTransientEffects();

  switch (kind) {
    case EffectKind::Breathing:
      return startBreathingWaveInternal(false);
    case EffectKind::Candle:
      return startCandleEffect(false);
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
  } else if (_candle.active) {
    finishCandleEffect(true);
  }
}

bool EffectsManager::startBreathingWaveInternal(bool requireAllOn) {
  if (_panels == nullptr || _panelCount == 0 || _breathing.active ||
      _candle.active || _sunriseActive || _sunsetActive || anyCascadeActive() ||
      _glitch.active) {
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
  _breathing.floorPercent = rollWaveFloorPercent();
  _breathing.active = true;
  _breathing.lastStepMs = hal::nowMs();
  resetAutoEffectSchedule();

  if (_observer != nullptr) {
    _observer->onStartWaveStateChanged();
    _observer->onEffectStateChanged();
  }
  FLOWERS_LOGF("EFFECTS: breathing wave started (floor=%.0f%%)\n",
               _breathing.floorPercent);

  stepBreathingWave();
  return _breathing.active;
}

void EffectsManager::stepBreathingWave() {
  if (!_breathing.active || _breathing.index >= _breathing.count) return;

  const uint8_t panelIndex = _breathing.sequence[_breathing.index++];
  if (panelIndex >= _panelCount || !_panels[panelIndex].isOn() ||
      !_panels[panelIndex].startBreathing(cfg::kBreathHalfDurationSec,
                                          _breathing.floorPercent)) {
    cancelBreathingWave();
    return;
  }

  _breathing.lastStepMs = hal::nowMs();
}

void EffectsManager::updateBreathingWave() {
  if (!_breathing.active) return;

  if (_sunriseActive || _sunsetActive || anyCascadeActive()) {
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

bool EffectsManager::startCandleEffect(bool requireAllOn) {
  if (_panels == nullptr || _panelCount == 0 || _candle.active ||
      _breathing.active || _sunriseActive || _sunsetActive ||
      anyCascadeActive() || _glitch.active) {
    return false;
  }

  uint8_t litCount = 0;
  for (uint8_t i = 0; i < _panelCount; ++i) {
    if (_panels[i].isOn() && !_panels[i].isFading()) {
      _candle.panelActive[i] = true;
      _candle.basePercent[i] = _panels[i].brightnessPercent();
      ++litCount;
    } else {
      if (requireAllOn) return false;
      _candle.panelActive[i] = false;
      _candle.basePercent[i] = 0.0f;
    }
  }
  if (litCount == 0) return false;

  const uint32_t now = hal::nowMs();
  _candle.active = true;
  _candle.startMs = now;
  _candle.durationMs = kCandleTotalMs;
  _candle.lastFrameMs = now - kCandleFrameMs;
  resetAutoEffectSchedule();

  FLOWERS_LOGLN("EFFECTS: candle started (15 s)");
  if (_observer != nullptr) {
    _observer->onEffectStateChanged();
  }
  return true;
}

void EffectsManager::updateCandleEffect() {
  if (!_candle.active) return;

  if (_sunriseActive || _sunsetActive || anyCascadeActive()) {
    finishCandleEffect(false);
    return;
  }

  const uint32_t now = hal::nowMs();
  const uint32_t elapsed = now - _candle.startMs;

  if (elapsed >= _candle.durationMs) {
    finishCandleEffect(false);
    return;
  }

  if (now - _candle.lastFrameMs < kCandleFrameMs) return;
  _candle.lastFrameMs = now;

  const float tSec = static_cast<float>(elapsed) / 1000.0f;
  const float env =
      trapezoidEnvelope(elapsed, _candle.durationMs, kCandleRampMs);

  for (uint8_t i = 0; i < _panelCount; ++i) {
    if (!_candle.panelActive[i]) continue;
    if (!_panels[i].isOn()) {
      _candle.panelActive[i] = false;
      continue;
    }

    const float base = _candle.basePercent[i];
    const float fi = static_cast<float>(i);
    const float wave = 0.50f * std::sin(tSec * 2.1f + fi * 1.7f) +
                       0.30f * std::sin(tSec * 4.7f + fi * 3.1f) +
                       0.20f * std::sin(tSec * 8.3f + fi * 0.9f);
    // Asymmetric flicker: +16% peak, -30% trough (~14% deeper dimming).
    float outPercent = base * (1.0f + env * (-0.07f + 0.23f * wave));
    if (outPercent < 1.0f) outPercent = 1.0f;
    if (outPercent > 100.0f) outPercent = 100.0f;
    _panels[i].setEffectPercent(outPercent, true);
  }
}

void EffectsManager::finishCandleEffect(bool restoreSmoothly) {
  if (!_candle.active) return;

  _candle.active = false;
  for (uint8_t i = 0; i < _panelCount; ++i) {
    if (!_candle.panelActive[i]) continue;
    _candle.panelActive[i] = false;
    if (_panels[i].isOn()) {
      if (restoreSmoothly) {
        _panels[i].setOn(true, config.fadeTimeSec());
      } else {
        _panels[i].setEffectPercent(_panels[i].brightnessPercent(), true);
      }
    }
  }

  resetAutoEffectSchedule();
  FLOWERS_LOGLN("EFFECTS: candle ended");
  if (_observer != nullptr) {
    _observer->onEffectStateChanged();
  }
}

void EffectsManager::startRandomAutoEffect() {
  if (!config.breathingEnabled()) {
    resetAutoEffectSchedule();
    return;
  }

  if (_sunriseActive || _sunsetActive || anyCascadeActive() || _glitch.active) {
    resetAutoEffectSchedule();
    return;
  }

  // Randomly mix Breathing wave and Candle flicker (50/50) every 8-10 minutes.
  const bool runCandle = hal::randomRange(0, 2) != 0;
  const bool started =
      runCandle ? startCandleEffect(true) : startBreathingWaveInternal(true);
  if (!started) {
    resetAutoEffectSchedule();
  }
}

// ---------------------------------------------------------------------------
// Glitch (periodic 3-4 min electrical flicker, independent of brightness)
// ---------------------------------------------------------------------------
bool EffectsManager::triggerGlitchNow() {
  if (_panels == nullptr || _panelCount == 0 || _glitch.active ||
      _sunriseActive || _sunsetActive || anyCascadeActive() ||
      _breathing.active || _candle.active) {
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
// Helpers
// ---------------------------------------------------------------------------
void EffectsManager::cancelTransientEffects() {
  cancelGlitch(true);
  cancelBreathingWave();
  finishCandleEffect(true);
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
