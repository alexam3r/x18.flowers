// Entry point. The firmware is fully modular: configuration, five LED panels,
// the Wi-Fi/MQTT/OTA layer and the effects engine (cascades, sunrise, sunset,
// breathing wave, candle flicker and glitch). setup() initialises peripherals
// and hardware TWDT; loop() only dispatches updates.

#include <Arduino.h>
#include <esp_task_wdt.h>

#include "Cie1931.h"
#include "Config.h"
#include "EffectsManager.h"
#include "LedPanel.h"
#include "NetworkManager.h"
#include "ResetReason.h"

LedPanel panels[cfg::kPanelCount];
FlowersNetworkManager network;
EffectsManager effects;

namespace {

constexpr uint32_t kTaskWdtTimeoutSec = 30;

void initTaskWatchdog() {
  esp_task_wdt_config_t wdtCfg = {};
  wdtCfg.timeout_ms = kTaskWdtTimeoutSec * 1000u;
  wdtCfg.idle_core_mask = 0;
  wdtCfg.trigger_panic = true;

  // Arduino Core 3.x may have already initialized TWDT; reconfigure in that case.
  if (esp_task_wdt_init(&wdtCfg) == ESP_ERR_INVALID_STATE) {
    esp_task_wdt_reconfigure(&wdtCfg);
  }
  esp_task_wdt_add(nullptr);
}

void printBootInfo() {
  Serial.println();
  Serial.println(F("=== flowers-esp32 (ESP32-C3 SuperMini) ==="));
  Serial.printf(
      "CONFIG: fade=%.2f s, interval=%.2f s, waveMin=%u%%, sun=%u/%u min, "
      "NVS=%s\n",
      config.fadeTimeSec(), config.waveIntervalSec(),
      static_cast<unsigned>(config.waveMinPercent()),
      static_cast<unsigned>(config.sunriseMinutes()),
      static_cast<unsigned>(config.sunsetMinutes()),
      config.ready() ? "ok" : "fallback");
  Serial.print(F("PANELS (bottom->top): "));
  for (uint8_t i = 0; i < cfg::kPanelCount; ++i) {
    Serial.printf("%u%s", static_cast<unsigned>(cfg::kPanelPins[i]),
                  (i + 1 < cfg::kPanelCount) ? ", " : "\n");
  }
}

void printCieCheck() {
  Serial.printf("CIE1931: 0%%=%u, 50%%=%u, 100%%=%u\n",
                static_cast<unsigned>(cie1931::percentToDuty(0.0f)),
                static_cast<unsigned>(cie1931::percentToDuty(50.0f)),
                static_cast<unsigned>(cie1931::percentToDuty(100.0f)));
}

void initPanels() {
  for (uint8_t i = 0; i < cfg::kPanelCount; ++i) {
    if (!panels[i].begin(cfg::kPanelPins[i], static_cast<uint8_t>(i + 1))) {
      Serial.printf("PANEL %u: init failed\n", static_cast<unsigned>(i + 1));
    }
  }
}

// Panels stay OFF after boot; only their brightness setpoints are restored.
// The next ON (manual, voice, group or sunrise) uses the saved per-panel value.
void restorePanelBrightness() {
  const PanelBrightnessSettings& saved = config.panelBrightness();
  for (uint8_t i = 0; i < cfg::kPanelCount; ++i) {
    panels[i].setBrightnessPercent(saved.panelPercent[i]);
  }
  network.setGlobalBrightnessPercent(saved.globalPercent);
  Serial.printf("PANELS: restored brightness p1=%u p2=%u p3=%u p4=%u p5=%u\n",
                static_cast<unsigned>(saved.panelPercent[0]),
                static_cast<unsigned>(saved.panelPercent[1]),
                static_cast<unsigned>(saved.panelPercent[2]),
                static_cast<unsigned>(saved.panelPercent[3]),
                static_cast<unsigned>(saved.panelPercent[4]));
}

}  // namespace

void setup() {
  Serial.begin(115200);
#if defined(ARDUINO_USB_CDC_ON_BOOT) && ARDUINO_USB_CDC_ON_BOOT
  // Never block loop() if USB-CDC is attached to a host without a serial reader.
  Serial.setTxTimeoutMs(0);
#endif
  // Guarantees that the USB-CDC console is attached before the first log line.
  delay(cfg::kBootUsbDelayMs);

  Serial.printf("BOOT: reset reason=%s\n",
                resetReasonName(esp_reset_reason()));

  config.begin();
  printBootInfo();
  printCieCheck();
  initPanels();
  restorePanelBrightness();

  network.setEffectsManager(&effects);
  network.begin(panels, cfg::kPanelCount);
  // Start effects after Wi-Fi is enabled so hardware RNG has full entropy.
  effects.begin(panels, cfg::kPanelCount, &network);

  initTaskWatchdog();
}

void loop() {
  esp_task_wdt_reset();
  for (LedPanel& panel : panels) {
    panel.update();
  }
  effects.update();
  network.update();
  delay(1);
}
