#pragma once

#include <Arduino.h>
#include <IPAddress.h>
#include <PubSubClient.h>
#include <WiFiClient.h>

#include "Config.h"
#include "IEffectsObserver.h"

class LedPanel;
class EffectsManager;

// Named FlowersNetworkManager because Arduino Core 3.x already defines a
// global NetworkManager class in its Network library.
//
// Owns Wi-Fi STA, dynamic gateway MQTT transport (with LWT availability and
// short-timeout non-stalling reconnect), ArduinoOTA, Wi-Fi watchdog, JSON
// telemetry, command routing and debounced NVS brightness persistence.
class FlowersNetworkManager : public IEffectsObserver {
 public:
  FlowersNetworkManager();

  bool begin(LedPanel* panels, uint8_t panelCount);
  void update();

  void setEffectsManager(EffectsManager* effects) { _effects = effects; }
  void setGlobalBrightnessPercent(int percent);

  // IEffectsObserver implementation.
  void onPanelStateChanged(const LedPanel& panel) override {
    publishPanelState(panel);
  }
  void onGroupStatesMayHaveChanged() override { publishGroupStates(); }
  void onSunriseStateChanged() override { publishSunriseState(); }
  void onSunsetStateChanged() override { publishSunsetState(); }
  void onStartWaveStateChanged() override { publishStartWaveState(); }
  void onEffectStateChanged() override { publishEffectState(); }
  void onStatusChanged() override { publishStatus(); }

  void publishStatus();
  void publishGroupStates(bool force = false);
  void publishSunriseState();
  void publishSunsetState();
  void publishStartWaveState();
  void publishEffectState();
  void publishConfigSwitches();

  void publishPanelState(const LedPanel& panel);
  void publishPanelBrightness(const LedPanel& panel);
  void publishGlobalBrightness();

 private:
  bool connectWifi();
  void applyWifiRadioSettings();
  void initOta();
  void resolveBroker();
  void maybeReconnectWifi();
  void resetWifiStack();
  void tryConnectMqtt();
  void clearRetainedCommands();
  void subscribeCommandTopics();
  void rememberPanelBrightness(uint8_t index, uint8_t percent);
  void rememberGlobalBrightness(uint8_t percent);
  void flushBrightnessSave(bool force = false);
  void checkHeapHealth();
  bool shouldPublishTransitionStatus() const;

  void publishAllStates();
  void handleMessage(char* topic, uint8_t* payload, unsigned int length);
  void handlePanelPower(LedPanel& panel, const char* message);
  void handlePanelBrightness(LedPanel& panel, const char* message);
  void handleGlobalBrightness(const char* message);
  void handleFadeTime(const char* message);
  void handleInterval(const char* message);
  void handleWaveMin(const char* message);
  void handleSunriseMinutes(const char* message);
  void handleSunsetMinutes(const char* message);
  void handleBreathingToggle(const char* message);
  void handleGlitchToggle(const char* message);
  void handleReboot(const char* message);

  WiFiClient _wifiClient;
  PubSubClient _mqtt;

  LedPanel* _panels = nullptr;
  uint8_t _panelCount = 0;
  EffectsManager* _effects = nullptr;

  IPAddress _brokerIp;
  bool _wifiConnected = false;
  bool _mqttWasConnected = false;
  bool _otaInitialized = false;
  bool _retainedCleared = false;
  bool _firstRunStatus = true;

  int _globalBrightnessPercent = cfg::kDefaultBrightnessPercent;

  // Pending user-set brightness. Snapshotted when a user command arrives and
  // flushed to NVS after the 2-second debounce window.
  PanelBrightnessSettings _pendingBrightness;
  bool _brightnessDirty = false;
  uint32_t _brightnessDirtyMs = 0;
  uint8_t _brightnessSaveRetries = 0;

  uint32_t _lastMqttAttemptMs = 0;
  uint32_t _mqttRetryIntervalMs = 5000;
  uint32_t _lastWifiReconnectMs = 0;
  uint32_t _wifiRetryIntervalMs = 15000;
  uint32_t _wifiLostMs = 0;
  uint32_t _lastRadioResetMs = 0;
  uint32_t _lastTelemetryMs = 0;
  uint32_t _lastHeapCheckMs = 0;
  uint32_t _lowHeapSinceMs = 0;

  bool _lastGroupFull = false;
  bool _lastGroupTop = false;
  bool _lastGroupBottom = false;

  bool _hasPublishedTransitionSnapshot = false;
  uint8_t _lastPublishedProgress = 0;
  uint8_t _lastPublishedActual[cfg::kPanelCount] = {};

  // Off-stack buffer for zero-allocation JSON telemetry serialization.
  char _statusBuf[1024] = {};
};
