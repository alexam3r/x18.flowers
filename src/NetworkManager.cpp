#include "NetworkManager.h"

#include <ArduinoOTA.h>
#include <WiFi.h>
#include <esp_task_wdt.h>
#include <esp_timer.h>

#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>

#include "EffectsManager.h"
#include "LedPanel.h"
#include "ResetReason.h"
#include "Secrets.h"

namespace {
constexpr uint32_t kMqttMinRetryMs = 5000;
constexpr uint32_t kMqttMaxRetryMs = 30000;
constexpr uint32_t kMqttTcpTimeoutMs = 250;
constexpr uint16_t kMqttSocketTimeoutSec = 1;
constexpr uint16_t kMqttBufferSize = 1024;

// Wi-Fi recovery ladder (no MCU reboot, lights stay ON uninterrupted):
//   0..60 s: soft WiFi.reconnect() with backoff 15 s -> 30 s
//   1..5 min: WiFi.disconnect(false) + WiFi.begin() with backoff 30 s -> 60 s
//   every 5 min: full WIFI_OFF -> WIFI_STA radio stack reset
constexpr uint32_t kWifiMinRetryMs = 15000;
constexpr uint32_t kWifiMaxRetryMs = 60000;
constexpr uint32_t kWifiHardReconnectAfterMs = 60000;

// Heap health guard (last-resort protection against SDK/lwIP memory leaks):
constexpr uint32_t kHeapCheckIntervalMs = 10000;
constexpr uint32_t kHeapWarnBytes = 24576;       // 24 KB -> soft Wi-Fi reset
constexpr uint32_t kHeapWarnMaxBlock = 10240;    // 10 KB contiguous
constexpr uint32_t kHeapCriticalBytes = 16384;   // 16 KB -> reboot if persists
constexpr uint32_t kHeapCriticalMaxBlock = 6144; // 6 KB contiguous
constexpr uint32_t kHeapCriticalPersistMs = 60000;

// Brightness is a rare user action; 2 s coalesces slider drags without leaving
// a long window where a power cut loses the last change.
constexpr uint32_t kBrightnessSaveDelayMs = 2000;
constexpr uint32_t kBrightnessRetryDelayMs = 60000;
constexpr uint8_t kBrightnessMaxRetries = 3;

constexpr size_t kMaxPayloadLen = 128;

bool parseLong(const char* text, long& value) {
  if (text == nullptr || *text == '\0') return false;
  char* end = nullptr;
  value = std::strtol(text, &end, 10);
  return end != text && end != nullptr && *end == '\0';
}

bool parseFloat(const char* text, float& value) {
  if (text == nullptr || *text == '\0') return false;
  char* end = nullptr;
  value = std::strtof(text, &end);
  return end != text && end != nullptr && *end == '\0';
}

bool parseOnOff(const char* text, bool& out) {
  if (std::strcmp(text, "ON") == 0) {
    out = true;
    return true;
  }
  if (std::strcmp(text, "OFF") == 0) {
    out = false;
    return true;
  }
  return false;
}

void trimPayload(const uint8_t* payload, unsigned int length, char* out,
                 size_t outSize) {
  if (outSize == 0) return;
  if (payload == nullptr || length == 0) {
    out[0] = '\0';
    return;
  }

  unsigned int start = 0;
  while (start < length && (payload[start] == ' ' || payload[start] == '\t' ||
                            payload[start] == '\r' || payload[start] == '\n')) {
    ++start;
  }
  unsigned int end = length;
  while (end > start &&
         (payload[end - 1] == ' ' || payload[end - 1] == '\t' ||
          payload[end - 1] == '\r' || payload[end - 1] == '\n')) {
    --end;
  }

  size_t copyLen = static_cast<size_t>(end - start);
  if (copyLen >= outSize) copyLen = outSize - 1;
  if (copyLen > 0) {
    std::memcpy(out, payload + start, copyLen);
  }
  out[copyLen] = '\0';
}
}  // namespace

FlowersNetworkManager::FlowersNetworkManager() : _mqtt(_wifiClient) {}

bool FlowersNetworkManager::begin(LedPanel* panels, uint8_t panelCount) {
  _panels = panels;
  _panelCount = (panelCount > cfg::kPanelCount) ? cfg::kPanelCount : panelCount;

  _mqtt.setBufferSize(kMqttBufferSize);
  _mqtt.setSocketTimeout(kMqttSocketTimeoutSec);
  _mqtt.setCallback([this](char* topic, uint8_t* payload, unsigned int length) {
    handleMessage(topic, payload, length);
  });

  const uint32_t now = millis();
  _lastTelemetryMs = now;
  _lastHeapCheckMs = now;
  _lowHeapSinceMs = 0;
  _lastWifiReconnectMs = now;
  _wifiRetryIntervalMs = kWifiMinRetryMs;
  _lastRadioResetMs = now;
  _lastMqttAttemptMs = now - kMqttMinRetryMs;
  _mqttRetryIntervalMs = kMqttMinRetryMs;
  _retainedCleared = false;
  _pendingBrightness = config.panelBrightness();

  const bool wifi = connectWifi();
  _wifiConnected = wifi;
  if (wifi) {
    resolveBroker();
    initOta();
  } else {
    _wifiLostMs = millis();
    _lastRadioResetMs = _wifiLostMs;
    Serial.println("NET: Wi-Fi is not connected at boot, will retry");
  }
  return wifi;
}

void FlowersNetworkManager::update() {
  // Also runs while Wi-Fi/MQTT is down: a user command must reach NVS after
  // the debounce window even if the broker disappears immediately afterwards.
  flushBrightnessSave();
  checkHeapHealth();

  if (WiFi.status() != WL_CONNECTED) {
    if (_wifiConnected) {
      _wifiConnected = false;
      _wifiLostMs = millis();
      _lastWifiReconnectMs = _wifiLostMs;
      _wifiRetryIntervalMs = kWifiMinRetryMs;
      _lastRadioResetMs = _wifiLostMs;
      if (_mqtt.connected()) {
        _mqtt.disconnect();
      }
      _wifiClient.stop();
      Serial.println("NET: Wi-Fi lost (lights keep running)");
    }
    maybeReconnectWifi();
    return;
  }

  if (!_wifiConnected) {
    _wifiConnected = true;
    applyWifiRadioSettings();
    const IPAddress ip = WiFi.localIP();
    Serial.printf("NET: Wi-Fi connected (host=%s, ip=%u.%u.%u.%u)\n",
                  cfg::kDeviceHostname, static_cast<unsigned>(ip[0]),
                  static_cast<unsigned>(ip[1]), static_cast<unsigned>(ip[2]),
                  static_cast<unsigned>(ip[3]));
    resolveBroker();
    initOta();
    _wifiRetryIntervalMs = kWifiMinRetryMs;
    _mqttRetryIntervalMs = kMqttMinRetryMs;
    _lastMqttAttemptMs = millis() - _mqttRetryIntervalMs;
    _firstRunStatus = true;
  }

  if (_otaInitialized) {
    ArduinoOTA.handle();
  }

  if (!_mqtt.connected()) {
    tryConnectMqtt();
  }

  const bool mqttNowConnected = _mqtt.connected();
  if (_mqttWasConnected && !mqttNowConnected) {
    Serial.printf("NET: MQTT disconnected (state=%d)\n", _mqtt.state());
  }
  _mqttWasConnected = mqttNowConnected;

  if (mqttNowConnected) {
    _mqtt.loop();
    publishGroupStates();

    const bool inTransition =
        (_effects != nullptr) && _effects->transitionActive();
    const uint32_t elapsed = millis() - _lastTelemetryMs;
    if (inTransition) {
      if (elapsed >= cfg::kTransitionStatusMinIntervalMs &&
          shouldPublishTransitionStatus()) {
        publishStatus();
      }
    } else if (elapsed >= cfg::kTelemetryIntervalMs) {
      publishStatus();
    }
  }
}

void FlowersNetworkManager::setGlobalBrightnessPercent(int percent) {
  if (percent < cfg::kMinBrightnessPercent) {
    percent = cfg::kMinBrightnessPercent;
  }
  if (percent > cfg::kMaxBrightnessPercent) {
    percent = cfg::kMaxBrightnessPercent;
  }
  _globalBrightnessPercent = percent;
}

void FlowersNetworkManager::applyWifiRadioSettings() {
  // The C3 SuperMini has a weak ceramic antenna: modem sleep loses DHCP/MQTT
  // packets, so both sleep and TX power are pinned explicitly.
  WiFi.setSleep(false);
  WiFi.setTxPower(WIFI_POWER_19_5dBm);
}

bool FlowersNetworkManager::connectWifi() {
  // Set hostname BEFORE WiFi.mode(WIFI_STA): in Arduino Core 3.x, enabling STA
  // copies NetworkManager::getHostname() into esp_netif_set_hostname(), which
  // sends DHCP Option 12 ("ESP-Flowers") to the router (MikroTik Active Host
  // Name). Also apply directly to WiFi.STA in case STA was already enabled.
  WiFi.setHostname(cfg::kDeviceHostname);
  WiFi.mode(WIFI_STA);
  WiFi.STA.setHostname(cfg::kDeviceHostname);
  WiFi.setAutoReconnect(true);
  applyWifiRadioSettings();

  if (WiFi.status() == WL_CONNECTED) {
    return true;
  }

  WiFi.begin(WIFI_SSID, WIFI_PASS);
  applyWifiRadioSettings();
  Serial.print("NET: connecting Wi-Fi");

  for (uint8_t attempt = 0; attempt < cfg::kWifiConnectRetries; ++attempt) {
    if (WiFi.status() == WL_CONNECTED) {
      break;
    }
    delay(cfg::kWifiConnectRetryMs);
    Serial.print('.');
  }
  Serial.println();

  if (WiFi.status() == WL_CONNECTED) {
    applyWifiRadioSettings();
    const IPAddress ip = WiFi.localIP();
    Serial.printf("NET: Wi-Fi connected (host=%s, ip=%u.%u.%u.%u)\n",
                  cfg::kDeviceHostname, static_cast<unsigned>(ip[0]),
                  static_cast<unsigned>(ip[1]), static_cast<unsigned>(ip[2]),
                  static_cast<unsigned>(ip[3]));
    return true;
  }
  return false;
}

void FlowersNetworkManager::initOta() {
  if (_otaInitialized) return;

  ArduinoOTA.setHostname(cfg::kDeviceHostname);
#ifdef OTA_PASS
  ArduinoOTA.setPassword(OTA_PASS);
#else
  ArduinoOTA.setPassword(MQTT_PASS);
#endif

  ArduinoOTA.onStart([this]() {
    Serial.println("OTA: update starting");
    flushBrightnessSave(true);
    // Remove loop task from TWDT during flash erase/write to prevent spurious
    // watchdog resets mid-update.
    esp_task_wdt_delete(nullptr);
  });
  ArduinoOTA.onEnd([]() { Serial.println("\nOTA: update complete"); });
  ArduinoOTA.onError([](ota_error_t error) {
    Serial.printf("OTA: error[%u]\n", static_cast<unsigned>(error));
    esp_task_wdt_add(nullptr);
  });

  ArduinoOTA.begin();
  _otaInitialized = true;
  const IPAddress ip = WiFi.localIP();
  Serial.printf("OTA: ready on %s.local (%u.%u.%u.%u)\n", cfg::kDeviceHostname,
                static_cast<unsigned>(ip[0]), static_cast<unsigned>(ip[1]),
                static_cast<unsigned>(ip[2]), static_cast<unsigned>(ip[3]));
}

void FlowersNetworkManager::resolveBroker() {
  _brokerIp = WiFi.gatewayIP();
  _mqtt.setServer(_brokerIp, cfg::kMqttPort);
  Serial.printf("NET: MQTT broker (gateway) %u.%u.%u.%u:%u, client id=%s\n",
                static_cast<unsigned>(_brokerIp[0]),
                static_cast<unsigned>(_brokerIp[1]),
                static_cast<unsigned>(_brokerIp[2]),
                static_cast<unsigned>(_brokerIp[3]),
                static_cast<unsigned>(cfg::kMqttPort), cfg::kClientId);
}

void FlowersNetworkManager::resetWifiStack() {
  Serial.println("NET: resetting Wi-Fi radio stack (no MCU reboot)");
  if (_mqtt.connected()) {
    _mqtt.disconnect();
  }
  _wifiClient.stop();
  if (_otaInitialized) {
    ArduinoOTA.end();
    _otaInitialized = false;
  }
  _wifiConnected = false;

  WiFi.disconnect(false, false);
  WiFi.mode(WIFI_OFF);
  esp_task_wdt_reset();
  delay(100);

  WiFi.setHostname(cfg::kDeviceHostname);
  WiFi.mode(WIFI_STA);
  WiFi.STA.setHostname(cfg::kDeviceHostname);
  WiFi.setAutoReconnect(true);
  WiFi.begin(WIFI_SSID, WIFI_PASS);
  applyWifiRadioSettings();

  const uint32_t now = millis();
  _lastRadioResetMs = now;
  _lastWifiReconnectMs = now;
}

void FlowersNetworkManager::maybeReconnectWifi() {
  const uint32_t now = millis();

  // Every 5 minutes offline: full radio stack reset (keeps LEDs lit, no reboot).
  if (now - _lastRadioResetMs >= cfg::kWifiRadioResetMs) {
    resetWifiStack();
    return;
  }

  if (now - _lastWifiReconnectMs < _wifiRetryIntervalMs) return;
  _lastWifiReconnectMs = now;

  // Exponential backoff (15 s -> 30 s -> 60 s) so we never interrupt an
  // in-progress 4-way handshake or DHCP lease negotiation.
  _wifiRetryIntervalMs = (_wifiRetryIntervalMs < kWifiMaxRetryMs)
                             ? (_wifiRetryIntervalMs * 2u)
                             : kWifiMaxRetryMs;
  if (_wifiRetryIntervalMs > kWifiMaxRetryMs) {
    _wifiRetryIntervalMs = kWifiMaxRetryMs;
  }

  if (now - _wifiLostMs >= kWifiHardReconnectAfterMs) {
    Serial.printf("NET: Wi-Fi full reconnect (next retry in %lu s)\n",
                  static_cast<unsigned long>(_wifiRetryIntervalMs / 1000UL));
    WiFi.disconnect(false, false);
    WiFi.begin(WIFI_SSID, WIFI_PASS);
    applyWifiRadioSettings();
  } else {
    Serial.printf("NET: Wi-Fi reconnect attempt (next retry in %lu s)\n",
                  static_cast<unsigned long>(_wifiRetryIntervalMs / 1000UL));
    WiFi.reconnect();
  }
}

void FlowersNetworkManager::tryConnectMqtt() {
  const uint32_t now = millis();
  if (now - _lastMqttAttemptMs < _mqttRetryIntervalMs) return;
  _lastMqttAttemptMs = now;

  // Always pick up gateway changes (or recover from transient 0.0.0.0).
  const IPAddress gw = WiFi.gatewayIP();
  if (gw == IPAddress(0, 0, 0, 0)) {
    Serial.println("NET: gateway IP is 0.0.0.0, delaying MQTT connect");
    return;
  }
  if (gw != _brokerIp) {
    resolveBroker();
  }

  // Short-timeout TCP pre-connect avoids blocking loop() when broker is down;
  // PubSubClient::connect() reuses the already-open socket.
  if (!_wifiClient.connected()) {
    if (!_wifiClient.connect(_brokerIp, cfg::kMqttPort, kMqttTcpTimeoutMs)) {
      _wifiClient.stop();
      Serial.printf("NET: MQTT TCP connect timed out, retry in %lu s\n",
                    static_cast<unsigned long>(_mqttRetryIntervalMs / 1000UL));
      _mqttRetryIntervalMs = (_mqttRetryIntervalMs < kMqttMaxRetryMs)
                                 ? (_mqttRetryIntervalMs * 2u)
                                 : kMqttMaxRetryMs;
      if (_mqttRetryIntervalMs > kMqttMaxRetryMs) {
        _mqttRetryIntervalMs = kMqttMaxRetryMs;
      }
      return;
    }
  }

  Serial.printf("NET: MQTT connecting as %s...\n", cfg::kClientId);
  const bool ok = _mqtt.connect(cfg::kClientId, MQTT_USER, MQTT_PASS,
                                cfg::kTopicAvailability, 0, true, "offline");
  if (!ok) {
    Serial.printf("NET: MQTT connect failed, rc=%d\n", _mqtt.state());
    _wifiClient.stop();
    _mqttRetryIntervalMs = (_mqttRetryIntervalMs < kMqttMaxRetryMs)
                               ? (_mqttRetryIntervalMs * 2u)
                               : kMqttMaxRetryMs;
    if (_mqttRetryIntervalMs > kMqttMaxRetryMs) {
      _mqttRetryIntervalMs = kMqttMaxRetryMs;
    }
    return;
  }

  _mqttRetryIntervalMs = kMqttMinRetryMs;
  Serial.println("NET: MQTT connected");
  esp_task_wdt_reset();

  // Publish LWT availability as online (retained).
  _mqtt.publish(cfg::kTopicAvailability, "online", true);

  // Clear stale retained commands once per boot before subscribing.
  if (!_retainedCleared) {
    clearRetainedCommands();
  }
  subscribeCommandTopics();

  _firstRunStatus = true;
  publishAllStates();
  _lastTelemetryMs = millis();
}

namespace {
const char* const kSimpleCommandTopics[] = {
    cfg::kTopicBrightness,
    cfg::kTopicFullLight,
    cfg::kTopicTopLight,
    cfg::kTopicBottomLight,
    cfg::kTopicSunrise,
    cfg::kTopicSunset,
    cfg::kTopicStartWave,
    cfg::kTopicEffect,
    cfg::kTopicConfigFadeTime,
    cfg::kTopicConfigInterval,
    cfg::kTopicConfigWaveMin,
    cfg::kTopicConfigSunriseMinutes,
    cfg::kTopicConfigSunsetMinutes,
    cfg::kTopicConfigBreathing,
    cfg::kTopicConfigGlitch,
    cfg::kTopicConfigReboot,
};
}  // namespace

void FlowersNetworkManager::clearRetainedCommands() {
  uint8_t failed = 0;
  for (const char* topic : kSimpleCommandTopics) {
    if (!_mqtt.connected()) {
      ++failed;
      break;
    }
    esp_task_wdt_reset();
    if (!_mqtt.publish(topic, "", true)) {
      ++failed;
    }
  }

  char topicBuf[64];
  for (uint8_t i = 0; i < _panelCount; ++i) {
    if (!_mqtt.connected()) {
      ++failed;
      break;
    }
    esp_task_wdt_reset();
    std::snprintf(topicBuf, sizeof(topicBuf), "%s%u", cfg::kTopicPanelPrefix,
                  static_cast<unsigned>(i + 1));
    if (!_mqtt.publish(topicBuf, "", true)) {
      ++failed;
    }

    if (!_mqtt.connected()) {
      ++failed;
      break;
    }
    std::snprintf(topicBuf, sizeof(topicBuf), "%s%u%s", cfg::kTopicPanelPrefix,
                  static_cast<unsigned>(i + 1),
                  cfg::kTopicPanelBrightnessSuffix);
    if (!_mqtt.publish(topicBuf, "", true)) {
      ++failed;
    }
  }

  if (failed != 0) {
    Serial.printf("NET: retained command cleanup: %u publish(es) failed\n",
                  static_cast<unsigned>(failed));
  } else {
    _retainedCleared = true;
    Serial.println("NET: retained command topics cleared");
  }
}

void FlowersNetworkManager::subscribeCommandTopics() {
  // Exact command-topic subscriptions instead of '#' eliminate receiving echoes
  // of our own 10-second status JSON and all *_state publications.
  uint8_t failed = 0;
  for (const char* topic : kSimpleCommandTopics) {
    if (!_mqtt.connected()) {
      ++failed;
      break;
    }
    esp_task_wdt_reset();
    if (!_mqtt.subscribe(topic)) {
      ++failed;
    }
  }

  char topicBuf[64];
  for (uint8_t i = 0; i < _panelCount; ++i) {
    if (!_mqtt.connected()) {
      ++failed;
      break;
    }
    esp_task_wdt_reset();
    std::snprintf(topicBuf, sizeof(topicBuf), "%s%u", cfg::kTopicPanelPrefix,
                  static_cast<unsigned>(i + 1));
    if (!_mqtt.subscribe(topicBuf)) {
      ++failed;
    }

    if (!_mqtt.connected()) {
      ++failed;
      break;
    }
    std::snprintf(topicBuf, sizeof(topicBuf), "%s%u%s", cfg::kTopicPanelPrefix,
                  static_cast<unsigned>(i + 1),
                  cfg::kTopicPanelBrightnessSuffix);
    if (!_mqtt.subscribe(topicBuf)) {
      ++failed;
    }
  }

  if (failed != 0) {
    Serial.printf("NET: %u MQTT subscription(s) failed\n",
                  static_cast<unsigned>(failed));
  }
}

void FlowersNetworkManager::rememberPanelBrightness(uint8_t index,
                                                    uint8_t percent) {
  if (index >= cfg::kPanelCount) return;
  _pendingBrightness.panelPercent[index] = percent;
  _brightnessDirty = true;
  _brightnessDirtyMs = millis();
  _brightnessSaveRetries = 0;
}

void FlowersNetworkManager::rememberGlobalBrightness(uint8_t percent) {
  _pendingBrightness.globalPercent = percent;
  for (uint8_t& panelPercent : _pendingBrightness.panelPercent) {
    panelPercent = percent;
  }
  _brightnessDirty = true;
  _brightnessDirtyMs = millis();
  _brightnessSaveRetries = 0;
}

void FlowersNetworkManager::flushBrightnessSave(bool force) {
  if (!_brightnessDirty || _panels == nullptr) return;

  if (!config.ready()) {
    Serial.println("CONFIG: NVS unavailable, skipping panel brightness save");
    _brightnessDirty = false;
    return;
  }

  const uint32_t waitMs = (_brightnessSaveRetries == 0)
                              ? kBrightnessSaveDelayMs
                              : kBrightnessRetryDelayMs;
  if (!force && millis() - _brightnessDirtyMs < waitMs) return;

  if (!config.savePanelBrightness(_pendingBrightness)) {
    ++_brightnessSaveRetries;
    if (_brightnessSaveRetries >= kBrightnessMaxRetries) {
      Serial.println("CONFIG: giving up on panel brightness save after retries");
      _brightnessDirty = false;
    } else {
      Serial.println("CONFIG: failed to save panel brightness, backing off");
      _brightnessDirtyMs = millis();
    }
    return;
  }

  _brightnessDirty = false;
  _brightnessSaveRetries = 0;
  Serial.printf(
      "CONFIG: saved panel brightness p1=%u p2=%u p3=%u p4=%u p5=%u, "
      "global=%u%%\n",
      static_cast<unsigned>(_pendingBrightness.panelPercent[0]),
      static_cast<unsigned>(_pendingBrightness.panelPercent[1]),
      static_cast<unsigned>(_pendingBrightness.panelPercent[2]),
      static_cast<unsigned>(_pendingBrightness.panelPercent[3]),
      static_cast<unsigned>(_pendingBrightness.panelPercent[4]),
      static_cast<unsigned>(_pendingBrightness.globalPercent));
}

void FlowersNetworkManager::checkHeapHealth() {
  const uint32_t now = millis();
  if (now - _lastHeapCheckMs < kHeapCheckIntervalMs) return;
  _lastHeapCheckMs = now;

  const uint32_t freeHeap = ESP.getFreeHeap();
  const uint32_t maxAlloc = ESP.getMaxAllocHeap();

  if (freeHeap < kHeapWarnBytes || maxAlloc < kHeapWarnMaxBlock) {
    // First try reclaiming lwIP/mDNS/OTA buffers by resetting Wi-Fi without
    // rebooting the MCU (lights stay ON).
    if (now - _lastRadioResetMs >= cfg::kWifiRadioResetMs) {
      Serial.printf(
          "MEM: low heap (free=%lu, maxBlock=%lu), resetting Wi-Fi stack\n",
          static_cast<unsigned long>(freeHeap),
          static_cast<unsigned long>(maxAlloc));
      resetWifiStack();
    }
  }

  if (freeHeap < kHeapCriticalBytes || maxAlloc < kHeapCriticalMaxBlock) {
    if (_lowHeapSinceMs == 0) {
      _lowHeapSinceMs = now;
      Serial.printf("MEM: CRITICAL low heap (free=%lu, maxBlock=%lu)\n",
                    static_cast<unsigned long>(freeHeap),
                    static_cast<unsigned long>(maxAlloc));
    } else if (now - _lowHeapSinceMs >= kHeapCriticalPersistMs) {
      Serial.println(
          "MEM: critical heap exhaustion persisted 60 s, last-resort restart");
      flushBrightnessSave(true);
      delay(200);
      ESP.restart();
    }
  } else {
    _lowHeapSinceMs = 0;
  }
}

void FlowersNetworkManager::publishGroupStates(bool force) {
  if (!_mqtt.connected() || _panels == nullptr) return;

  bool bottom = false;
  bool top = false;
  bool full = false;

  for (uint8_t i = 0; i < _panelCount; ++i) {
    if (!_panels[i].isOn()) continue;
    full = true;
    if (i < 2) {
      bottom = true;
    } else {
      top = true;
    }
  }

  const bool publishAll = force || _firstRunStatus;
  bool allOk = true;

  if (publishAll || bottom != _lastGroupBottom) {
    if (_mqtt.publish(cfg::kTopicBottomLightState, bottom ? "ON" : "OFF",
                      true)) {
      _lastGroupBottom = bottom;
    } else {
      allOk = false;
    }
  }
  if (publishAll || top != _lastGroupTop) {
    if (_mqtt.publish(cfg::kTopicTopLightState, top ? "ON" : "OFF", true)) {
      _lastGroupTop = top;
    } else {
      allOk = false;
    }
  }
  if (publishAll || full != _lastGroupFull) {
    if (_mqtt.publish(cfg::kTopicFullLightState, full ? "ON" : "OFF", true)) {
      _lastGroupFull = full;
    } else {
      allOk = false;
    }
  }

  if (allOk) {
    _firstRunStatus = false;
  }
}

bool FlowersNetworkManager::shouldPublishTransitionStatus() const {
  if (_effects == nullptr || _panels == nullptr) return false;
  if (!_hasPublishedTransitionSnapshot) return true;

  const TransitionStatus tr = _effects->transitionStatus();
  if (tr.progress != _lastPublishedProgress) return true;

  for (uint8_t i = 0; i < _panelCount; ++i) {
    if (_effects->panelActualBrightness(i) != _lastPublishedActual[i]) {
      return true;
    }
  }
  return false;
}

void FlowersNetworkManager::publishStatus() {
  if (!_mqtt.connected() || _panels == nullptr) return;

  const bool sunrise = (_effects != nullptr) && _effects->sunriseActive();
  const bool sunset = (_effects != nullptr) && _effects->sunsetActive();
  const char* effectName =
      (_effects != nullptr) ? _effects->activeEffectName() : "none";
  const unsigned long long uptimeSec =
      static_cast<unsigned long long>(esp_timer_get_time() / 1000000ULL);

  TransitionStatus tr;
  uint8_t actualPerPanel[cfg::kPanelCount] = {};
  uint8_t overallActual = 0;

  if (_effects != nullptr) {
    tr = _effects->transitionStatus();
    for (uint8_t i = 0; i < _panelCount; ++i) {
      actualPerPanel[i] = _effects->panelActualBrightness(i);
    }
    overallActual = _effects->overallActualBrightness();
  } else {
    uint32_t sum = 0;
    uint8_t activeCount = 0;
    for (uint8_t i = 0; i < _panelCount; ++i) {
      if (!_panels[i].isOn()) continue;
      const long rounded = std::lroundf(_panels[i].brightnessPercent());
      const uint8_t value =
          (rounded < 0) ? 0 : ((rounded > 100) ? 100 : static_cast<uint8_t>(rounded));
      actualPerPanel[i] = value;
      sum += value;
      ++activeCount;
    }
    if (activeCount > 0) {
      overallActual = static_cast<uint8_t>((sum + activeCount / 2u) / activeCount);
    }
  }

  // Zero-allocation serialization directly into off-stack member buffer
  // eliminates all heap churn in loop() over multi-month uptime.
  int pos = std::snprintf(
      _statusBuf, sizeof(_statusBuf),
      "{\"system\":{\"free_ram\":%lu,\"min_free_ram\":%lu,"
      "\"max_alloc_ram\":%lu,\"uptime\":%llu,\"reset_reason\":\"%s\","
      "\"rssi\":%d,\"sunrise_mode\":\"%s\",\"sunset_mode\":\"%s\","
      "\"effect\":\"%s\"},\"config\":{\"fade_s\":%.2f,\"int_s\":%.2f,"
      "\"wave_min\":%u,\"sunrise_min\":%u,\"sunset_min\":%u,"
      "\"auto_effects\":\"%s\",\"glitch\":\"%s\"},\"brightness\":%d,"
      "\"actual_brightness\":%u,\"transition\":{\"mode\":\"%s\","
      "\"progress\":%u,\"remaining_min\":%u},\"panels\":{",
      static_cast<unsigned long>(ESP.getFreeHeap()),
      static_cast<unsigned long>(ESP.getMinFreeHeap()),
      static_cast<unsigned long>(ESP.getMaxAllocHeap()), uptimeSec,
      resetReasonName(esp_reset_reason()), static_cast<int>(WiFi.RSSI()),
      sunrise ? "ACTIVE" : "OFF", sunset ? "ACTIVE" : "OFF", effectName,
      static_cast<double>(config.fadeTimeSec()),
      static_cast<double>(config.waveIntervalSec()),
      static_cast<unsigned>(config.waveMinPercent()),
      static_cast<unsigned>(config.sunriseMinutes()),
      static_cast<unsigned>(config.sunsetMinutes()),
      config.breathingEnabled() ? "ON" : "OFF",
      config.glitchEnabled() ? "ON" : "OFF", _globalBrightnessPercent,
      static_cast<unsigned>(overallActual), tr.mode,
      static_cast<unsigned>(tr.progress),
      static_cast<unsigned>(tr.remainingMin));

  if (pos < 0 || static_cast<size_t>(pos) >= sizeof(_statusBuf)) {
    Serial.println("NET: status JSON overflowed buffer");
    return;
  }

  for (uint8_t i = 0; i < _panelCount; ++i) {
    const int n = std::snprintf(
        _statusBuf + pos, sizeof(_statusBuf) - static_cast<size_t>(pos),
        "%s\"p%u\":{\"state\":\"%s\",\"brightness\":%d,"
        "\"actual_brightness\":%u}",
        (i == 0) ? "" : ",", static_cast<unsigned>(i + 1),
        _panels[i].isOn() ? "ON" : "OFF",
        static_cast<int>(std::lroundf(_panels[i].brightnessPercent())),
        static_cast<unsigned>(actualPerPanel[i]));
    if (n < 0 || static_cast<size_t>(pos + n) >= sizeof(_statusBuf)) {
      Serial.println("NET: status JSON overflowed buffer");
      return;
    }
    pos += n;
  }

  const int tail = std::snprintf(
      _statusBuf + pos, sizeof(_statusBuf) - static_cast<size_t>(pos), "}}");
  if (tail < 0 || static_cast<size_t>(pos + tail) >= sizeof(_statusBuf)) {
    Serial.println("NET: status JSON overflowed buffer");
    return;
  }
  pos += tail;

  if (!_mqtt.publish(cfg::kTopicStatus, _statusBuf, false)) {
    Serial.printf("NET: failed to publish status (%d bytes)\n", pos);
    return;
  }

  _lastTelemetryMs = millis();
  _lastPublishedProgress = tr.progress;
  for (uint8_t i = 0; i < _panelCount; ++i) {
    _lastPublishedActual[i] = actualPerPanel[i];
  }
  _hasPublishedTransitionSnapshot = true;
}

void FlowersNetworkManager::publishAllStates() {
  if (!_mqtt.connected() || _panels == nullptr) return;

  for (uint8_t i = 0; i < _panelCount; ++i) {
    if (!_mqtt.connected()) return;
    esp_task_wdt_reset();
    publishPanelState(_panels[i]);
    publishPanelBrightness(_panels[i]);
  }
  if (!_mqtt.connected()) return;
  esp_task_wdt_reset();
  publishGlobalBrightness();
  publishSunriseState();
  publishSunsetState();
  publishStartWaveState();
  publishEffectState();
  publishConfigSwitches();
  publishGroupStates(true);
  publishStatus();
}

void FlowersNetworkManager::publishPanelState(const LedPanel& panel) {
  if (!_mqtt.connected()) return;

  char stateTopic[64];
  std::snprintf(stateTopic, sizeof(stateTopic), "%s%u%s",
                cfg::kTopicPanelPrefix, static_cast<unsigned>(panel.id()),
                cfg::kTopicPanelStateSuffix);
  _mqtt.publish(stateTopic, panel.isOn() ? "ON" : "OFF", true);
}

void FlowersNetworkManager::publishPanelBrightness(const LedPanel& panel) {
  if (!_mqtt.connected()) return;

  char topic[64];
  std::snprintf(topic, sizeof(topic), "%s%u%s", cfg::kTopicPanelPrefix,
                static_cast<unsigned>(panel.id()),
                cfg::kTopicPanelBrightnessStateSuffix);
  char payload[8];
  std::snprintf(payload, sizeof(payload), "%d",
                static_cast<int>(std::lroundf(panel.brightnessPercent())));
  _mqtt.publish(topic, payload, true);
}

void FlowersNetworkManager::publishGlobalBrightness() {
  if (!_mqtt.connected()) return;

  char payload[8];
  std::snprintf(payload, sizeof(payload), "%d", _globalBrightnessPercent);
  _mqtt.publish(cfg::kTopicBrightnessState, payload, true);
}

void FlowersNetworkManager::publishSunriseState() {
  if (!_mqtt.connected()) return;
  const bool active = (_effects != nullptr) && _effects->sunriseActive();
  _mqtt.publish(cfg::kTopicSunriseState, active ? "ON" : "OFF", true);
}

void FlowersNetworkManager::publishSunsetState() {
  if (!_mqtt.connected()) return;
  const bool active = (_effects != nullptr) && _effects->sunsetActive();
  _mqtt.publish(cfg::kTopicSunsetState, active ? "ON" : "OFF", true);
}

void FlowersNetworkManager::publishStartWaveState() {
  if (!_mqtt.connected()) return;
  const bool active = (_effects != nullptr) && _effects->breathingActive();
  _mqtt.publish(cfg::kTopicStartWaveState, active ? "ON" : "OFF", true);
}

void FlowersNetworkManager::publishEffectState() {
  if (!_mqtt.connected()) return;
  const char* name =
      (_effects != nullptr) ? _effects->activeEffectName() : "none";
  _mqtt.publish(cfg::kTopicEffectState, name, true);
}

void FlowersNetworkManager::publishConfigSwitches() {
  if (!_mqtt.connected()) return;
  _mqtt.publish(cfg::kTopicConfigBreathingState,
                config.breathingEnabled() ? "ON" : "OFF", true);
  _mqtt.publish(cfg::kTopicConfigGlitchState,
                config.glitchEnabled() ? "ON" : "OFF", true);
}

void FlowersNetworkManager::handleMessage(char* topic, uint8_t* payload,
                                          unsigned int length) {
  if (topic == nullptr || _panels == nullptr) return;

  const size_t baseLen = std::strlen(cfg::kTopicBase);
  if (std::strncmp(topic, cfg::kTopicBase, baseLen) != 0) return;

  const char* suffix = topic + baseLen;

  char message[kMaxPayloadLen];
  trimPayload(payload, length, message, sizeof(message));

  if (std::strncmp(suffix, "panel_", 6) == 0) {
    const char* p = suffix + 6;
    long panelNumber = 0;
    bool hasDigits = false;

    while (*p >= '0' && *p <= '9') {
      panelNumber = panelNumber * 10 + (*p - '0');
      ++p;
      hasDigits = true;
      if (panelNumber > _panelCount) return;
    }

    if (!hasDigits || panelNumber < 1) return;

    LedPanel& panel = _panels[panelNumber - 1];
    if (*p == '\0') {
      handlePanelPower(panel, message);
    } else if (std::strcmp(p, "/brightness") == 0) {
      handlePanelBrightness(panel, message);
    }
    return;
  }

  if (std::strcmp(suffix, "brightness") == 0) {
    handleGlobalBrightness(message);
  } else if (std::strcmp(suffix, "config/fadeTime") == 0) {
    handleFadeTime(message);
  } else if (std::strcmp(suffix, "config/interval") == 0) {
    handleInterval(message);
  } else if (std::strcmp(suffix, "config/waveMin") == 0) {
    handleWaveMin(message);
  } else if (std::strcmp(suffix, "config/sunriseMinutes") == 0) {
    handleSunriseMinutes(message);
  } else if (std::strcmp(suffix, "config/sunsetMinutes") == 0) {
    handleSunsetMinutes(message);
  } else if (std::strcmp(suffix, "config/breathing") == 0) {
    handleBreathingToggle(message);
  } else if (std::strcmp(suffix, "config/glitch") == 0) {
    handleGlitchToggle(message);
  } else if (std::strcmp(suffix, "config/reboot") == 0) {
    handleReboot(message);
  } else if (std::strcmp(suffix, "fullLight") == 0 ||
             std::strcmp(suffix, "topLight") == 0 ||
             std::strcmp(suffix, "bottomLight") == 0) {
    if (_effects == nullptr) return;
    bool on = false;
    if (!parseOnOff(message, on)) {
      Serial.printf("MQTT: invalid %s payload '%s'\n", suffix, message);
      return;
    }
    if (std::strcmp(suffix, "fullLight") == 0) {
      _effects->setFullLight(on);
    } else if (std::strcmp(suffix, "topLight") == 0) {
      _effects->setTopLight(on);
    } else {
      _effects->setBottomLight(on);
    }
  } else if (std::strcmp(suffix, "sunrise") == 0) {
    if (_effects == nullptr) return;
    bool on = false;
    if (!parseOnOff(message, on)) {
      Serial.printf("MQTT: invalid sunrise payload '%s'\n", message);
      return;
    }
    if (on) {
      if (!_effects->startSunrise()) {
        Serial.println("EFFECTS: sunrise not started");
      }
    } else {
      _effects->stopSunrise();
    }
  } else if (std::strcmp(suffix, "sunset") == 0) {
    if (_effects == nullptr) return;
    bool on = false;
    if (!parseOnOff(message, on)) {
      Serial.printf("MQTT: invalid sunset payload '%s'\n", message);
      return;
    }
    if (on) {
      if (!_effects->startSunset()) {
        Serial.println("EFFECTS: sunset not started");
      }
    } else {
      _effects->stopSunset();
    }
  } else if (std::strcmp(suffix, "startWave") == 0) {
    if (_effects == nullptr) return;
    // Empty retained cleanup payload must not trigger the effect.
    if (message[0] == '\0') return;
    if (std::strcmp(message, "OFF") == 0) {
      _effects->stopBreathingWave();
      return;
    }
    if (_effects->startBreathingWave()) {
      Serial.println("EFFECTS: manual breathing wave started");
    } else {
      Serial.println("EFFECTS: breathing wave not started");
    }
  } else if (std::strcmp(suffix, "effect") == 0) {
    if (_effects == nullptr || message[0] == '\0') return;
    EffectKind kind = EffectKind::None;
    if (!parseEffectKind(message, kind)) {
      Serial.printf("MQTT: invalid effect payload '%s'\n", message);
      return;
    }
    if (!_effects->startEffect(kind)) {
      Serial.printf("EFFECTS: effect '%s' not started\n", message);
      publishEffectState();
    }
  }
}

void FlowersNetworkManager::handlePanelPower(LedPanel& panel,
                                             const char* message) {
  bool requested = false;
  if (!parseOnOff(message, requested)) {
    Serial.printf("MQTT: invalid panel payload '%s'\n", message);
    return;
  }

  const uint8_t panelIdx = static_cast<uint8_t>(panel.id() - 1);
  const bool inOverrideMode =
      (_effects != nullptr) && _effects->isPanelUnderOverrideableMode(panelIdx);

  // Ignore duplicate commands unless the panel is visually driven by Sunrise,
  // Sunset or Nightlight (where ON restores the panel's saved brightness).
  if (panel.isOn() == requested && !inOverrideMode) {
    return;
  }

  Serial.printf("MQTT: panel_%u -> %s\n", static_cast<unsigned>(panel.id()),
                requested ? "ON" : "OFF");
  if (_effects != nullptr) {
    _effects->onManualOverrideForPanel(panelIdx, false);
  }
  panel.setOn(requested, config.fadeTimeSec());
  publishPanelState(panel);
  publishGroupStates();
  publishStatus();
}

void FlowersNetworkManager::handlePanelBrightness(LedPanel& panel,
                                                  const char* message) {
  long requested = 0;
  if (!parseLong(message, requested) ||
      requested < cfg::kMinBrightnessPercent ||
      requested > cfg::kMaxBrightnessPercent) {
    Serial.printf("MQTT: invalid panel brightness '%s'\n", message);
    return;
  }

  const int value = static_cast<int>(requested);
  const uint8_t panelIdx = static_cast<uint8_t>(panel.id() - 1);
  const bool inOverrideMode =
      (_effects != nullptr) && _effects->isPanelUnderOverrideableMode(panelIdx);

  if (static_cast<int>(std::lroundf(panel.brightnessPercent())) == value &&
      !inOverrideMode) {
    return;
  }

  Serial.printf("MQTT: panel_%u brightness -> %d%%\n",
                static_cast<unsigned>(panel.id()), value);
  if (_effects != nullptr) {
    _effects->onManualOverrideForPanel(panelIdx, false);
  }
  panel.setBrightnessPercent(static_cast<float>(value), config.fadeTimeSec());
  publishPanelBrightness(panel);
  rememberPanelBrightness(panelIdx, static_cast<uint8_t>(value));
  publishStatus();
}

void FlowersNetworkManager::handleGlobalBrightness(const char* message) {
  long requested = 0;
  if (!parseLong(message, requested) ||
      requested < cfg::kMinBrightnessPercent ||
      requested > cfg::kMaxBrightnessPercent) {
    Serial.printf("MQTT: invalid global brightness '%s'\n", message);
    return;
  }

  const int value = static_cast<int>(requested);
  const bool inOverrideMode =
      (_effects != nullptr) && _effects->anyPanelUnderOverrideableMode();

  bool allMatch = (_globalBrightnessPercent == value);
  for (uint8_t i = 0; i < _panelCount && allMatch; ++i) {
    if (static_cast<int>(std::lroundf(_panels[i].brightnessPercent())) !=
        value) {
      allMatch = false;
    }
  }
  if (allMatch && !inOverrideMode) return;

  Serial.printf("MQTT: global brightness -> %d%%\n", value);
  if (_effects != nullptr) {
    _effects->onManualOverride(false);
  }
  setGlobalBrightnessPercent(value);
  for (uint8_t i = 0; i < _panelCount; ++i) {
    _panels[i].setBrightnessPercent(static_cast<float>(value),
                                    config.fadeTimeSec());
    publishPanelBrightness(_panels[i]);
  }
  publishGlobalBrightness();
  rememberGlobalBrightness(static_cast<uint8_t>(value));
  publishStatus();
}

void FlowersNetworkManager::handleFadeTime(const char* message) {
  float value = 0.0f;
  if (!parseFloat(message, value) || !Config::isValidFadeTime(value)) {
    Serial.printf("MQTT: invalid fadeTime '%s'\n", message);
    return;
  }
  if (std::fabs(value - config.fadeTimeSec()) < 0.001f) return;
  if (!config.setFadeTimeSec(value)) {
    Serial.println("CONFIG: failed to save fadeTime");
    return;
  }

  Serial.printf("CONFIG: fadeTime=%.2f s\n", value);
  publishStatus();
}

void FlowersNetworkManager::handleInterval(const char* message) {
  float value = 0.0f;
  if (!parseFloat(message, value) || !Config::isValidWaveInterval(value)) {
    Serial.printf("MQTT: invalid interval '%s'\n", message);
    return;
  }
  if (std::fabs(value - config.waveIntervalSec()) < 0.001f) return;
  if (!config.setWaveIntervalSec(value)) {
    Serial.println("CONFIG: failed to save interval");
    return;
  }

  Serial.printf("CONFIG: interval=%.2f s\n", value);
  publishStatus();
}

void FlowersNetworkManager::handleWaveMin(const char* message) {
  long value = 0;
  if (!parseLong(message, value) || value < cfg::kMinWaveMinPercent ||
      value > cfg::kMaxWaveMinPercent) {
    Serial.printf("MQTT: invalid waveMin '%s'\n", message);
    return;
  }
  const uint8_t percent = static_cast<uint8_t>(value);
  if (percent == config.waveMinPercent()) return;
  if (!config.setWaveMinPercent(percent)) {
    Serial.println("CONFIG: failed to save waveMin");
    return;
  }

  Serial.printf("CONFIG: waveMin=%u%%\n", static_cast<unsigned>(percent));
  publishStatus();
}

void FlowersNetworkManager::handleSunriseMinutes(const char* message) {
  long value = 0;
  if (!parseLong(message, value) || value < cfg::kMinSunDurationMin ||
      value > cfg::kMaxSunDurationMin) {
    Serial.printf("MQTT: invalid sunriseMinutes '%s'\n", message);
    return;
  }
  const uint16_t minutes = static_cast<uint16_t>(value);
  if (minutes == config.sunriseMinutes()) return;
  if (!config.setSunriseMinutes(minutes)) {
    Serial.println("CONFIG: failed to save sunriseMinutes");
    return;
  }

  Serial.printf("CONFIG: sunriseMinutes=%u\n", static_cast<unsigned>(minutes));
  publishStatus();
}

void FlowersNetworkManager::handleSunsetMinutes(const char* message) {
  long value = 0;
  if (!parseLong(message, value) || value < cfg::kMinSunDurationMin ||
      value > cfg::kMaxSunDurationMin) {
    Serial.printf("MQTT: invalid sunsetMinutes '%s'\n", message);
    return;
  }
  const uint16_t minutes = static_cast<uint16_t>(value);
  if (minutes == config.sunsetMinutes()) return;
  if (!config.setSunsetMinutes(minutes)) {
    Serial.println("CONFIG: failed to save sunsetMinutes");
    return;
  }

  Serial.printf("CONFIG: sunsetMinutes=%u\n", static_cast<unsigned>(minutes));
  publishStatus();
}

void FlowersNetworkManager::handleBreathingToggle(const char* message) {
  bool enabled = false;
  if (!parseOnOff(message, enabled)) {
    Serial.printf("MQTT: invalid config/breathing '%s'\n", message);
    return;
  }
  if (enabled == config.breathingEnabled()) return;
  if (!config.setBreathingEnabled(enabled)) {
    Serial.println("CONFIG: failed to save breathingEnabled");
    return;
  }

  Serial.printf("CONFIG: autoEffects=%s\n", enabled ? "ON" : "OFF");
  publishConfigSwitches();
  publishStatus();
}

void FlowersNetworkManager::handleGlitchToggle(const char* message) {
  bool enabled = false;
  if (!parseOnOff(message, enabled)) {
    Serial.printf("MQTT: invalid config/glitch '%s'\n", message);
    return;
  }
  if (enabled == config.glitchEnabled()) return;
  if (!config.setGlitchEnabled(enabled)) {
    Serial.println("CONFIG: failed to save glitchEnabled");
    return;
  }

  Serial.printf("CONFIG: glitch=%s\n", enabled ? "ON" : "OFF");
  publishConfigSwitches();
  publishStatus();
}

void FlowersNetworkManager::handleReboot(const char* message) {
  if (std::strcmp(message, "ON") != 0) return;
  Serial.println("MQTT: reboot requested");
  flushBrightnessSave(true);
  publishStatus();
  delay(500);
  ESP.restart();
}
