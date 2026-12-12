#include <unity.h>

#include <cmath>
#include <cstring>

#include "Cie1931.h"
#include "Config.h"
#include "EffectsManager.h"
#include "IEffectsObserver.h"
#include "LedPanel.h"
#include "PlatformHal.h"

// Include pure/HAL-abstracted implementation files directly for host testing.
#include "../../src/Config.cpp"
#include "../../src/EffectsManager.cpp"
#include "../../src/LedPanel.cpp"

namespace {

struct MockObserver : public IEffectsObserver {
  int panelStateCount = 0;
  int groupCount = 0;
  int sunriseCount = 0;
  int sunsetCount = 0;
  int startWaveCount = 0;
  int effectCount = 0;
  int nightlightCount = 0;
  int statusCount = 0;

  void reset() { *this = MockObserver{}; }

  void onPanelStateChanged(const LedPanel&) override { ++panelStateCount; }
  void onGroupStatesMayHaveChanged() override { ++groupCount; }
  void onSunriseStateChanged() override { ++sunriseCount; }
  void onSunsetStateChanged() override { ++sunsetCount; }
  void onStartWaveStateChanged() override { ++startWaveCount; }
  void onEffectStateChanged() override { ++effectCount; }
  void onNightlightStateChanged() override { ++nightlightCount; }
  void onStatusChanged() override { ++statusCount; }
};

LedPanel panels[cfg::kPanelCount];
EffectsManager effects;
MockObserver observer;

void tickAll(uint32_t stepMs, uint32_t totalMs) {
  uint32_t elapsed = 0;
  while (elapsed < totalMs) {
    const uint32_t dt = (totalMs - elapsed < stepMs) ? (totalMs - elapsed) : stepMs;
    hal::advanceMillis(dt);
    elapsed += dt;
    for (LedPanel& p : panels) p.update();
    effects.update();
  }
}

void turnAllPanelsOnSteady(const uint8_t levels[cfg::kPanelCount]) {
  for (uint8_t i = 0; i < cfg::kPanelCount; ++i) {
    panels[i].setBrightnessPercent(static_cast<float>(levels[i]));
    panels[i].setOn(true, 0.1f);
  }
  tickAll(20, 120);
}

}  // namespace

void setUp() {
  hal::resetHostHal();
  hal::setMillis(10000);
  config.begin();
  observer.reset();
  for (uint8_t i = 0; i < cfg::kPanelCount; ++i) {
    panels[i] = LedPanel{};
    panels[i].begin(cfg::kPanelPins[i], static_cast<uint8_t>(i + 1));
  }
  effects.begin(panels, cfg::kPanelCount, &observer);
}

void tearDown() {}

void test_continuous_fade_exact_durations() {
  // 0.1 s quick fade finishes at exactly 100 ms (previously took 200 ms).
  panels[0].setOn(true, 0.1f);
  TEST_ASSERT_TRUE(panels[0].isFading());
  tickAll(5, 60);  // 60 ms is a multiple of 15 ms -> smoothstep(0.6) = 64.8%
  TEST_ASSERT_TRUE(panels[0].isFading());
  TEST_ASSERT_FLOAT_WITHIN(1.0f, 64.8f, panels[0].currentPercent());
  tickAll(5, 40);
  TEST_ASSERT_FALSE(panels[0].isFading());
  TEST_ASSERT_EQUAL_UINT16(4095, panels[0].currentDuty());

  // 0.5 s fade off finishes at 500 ms (previously 400 ms).
  panels[0].setOn(false, 0.5f);
  tickAll(20, 420);
  TEST_ASSERT_TRUE(panels[0].isFading());
  tickAll(20, 100);
  TEST_ASSERT_FALSE(panels[0].isFading());
  TEST_ASSERT_EQUAL_UINT16(0, panels[0].currentDuty());
}

void test_sunrise_ramps_to_nvs_setpoints_without_overwriting() {
  TEST_ASSERT_TRUE(config.setSunriseMinutes(10));
  const uint8_t saved[cfg::kPanelCount] = {100, 80, 65, 50, 40};
  for (uint8_t i = 0; i < cfg::kPanelCount; ++i) {
    panels[i].setBrightnessPercent(static_cast<float>(saved[i]));
  }

  observer.reset();
  TEST_ASSERT_TRUE(effects.startSunrise());
  TEST_ASSERT_TRUE(effects.sunriseActive());
  // Exactly one status publish on start, and all panels already ON.
  TEST_ASSERT_EQUAL_INT(1, observer.statusCount);
  for (uint8_t i = 0; i < cfg::kPanelCount; ++i) {
    TEST_ASSERT_TRUE(panels[i].isOn());
    TEST_ASSERT_EQUAL_FLOAT(static_cast<float>(saved[i]),
                            panels[i].brightnessPercent());
    TEST_ASSERT_TRUE(effects.isPanelUnderOverrideableMode(i));
  }

  // Halfway through 10 minutes (5 min = 300 000 ms).
  tickAll(1000, 300000);
  TEST_ASSERT_TRUE(effects.sunriseActive());
  TEST_ASSERT_FLOAT_WITHIN(0.5f, 50.0f, panels[0].currentPercent());
  TEST_ASSERT_FLOAT_WITHIN(0.5f, 20.0f, panels[4].currentPercent());

  // Complete at 10 minutes.
  tickAll(1000, 300000);
  TEST_ASSERT_FALSE(effects.sunriseActive());
  for (uint8_t i = 0; i < cfg::kPanelCount; ++i) {
    TEST_ASSERT_TRUE(panels[i].isOn());
    TEST_ASSERT_FLOAT_WITHIN(0.1f, static_cast<float>(saved[i]),
                             panels[i].currentPercent());
    TEST_ASSERT_EQUAL_FLOAT(static_cast<float>(saved[i]),
                            panels[i].brightnessPercent());
  }
}

void test_sunrise_partial_group_and_manual_brightness_override() {
  TEST_ASSERT_TRUE(config.setSunriseMinutes(10));
  const uint8_t saved[cfg::kPanelCount] = {100, 80, 60, 60, 60};
  for (uint8_t i = 0; i < cfg::kPanelCount; ++i) {
    panels[i].setBrightnessPercent(static_cast<float>(saved[i]));
  }
  TEST_ASSERT_TRUE(effects.startSunrise());
  tickAll(1000, 60000);  // 10% into sunrise

  // Manual brightness override on panel 1 removes ONLY panel 1 from sunrise,
  // does NOT turn off the shelf!
  effects.onManualOverrideForPanel(0);
  panels[0].setBrightnessPercent(70.0f, 0.2f);
  tickAll(20, 220);
  TEST_ASSERT_TRUE(effects.sunriseActive());
  TEST_ASSERT_FALSE(effects.isPanelUnderOverrideableMode(0));
  TEST_ASSERT_TRUE(effects.isPanelUnderOverrideableMode(1));
  TEST_ASSERT_TRUE(panels[0].isOn());
  TEST_ASSERT_FLOAT_WITHIN(0.2f, 70.0f, panels[0].currentPercent());

  // topLight OFF turns off shelves 3..5 immediately while shelf 2 continues.
  observer.reset();
  effects.setTopLight(false);
  tickAll(20, 120);
  TEST_ASSERT_TRUE(effects.sunriseActive());
  TEST_ASSERT_FALSE(panels[2].isOn());
  TEST_ASSERT_FALSE(panels[3].isOn());
  TEST_ASSERT_FALSE(panels[4].isOn());
  TEST_ASSERT_TRUE(panels[1].isOn());
  TEST_ASSERT_TRUE(effects.isPanelUnderOverrideableMode(1));
  TEST_ASSERT_EQUAL_INT(1, observer.statusCount);
}

void test_sunset_no_flash_override_flag_and_off_behaviour() {
  TEST_ASSERT_TRUE(config.setSunsetMinutes(10));
  const uint8_t levels[cfg::kPanelCount] = {100, 80, 60, 40, 20};
  turnAllPanelsOnSteady(levels);

  // Put shelf 0 mid-fade at ~30% before starting sunset.
  panels[0].setEffectPercent(30.0f, true);

  TEST_ASSERT_TRUE(effects.startSunset());
  TEST_ASSERT_TRUE(effects.sunsetActive());
  TEST_ASSERT_TRUE(effects.isPanelUnderOverrideableMode(0));
  // No flash up to 100%: starts from current 30%.
  TEST_ASSERT_FLOAT_WITHIN(0.2f, 30.0f, panels[0].currentPercent());

  // Halfway through 10 min sunset.
  tickAll(1000, 300000);
  TEST_ASSERT_FLOAT_WITHIN(0.5f, 15.0f, panels[0].currentPercent());
  TEST_ASSERT_FLOAT_WITHIN(0.5f, 40.0f, panels[1].currentPercent());

  // stopSunset() during active sunset publishes status once and turns all off.
  observer.reset();
  effects.stopSunset();
  TEST_ASSERT_FALSE(effects.sunsetActive());
  TEST_ASSERT_EQUAL_INT(1, observer.statusCount);
  tickAll(20, 150);
  for (uint8_t i = 0; i < cfg::kPanelCount; ++i) {
    TEST_ASSERT_FALSE(panels[i].isOn());
    // Saved brightness setpoints remain untouched.
    TEST_ASSERT_EQUAL_FLOAT(static_cast<float>(levels[i]),
                            panels[i].brightnessPercent());
  }

  // Per user request 1.3: stopSunset() when inactive still turns shelf off.
  turnAllPanelsOnSteady(levels);
  effects.stopSunset();
  tickAll(50, 4000);
  for (uint8_t i = 0; i < cfg::kPanelCount; ++i) {
    TEST_ASSERT_FALSE(panels[i].isOn());
  }
}

void test_parallel_cascades_do_not_overwrite_each_other() {
  TEST_ASSERT_TRUE(config.setWaveIntervalSec(1.0f));
  TEST_ASSERT_TRUE(config.setFadeTimeSec(0.1f));

  // Trigger bottomLight ON and immediately topLight ON (within < interval).
  effects.setBottomLight(true);
  hal::advanceMillis(100);
  effects.setTopLight(true);

  // Advance past all scheduled steps (0, 1s, 2s) + fade.
  tickAll(50, 2600);
  for (uint8_t i = 0; i < cfg::kPanelCount; ++i) {
    TEST_ASSERT_TRUE(panels[i].isOn());
  }
}

void test_group_anti_echo_preserves_active_effect() {
  const uint8_t levels[cfg::kPanelCount] = {80, 80, 80, 80, 80};
  turnAllPanelsOnSteady(levels);

  TEST_ASSERT_TRUE(effects.startEffect(EffectKind::Clouds));
  TEST_ASSERT_EQUAL_STRING("clouds", effects.activeEffectName());

  // Duplicate fullLight ON when all 5 panels are already ON is ignored.
  effects.setFullLight(true);
  TEST_ASSERT_EQUAL_STRING("clouds", effects.activeEffectName());
}

void test_new_effects_and_exact_pwm_restore() {
  const uint8_t levels[cfg::kPanelCount] = {100, 80, 60, 50, 40};
  turnAllPanelsOnSteady(levels);

  uint16_t expectedDuty[cfg::kPanelCount];
  for (uint8_t i = 0; i < cfg::kPanelCount; ++i) {
    expectedDuty[i] = cie1931::percentToDuty(static_cast<float>(levels[i]));
  }

  // Test Clouds, Shimmer, Candle, Storm to natural completion.
  const EffectKind kinds[] = {EffectKind::Clouds, EffectKind::Shimmer,
                              EffectKind::Candle, EffectKind::Storm};
  for (EffectKind kind : kinds) {
    TEST_ASSERT_TRUE(effects.startEffect(kind));
    TEST_ASSERT_EQUAL_INT(static_cast<int>(kind),
                          static_cast<int>(effects.activeEffect()));
    tickAll(50, 21000);
    TEST_ASSERT_EQUAL_INT(static_cast<int>(EffectKind::None),
                          static_cast<int>(effects.activeEffect()));
    for (uint8_t i = 0; i < cfg::kPanelCount; ++i) {
      TEST_ASSERT_EQUAL_UINT16(expectedDuty[i], panels[i].currentDuty());
      TEST_ASSERT_EQUAL_UINT16(expectedDuty[i], hal::hostPinDuty(panels[i].pin()));
    }
  }

  // Test Breathing start and manual stop (startWave OFF).
  TEST_ASSERT_TRUE(effects.startBreathingWave());
  TEST_ASSERT_TRUE(effects.breathingActive());
  tickAll(50, 600);
  effects.stopBreathingWave();
  TEST_ASSERT_FALSE(effects.breathingActive());
  tickAll(50, 2500);
  for (uint8_t i = 0; i < cfg::kPanelCount; ++i) {
    TEST_ASSERT_EQUAL_UINT16(expectedDuty[i], panels[i].currentDuty());
  }

  // Test Nightlight preserves setpoints and restores cleanly.
  TEST_ASSERT_TRUE(effects.startNightlight());
  TEST_ASSERT_TRUE(effects.nightlightActive());
  TEST_ASSERT_TRUE(effects.isPanelUnderOverrideableMode(2));
  tickAll(50, 2200);
  TEST_ASSERT_FLOAT_WITHIN(0.2f, cfg::kNightlightPercent,
                           panels[0].currentPercent());
  TEST_ASSERT_EQUAL_FLOAT(100.0f, panels[0].brightnessPercent());
  effects.stopNightlight();
  TEST_ASSERT_FALSE(effects.nightlightActive());
  tickAll(50, 2200);
  TEST_ASSERT_FALSE(panels[0].isOn());

  // Test Notify on OFF shelf pulses hardware PWM without changing isOn().
  TEST_ASSERT_TRUE(effects.triggerNotify(2));
  TEST_ASSERT_TRUE(effects.notifyActive());
  TEST_ASSERT_TRUE(hal::hostPinDuty(panels[2].pin()) > 0);
  TEST_ASSERT_FALSE(panels[2].isOn());
  tickAll(50, 1200);
  TEST_ASSERT_FALSE(effects.notifyActive());
  TEST_ASSERT_EQUAL_UINT16(0, hal::hostPinDuty(panels[2].pin()));
  TEST_ASSERT_FALSE(panels[2].isOn());

  // Test Glitch manual trigger & auto toggle.
  turnAllPanelsOnSteady(levels);
  TEST_ASSERT_TRUE(config.setGlitchEnabled(false));
  TEST_ASSERT_TRUE(effects.startEffect(EffectKind::Glitch));
  TEST_ASSERT_TRUE(effects.glitchActive());
  tickAll(20, 600);
  TEST_ASSERT_FALSE(effects.glitchActive());
  for (uint8_t i = 0; i < cfg::kPanelCount; ++i) {
    TEST_ASSERT_EQUAL_UINT16(expectedDuty[i], hal::hostPinDuty(panels[i].pin()));
  }
}

int main(int, char**) {
  UNITY_BEGIN();
  RUN_TEST(test_continuous_fade_exact_durations);
  RUN_TEST(test_sunrise_ramps_to_nvs_setpoints_without_overwriting);
  RUN_TEST(test_sunrise_partial_group_and_manual_brightness_override);
  RUN_TEST(test_sunset_no_flash_override_flag_and_off_behaviour);
  RUN_TEST(test_parallel_cascades_do_not_overwrite_each_other);
  RUN_TEST(test_group_anti_echo_preserves_active_effect);
  RUN_TEST(test_new_effects_and_exact_pwm_restore);
  return UNITY_END();
}
