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
  int statusCount = 0;

  void reset() { *this = MockObserver{}; }

  void onPanelStateChanged(const LedPanel&) override { ++panelStateCount; }
  void onGroupStatesMayHaveChanged() override { ++groupCount; }
  void onSunriseStateChanged() override { ++sunriseCount; }
  void onSunsetStateChanged() override { ++sunsetCount; }
  void onStartWaveStateChanged() override { ++startWaveCount; }
  void onEffectStateChanged() override { ++effectCount; }
  void onStatusChanged() override { ++statusCount; }
};

LedPanel panels[cfg::kPanelCount];
EffectsManager effects;
MockObserver observer;

void tickAll(uint32_t stepMs, uint32_t totalMs) {
  uint32_t elapsed = 0;
  while (elapsed < totalMs) {
    const uint32_t dt =
        (totalMs - elapsed < stepMs) ? (totalMs - elapsed) : stepMs;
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

void test_config_ranges_match_contract() {
  TEST_ASSERT_TRUE(config.setFadeTimeSec(0.1f));
  TEST_ASSERT_TRUE(config.setFadeTimeSec(2.5f));
  TEST_ASSERT_FALSE(config.setFadeTimeSec(2.6f));
  TEST_ASSERT_FALSE(config.setFadeTimeSec(0.05f));

  TEST_ASSERT_TRUE(config.setWaveIntervalSec(0.1f));
  TEST_ASSERT_TRUE(config.setWaveIntervalSec(2.0f));
  TEST_ASSERT_FALSE(config.setWaveIntervalSec(0.0f));
  TEST_ASSERT_FALSE(config.setWaveIntervalSec(2.1f));

  TEST_ASSERT_TRUE(config.setWaveMinPercent(5));
  TEST_ASSERT_TRUE(config.setWaveMinPercent(45));
  TEST_ASSERT_FALSE(config.setWaveMinPercent(4));
  TEST_ASSERT_FALSE(config.setWaveMinPercent(46));
}

void test_continuous_fade_exact_durations() {
  panels[0].setOn(true, 0.1f);
  TEST_ASSERT_TRUE(panels[0].isFading());
  tickAll(5, 60);  // 60 ms -> smoothstep(0.6) = 64.8%
  TEST_ASSERT_TRUE(panels[0].isFading());
  TEST_ASSERT_FLOAT_WITHIN(1.0f, 64.8f, panels[0].currentPercent());
  tickAll(5, 40);
  TEST_ASSERT_FALSE(panels[0].isFading());
  TEST_ASSERT_EQUAL_UINT16(4095, panels[0].currentDuty());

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
  TEST_ASSERT_EQUAL_INT(1, observer.statusCount);
  for (uint8_t i = 0; i < cfg::kPanelCount; ++i) {
    TEST_ASSERT_TRUE(panels[i].isOn());
    TEST_ASSERT_EQUAL_FLOAT(static_cast<float>(saved[i]),
                            panels[i].brightnessPercent());
    TEST_ASSERT_TRUE(effects.isPanelUnderOverrideableMode(i));
  }

  tickAll(1000, 300000);
  TEST_ASSERT_TRUE(effects.sunriseActive());
  TEST_ASSERT_FLOAT_WITHIN(0.5f, 50.0f, panels[0].currentPercent());
  TEST_ASSERT_FLOAT_WITHIN(0.5f, 20.0f, panels[4].currentPercent());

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
  tickAll(1000, 60000);

  effects.onManualOverrideForPanel(0);
  panels[0].setBrightnessPercent(70.0f, 0.2f);
  tickAll(20, 220);
  TEST_ASSERT_TRUE(effects.sunriseActive());
  TEST_ASSERT_FALSE(effects.isPanelUnderOverrideableMode(0));
  TEST_ASSERT_TRUE(effects.isPanelUnderOverrideableMode(1));
  TEST_ASSERT_TRUE(panels[0].isOn());
  TEST_ASSERT_FLOAT_WITHIN(0.2f, 70.0f, panels[0].currentPercent());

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

  panels[0].setEffectPercent(30.0f, true);

  TEST_ASSERT_TRUE(effects.startSunset());
  TEST_ASSERT_TRUE(effects.sunsetActive());
  TEST_ASSERT_TRUE(effects.isPanelUnderOverrideableMode(0));
  TEST_ASSERT_FLOAT_WITHIN(0.2f, 30.0f, panels[0].currentPercent());

  tickAll(1000, 300000);
  TEST_ASSERT_FLOAT_WITHIN(0.5f, 15.0f, panels[0].currentPercent());
  TEST_ASSERT_FLOAT_WITHIN(0.5f, 40.0f, panels[1].currentPercent());

  // stopSunset() during active sunset fades all panels simultaneously over
  // fadeTimeSec (not an abrupt 0.1 s snap off) and publishes status once.
  TEST_ASSERT_TRUE(config.setFadeTimeSec(2.0f));
  observer.reset();
  effects.stopSunset();
  TEST_ASSERT_FALSE(effects.sunsetActive());
  TEST_ASSERT_EQUAL_INT(1, observer.statusCount);

  // Mid-fade (1.0 s): all panels are fading smoothly, not snapped to 0 yet.
  tickAll(20, 1000);
  for (uint8_t i = 0; i < cfg::kPanelCount; ++i) {
    TEST_ASSERT_FALSE(panels[i].isOn());
    TEST_ASSERT_TRUE(panels[i].isFading());
    TEST_ASSERT_TRUE(panels[i].currentDuty() > 0);
  }

  // End of fade (2.0 s): all panels off and saved NVS setpoints untouched.
  tickAll(20, 1050);
  for (uint8_t i = 0; i < cfg::kPanelCount; ++i) {
    TEST_ASSERT_FALSE(panels[i].isFading());
    TEST_ASSERT_EQUAL_UINT16(0, panels[i].currentDuty());
    TEST_ASSERT_EQUAL_FLOAT(static_cast<float>(levels[i]),
                            panels[i].brightnessPercent());
  }

  // fullLight ON during active sunrise fades all panels simultaneously from
  // their current sunrise level up to their NVS setpoints over fadeTimeSec.
  TEST_ASSERT_TRUE(config.setSunriseMinutes(10));
  TEST_ASSERT_TRUE(effects.startSunrise());
  tickAll(1000, 120000);  // 20% into sunrise
  effects.setFullLight(true);
  TEST_ASSERT_FALSE(effects.sunriseActive());
  tickAll(20, 1000);  // mid-fade: every shelf is smoothly rising together
  for (uint8_t i = 0; i < cfg::kPanelCount; ++i) {
    TEST_ASSERT_TRUE(panels[i].isOn());
    TEST_ASSERT_TRUE(panels[i].isFading());
  }
  tickAll(20, 1050);  // end of fade: exact NVS setpoints reached
  for (uint8_t i = 0; i < cfg::kPanelCount; ++i) {
    TEST_ASSERT_FALSE(panels[i].isFading());
    TEST_ASSERT_EQUAL_UINT16(
        cie1931::percentToDuty(static_cast<float>(levels[i])),
        panels[i].currentDuty());
  }

  // stopSunset() when inactive still turns shelf off (per user requirement).
  turnAllPanelsOnSteady(levels);
  effects.stopSunset();
  tickAll(50, 4500);
  for (uint8_t i = 0; i < cfg::kPanelCount; ++i) {
    TEST_ASSERT_FALSE(panels[i].isOn());
    TEST_ASSERT_EQUAL_UINT16(0, panels[i].currentDuty());
  }
}

void test_parallel_cascades_do_not_overwrite_each_other() {
  TEST_ASSERT_TRUE(config.setWaveIntervalSec(1.0f));
  TEST_ASSERT_TRUE(config.setFadeTimeSec(0.1f));

  effects.setBottomLight(true);
  hal::advanceMillis(100);
  effects.setTopLight(true);

  tickAll(50, 2600);
  for (uint8_t i = 0; i < cfg::kPanelCount; ++i) {
    TEST_ASSERT_TRUE(panels[i].isOn());
  }
}

void test_group_anti_echo_preserves_active_effect() {
  const uint8_t levels[cfg::kPanelCount] = {80, 80, 80, 80, 80};
  turnAllPanelsOnSteady(levels);

  TEST_ASSERT_TRUE(effects.startEffect(EffectKind::Candle));
  TEST_ASSERT_EQUAL_STRING("candle", effects.activeEffectName());

  effects.setFullLight(true);
  TEST_ASSERT_EQUAL_STRING("candle", effects.activeEffectName());
}

void test_breathing_wave_depth_jitter_and_floor_clamp() {
  const uint8_t levels[cfg::kPanelCount] = {100, 80, 60, 40, 12};
  turnAllPanelsOnSteady(levels);

  // Set waveMin = 15% -> actual floor must be in [10, 20]%.
  TEST_ASSERT_TRUE(config.setWaveMinPercent(15));
  TEST_ASSERT_TRUE(config.setWaveIntervalSec(0.5f));

  // forcedRandom=0 -> up=false (starts from shelf 4), floor = 10 + 0 = 10%.
  hal::setForcedRandom(0);
  TEST_ASSERT_TRUE(effects.startBreathingWave());
  TEST_ASSERT_FLOAT_WITHIN(0.01f, 10.0f, effects.lastBreathingFloorPercent());
  effects.stopBreathingWave();
  tickAll(50, 2500);

  // forcedRandom=10 -> up=false, floor = 10 + (10 % 11) = 20%.
  // Wait for shelf 4 (setpoint 12% < 20% floor) to hit bottom at 2000 ms:
  // it must dip to half its setpoint (6%), NOT brighten up to 20%!
  // Shelf 0 (setpoint 100%) starts at t=2000ms and hits bottom at t=4000ms at 20%.
  hal::setForcedRandom(10);
  TEST_ASSERT_TRUE(effects.startBreathingWave());
  TEST_ASSERT_FLOAT_WITHIN(0.01f, 20.0f, effects.lastBreathingFloorPercent());

  // Right before shelf 4 finishes phase down (1990 ms): near 6%, never > 12%.
  tickAll(15, 1980);
  TEST_ASSERT_TRUE(panels[4].currentPercent() < 8.0f);
  TEST_ASSERT_TRUE(panels[4].currentPercent() > 4.0f);

  // At t=3980ms, shelf 0 (started at 2000ms) is right near its 20% floor (NOT 0%!).
  tickAll(15, 2000);
  TEST_ASSERT_FLOAT_WITHIN(2.0f, 20.0f, panels[0].currentPercent());

  // Finish wave and verify all shelves return to exact setpoints.
  tickAll(50, 3000);
  TEST_ASSERT_FALSE(effects.breathingActive());
  for (uint8_t i = 0; i < cfg::kPanelCount; ++i) {
    TEST_ASSERT_EQUAL_UINT16(
        cie1931::percentToDuty(static_cast<float>(levels[i])),
        panels[i].currentDuty());
  }

  // Check boundary values: 5% -> [0, 10]%, 45% -> [40, 50]%.
  TEST_ASSERT_TRUE(config.setWaveMinPercent(5));
  hal::setForcedRandom(0);
  TEST_ASSERT_TRUE(effects.startBreathingWave());
  TEST_ASSERT_FLOAT_WITHIN(0.01f, 0.0f, effects.lastBreathingFloorPercent());
  effects.stopBreathingWave();
  tickAll(50, 2500);

  TEST_ASSERT_TRUE(config.setWaveMinPercent(45));
  hal::setForcedRandom(10);
  TEST_ASSERT_TRUE(effects.startBreathingWave());
  TEST_ASSERT_FLOAT_WITHIN(0.01f, 50.0f, effects.lastBreathingFloorPercent());
  effects.stopBreathingWave();
  tickAll(50, 2500);
}

void test_candle_and_glitch_exact_pwm_restore() {
  const uint8_t levels[cfg::kPanelCount] = {100, 80, 60, 50, 40};
  turnAllPanelsOnSteady(levels);

  uint16_t expectedDuty[cfg::kPanelCount];
  for (uint8_t i = 0; i < cfg::kPanelCount; ++i) {
    expectedDuty[i] = cie1931::percentToDuty(static_cast<float>(levels[i]));
  }

  // Candle runs 15 s and restores exact PWM on completion.
  TEST_ASSERT_TRUE(effects.startEffect(EffectKind::Candle));
  TEST_ASSERT_EQUAL_STRING("candle", effects.activeEffectName());
  tickAll(50, 14000);
  TEST_ASSERT_EQUAL_STRING("candle", effects.activeEffectName());
  tickAll(50, 1500);
  TEST_ASSERT_EQUAL_STRING("none", effects.activeEffectName());
  for (uint8_t i = 0; i < cfg::kPanelCount; ++i) {
    TEST_ASSERT_EQUAL_UINT16(expectedDuty[i], panels[i].currentDuty());
    TEST_ASSERT_EQUAL_UINT16(expectedDuty[i], hal::hostPinDuty(panels[i].pin()));
  }

  // Glitch manual trigger works even when auto-glitch is OFF and restores PWM.
  TEST_ASSERT_TRUE(config.setGlitchEnabled(false));
  TEST_ASSERT_TRUE(effects.startEffect(EffectKind::Glitch));
  TEST_ASSERT_TRUE(effects.glitchActive());
  tickAll(20, 600);
  TEST_ASSERT_FALSE(effects.glitchActive());
  for (uint8_t i = 0; i < cfg::kPanelCount; ++i) {
    TEST_ASSERT_EQUAL_UINT16(expectedDuty[i], hal::hostPinDuty(panels[i].pin()));
  }
}

void test_actual_brightness_and_transition_status() {
  // 1. All panels OFF -> idle transition and zero actual brightness.
  TransitionStatus tr = effects.transitionStatus();
  TEST_ASSERT_EQUAL_STRING("none", tr.mode);
  TEST_ASSERT_EQUAL_UINT8(0, tr.progress);
  TEST_ASSERT_EQUAL_UINT16(0, tr.remainingMin);
  TEST_ASSERT_EQUAL_UINT8(0, effects.overallActualBrightness());
  for (uint8_t i = 0; i < cfg::kPanelCount; ++i) {
    TEST_ASSERT_EQUAL_UINT8(0, effects.panelActualBrightness(i));
  }

  // 2. Sunrise (10 min, saved setpoints {100, 80, 65, 50, 40}).
  TEST_ASSERT_TRUE(config.setSunriseMinutes(10));
  const uint8_t saved[cfg::kPanelCount] = {100, 80, 65, 50, 40};
  for (uint8_t i = 0; i < cfg::kPanelCount; ++i) {
    panels[i].setBrightnessPercent(static_cast<float>(saved[i]));
  }
  TEST_ASSERT_TRUE(effects.startSunrise());

  tr = effects.transitionStatus();
  TEST_ASSERT_EQUAL_STRING("sunrise", tr.mode);
  TEST_ASSERT_EQUAL_UINT8(0, tr.progress);
  TEST_ASSERT_EQUAL_UINT16(10, tr.remainingMin);
  TEST_ASSERT_EQUAL_UINT8(0, effects.overallActualBrightness());
  for (uint8_t i = 0; i < cfg::kPanelCount; ++i) {
    TEST_ASSERT_EQUAL_UINT8(0, effects.panelActualBrightness(i));
  }

  // At t = 1000 ms (0.167% -> raw 0.07..0.17%): every panel rounds UP to 1.
  tickAll(500, 1000);
  tr = effects.transitionStatus();
  TEST_ASSERT_EQUAL_STRING("sunrise", tr.mode);
  TEST_ASSERT_EQUAL_UINT16(10, tr.remainingMin);
  TEST_ASSERT_EQUAL_UINT8(1, effects.overallActualBrightness());
  for (uint8_t i = 0; i < cfg::kPanelCount; ++i) {
    TEST_ASSERT_EQUAL_UINT8(1, effects.panelActualBrightness(i));
  }

  // At t = 300000 ms (50% progress).
  tickAll(1000, 299000);
  tr = effects.transitionStatus();
  TEST_ASSERT_EQUAL_STRING("sunrise", tr.mode);
  TEST_ASSERT_EQUAL_UINT8(50, tr.progress);
  TEST_ASSERT_EQUAL_UINT16(5, tr.remainingMin);
  const uint8_t expectedMid[cfg::kPanelCount] = {50, 40, 33, 25, 20};
  for (uint8_t i = 0; i < cfg::kPanelCount; ++i) {
    TEST_ASSERT_EQUAL_UINT8(expectedMid[i], effects.panelActualBrightness(i));
  }
  TEST_ASSERT_EQUAL_UINT8(34, effects.overallActualBrightness());

  // Partial manual override: panel 0 -> 70%, top light (2..4) -> OFF.
  effects.onManualOverrideForPanel(0, false);
  panels[0].setBrightnessPercent(70.0f, 0.2f);
  effects.setTopLight(false);
  tickAll(20, 220);
  TEST_ASSERT_EQUAL_UINT8(70, effects.panelActualBrightness(0));
  TEST_ASSERT_EQUAL_UINT8(40, effects.panelActualBrightness(1));
  TEST_ASSERT_EQUAL_UINT8(0, effects.panelActualBrightness(2));
  TEST_ASSERT_EQUAL_UINT8(0, effects.panelActualBrightness(3));
  TEST_ASSERT_EQUAL_UINT8(0, effects.panelActualBrightness(4));
  TEST_ASSERT_EQUAL_UINT8(55, effects.overallActualBrightness());

  // Finish sunrise -> mode returns to "none".
  tickAll(1000, 300000);
  tr = effects.transitionStatus();
  TEST_ASSERT_EQUAL_STRING("none", tr.mode);
  TEST_ASSERT_EQUAL_UINT8(0, tr.progress);
  TEST_ASSERT_EQUAL_UINT16(0, tr.remainingMin);

  // 3. Sunset (10 min, panels ON at {100, 80, 60, 40, 20}).
  TEST_ASSERT_TRUE(config.setSunsetMinutes(10));
  const uint8_t levels[cfg::kPanelCount] = {100, 80, 60, 40, 20};
  turnAllPanelsOnSteady(levels);
  TEST_ASSERT_TRUE(effects.startSunset());

  tr = effects.transitionStatus();
  TEST_ASSERT_EQUAL_STRING("sunset", tr.mode);
  TEST_ASSERT_EQUAL_UINT8(0, tr.progress);
  TEST_ASSERT_EQUAL_UINT16(10, tr.remainingMin);
  TEST_ASSERT_EQUAL_UINT8(60, effects.overallActualBrightness());
  for (uint8_t i = 0; i < cfg::kPanelCount; ++i) {
    TEST_ASSERT_EQUAL_UINT8(levels[i], effects.panelActualBrightness(i));
  }

  // At t = 300000 ms (50% progress).
  tickAll(1000, 300000);
  tr = effects.transitionStatus();
  TEST_ASSERT_EQUAL_STRING("sunset", tr.mode);
  TEST_ASSERT_EQUAL_UINT8(50, tr.progress);
  TEST_ASSERT_EQUAL_UINT16(5, tr.remainingMin);
  const uint8_t expectedSunsetMid[cfg::kPanelCount] = {50, 40, 30, 20, 10};
  for (uint8_t i = 0; i < cfg::kPanelCount; ++i) {
    TEST_ASSERT_EQUAL_UINT8(expectedSunsetMid[i],
                            effects.panelActualBrightness(i));
  }
  TEST_ASSERT_EQUAL_UINT8(30, effects.overallActualBrightness());

  // At t = 599000 ms (1 s left -> raw 0.03..0.17%): rounds UP to 1.
  tickAll(1000, 299000);
  tr = effects.transitionStatus();
  TEST_ASSERT_EQUAL_STRING("sunset", tr.mode);
  TEST_ASSERT_EQUAL_UINT8(100, tr.progress);
  TEST_ASSERT_EQUAL_UINT16(1, tr.remainingMin);
  for (uint8_t i = 0; i < cfg::kPanelCount; ++i) {
    TEST_ASSERT_EQUAL_UINT8(1, effects.panelActualBrightness(i));
  }
  TEST_ASSERT_EQUAL_UINT8(1, effects.overallActualBrightness());

  // Complete sunset (t = 600000 ms).
  tickAll(100, 1000);
  tr = effects.transitionStatus();
  TEST_ASSERT_EQUAL_STRING("none", tr.mode);
  TEST_ASSERT_EQUAL_UINT8(0, tr.progress);
  TEST_ASSERT_EQUAL_UINT16(0, tr.remainingMin);
  TEST_ASSERT_EQUAL_UINT8(0, effects.overallActualBrightness());
  for (uint8_t i = 0; i < cfg::kPanelCount; ++i) {
    TEST_ASSERT_EQUAL_UINT8(0, effects.panelActualBrightness(i));
  }

  // 4. Decorative effects (breathing, candle, glitch) do not alter
  // actual_brightness or transition status.
  turnAllPanelsOnSteady(levels);
  TEST_ASSERT_TRUE(config.setWaveMinPercent(15));
  TEST_ASSERT_TRUE(effects.startBreathingWave());
  tickAll(50, 2000);
  TEST_ASSERT_EQUAL_STRING("none", effects.transitionStatus().mode);
  for (uint8_t i = 0; i < cfg::kPanelCount; ++i) {
    TEST_ASSERT_EQUAL_UINT8(levels[i], effects.panelActualBrightness(i));
  }
  TEST_ASSERT_EQUAL_UINT8(60, effects.overallActualBrightness());
  effects.stopBreathingWave();
  tickAll(50, 2500);

  TEST_ASSERT_TRUE(effects.startEffect(EffectKind::Candle));
  tickAll(50, 3000);
  TEST_ASSERT_EQUAL_STRING("none", effects.transitionStatus().mode);
  for (uint8_t i = 0; i < cfg::kPanelCount; ++i) {
    TEST_ASSERT_EQUAL_UINT8(levels[i], effects.panelActualBrightness(i));
  }
  effects.stopActiveEffect();
  tickAll(50, 2500);

  TEST_ASSERT_TRUE(effects.startEffect(EffectKind::Glitch));
  tickAll(20, 100);
  TEST_ASSERT_EQUAL_STRING("none", effects.transitionStatus().mode);
  for (uint8_t i = 0; i < cfg::kPanelCount; ++i) {
    TEST_ASSERT_EQUAL_UINT8(levels[i], effects.panelActualBrightness(i));
  }
  effects.stopActiveEffect();
}

int main(int, char**) {
  UNITY_BEGIN();
  RUN_TEST(test_config_ranges_match_contract);
  RUN_TEST(test_continuous_fade_exact_durations);
  RUN_TEST(test_sunrise_ramps_to_nvs_setpoints_without_overwriting);
  RUN_TEST(test_sunrise_partial_group_and_manual_brightness_override);
  RUN_TEST(test_sunset_no_flash_override_flag_and_off_behaviour);
  RUN_TEST(test_parallel_cascades_do_not_overwrite_each_other);
  RUN_TEST(test_group_anti_echo_preserves_active_effect);
  RUN_TEST(test_breathing_wave_depth_jitter_and_floor_clamp);
  RUN_TEST(test_candle_and_glitch_exact_pwm_restore);
  RUN_TEST(test_actual_brightness_and_transition_status);
  return UNITY_END();
}
