# Graph Report - flowers  (2026-12-12)

## Corpus Check
- 24 files · ~30,230 words
- Verdict: corpus is large enough that graph structure adds value.
- Unclassified: 2 file(s) not represented in the graph (top: (none) 1, .ini 1)

## Summary
- 764 nodes · 1371 edges · 40 communities (38 shown, 2 thin omitted)
- Extraction: 91% EXTRACTED · 9% INFERRED · 0% AMBIGUOUS · INFERRED: 118 edges (avg confidence: 0.88)
- Token cost: 0 input · 0 output

## Graph Freshness
- Built from commit: `a8445081`
- Run `git rev-parse HEAD` and compare to check if the graph is stale.
- Run `graphify update .` after code changes (no API cost).

## Community Hubs (Navigation)
- Config
- docs/main.cpp
- FlowersNetworkManager
- Config.h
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
- FlowersNetworkManager::publishStatus
- light
- .publishStatus
- startWave
- FlowersNetworkManager::handlePanelBrightness
- sensor
- switch
- device
- src/main.cpp
- select
- Cie1931.h
- CandleEffect
- GlitchManager
- BreathingWave
- Glitch
- .publishSunriseState
- 5.2. Остальные топики
- PendingPanelAction

## God Nodes (most connected - your core abstractions)
1. `EffectsManager` - 135 edges
2. `FlowersNetworkManager` - 119 edges
3. `LedPanel` - 48 edges
4. `Config` - 44 edges
5. `LedPanel` - 22 edges
6. `startWave()` - 19 edges
7. `FlowersNetworkManager::handleMessage()` - 18 edges
8. `number` - 17 edges
9. `MockObserver` - 17 edges
10. `12. Журнал изменений` - 17 edges

## Surprising Connections (you probably didn't know these)
- `4. Архитектура` --references--> `FlowersNetworkManager`  [INFERRED]
  docs/HANDOFF.md → include/NetworkManager.h
- `4.1. Ответственность модулей` --references--> `FlowersNetworkManager`  [INFERRED]
  README.md → include/NetworkManager.h
- `Блок 3 — NetworkManager` --references--> `FlowersNetworkManager`  [INFERRED]
  README.md → include/NetworkManager.h
- `6.2. Контракт топиков` --references--> `startWave()`  [INFERRED]
  README.md → docs/main.cpp
- `6.4. Anti-echo и защита от зацикливания` --references--> `startWave()`  [INFERRED]
  README.md → docs/main.cpp

## Import Cycles
- None detected.

## Communities (40 total, 2 thin omitted)

### Community 0 - "Config"
Cohesion: 0.05
Nodes (29): Config, DeviceSettings, breathingEnabled, fadeTimeSec, glitchEnabled, sunriseMinutes, sunsetMinutes, waveIntervalSec (+21 more)

### Community 1 - "docs/main.cpp"
Cohesion: 0.05
Nodes (46): checkConnectionWatchdog(), LedPanel, _breathMode, _breathPhaseDown, _channel, _currentDuty, _fading, _id (+38 more)

### Community 2 - "FlowersNetworkManager"
Cohesion: 0.06
Nodes (27): FlowersNetworkManager, _brightnessDirty, _brightnessDirtyMs, _brightnessSaveRetries, _brokerIp, _effects, _firstRunStatus, _globalBrightnessPercent (+19 more)

### Community 3 - "Config.h"
Cohesion: 0.18
Nodes (3): IEffectsObserver, LedPanel, LedPanel

### Community 4 - "convert_json.js"
Cohesion: 0.05
Nodes (38): README, Железо и безопасность, Коммиты, Контекст для продолжения, Порядок работы, Правила работы над проектом, Проверки перед коммитом, x18.flowers — инструкции для Claude Code (+30 more)

### Community 5 - "test_effects.cpp"
Cohesion: 0.25
Nodes (11): setUp(), test_breathing_wave_depth_jitter_and_floor_clamp(), test_candle_and_glitch_exact_pwm_restore(), test_continuous_fade_exact_durations(), test_group_anti_echo_preserves_active_effect(), test_parallel_cascades_do_not_overwrite_each_other(), test_sunrise_partial_group_and_manual_brightness_override(), test_sunrise_ramps_to_nvs_setpoints_without_overwriting() (+3 more)

### Community 6 - "NetworkManager.cpp"
Cohesion: 0.08
Nodes (15): FlowersNetworkManager::applyWifiRadioSettings(), FlowersNetworkManager::checkWatchdog(), FlowersNetworkManager::clearRetainedCommands(), FlowersNetworkManager::flushBrightnessSave(), FlowersNetworkManager::handleReboot(), FlowersNetworkManager::initOta(), FlowersNetworkManager::publishConfigSwitches(), FlowersNetworkManager::publishGlobalBrightness() (+7 more)

### Community 7 - "x18.flowers — умный свет для цветочного стеллажа"
Cohesion: 0.06
Nodes (31): 10. Текущий статус, 11. Правила разработки, 13. Перенос проекта в другую среду, 1. Что это за проект и зачем он нужен, 2. Целевой функционал, 3.1. Состав, 3.2. Распиновка, 3.3. ШИМ (+23 more)

### Community 8 - "12. Журнал изменений"
Cohesion: 0.14
Nodes (13): 12. Журнал изменений, Home Assistant — сущности полок и Yandex Smart Home, v2.1 — отбор эффектов по итогам проверки на железе, глубина волны и диапазоны HA, v2 — ревизия кода, симметричный 2-часовой «Рассвет», новые эффекты, LWT и OTA, Блок 1 — фундамент, Блок 3 — NetworkManager, Блок 4 — роутинг MQTT и anti-echo, Исправление MQTT-эхо-петли панелей (+5 more)

### Community 9 - "EffectsManager"
Cohesion: 0.05
Nodes (25): EffectsManager, _autoEffectIntervalMs, _autoEffectLastMs, _breathing, _candle, _glitchIntervalMs, _glitchLastMs, _observer (+17 more)

### Community 10 - "LedPanel"
Cohesion: 0.07
Nodes (26): LedPanel, _breathDurationSec, _breathing, _breathPhaseDown, _fadeDurationMs, _fadeStartMs, _fadeStartPercent, _fadeTargetPercent (+18 more)

### Community 11 - ".onEffectStateChanged"
Cohesion: 0.14
Nodes (13): EffectsManager::begin(), EffectsManager::cancelBreathingWave(), EffectsManager::cancelGlitch(), EffectsManager::finishBreathingWave(), EffectsManager::finishCandleEffect(), EffectsManager::startBreathingWave(), EffectsManager::startBreathingWaveInternal(), EffectsManager::startCandleEffect() (+5 more)

### Community 12 - ".onStatusChanged"
Cohesion: 0.18
Nodes (17): IEffectsObserver, EffectsManager::finishSunrise(), EffectsManager::finishSunset(), EffectsManager::onManualOverride(), EffectsManager::onManualOverrideForPanel(), EffectsManager::scheduleCascade(), EffectsManager::setBottomLight(), EffectsManager::setFullLight() (+9 more)

### Community 13 - "EffectsManager.cpp"
Cohesion: 0.11
Nodes (18): EffectsManager::anyCascadeActive(), EffectsManager::anySunrisePanelActive(), EffectsManager::anySunsetPanelActive(), EffectsManager::cancelAllCascades(), EffectsManager::cancelSunriseSilent(), EffectsManager::cancelSunsetSilent(), EffectsManager::cancelTransientEffects(), EffectsManager::groupMatchesTarget() (+10 more)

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
Cohesion: 0.18
Nodes (9): EffectKind, Breathing, Candle, Glitch, None, effectKindName(), EffectsManager::activeEffect(), parseEffectKind() (+1 more)

### Community 18 - "FlowersNetworkManager::publishAllStates"
Cohesion: 0.18
Nodes (3): LedPanel, Блок 6 — «Дыхание», Glitch и финализация, FlowersNetworkManager::publishAllStates()

### Community 19 - "FlowersNetworkManager::update"
Cohesion: 0.14
Nodes (5): FlowersNetworkManager::begin(), FlowersNetworkManager::connectWifi(), FlowersNetworkManager::maybeReconnectWifi(), FlowersNetworkManager::tryConnectMqtt(), FlowersNetworkManager::update()

### Community 20 - "number"
Cohesion: 0.12
Nodes (16): number, availability_topic, command_topic, entity_category, icon, max, min, mode (+8 more)

### Community 21 - "FlowersNetworkManager::publishStatus"
Cohesion: 0.20
Nodes (4): resetReasonName(), FlowersNetworkManager::publishStatus(), FlowersNetworkManager::publishSunriseState(), FlowersNetworkManager::publishSunsetState()

### Community 22 - "light"
Cohesion: 0.14
Nodes (14): availability_topic, brightness_command_topic, brightness_scale, brightness_state_topic, command_topic, icon, name, payload_available (+6 more)

### Community 23 - ".publishStatus"
Cohesion: 0.19
Nodes (8): FlowersNetworkManager::handleBreathingToggle(), FlowersNetworkManager::handleGlitchToggle(), FlowersNetworkManager::handleGlobalBrightness(), FlowersNetworkManager::handleSunriseMinutes(), FlowersNetworkManager::handleSunsetMinutes(), FlowersNetworkManager::handleWaveMin(), parseLong(), parseOnOff()

### Community 24 - "startWave"
Cohesion: 0.19
Nodes (14): 10. Известные ограничения и возможные улучшения, 11. Правила работы, 12. Готовый промт для нового агента, 1. Что это за проект, 2. Быстрый старт в новой среде, 3. Что лежит в GitHub, 4. Архитектура, 6. Поведение эффектов (+6 more)

### Community 25 - "FlowersNetworkManager::handlePanelBrightness"
Cohesion: 0.33
Nodes (4): FlowersNetworkManager::handlePanelBrightness(), FlowersNetworkManager::handlePanelPower(), FlowersNetworkManager::publishPanelBrightness(), FlowersNetworkManager::publishPanelState()

### Community 27 - "sensor"
Cohesion: 0.15
Nodes (13): sensor, availability_topic, device_class, entity_category, icon, name, payload_available, payload_not_available (+5 more)

### Community 28 - "switch"
Cohesion: 0.17
Nodes (12): switch, availability_topic, command_topic, entity_category, icon, name, payload_available, payload_not_available (+4 more)

### Community 29 - "device"
Cohesion: 0.56
Nodes (10): identifiers, manufacturer, model, name, suggested_area, device, device, device (+2 more)

### Community 30 - "src/main.cpp"
Cohesion: 0.36
Nodes (6): initPanels(), initTaskWatchdog(), printBootInfo(), printCieCheck(), restorePanelBrightness(), setup()

### Community 31 - "select"
Cohesion: 0.18
Nodes (11): mqtt, select, availability_topic, command_topic, icon, name, options, payload_available (+3 more)

### Community 32 - "Cie1931.h"
Cohesion: 0.48
Nodes (5): clampPercent(), dutyToPercent(), percentToDuty(), percentToLuminance(), Блок 2 — CIE1931 и LedPanel

### Community 33 - "CandleEffect"
Cohesion: 0.29
Nodes (7): CandleEffect, active, basePercent, durationMs, lastFrameMs, panelActive, startMs

### Community 35 - "GlitchManager"
Cohesion: 0.20
Nodes (9): GlitchManager, active, effectEndTime, nextFlickerTime, nextGlitchTime, originalDuty, targetPanelIndex, Блок 6: Обновленные «Дыхание» и «Глюк» (Без ограничений по яркости) + Финализация (+1 more)

### Community 37 - "BreathingWave"
Cohesion: 0.29
Nodes (7): BreathingWave, active, count, floorPercent, index, lastStepMs, sequence

### Community 38 - "Glitch"
Cohesion: 0.33
Nodes (6): Glitch, active, endMs, nextFlickerMs, originalDuty, panelIndex

### Community 42 - "5.2. Остальные топики"
Cohesion: 0.50
Nodes (3): 5.1. `panel_N` — только команда, состояние в `panel_N_state`, 5.2. Остальные топики, 5. Критичные изменения MQTT

### Community 43 - "PendingPanelAction"
Cohesion: 0.50
Nodes (4): PendingPanelAction, active, executeAtMs, turnOn

## Knowledge Gaps
- **128 isolated node(s):** `fadeTimeSec`, `waveIntervalSec`, `waveMinPercent`, `sunriseMinutes`, `sunsetMinutes` (+123 more)
  These have ≤1 connection - possible missing edges or undocumented components. (Counts symbols only; 356 node(s) total have ≤1 connection when file, concept and rationale nodes are included.)
- **2 thin communities (<3 nodes) omitted from report** — run `graphify query` to explore isolated nodes.

## Suggested Questions
_Questions this graph is uniquely positioned to answer:_

- **Why does `EffectsManager` connect `EffectsManager` to `CandleEffect`, `FlowersNetworkManager`, `Config.h`, `BreathingWave`, `NetworkManager.cpp`, `Glitch`, `.onEffectStateChanged`, `.onStatusChanged`, `EffectsManager.cpp`, `6. Сеть и MQTT`, `PendingPanelAction`, `EffectKind`, `FlowersNetworkManager::publishStatus`, `.publishStatus`, `FlowersNetworkManager::handlePanelBrightness`?**
  _High betweenness centrality (0.283) - this node is a cross-community bridge._
- **Are the 4 inferred relationships involving `EffectsManager` (e.g. with `FlowersNetworkManager::handleGlobalBrightness()` and `FlowersNetworkManager::handleMessage()`) actually correct?**
  _`EffectsManager` has 4 INFERRED edges - model-reasoned connections that need verification._
- **What connects `fadeTimeSec`, `waveIntervalSec`, `waveMinPercent` to the rest of the system?**
  _128 weakly-connected nodes found - possible documentation gaps or missing edges._
- **Should `Config` be split into smaller, more focused modules?**
  _Cohesion score 0.05263157894736842 - nodes in this community are weakly interconnected._
- **Why does `FlowersNetworkManager` connect `FlowersNetworkManager` to `Config`, `Config.h`, `NetworkManager.cpp`, `x18.flowers — умный свет для цветочного стеллажа`, `12. Журнал изменений`, `.publishSunriseState`, `5.2. Остальные топики`, `EffectKind`, `FlowersNetworkManager::publishAllStates`, `FlowersNetworkManager::update`, `FlowersNetworkManager::publishStatus`, `.publishStatus`, `startWave`, `FlowersNetworkManager::handlePanelBrightness`?**
  _High betweenness centrality (0.226) - this node is a cross-community bridge._
- **Are the 3 inferred relationships involving `FlowersNetworkManager` (e.g. with `4. Архитектура` and `4.1. Ответственность модулей`) actually correct?**
  _`FlowersNetworkManager` has 3 INFERRED edges - model-reasoned connections that need verification._
- **Should `docs/main.cpp` be split into smaller, more focused modules?**
  _Cohesion score 0.05423728813559322 - nodes in this community are weakly interconnected._