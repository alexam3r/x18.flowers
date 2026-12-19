# Graph Report - flowers  (2026-12-19)

## Corpus Check
- 25 files · ~33,741 words
- Verdict: corpus is large enough that graph structure adds value.
- Unclassified: 2 file(s) not represented in the graph (top: (none) 1, .ini 1)

## Summary
- 804 nodes · 1444 edges · 44 communities (42 shown, 2 thin omitted)
- Extraction: 91% EXTRACTED · 9% INFERRED · 0% AMBIGUOUS · INFERRED: 130 edges (avg confidence: 0.88)
- Token cost: 0 input · 0 output

## Graph Freshness
- Built from commit: `398be9dd`
- Run `git rev-parse HEAD` and compare to check if the graph is stale.
- Run `graphify update .` after code changes (no API cost).

## Community Hubs (Navigation)
- Config
- docs/main.cpp
- FlowersNetworkManager
- 4. Сетевой стек и MQTT-протокол
- convert_json.js
- LedPanel
- NetworkManager.cpp
- x18.flowers — умный свет для цветочного стеллажа
- 12. Журнал изменений
- EffectsManager
- LedPanel
- .onEffectStateChanged
- .onStatusChanged
- EffectsManager.cpp
- 6. Сеть и MQTT
- test_effects.cpp
- PlatformHal.h
- EffectKind
- .publishStatus
- FlowersNetworkManager::update
- number
- WaveAnimation
- light
- .applyWifiRadioSettings
- startWave
- FlowersNetworkManager::handlePanelBrightness
- src/main.cpp
- sensor
- switch
- device
- 9. Сборка, прошивка, тесты
- select
- EffectsManager::updateBreathingWave
- CandleEffect
- updateGlitchManager
- GlitchManager
- Glitch
- BreathingWave
- 7. Эффекты
- 3. Аппаратная платформа
- .publishAllStates
- .publishSunriseState
- .publishStartWaveState
- PendingPanelAction

## God Nodes (most connected - your core abstractions)
1. `EffectsManager` - 144 edges
2. `FlowersNetworkManager` - 131 edges
3. `LedPanel` - 48 edges
4. `Config` - 44 edges
5. `LedPanel` - 22 edges
6. `12. Журнал изменений` - 20 edges
7. `startWave()` - 19 edges
8. `FlowersNetworkManager::handleMessage()` - 18 edges
9. `MockObserver` - 17 edges
10. `number` - 17 edges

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

## Communities (44 total, 2 thin omitted)

### Community 0 - "Config"
Cohesion: 0.05
Nodes (29): Config, DeviceSettings, breathingEnabled, fadeTimeSec, glitchEnabled, sunriseMinutes, sunsetMinutes, waveIntervalSec (+21 more)

### Community 1 - "docs/main.cpp"
Cohesion: 0.20
Nodes (14): checkConnectionWatchdog(), loop(), mqttCallback(), reconnect(), saveConfigFade(), saveConfigInterval(), sendTelemetry(), setupBreathing() (+6 more)

### Community 2 - "FlowersNetworkManager"
Cohesion: 0.05
Nodes (35): FlowersNetworkManager, _brightnessDirty, _brightnessDirtyMs, _brightnessSaveRetries, _brokerIp, _effects, _firstRunStatus, _globalBrightnessPercent (+27 more)

### Community 3 - "4. Сетевой стек и MQTT-протокол"
Cohesion: 0.13
Nodes (15): 1. Аппаратная база (Без изменений), 2. Модульная архитектура прошивки, 3. Математика света и ШИМ (CIE1931), 4.1. Подключение, 4.2. Контракт топиков (Индивидуальное, групповое и системное управление), 4.3. Формат телеметрии (`home/flat7/flowers/status`), 4.4. Сохранение яркости полок (NVS), 4.5. Режим «Закат» (Sunset) (+7 more)

### Community 4 - "convert_json.js"
Cohesion: 0.06
Nodes (26): README, Железо и безопасность, Коммиты, Контекст для продолжения, Порядок работы, Правила работы над проектом, Проверки перед коммитом, x18.flowers — инструкции для Claude Code (+18 more)

### Community 5 - "LedPanel"
Cohesion: 0.13
Nodes (12): LedPanel, _breathMode, _breathPhaseDown, _channel, _currentDuty, _fading, _id, _isOn (+4 more)

### Community 6 - "NetworkManager.cpp"
Cohesion: 0.09
Nodes (16): FlowersNetworkManager::applyWifiRadioSettings(), FlowersNetworkManager::clearRetainedCommands(), FlowersNetworkManager::flushBrightnessSave(), FlowersNetworkManager::handleBreathingToggle(), FlowersNetworkManager::handleGlitchToggle(), FlowersNetworkManager::publishConfigSwitches(), FlowersNetworkManager::publishGlobalBrightness(), FlowersNetworkManager::publishGroupStates() (+8 more)

### Community 7 - "x18.flowers — умный свет для цветочного стеллажа"
Cohesion: 0.18
Nodes (11): 10. Текущий статус, 11. Правила разработки, 13. Перенос проекта в другую среду, 1. Что это за проект и зачем он нужен, 2. Целевой функционал, 4.1. Ответственность модулей, 4.2. Поток данных, 4. Архитектура прошивки (+3 more)

### Community 8 - "12. Журнал изменений"
Cohesion: 0.13
Nodes (14): 12. Журнал изменений, Home Assistant — сущности полок и Yandex Smart Home, v2.1 — отбор эффектов по итогам проверки на железе, глубина волны и диапазоны HA, v2.4 — фактическая яркость и прогресс «Рассвета»/«Заката» в `status`, v2 — ревизия кода, симметричный 2-часовой «Рассвет», новые эффекты, LWT и OTA, Блок 1 — фундамент, Блок 3 — NetworkManager, Блок 4 — роутинг MQTT и anti-echo (+6 more)

### Community 9 - "EffectsManager"
Cohesion: 0.05
Nodes (23): EffectsManager, _autoEffectIntervalMs, _autoEffectLastMs, _breathing, _candle, _glitchIntervalMs, _glitchLastMs, _observer (+15 more)

### Community 10 - "LedPanel"
Cohesion: 0.07
Nodes (26): LedPanel, _breathDurationSec, _breathing, _breathPhaseDown, _fadeDurationMs, _fadeStartMs, _fadeStartPercent, _fadeTargetPercent (+18 more)

### Community 11 - ".onEffectStateChanged"
Cohesion: 0.14
Nodes (13): EffectsManager::begin(), EffectsManager::cancelBreathingWave(), EffectsManager::cancelGlitch(), EffectsManager::finishBreathingWave(), EffectsManager::finishCandleEffect(), EffectsManager::startBreathingWave(), EffectsManager::startBreathingWaveInternal(), EffectsManager::startCandleEffect() (+5 more)

### Community 12 - ".onStatusChanged"
Cohesion: 0.19
Nodes (16): IEffectsObserver, EffectsManager::finishSunrise(), EffectsManager::finishSunset(), EffectsManager::onManualOverride(), EffectsManager::onManualOverrideForPanel(), EffectsManager::scheduleCascade(), EffectsManager::setBottomLight(), EffectsManager::setFullLight() (+8 more)

### Community 13 - "EffectsManager.cpp"
Cohesion: 0.11
Nodes (20): EffectsManager::anyCascadeActive(), EffectsManager::anyPanelUnderOverrideableMode(), EffectsManager::anySunrisePanelActive(), EffectsManager::anySunsetPanelActive(), EffectsManager::cancelAllCascades(), EffectsManager::cancelSunrisePanelSilent(), EffectsManager::cancelSunriseSilent(), EffectsManager::cancelSunsetPanelSilent() (+12 more)

### Community 14 - "6. Сеть и MQTT"
Cohesion: 0.20
Nodes (9): 6.1. Подключение, 6.2. Контракт топиков, 6.4. Anti-echo и защита от зацикливания, 6.5. Обработка команд (Блок 4), 6.6. Групповые команды и «Рассвет» (Блок 5), 6.7. «Дыхание» и «Glitch» (Блок 6), 6.8. Сохранение яркости полок (NVS), 6.9. Режим «Закат» (+1 more)

### Community 15 - "test_effects.cpp"
Cohesion: 0.08
Nodes (21): LedPanel, MockObserver, effectCount, groupCount, panelStateCount, startWaveCount, statusCount, sunriseCount (+13 more)

### Community 16 - "PlatformHal.h"
Cohesion: 0.18
Nodes (16): advanceMillis(), HostHalState, clockMs, forcedRandom, pinDuty, pwmWriteCount, rngState, hostPinDuty() (+8 more)

### Community 17 - "EffectKind"
Cohesion: 0.10
Nodes (13): EffectKind, Breathing, Candle, Glitch, None, resetReasonName(), effectKindName(), EffectsManager::activeEffect() (+5 more)

### Community 18 - ".publishStatus"
Cohesion: 0.18
Nodes (7): FlowersNetworkManager::handleGlobalBrightness(), FlowersNetworkManager::handlePanelBrightness(), FlowersNetworkManager::handleSunriseMinutes(), FlowersNetworkManager::handleSunsetMinutes(), FlowersNetworkManager::handleWaveMin(), FlowersNetworkManager::publishAllStates(), parseLong()

### Community 19 - "FlowersNetworkManager::update"
Cohesion: 0.15
Nodes (4): v2.2 — стрессоустойчивость связи без перезагрузок и нулевые аллокации памяти, FlowersNetworkManager::begin(), FlowersNetworkManager::tryConnectMqtt(), FlowersNetworkManager::update()

### Community 20 - "number"
Cohesion: 0.12
Nodes (16): number, availability_topic, command_topic, entity_category, icon, max, min, mode (+8 more)

### Community 21 - "WaveAnimation"
Cohesion: 0.15
Nodes (12): SunriseManager, active, panelStarted, startTime, WaveAnimation, active, currentIndex, isBreathingWave (+4 more)

### Community 22 - "light"
Cohesion: 0.14
Nodes (14): availability_topic, brightness_command_topic, brightness_scale, brightness_state_topic, command_topic, icon, name, payload_available (+6 more)

### Community 23 - ".applyWifiRadioSettings"
Cohesion: 0.18
Nodes (7): v2.3 — DHCP-имя хоста `ESP-Flowers` и профиль OTA для VS Code, FlowersNetworkManager::checkHeapHealth(), FlowersNetworkManager::connectWifi(), FlowersNetworkManager::handleReboot(), FlowersNetworkManager::initOta(), FlowersNetworkManager::maybeReconnectWifi(), FlowersNetworkManager::resetWifiStack()

### Community 24 - "startWave"
Cohesion: 0.19
Nodes (14): 10. Известные ограничения и возможные улучшения, 11. Правила работы, 12. Готовый промт для нового агента, 1. Что это за проект, 2. Быстрый старт в новой среде, 3. Что лежит в GitHub, 4. Архитектура, 6. Поведение эффектов (+6 more)

### Community 25 - "FlowersNetworkManager::handlePanelBrightness"
Cohesion: 0.21
Nodes (5): LedPanel, 6.3. Телеметрия, FlowersNetworkManager::handlePanelPower(), FlowersNetworkManager::publishPanelBrightness(), FlowersNetworkManager::publishPanelState()

### Community 26 - "src/main.cpp"
Cohesion: 0.06
Nodes (18): clampPercent(), dutyToPercent(), percentToDuty(), percentToLuminance(), IEffectsObserver, LedPanel, TransitionStatus, mode (+10 more)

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

### Community 32 - "EffectsManager::updateBreathingWave"
Cohesion: 0.25
Nodes (4): EffectsManager::cancelTransientEffects(), EffectsManager::stepBreathingWave(), EffectsManager::stopBreathingWave(), EffectsManager::updateBreathingWave()

### Community 33 - "CandleEffect"
Cohesion: 0.29
Nodes (7): CandleEffect, active, basePercent, durationMs, lastFrameMs, panelActive, startMs

### Community 34 - "updateGlitchManager"
Cohesion: 0.29
Nodes (4): loadConfig(), scheduleNextGlitch(), setup(), updateGlitchManager()

### Community 35 - "GlitchManager"
Cohesion: 0.17
Nodes (12): GlitchManager, active, effectEndTime, nextFlickerTime, nextGlitchTime, originalDuty, targetPanelIndex, Блок 2: Модуль `Cie1931` и рефакторинг класса `LedPanel` (Индивидуальная яркость) (+4 more)

### Community 36 - "Glitch"
Cohesion: 0.33
Nodes (6): Glitch, active, endMs, nextFlickerMs, originalDuty, panelIndex

### Community 37 - "BreathingWave"
Cohesion: 0.29
Nodes (7): BreathingWave, active, count, floorPercent, index, lastStepMs, sequence

### Community 38 - "7. Эффекты"
Cohesion: 0.33
Nodes (6): 7.1. Рассвет (реализован), 7.2. «Дыхание» (волна) — реализовано, 7.3. Электрические помехи (Glitch) — реализовано, 7.4. Каскадные волны (реализованы), 7.5. «Закат» (реализован), 7. Эффекты

### Community 39 - "3. Аппаратная платформа"
Cohesion: 0.50
Nodes (4): 3.1. Состав, 3.2. Распиновка, 3.3. ШИМ, 3. Аппаратная платформа

### Community 40 - ".publishAllStates"
Cohesion: 0.50
Nodes (3): 5.1. `panel_N` — только команда, состояние в `panel_N_state`, 5.2. Остальные топики, 5. Критичные изменения MQTT

### Community 43 - "PendingPanelAction"
Cohesion: 0.50
Nodes (4): PendingPanelAction, active, executeAtMs, turnOn

## Knowledge Gaps
- **139 isolated node(s):** `fadeTimeSec`, `waveIntervalSec`, `waveMinPercent`, `sunriseMinutes`, `sunsetMinutes` (+134 more)
  These have ≤1 connection - possible missing edges or undocumented components. (Counts symbols only; 375 node(s) total have ≤1 connection when file, concept and rationale nodes are included.)
- **2 thin communities (<3 nodes) omitted from report** — run `graphify query` to explore isolated nodes.

## Suggested Questions
_Questions this graph is uniquely positioned to answer:_

- **Why does `EffectsManager` connect `EffectsManager` to `EffectsManager::updateBreathingWave`, `CandleEffect`, `FlowersNetworkManager`, `Glitch`, `BreathingWave`, `NetworkManager.cpp`, `.onEffectStateChanged`, `.onStatusChanged`, `EffectsManager.cpp`, `6. Сеть и MQTT`, `PendingPanelAction`, `EffectKind`, `.publishStatus`, `FlowersNetworkManager::update`, `FlowersNetworkManager::handlePanelBrightness`, `src/main.cpp`?**
  _High betweenness centrality (0.281) - this node is a cross-community bridge._
- **Are the 6 inferred relationships involving `EffectsManager` (e.g. with `FlowersNetworkManager::handleGlobalBrightness()` and `FlowersNetworkManager::handleMessage()`) actually correct?**
  _`EffectsManager` has 6 INFERRED edges - model-reasoned connections that need verification._
- **What connects `fadeTimeSec`, `waveIntervalSec`, `waveMinPercent` to the rest of the system?**
  _139 weakly-connected nodes found - possible documentation gaps or missing edges._
- **Should `Config` be split into smaller, more focused modules?**
  _Cohesion score 0.05263157894736842 - nodes in this community are weakly interconnected._
- **Why does `FlowersNetworkManager` connect `FlowersNetworkManager` to `Config`, `NetworkManager.cpp`, `x18.flowers — умный свет для цветочного стеллажа`, `.publishAllStates`, `.publishSunriseState`, `.publishStartWaveState`, `12. Журнал изменений`, `EffectKind`, `.publishStatus`, `FlowersNetworkManager::update`, `.applyWifiRadioSettings`, `startWave`, `FlowersNetworkManager::handlePanelBrightness`, `src/main.cpp`?**
  _High betweenness centrality (0.240) - this node is a cross-community bridge._
- **Are the 3 inferred relationships involving `FlowersNetworkManager` (e.g. with `4. Архитектура` and `4.1. Ответственность модулей`) actually correct?**
  _`FlowersNetworkManager` has 3 INFERRED edges - model-reasoned connections that need verification._
- **Should `FlowersNetworkManager` be split into smaller, more focused modules?**
  _Cohesion score 0.04941176470588235 - nodes in this community are weakly interconnected._