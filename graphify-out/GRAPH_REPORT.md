# Graph Report - flowers  (2026-12-12)

## Corpus Check
- 24 files · ~31,387 words
- Verdict: corpus is large enough that graph structure adds value.
- Unclassified: 2 file(s) not represented in the graph (top: (none) 1, .ini 1)

## Summary
- 796 nodes · 1454 edges · 46 communities (43 shown, 3 thin omitted)
- Extraction: 91% EXTRACTED · 9% INFERRED · 0% AMBIGUOUS · INFERRED: 134 edges (avg confidence: 0.88)
- Token cost: 0 input · 0 output

## Graph Freshness
- Built from commit: `c5c306f9`
- Run `git rev-parse HEAD` and compare to check if the graph is stale.
- Run `graphify update .` after code changes (no API cost).

## Community Hubs (Navigation)
- Config
- LedPanel
- FlowersNetworkManager
- test_effects.cpp
- convert_json.js
- РАЗДЕЛ 4. Поэтапный план рефакторинга (`write-plans`)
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
- docs/main.cpp
- sensor
- switch
- device
- button
- select
- 9. Сборка, прошивка, тесты
- loop
- WaveAnimation
- GlitchManager
- NotifyPulse
- BreathingWave
- Glitch
- 7. Эффекты
- updateGlitchManager
- .publishSunriseState
- 5.2. Остальные топики
- PendingPanelAction
- FlowersNetworkManager::handleGlobalBrightness
- 3. Аппаратная платформа

## God Nodes (most connected - your core abstractions)
1. `EffectsManager` - 152 edges
2. `FlowersNetworkManager` - 120 edges
3. `LedPanel` - 50 edges
4. `Config` - 40 edges
5. `LedPanel` - 22 edges
6. `MockObserver` - 19 edges
7. `startWave()` - 19 edges
8. `FlowersNetworkManager::handleMessage()` - 18 edges
9. `number` - 17 edges
10. `EffectsManager::setFullLight()` - 16 edges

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

## Communities (46 total, 3 thin omitted)

### Community 0 - "Config"
Cohesion: 0.06
Nodes (25): Config, DeviceSettings, breathingEnabled, fadeTimeSec, glitchEnabled, sunriseMinutes, sunsetMinutes, waveIntervalSec (+17 more)

### Community 1 - "LedPanel"
Cohesion: 0.14
Nodes (12): LedPanel, _breathMode, _breathPhaseDown, _channel, _currentDuty, _fading, _id, _isOn (+4 more)

### Community 2 - "FlowersNetworkManager"
Cohesion: 0.06
Nodes (27): FlowersNetworkManager, _brightnessDirty, _brightnessDirtyMs, _brightnessSaveRetries, _brokerIp, _effects, _firstRunStatus, _globalBrightnessPercent (+19 more)

### Community 3 - "test_effects.cpp"
Cohesion: 0.06
Nodes (24): clampPercent(), dutyToPercent(), percentToDuty(), percentToLuminance(), IEffectsObserver, LedPanel, LedPanel, Блок 2 — CIE1931 и LedPanel (+16 more)

### Community 4 - "convert_json.js"
Cohesion: 0.05
Nodes (38): README, Железо и безопасность, Коммиты, Контекст для продолжения, Порядок работы, Правила работы над проектом, Проверки перед коммитом, x18.flowers — инструкции для Claude Code (+30 more)

### Community 5 - "РАЗДЕЛ 4. Поэтапный план рефакторинга (`write-plans`)"
Cohesion: 0.18
Nodes (11): checkConnectionWatchdog(), SunriseManager, active, panelStarted, startTime, Блок 2: Модуль `Cie1931` и рефакторинг класса `LedPanel` (Индивидуальная яркость), Блок 3: Модуль `NetworkManager` (Динамический Gateway IP, Watchdog, Телеметрия), Блок 4: Роутинг команд MQTT и индивидуальное управление полками (+3 more)

### Community 6 - "NetworkManager.cpp"
Cohesion: 0.08
Nodes (15): FlowersNetworkManager::applyWifiRadioSettings(), FlowersNetworkManager::checkWatchdog(), FlowersNetworkManager::clearRetainedCommands(), FlowersNetworkManager::flushBrightnessSave(), FlowersNetworkManager::handleReboot(), FlowersNetworkManager::initOta(), FlowersNetworkManager::publishConfigSwitches(), FlowersNetworkManager::publishGlobalBrightness() (+7 more)

### Community 7 - "x18.flowers — умный свет для цветочного стеллажа"
Cohesion: 0.18
Nodes (11): 10. Текущий статус, 11. Правила разработки, 13. Перенос проекта в другую среду, 1. Что это за проект и зачем он нужен, 2. Целевой функционал, 4.1. Ответственность модулей, 4.2. Поток данных, 4. Архитектура прошивки (+3 more)

### Community 8 - "12. Журнал изменений"
Cohesion: 0.15
Nodes (12): 12. Журнал изменений, Home Assistant — сущности полок и Yandex Smart Home, v2 — ревизия кода, симметричный 2-часовой «Рассвет», новые эффекты, LWT и OTA, Блок 1 — фундамент, Блок 3 — NetworkManager, Блок 4 — роутинг MQTT и anti-echo, Исправление MQTT-эхо-петли панелей, Передача проекта в другую среду (+4 more)

### Community 9 - "EffectsManager"
Cohesion: 0.04
Nodes (29): EffectsManager, _ambient, _autoEffectIntervalMs, _autoEffectLastMs, _breathing, _glitchIntervalMs, _glitchLastMs, _lastAutoEffect (+21 more)

### Community 10 - "LedPanel"
Cohesion: 0.07
Nodes (27): LedPanel, _breathDurationSec, _breathing, _breathPhaseDown, _fadeDurationMs, _fadeStartMs, _fadeStartPercent, _fadeTargetPercent (+19 more)

### Community 11 - ".onEffectStateChanged"
Cohesion: 0.12
Nodes (14): effectKindName(), EffectsManager::begin(), EffectsManager::cancelBreathingWave(), EffectsManager::cancelGlitch(), EffectsManager::finishAmbientEffect(), EffectsManager::finishBreathingWave(), EffectsManager::startAmbientEffect(), EffectsManager::startBreathingWave() (+6 more)

### Community 12 - ".onStatusChanged"
Cohesion: 0.21
Nodes (16): IEffectsObserver, EffectsManager::finishSunrise(), EffectsManager::finishSunset(), EffectsManager::onManualOverride(), EffectsManager::onManualOverrideForPanel(), EffectsManager::scheduleCascade(), EffectsManager::setBottomLight(), EffectsManager::setFullLight() (+8 more)

### Community 13 - "EffectsManager.cpp"
Cohesion: 0.10
Nodes (23): EffectsManager::anyCascadeActive(), EffectsManager::anySunrisePanelActive(), EffectsManager::anySunsetPanelActive(), EffectsManager::cancelAllCascades(), EffectsManager::cancelNightlightSilent(), EffectsManager::cancelNotify(), EffectsManager::cancelSunriseSilent(), EffectsManager::cancelSunsetSilent() (+15 more)

### Community 14 - "6. Сеть и MQTT"
Cohesion: 0.20
Nodes (9): 6.1. Подключение, 6.2. Контракт топиков, 6.4. Anti-echo и защита от зацикливания, 6.5. Обработка команд (Блок 4), 6.6. Групповые команды и «Рассвет» (Блок 5), 6.7. «Дыхание» и «Glitch» (Блок 6), 6.8. Сохранение яркости полок (NVS), 6.9. Режим «Закат» (+1 more)

### Community 15 - "MockObserver"
Cohesion: 0.11
Nodes (9): MockObserver, effectCount, groupCount, nightlightCount, panelStateCount, startWaveCount, statusCount, sunriseCount (+1 more)

### Community 16 - "PlatformHal.h"
Cohesion: 0.18
Nodes (16): advanceMillis(), HostHalState, clockMs, forcedRandom, pinDuty, pwmWriteCount, rngState, hostPinDuty() (+8 more)

### Community 17 - "EffectKind"
Cohesion: 0.12
Nodes (17): EffectKind, Breathing, Candle, Clouds, Glitch, None, Shimmer, Storm (+9 more)

### Community 18 - "FlowersNetworkManager::publishAllStates"
Cohesion: 0.15
Nodes (3): LedPanel, Блок 6 — «Дыхание», Glitch и финализация, FlowersNetworkManager::publishAllStates()

### Community 19 - "FlowersNetworkManager::update"
Cohesion: 0.14
Nodes (5): FlowersNetworkManager::begin(), FlowersNetworkManager::connectWifi(), FlowersNetworkManager::maybeReconnectWifi(), FlowersNetworkManager::tryConnectMqtt(), FlowersNetworkManager::update()

### Community 20 - "number"
Cohesion: 0.12
Nodes (16): number, availability_topic, command_topic, entity_category, icon, max, min, mode (+8 more)

### Community 21 - "FlowersNetworkManager::publishStatus"
Cohesion: 0.13
Nodes (6): resetReasonName(), FlowersNetworkManager::publishEffectState(), FlowersNetworkManager::publishNightlightState(), FlowersNetworkManager::publishStatus(), FlowersNetworkManager::publishSunriseState(), FlowersNetworkManager::publishSunsetState()

### Community 22 - "light"
Cohesion: 0.14
Nodes (14): availability_topic, brightness_command_topic, brightness_scale, brightness_state_topic, command_topic, icon, name, payload_available (+6 more)

### Community 23 - ".publishStatus"
Cohesion: 0.24
Nodes (8): FlowersNetworkManager::handleBreathingToggle(), FlowersNetworkManager::handleFadeTime(), FlowersNetworkManager::handleGlitchToggle(), FlowersNetworkManager::handleInterval(), FlowersNetworkManager::handleSunriseMinutes(), FlowersNetworkManager::handleSunsetMinutes(), parseLong(), parseOnOff()

### Community 24 - "startWave"
Cohesion: 0.19
Nodes (14): 10. Известные ограничения и возможные улучшения, 11. Правила работы, 12. Готовый промт для нового агента, 1. Что это за проект, 2. Быстрый старт в новой среде, 3. Что лежит в GitHub, 4. Архитектура, 6. Поведение эффектов (+6 more)

### Community 25 - "FlowersNetworkManager::handlePanelBrightness"
Cohesion: 0.29
Nodes (5): 6.3. Телеметрия, FlowersNetworkManager::handlePanelBrightness(), FlowersNetworkManager::handlePanelPower(), FlowersNetworkManager::publishPanelBrightness(), FlowersNetworkManager::publishPanelState()

### Community 26 - "docs/main.cpp"
Cohesion: 0.29
Nodes (9): loadConfig(), mqttCallback(), saveConfigFade(), saveConfigInterval(), setup(), setupBreathing(), startSunrise(), stopSunrise() (+1 more)

### Community 27 - "sensor"
Cohesion: 0.15
Nodes (13): sensor, availability_topic, device_class, entity_category, icon, name, payload_available, payload_not_available (+5 more)

### Community 28 - "switch"
Cohesion: 0.17
Nodes (12): switch, availability_topic, command_topic, entity_category, icon, name, payload_available, payload_not_available (+4 more)

### Community 29 - "device"
Cohesion: 0.55
Nodes (11): device, identifiers, manufacturer, model, name, suggested_area, device, device (+3 more)

### Community 30 - "button"
Cohesion: 0.20
Nodes (10): availability_topic, command_topic, icon, name, payload_available, payload_not_available, payload_press, unique_id (+2 more)

### Community 31 - "select"
Cohesion: 0.20
Nodes (10): select, availability_topic, command_topic, icon, name, options, payload_available, payload_not_available (+2 more)

### Community 32 - "9. Сборка, прошивка, тесты"
Cohesion: 0.20
Nodes (10): 9.1. Требования, 9.2. Секреты, 9.3. Сборка и прошивка, 9.4. Тесты, 9.5. Граф зависимостей, 9.6. Home Assistant, 9.7. Телеметрия в MySQL через Node-RED, 9. Сборка, прошивка, тесты (+2 more)

### Community 33 - "loop"
Cohesion: 0.29
Nodes (6): loop(), reconnect(), sendTelemetry(), updateGroupStatuses(), updateSunrise(), updateWaveAnimation()

### Community 34 - "WaveAnimation"
Cohesion: 0.25
Nodes (7): WaveAnimation, active, currentIndex, isBreathingWave, lastStepTime, sequence, turningOn

### Community 35 - "GlitchManager"
Cohesion: 0.29
Nodes (7): GlitchManager, active, effectEndTime, nextFlickerTime, nextGlitchTime, originalDuty, targetPanelIndex

### Community 36 - "NotifyPulse"
Cohesion: 0.29
Nodes (7): NotifyPulse, active, nextPhaseMs, panelActive, phase, pulseDuty, savedDuty

### Community 37 - "BreathingWave"
Cohesion: 0.33
Nodes (6): BreathingWave, active, count, index, lastStepMs, sequence

### Community 38 - "Glitch"
Cohesion: 0.33
Nodes (6): Glitch, active, endMs, nextFlickerMs, originalDuty, panelIndex

### Community 39 - "7. Эффекты"
Cohesion: 0.33
Nodes (6): 7.1. Рассвет (реализован), 7.2. «Дыхание» (волна) — реализовано, 7.3. Электрические помехи (Glitch) — реализовано, 7.4. Каскадные волны (реализованы), 7.5. «Закат» (реализован), 7. Эффекты

### Community 42 - "5.2. Остальные топики"
Cohesion: 0.50
Nodes (3): 5.1. `panel_N` — только команда, состояние в `panel_N_state`, 5.2. Остальные топики, 5. Критичные изменения MQTT

### Community 43 - "PendingPanelAction"
Cohesion: 0.50
Nodes (4): PendingPanelAction, active, executeAtMs, turnOn

### Community 45 - "3. Аппаратная платформа"
Cohesion: 0.50
Nodes (4): 3.1. Состав, 3.2. Распиновка, 3.3. ШИМ, 3. Аппаратная платформа

## Knowledge Gaps
- **138 isolated node(s):** `fadeTimeSec`, `waveIntervalSec`, `sunriseMinutes`, `sunsetMinutes`, `breathingEnabled` (+133 more)
  These have ≤1 connection - possible missing edges or undocumented components. (Counts symbols only; 375 node(s) total have ≤1 connection when file, concept and rationale nodes are included.)
- **3 thin communities (<3 nodes) omitted from report** — run `graphify query` to explore isolated nodes.

## Suggested Questions
_Questions this graph is uniquely positioned to answer:_

- **Why does `EffectsManager` connect `EffectsManager` to `FlowersNetworkManager`, `test_effects.cpp`, `NotifyPulse`, `BreathingWave`, `NetworkManager.cpp`, `Glitch`, `.onEffectStateChanged`, `.onStatusChanged`, `EffectsManager.cpp`, `6. Сеть и MQTT`, `PendingPanelAction`, `FlowersNetworkManager::handleGlobalBrightness`, `EffectKind`, `FlowersNetworkManager::publishStatus`, `FlowersNetworkManager::handlePanelBrightness`?**
  _High betweenness centrality (0.290) - this node is a cross-community bridge._
- **Are the 4 inferred relationships involving `EffectsManager` (e.g. with `FlowersNetworkManager::handleGlobalBrightness()` and `FlowersNetworkManager::handleMessage()`) actually correct?**
  _`EffectsManager` has 4 INFERRED edges - model-reasoned connections that need verification._
- **What connects `fadeTimeSec`, `waveIntervalSec`, `sunriseMinutes` to the rest of the system?**
  _138 weakly-connected nodes found - possible documentation gaps or missing edges._
- **Should `Config` be split into smaller, more focused modules?**
  _Cohesion score 0.0603921568627451 - nodes in this community are weakly interconnected._
- **Why does `FlowersNetworkManager` connect `FlowersNetworkManager` to `Config`, `test_effects.cpp`, `NetworkManager.cpp`, `x18.flowers — умный свет для цветочного стеллажа`, `12. Журнал изменений`, `.publishSunriseState`, `5.2. Остальные топики`, `FlowersNetworkManager::handleGlobalBrightness`, `FlowersNetworkManager::publishAllStates`, `FlowersNetworkManager::update`, `FlowersNetworkManager::publishStatus`, `.publishStatus`, `startWave`, `FlowersNetworkManager::handlePanelBrightness`?**
  _High betweenness centrality (0.219) - this node is a cross-community bridge._
- **Are the 3 inferred relationships involving `FlowersNetworkManager` (e.g. with `4. Архитектура` and `4.1. Ответственность модулей`) actually correct?**
  _`FlowersNetworkManager` has 3 INFERRED edges - model-reasoned connections that need verification._
- **Should `LedPanel` be split into smaller, more focused modules?**
  _Cohesion score 0.14166666666666666 - nodes in this community are weakly interconnected._