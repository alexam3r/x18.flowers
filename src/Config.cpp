#include "Config.h"

#include <cstring>

namespace {

bool validBrightness(uint8_t value) {
  return value >= cfg::kMinBrightnessPercent &&
         value <= cfg::kMaxBrightnessPercent;
}

bool validPanelBrightness(const PanelBrightnessSettings& settings) {
  if (!validBrightness(settings.globalPercent)) return false;
  for (uint8_t value : settings.panelPercent) {
    if (!validBrightness(value)) return false;
  }
  return true;
}

}  // namespace

Config config;

bool Config::begin() {
  _settings = DeviceSettings{};
  _panelBrightness = PanelBrightnessSettings{};

#if defined(ARDUINO)
  _ready = _prefs.begin(cfg::kNvsNamespace, false);
  if (!_ready) {
    Serial.println("CONFIG: NVS unavailable, using defaults");
    return false;
  }

  loadPanelBrightness();

  const float storedFade =
      _prefs.getFloat(cfg::kNvsKeyFadeTime, cfg::kDefaultFadeTimeSec);
  const float storedInterval =
      _prefs.getFloat(cfg::kNvsKeyWaveInterval, cfg::kDefaultWaveIntervalSec);
  const uint8_t storedWaveMin =
      _prefs.getUChar(cfg::kNvsKeyWaveMin, cfg::kDefaultWaveMinPercent);
  const uint16_t storedSunriseMin = _prefs.getUShort(
      cfg::kNvsKeySunriseMinutes, cfg::kDefaultSunDurationMin);
  const uint16_t storedSunsetMin =
      _prefs.getUShort(cfg::kNvsKeySunsetMinutes, cfg::kDefaultSunDurationMin);
  const bool storedBreathing =
      _prefs.getBool(cfg::kNvsKeyBreathingEnabled, true);
  const bool storedGlitch = _prefs.getBool(cfg::kNvsKeyGlitchEnabled, true);

  _settings.fadeTimeSec =
      isValidFadeTime(storedFade) ? storedFade : cfg::kDefaultFadeTimeSec;
  _settings.waveIntervalSec = isValidWaveInterval(storedInterval)
                                  ? storedInterval
                                  : cfg::kDefaultWaveIntervalSec;
  _settings.waveMinPercent = isValidWaveMin(storedWaveMin)
                                 ? storedWaveMin
                                 : cfg::kDefaultWaveMinPercent;
  _settings.sunriseMinutes = isValidSunDuration(storedSunriseMin)
                                 ? storedSunriseMin
                                 : cfg::kDefaultSunDurationMin;
  _settings.sunsetMinutes = isValidSunDuration(storedSunsetMin)
                                ? storedSunsetMin
                                : cfg::kDefaultSunDurationMin;
  _settings.breathingEnabled = storedBreathing;
  _settings.glitchEnabled = storedGlitch;

  Serial.printf(
      "CONFIG: loaded fade=%.2f s, interval=%.2f s, waveMin=%u%%, "
      "sun=%u/%u min, autoEffects=%s, glitch=%s\n",
      _settings.fadeTimeSec, _settings.waveIntervalSec,
      static_cast<unsigned>(_settings.waveMinPercent),
      static_cast<unsigned>(_settings.sunriseMinutes),
      static_cast<unsigned>(_settings.sunsetMinutes),
      _settings.breathingEnabled ? "ON" : "OFF",
      _settings.glitchEnabled ? "ON" : "OFF");
  return true;
#else
  _ready = true;
  return true;
#endif
}

bool Config::loadPanelBrightness() {
#if defined(ARDUINO)
  PanelBrightnessSettings stored;
  const size_t read =
      _prefs.getBytes(cfg::kNvsKeyPanelBrightness, &stored, sizeof(stored));
  if (read != sizeof(stored)) {
    Serial.println("CONFIG: no stored panel brightness, using 100%");
    return false;
  }

  if (stored.version != 1 || !validPanelBrightness(stored)) {
    Serial.println("CONFIG: invalid panel brightness in NVS, using 100%");
    return false;
  }

  _panelBrightness = stored;
  Serial.printf(
      "CONFIG: loaded panel brightness p1=%u p2=%u p3=%u p4=%u p5=%u, "
      "global=%u%%\n",
      static_cast<unsigned>(_panelBrightness.panelPercent[0]),
      static_cast<unsigned>(_panelBrightness.panelPercent[1]),
      static_cast<unsigned>(_panelBrightness.panelPercent[2]),
      static_cast<unsigned>(_panelBrightness.panelPercent[3]),
      static_cast<unsigned>(_panelBrightness.panelPercent[4]),
      static_cast<unsigned>(_panelBrightness.globalPercent));
  return true;
#else
  return true;
#endif
}

bool Config::savePanelBrightness(const PanelBrightnessSettings& settings) {
  if (!_ready) return false;

  PanelBrightnessSettings next = settings;
  next.version = 1;
  if (!validPanelBrightness(next)) return false;

  if (next.globalPercent == _panelBrightness.globalPercent &&
      std::memcmp(next.panelPercent, _panelBrightness.panelPercent,
                  sizeof(next.panelPercent)) == 0) {
    return true;  // nothing changed
  }

#if defined(ARDUINO)
  if (_prefs.putBytes(cfg::kNvsKeyPanelBrightness, &next, sizeof(next)) !=
      sizeof(next)) {
    return false;
  }
#endif

  _panelBrightness = next;
  return true;
}

bool Config::persistFloat(const char* key, float value) {
  if (!_ready) return false;
#if defined(ARDUINO)
  return _prefs.putFloat(key, value) == sizeof(float);
#else
  (void)key;
  (void)value;
  return true;
#endif
}

bool Config::setFadeTimeSec(float seconds) {
  if (!isValidFadeTime(seconds)) return false;
  if (!persistFloat(cfg::kNvsKeyFadeTime, seconds)) return false;
  _settings.fadeTimeSec = seconds;
  return true;
}

bool Config::setWaveIntervalSec(float seconds) {
  if (!isValidWaveInterval(seconds)) return false;
  if (!persistFloat(cfg::kNvsKeyWaveInterval, seconds)) return false;
  _settings.waveIntervalSec = seconds;
  return true;
}

bool Config::setWaveMinPercent(uint8_t percent) {
  if (!isValidWaveMin(percent) || !_ready) return false;
#if defined(ARDUINO)
  if (_prefs.putUChar(cfg::kNvsKeyWaveMin, percent) != sizeof(uint8_t)) {
    return false;
  }
#endif
  _settings.waveMinPercent = percent;
  return true;
}

bool Config::setSunriseMinutes(uint16_t minutes) {
  if (!isValidSunDuration(minutes) || !_ready) return false;
#if defined(ARDUINO)
  if (_prefs.putUShort(cfg::kNvsKeySunriseMinutes, minutes) !=
      sizeof(uint16_t)) {
    return false;
  }
#endif
  _settings.sunriseMinutes = minutes;
  return true;
}

bool Config::setSunsetMinutes(uint16_t minutes) {
  if (!isValidSunDuration(minutes) || !_ready) return false;
#if defined(ARDUINO)
  if (_prefs.putUShort(cfg::kNvsKeySunsetMinutes, minutes) !=
      sizeof(uint16_t)) {
    return false;
  }
#endif
  _settings.sunsetMinutes = minutes;
  return true;
}

bool Config::setBreathingEnabled(bool enabled) {
  if (!_ready) return false;
#if defined(ARDUINO)
  if (_prefs.putBool(cfg::kNvsKeyBreathingEnabled, enabled) != sizeof(bool)) {
    return false;
  }
#endif
  _settings.breathingEnabled = enabled;
  return true;
}

bool Config::setGlitchEnabled(bool enabled) {
  if (!_ready) return false;
#if defined(ARDUINO)
  if (_prefs.putBool(cfg::kNvsKeyGlitchEnabled, enabled) != sizeof(bool)) {
    return false;
  }
#endif
  _settings.glitchEnabled = enabled;
  return true;
}
