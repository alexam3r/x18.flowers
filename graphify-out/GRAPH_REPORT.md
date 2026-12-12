# Graph Report - flowers  (2026-12-13)

## Corpus Check
- 25 files · ~32,283 words
- Verdict: corpus is large enough that graph structure adds value.
- Unclassified: 2 file(s) not represented in the graph (top: (none) 1, .ini 1)

## Summary
- 785 nodes · 1404 edges · 42 communities (40 shown, 2 thin omitted)
- Extraction: 91% EXTRACTED · 9% INFERRED · 0% AMBIGUOUS · INFERRED: 124 edges (avg confidence: 0.88)
- Token cost: 0 input · 0 output

## Graph Freshness
- Built from commit: `dd05c0a7`
- Run `git rev-parse HEAD` and compare to check if the graph is stale.
- Run `graphify update .` after code changes (no API cost).

## Community Hubs (Navigation)
- Config
- docs/main.cpp
- FlowersNetworkManager
- 4. Сетевой стек и MQTT-протокол
- convert_json.js
- test_effects.cpp
- NetworkManager.cpp
- x18.flowers — умный свет для цветочного стеллажа
- 12. Журнал изменений
- EffectsManager
- LedPanel
- .onEffectStateChanged
- .onStatusChanged
- EffectsManager.cpp
- 6. Сеть и MQTT
- MockObserver
- PlatformHal.h
- EffectKind
- FlowersNetworkManager::publishAllStates
- FlowersNetworkManager::update
- number
- EffectsManager::updateSunrise
- light
- .publishStatus
- startWave
- FlowersNetworkManager::handlePanelBrightness
- Config.h
- sensor
- switch
- device
- 9. Сборка, прошивка, тесты
- select
- CandleEffect
- src/main.cpp
- GlitchManager
- Cie1931.h
- BreathingWave
- 7. Эффекты
- 3. Аппаратная платформа
- .publishSunriseState
- PendingPanelAction

## God Nodes (most connected - your core abstractions)
1. `EffectsManager` - 135 edges
2. `FlowersNetworkManager` - 126 edges
3. `LedPanel` - 48 edges
4. `Config` - 44 edges
5. `LedPanel` - 22 edges
6. `12. Журнал изменений` - 19 edges
7. `startWave()` - 19 edges
8. `FlowersNetworkManager::handleMessage()` - 18 edges
9. `number` - 17 edges
10. `MockObserver` - 17 edges

## Surprising Connections (you probably didn't know these)
- `4.1. Ответственность модулей` --references--> `FlowersNetworkManager`  [INFERRED]
  README.md → include/NetworkManager.h
- `6.2. Контракт топиков` --references--> `startWave()`  [INFERRED]
  README.md → docs/main.cpp
- `6.4. Anti-echo и защита от зацикливания` --references--> `startWave()`  [INFERRED]
  README.md → docs/main.cpp
- `6.7. «Дыхание» и «Glitch» (Блок 6)` --references--> `startWave()`  [INFERRED]
  README.md → docs/main.cpp
- `Блок 3 — NetworkManager` --references--> `FlowersNetworkManager`  [INFERRED]
  README.md → include/NetworkManager.h

## Import Cycles
- None detected.

## Communities (42 total, 2 thin omitted)

### Community 0 - "Config"
Cohesion: 0.05
Nodes (29): Config, DeviceSettings, breathingEnabled, fadeTimeSec, glitchEnabled, sunriseMinutes, sunsetMinutes, waveIntervalSec (+21 more)

### Community 1 - "docs/main.cpp"
Cohesion: 0.05
Nodes (46): checkConnectionWatchdog(), LedPanel, _breathMode, _breathPhaseDown, _channel, _currentDuty, _fading, _id (+38 more)

### Community 2 - "FlowersNetworkManager"
Cohesion: 0.05
Nodes (32): FlowersNetworkManager, _brightnessDirty, _brightnessDirtyMs, _brightnessSaveRetries, _brokerIp, _effects, _firstRunStatus, _globalBrightnessPercent (+24 more)

### Community 3 - "4. Сетевой стек и MQTT-протокол"
Cohesion: 0.13
Nodes (15): 1. Аппаратная база (Без изменений), 2. Модульная архитектура прошивки, 3. Математика света и ШИМ (CIE1931), 4.1. Подключение, 4.2. Контракт топиков (Индивидуальное, групповое и системное управление), 4.3. Формат телеметрии (`home/flat7/flowers/status`), 4.4. Сохранение яркости полок (NVS), 4.5. Режим «Закат» (Sunset) (+7 more)

### Community 4 - "convert_json.js"
Cohesion: 0.06
Nodes (26): README, Железо и безопасность, Коммиты, Контекст для продолжения, Порядок работы, Правила работы над проектом, Проверки перед коммитом, x18.flowers — инструкции для Claude Code (+18 more)

### Community 5 - "test_effects.cpp"
Cohesion: 0.25
Nodes (11): setUp(), test_breathing_wave_depth_jitter_and_floor_clamp(), test_candle_and_glitch_exact_pwm_restore(), test_continuous_fade_exact_durations(), test_group_anti_echo_preserves_active_effect(), test_parallel_cascades_do_not_overwrite_each_other(), test_sunrise_partial_group_and_manual_brightness_override(), test_sunrise_ramps_to_nvs_setpoints_without_overwriting() (+3 more)

### Community 6 - "NetworkManager.cpp"
Cohesion: 0.08
Nodes (18): FlowersNetworkManager::applyWifiRadioSettings(), FlowersNetworkManager::checkHeapHealth(), FlowersNetworkManager::clearRetainedCommands(), FlowersNetworkManager::connectWifi(), FlowersNetworkManager::flushBrightnessSave(), FlowersNetworkManager::handleReboot(), FlowersNetworkManager::initOta(), FlowersNetworkManager::maybeReconnectWifi() (+10 more)

### Community 7 - "x18.flowers — умный свет для цветочного стеллажа"
Cohesion: 0.18
Nodes (11): 10. Текущий статус, 11. Правила разработки, 13. Перенос проекта в другую среду, 1. Что это за проект и зачем он нужен, 2. Целевой функционал, 4.1. Ответственность модулей, 4.2. Поток данных, 4. Архитектура прошивки (+3 more)

### Community 8 - "12. Журнал изменений"
Cohesion: 0.14
Nodes (13): 12. Журнал изменений, Home Assistant — сущности полок и Yandex Smart Home, v2.1 — отбор эффектов по итогам проверки на железе, глубина волны и диапазоны HA, v2 — ревизия кода, симметричный 2-часовой «Рассвет», новые эффекты, LWT и OTA, Блок 1 — фундамент, Блок 3 — NetworkManager, Блок 4 — роутинг MQTT и anti-echo, Исправление MQTT-эхо-петли панелей (+5 more)

### Community 9 - "EffectsManager"
Cohesion: 0.05
Nodes (22): EffectsManager, _autoEffectIntervalMs, _autoEffectLastMs, _breathing, _candle, _glitchIntervalMs, _glitchLastMs, _observer (+14 more)

### Community 10 - "LedPanel"
Cohesion: 0.07
Nodes (26): LedPanel, _breathDurationSec, _breathing, _breathPhaseDown, _fadeDurationMs, _fadeStartMs, _fadeStartPercent, _fadeTargetPercent (+18 more)

### Community 11 - ".onEffectStateChanged"
Cohesion: 0.12
Nodes (14): EffectsManager::begin(), EffectsManager::cancelBreathingWave(), EffectsManager::cancelGlitch(), EffectsManager::finishBreathingWave(), EffectsManager::finishCandleEffect(), EffectsManager::startBreathingWave(), EffectsManager::startBreathingWaveInternal(), EffectsManager::startCandleEffect() (+6 more)

### Community 12 - ".onStatusChanged"
Cohesion: 0.19
Nodes (15): IEffectsObserver, EffectsManager::finishSunrise(), EffectsManager::finishSunset(), EffectsManager::onManualOverride(), EffectsManager::onManualOverrideForPanel(), EffectsManager::scheduleCascade(), EffectsManager::setBottomLight(), EffectsManager::setFullLight() (+7 more)

### Community 13 - "EffectsManager.cpp"
Cohesion: 0.12
Nodes (17): EffectsManager::anyCascadeActive(), EffectsManager::anySunrisePanelActive(), EffectsManager::anySunsetPanelActive(), EffectsManager::cancelAllCascades(), EffectsManager::cancelSunriseSilent(), EffectsManager::cancelSunsetSilent(), EffectsManager::cancelTransientEffects(), EffectsManager::groupMatchesTarget() (+9 more)

### Community 14 - "6. Сеть и MQTT"
Cohesion: 0.20
Nodes (9): 6.1. Подключение, 6.2. Контракт топиков, 6.4. Anti-echo и защита от зацикливания, 6.5. Обработка команд (Блок 4), 6.6. Групповые команды и «Рассвет» (Блок 5), 6.7. «Дыхание» и «Glitch» (Блок 6), 6.8. Сохранение яркости полок (NVS), 6.9. Режим «Закат» (+1 more)

### Community 15 - "MockObserver"
Cohesion: 0.12
Nodes (8): MockObserver, effectCount, groupCount, panelStateCount, startWaveCount, statusCount, sunriseCount, sunsetCount

### Community 16 - "PlatformHal.h"
Cohesion: 0.18
Nodes (16): advanceMillis(), HostHalState, clockMs, forcedRandom, pinDuty, pwmWriteCount, rngState, hostPinDuty() (+8 more)

### Community 17 - "EffectKind"
Cohesion: 0.10
Nodes (13): EffectKind, Breathing, Candle, Glitch, None, resetReasonName(), effectKindName(), EffectsManager::activeEffect() (+5 more)

### Community 18 - "FlowersNetworkManager::publishAllStates"
Cohesion: 0.20
Nodes (3): Блок 6 — «Дыхание», Glitch и финализация, FlowersNetworkManager::handleGlobalBrightness(), FlowersNetworkManager::publishAllStates()

### Community 19 - "FlowersNetworkManager::update"
Cohesion: 0.13
Nodes (5): v2.2 — стрессоустойчивость связи без перезагрузок и нулевые аллокации памяти, v2.3 — DHCP-имя хоста `ESP-Flowers` и профиль OTA для VS Code, FlowersNetworkManager::begin(), FlowersNetworkManager::tryConnectMqtt(), FlowersNetworkManager::update()

### Community 20 - "number"
Cohesion: 0.12
Nodes (16): number, availability_topic, command_topic, entity_category, icon, max, min, mode (+8 more)

### Community 21 - "EffectsManager::updateSunrise"
Cohesion: 0.22
Nodes (5): EffectsManager::anyPanelUnderOverrideableMode(), EffectsManager::cancelSunrisePanelSilent(), EffectsManager::cancelSunsetPanelSilent(), EffectsManager::updateSunrise(), EffectsManager::updateSunset()

### Community 22 - "light"
Cohesion: 0.14
Nodes (14): availability_topic, brightness_command_topic, brightness_scale, brightness_state_topic, command_topic, icon, name, payload_available (+6 more)

### Community 23 - ".publishStatus"
Cohesion: 0.29
Nodes (7): FlowersNetworkManager::handleBreathingToggle(), FlowersNetworkManager::handleGlitchToggle(), FlowersNetworkManager::handleSunriseMinutes(), FlowersNetworkManager::handleSunsetMinutes(), FlowersNetworkManager::handleWaveMin(), parseLong(), parseOnOff()

### Community 24 - "startWave"
Cohesion: 0.15
Nodes (17): 10. Известные ограничения и возможные улучшения, 11. Правила работы, 12. Готовый промт для нового агента, 1. Что это за проект, 2. Быстрый старт в новой среде, 3. Что лежит в GitHub, 4. Архитектура, 5.1. `panel_N` — только команда, состояние в `panel_N_state` (+9 more)

### Community 25 - "FlowersNetworkManager::handlePanelBrightness"
Cohesion: 0.25
Nodes (5): LedPanel, FlowersNetworkManager::handlePanelBrightness(), FlowersNetworkManager::handlePanelPower(), FlowersNetworkManager::publishPanelBrightness(), FlowersNetworkManager::publishPanelState()

### Community 26 - "Config.h"
Cohesion: 0.18
Nodes (3): IEffectsObserver, LedPanel, LedPanel

### Community 27 - "sensor"
Cohesion: 0.15
Nodes (13): sensor, availability_topic, device_class, entity_category, icon, name, payload_available, payload_not_available (+5 more)

### Community 28 - "switch"
Cohesion: 0.17
Nodes (12): switch, availability_topic, command_topic, entity_category, icon, name, payload_available, payload_not_available (+4 more)

### Community 29 - "device"
Cohesion: 0.56
Nodes (10): identifiers, manufacturer, model, name, suggested_area, device, device, device (+2 more)

### Community 30 - "9. Сборка, прошивка, тесты"
Cohesion: 0.17
Nodes (12): 9.1. Требования, 9.2. Секреты, 9.3.1. Прошивка по USB (профиль `esp32-c3-devkitm-1`), 9.3.2. Прошивка по воздуху (OTA) из VS Code на Ubuntu 26.04, 9.3. Сборка и прошивка, 9.4. Тесты, 9.5. Граф зависимостей, 9.6. Home Assistant (+4 more)

### Community 31 - "select"
Cohesion: 0.18
Nodes (11): mqtt, select, availability_topic, command_topic, icon, name, options, payload_available (+3 more)

### Community 33 - "CandleEffect"
Cohesion: 0.14
Nodes (13): CandleEffect, active, basePercent, durationMs, lastFrameMs, panelActive, startMs, Glitch (+5 more)

### Community 34 - "src/main.cpp"
Cohesion: 0.36
Nodes (6): initPanels(), initTaskWatchdog(), printBootInfo(), printCieCheck(), restorePanelBrightness(), setup()

### Community 35 - "GlitchManager"
Cohesion: 0.20
Nodes (9): GlitchManager, active, effectEndTime, nextFlickerTime, nextGlitchTime, originalDuty, targetPanelIndex, Блок 6: Обновленные «Дыхание» и «Глюк» (Без ограничений по яркости) + Финализация (+1 more)

### Community 36 - "Cie1931.h"
Cohesion: 0.48
Nodes (5): clampPercent(), dutyToPercent(), percentToDuty(), percentToLuminance(), Блок 2 — CIE1931 и LedPanel

### Community 37 - "BreathingWave"
Cohesion: 0.29
Nodes (7): BreathingWave, active, count, floorPercent, index, lastStepMs, sequence

### Community 38 - "7. Эффекты"
Cohesion: 0.33
Nodes (6): 7.1. Рассвет (реализован), 7.2. «Дыхание» (волна) — реализовано, 7.3. Электрические помехи (Glitch) — реализовано, 7.4. Каскадные волны (реализованы), 7.5. «Закат» (реализован), 7. Эффекты

### Community 39 - "3. Аппаратная платформа"
Cohesion: 0.50
Nodes (4): 3.1. Состав, 3.2. Распиновка, 3.3. ШИМ, 3. Аппаратная платформа

### Community 43 - "PendingPanelAction"
Cohesion: 0.50
Nodes (4): PendingPanelAction, active, executeAtMs, turnOn

## Knowledge Gaps
- **133 isolated node(s):** `fadeTimeSec`, `waveIntervalSec`, `waveMinPercent`, `sunriseMinutes`, `sunsetMinutes` (+128 more)
  These have ≤1 connection - possible missing edges or undocumented components. (Counts symbols only; 367 node(s) total have ≤1 connection when file, concept and rationale nodes are included.)
- **2 thin communities (<3 nodes) omitted from report** — run `graphify query` to explore isolated nodes.

## Suggested Questions
_Questions this graph is uniquely positioned to answer:_

- **Why does `EffectsManager` connect `EffectsManager` to `CandleEffect`, `FlowersNetworkManager`, `BreathingWave`, `NetworkManager.cpp`, `.onEffectStateChanged`, `.onStatusChanged`, `EffectsManager.cpp`, `6. Сеть и MQTT`, `PendingPanelAction`, `EffectKind`, `FlowersNetworkManager::publishAllStates`, `EffectsManager::updateSunrise`, `FlowersNetworkManager::handlePanelBrightness`, `Config.h`?**
  _High betweenness centrality (0.275) - this node is a cross-community bridge._
- **Are the 4 inferred relationships involving `EffectsManager` (e.g. with `FlowersNetworkManager::handleGlobalBrightness()` and `FlowersNetworkManager::handleMessage()`) actually correct?**
  _`EffectsManager` has 4 INFERRED edges - model-reasoned connections that need verification._
- **What connects `fadeTimeSec`, `waveIntervalSec`, `waveMinPercent` to the rest of the system?**
  _133 weakly-connected nodes found - possible documentation gaps or missing edges._
- **Should `Config` be split into smaller, more focused modules?**
  _Cohesion score 0.05263157894736842 - nodes in this community are weakly interconnected._
- **Why does `FlowersNetworkManager` connect `FlowersNetworkManager` to `Config`, `NetworkManager.cpp`, `x18.flowers — умный свет для цветочного стеллажа`, `12. Журнал изменений`, `.publishSunriseState`, `EffectKind`, `FlowersNetworkManager::publishAllStates`, `FlowersNetworkManager::update`, `.publishStatus`, `startWave`, `FlowersNetworkManager::handlePanelBrightness`, `Config.h`?**
  _High betweenness centrality (0.240) - this node is a cross-community bridge._
- **Are the 3 inferred relationships involving `FlowersNetworkManager` (e.g. with `4. Архитектура` and `4.1. Ответственность модулей`) actually correct?**
  _`FlowersNetworkManager` has 3 INFERRED edges - model-reasoned connections that need verification._
- **Should `docs/main.cpp` be split into smaller, more focused modules?**
  _Cohesion score 0.053005464480874315 - nodes in this community are weakly interconnected._