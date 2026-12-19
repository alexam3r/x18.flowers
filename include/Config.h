#pragma once

#include <cmath>
#include <cstdint>

#if defined(ARDUINO)
#include <Arduino.h>
#include <Preferences.h>
#endif

// ---------------------------------------------------------------------------
// Compile-time configuration and NVS-backed mutable settings.
//
// Physical installation invariants (pins, PWM frequency/resolution, client ID,
// MQTT topic base) live in namespace cfg. User-tunable settings live in NVS
// ("flowers" namespace) and are managed by the Config class below.
// ---------------------------------------------------------------------------

namespace cfg {

// --- Hardware --------------------------------------------------------------
// Shelf 1 is the bottom shelf, shelf 5 is the top one.
// ESP32-C3 SuperMini: GPIO 2/8/9 are strapping pins and must stay unused.
constexpr uint8_t kPanelCount = 5;
constexpr uint8_t kPanelPins[kPanelCount] = {0, 1, 3, 4, 10};

// --- PWM -------------------------------------------------------------------
// Hardware LEDC limit at 4 kHz on ESP32-C3 is 14 bit; 12 bit is the contract.
constexpr uint32_t kPwmFreqHz = 4000;
constexpr uint8_t kPwmResolutionBits = 12;
constexpr uint32_t kPwmMaxDuty = (1u << kPwmResolutionBits) - 1u;  // 4095
// Continuous time-based fade refresh cadence (~66 Hz).
constexpr uint32_t kFadeUpdateIntervalMs = 15;

// --- Network ---------------------------------------------------------------
// DHCP Option 12 hostname (Active Host Name in MikroTik DHCP Leases) and mDNS
// hostname for ArduinoOTA (ESP-Flowers.local).
constexpr char kDeviceHostname[] = "ESP-Flowers";
// MQTT Client ID (strict contract).
constexpr char kClientId[] = "flowers-esp32";
constexpr uint16_t kMqttPort = 1883;
constexpr char kTopicBase[] = "home/flat7/flowers/";

// Command topics.
constexpr char kTopicBrightness[] = "home/flat7/flowers/brightness";
constexpr char kTopicFullLight[] = "home/flat7/flowers/fullLight";
constexpr char kTopicTopLight[] = "home/flat7/flowers/topLight";
constexpr char kTopicBottomLight[] = "home/flat7/flowers/bottomLight";
constexpr char kTopicSunrise[] = "home/flat7/flowers/sunrise";
constexpr char kTopicSunset[] = "home/flat7/flowers/sunset";
constexpr char kTopicStartWave[] = "home/flat7/flowers/startWave";
constexpr char kTopicEffect[] = "home/flat7/flowers/effect";
constexpr char kTopicConfigFadeTime[] = "home/flat7/flowers/config/fadeTime";
constexpr char kTopicConfigInterval[] = "home/flat7/flowers/config/interval";
constexpr char kTopicConfigWaveMin[] = "home/flat7/flowers/config/waveMin";
constexpr char kTopicConfigSunriseMinutes[] =
    "home/flat7/flowers/config/sunriseMinutes";
constexpr char kTopicConfigSunsetMinutes[] =
    "home/flat7/flowers/config/sunsetMinutes";
constexpr char kTopicConfigBreathing[] = "home/flat7/flowers/config/breathing";
constexpr char kTopicConfigGlitch[] = "home/flat7/flowers/config/glitch";
constexpr char kTopicConfigReboot[] = "home/flat7/flowers/config/reboot";

// State / telemetry topics.
constexpr char kTopicAvailability[] = "home/flat7/flowers/availability";
constexpr char kTopicStatus[] = "home/flat7/flowers/status";
constexpr char kTopicFullLightState[] = "home/flat7/flowers/fullLight_state";
constexpr char kTopicTopLightState[] = "home/flat7/flowers/topLight_state";
constexpr char kTopicBottomLightState[] =
    "home/flat7/flowers/bottomLight_state";
constexpr char kTopicSunriseState[] = "home/flat7/flowers/sunrise_state";
constexpr char kTopicSunsetState[] = "home/flat7/flowers/sunset_state";
constexpr char kTopicStartWaveState[] = "home/flat7/flowers/startWave_state";
constexpr char kTopicEffectState[] = "home/flat7/flowers/effect_state";
constexpr char kTopicBrightnessState[] = "home/flat7/flowers/brightness_state";
constexpr char kTopicConfigBreathingState[] =
    "home/flat7/flowers/config/breathing_state";
constexpr char kTopicConfigGlitchState[] =
    "home/flat7/flowers/config/glitch_state";

// Per-panel topic pieces:
//   <kTopicPanelPrefix><id>[kTopicPanelStateSuffix]
//   <kTopicPanelPrefix><id>[kTopicPanelBrightnessSuffix]
constexpr char kTopicPanelPrefix[] = "home/flat7/flowers/panel_";
constexpr char kTopicPanelStateSuffix[] = "_state";
constexpr char kTopicPanelBrightnessSuffix[] = "/brightness";
constexpr char kTopicPanelBrightnessStateSuffix[] = "/brightness_state";

// --- Timings ---------------------------------------------------------------
constexpr uint32_t kBootUsbDelayMs = 5000;
constexpr uint32_t kTelemetryIntervalMs = 10000;
constexpr uint32_t kTransitionStatusMinIntervalMs = 15000;
// Full Wi-Fi radio reset cadence when offline (no MCU reboot, lights stay ON).
constexpr uint32_t kWifiRadioResetMs = 300000;
constexpr uint32_t kWifiConnectRetryMs = 500;
constexpr uint8_t kWifiConnectRetries = 20;

// Sunrise & Sunset: every active panel ramps linearly in perceived lightness L*
// between 0% and its NVS setpoint over the configured duration (default 2 h).
constexpr uint32_t kSunStepMs = 500;

// Breathing half-cycle duration (down to wave floor, then back to setpoint).
constexpr float kBreathHalfDurationSec = 2.0f;

// Automatic ambient effect rotation window (8..10 minutes).
constexpr int kBreathingMinSec = 480;
constexpr int kBreathingMaxSec = 600;

// Glitch scheduling window (3..4 minutes) and duration.
constexpr uint32_t kGlitchMinIntervalMs = 180000;
constexpr uint32_t kGlitchMaxIntervalMs = 240000;
constexpr uint32_t kGlitchMinDurationMs = 200;
constexpr uint32_t kGlitchMaxDurationMs = 500;

// --- Mutable settings (NVS) ------------------------------------------------
constexpr char kNvsNamespace[] = "flowers";
constexpr char kNvsKeyFadeTime[] = "fadeTime";
constexpr char kNvsKeyWaveInterval[] = "interval";
constexpr char kNvsKeyWaveMin[] = "waveMin";
constexpr char kNvsKeySunriseMinutes[] = "sunriseMin";
constexpr char kNvsKeySunsetMinutes[] = "sunsetMin";
constexpr char kNvsKeyBreathingEnabled[] = "breathEn";
constexpr char kNvsKeyGlitchEnabled[] = "glitchEn";
// One NVS blob with five per-panel brightness values and the global setpoint.
constexpr char kNvsKeyPanelBrightness[] = "panelBrightness";

constexpr float kDefaultFadeTimeSec = 2.0f;
constexpr float kMinFadeTimeSec = 0.1f;
constexpr float kMaxFadeTimeSec = 2.5f;

constexpr float kDefaultWaveIntervalSec = 0.5f;
constexpr float kMinWaveIntervalSec = 0.1f;
constexpr float kMaxWaveIntervalSec = 2.0f;

// Wave dip floor setpoint (5..45 %). Each wave rolls setpoint +/- 5 % (0..50 %).
constexpr uint8_t kDefaultWaveMinPercent = 15;
constexpr uint8_t kMinWaveMinPercent = 5;
constexpr uint8_t kMaxWaveMinPercent = 45;
constexpr uint8_t kWaveMinJitterPercent = 5;
constexpr uint8_t kWaveMinActualFloor = 0;
constexpr uint8_t kWaveMinActualCeil = 50;

constexpr uint16_t kDefaultSunDurationMin = 120;
constexpr uint16_t kMinSunDurationMin = 10;
constexpr uint16_t kMaxSunDurationMin = 180;

constexpr int kDefaultBrightnessPercent = 100;
constexpr int kMinBrightnessPercent = 1;
constexpr int kMaxBrightnessPercent = 100;

}  // namespace cfg

// Settings persisted in the "flowers" NVS namespace.
struct DeviceSettings {
  float fadeTimeSec = cfg::kDefaultFadeTimeSec;
  float waveIntervalSec = cfg::kDefaultWaveIntervalSec;
  uint8_t waveMinPercent = cfg::kDefaultWaveMinPercent;
  uint16_t sunriseMinutes = cfg::kDefaultSunDurationMin;
  uint16_t sunsetMinutes = cfg::kDefaultSunDurationMin;
  bool breathingEnabled = true;
  bool glitchEnabled = true;
};

// Persisted brightness, not power state: after boot all panels stay OFF.
// The values are applied to the panels while they are off, so the next ON
// restores exactly what the user set (including different per-panel levels).
struct PanelBrightnessSettings {
  uint8_t version = 1;
  uint8_t globalPercent = cfg::kDefaultBrightnessPercent;
  uint8_t panelPercent[cfg::kPanelCount] = {
      cfg::kDefaultBrightnessPercent, cfg::kDefaultBrightnessPercent,
      cfg::kDefaultBrightnessPercent, cfg::kDefaultBrightnessPercent,
      cfg::kDefaultBrightnessPercent};
};

// NVS stores the raw bytes; keep the layout stable and padding-free.
static_assert(sizeof(PanelBrightnessSettings) == 7,
              "PanelBrightnessSettings NVS layout changed");

// Reads and writes user-tunable settings from/to NVS (Preferences on ESP32,
// in-memory store on native host tests).
class Config {
 public:
  bool begin();

  const DeviceSettings& settings() const { return _settings; }
  float fadeTimeSec() const { return _settings.fadeTimeSec; }
  float waveIntervalSec() const { return _settings.waveIntervalSec; }
  uint8_t waveMinPercent() const { return _settings.waveMinPercent; }
  uint16_t sunriseMinutes() const { return _settings.sunriseMinutes; }
  uint16_t sunsetMinutes() const { return _settings.sunsetMinutes; }
  uint32_t sunriseDurationMs() const {
    return static_cast<uint32_t>(_settings.sunriseMinutes) * 60UL * 1000UL;
  }
  uint32_t sunsetDurationMs() const {
    return static_cast<uint32_t>(_settings.sunsetMinutes) * 60UL * 1000UL;
  }
  bool breathingEnabled() const { return _settings.breathingEnabled; }
  bool glitchEnabled() const { return _settings.glitchEnabled; }
  bool ready() const { return _ready; }

  const PanelBrightnessSettings& panelBrightness() const {
    return _panelBrightness;
  }
  bool savePanelBrightness(const PanelBrightnessSettings& settings);

  bool setFadeTimeSec(float seconds);
  bool setWaveIntervalSec(float seconds);
  bool setWaveMinPercent(uint8_t percent);
  bool setSunriseMinutes(uint16_t minutes);
  bool setSunsetMinutes(uint16_t minutes);
  bool setBreathingEnabled(bool enabled);
  bool setGlitchEnabled(bool enabled);

  static bool isValidFadeTime(float seconds) {
    return std::isfinite(seconds) && seconds >= cfg::kMinFadeTimeSec &&
           seconds <= cfg::kMaxFadeTimeSec;
  }
  static bool isValidWaveInterval(float seconds) {
    return std::isfinite(seconds) && seconds >= cfg::kMinWaveIntervalSec &&
           seconds <= cfg::kMaxWaveIntervalSec;
  }
  static bool isValidWaveMin(uint8_t percent) {
    return percent >= cfg::kMinWaveMinPercent &&
           percent <= cfg::kMaxWaveMinPercent;
  }
  static bool isValidSunDuration(uint16_t minutes) {
    return minutes >= cfg::kMinSunDurationMin &&
           minutes <= cfg::kMaxSunDurationMin;
  }

 private:
  bool persistFloat(const char* key, float value);
  bool loadPanelBrightness();

#if defined(ARDUINO)
  Preferences _prefs;
#endif
  DeviceSettings _settings;
  PanelBrightnessSettings _panelBrightness;
  bool _ready = false;
};

// Single process-wide configuration instance.
extern Config config;
