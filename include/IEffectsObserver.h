#pragma once

class LedPanel;

// Decouples EffectsManager from FlowersNetworkManager so effects can be
// unit-tested on the host without Wi-Fi/MQTT and without duplicating state.
class IEffectsObserver {
 public:
  virtual ~IEffectsObserver() = default;

  virtual void onPanelStateChanged(const LedPanel& panel) = 0;
  virtual void onGroupStatesMayHaveChanged() = 0;
  virtual void onSunriseStateChanged() = 0;
  virtual void onSunsetStateChanged() = 0;
  virtual void onStartWaveStateChanged() = 0;
  virtual void onEffectStateChanged() = 0;
  virtual void onNightlightStateChanged() = 0;
  virtual void onStatusChanged() = 0;
};
