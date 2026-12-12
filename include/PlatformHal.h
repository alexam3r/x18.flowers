#pragma once

#include <cstdint>

#if defined(ARDUINO)
#include <Arduino.h>
#else
#include <cstdio>
#endif

// Thin hardware abstraction so LedPanel and EffectsManager run identically on
// ESP32-C3 hardware and inside host-side native unit tests.
namespace hal {

#if defined(ARDUINO)

inline uint32_t nowMs() { return millis(); }

inline long randomRange(long minInclusive, long maxExclusive) {
  if (maxExclusive <= minInclusive) return minInclusive;
  return random(minInclusive, maxExclusive);
}

inline bool pwmAttach(uint8_t pin, uint8_t /*channel*/, uint32_t freqHz,
                      uint8_t resBits) {
#if defined(ESP_ARDUINO_VERSION_MAJOR) && ESP_ARDUINO_VERSION_MAJOR >= 3
  return ledcAttach(pin, freqHz, resBits);
#else
  ledcSetup(channel, freqHz, resBits);
  ledcAttachPin(pin, channel);
  return true;
#endif
}

inline void pwmWrite(uint8_t pin, uint8_t /*channel*/, uint16_t duty) {
#if defined(ESP_ARDUINO_VERSION_MAJOR) && ESP_ARDUINO_VERSION_MAJOR >= 3
  ledcWrite(pin, duty);
#else
  ledcWrite(channel, duty);
#endif
}

#define FLOWERS_LOGLN(msg) Serial.println(msg)
#define FLOWERS_LOGF(fmt, ...) Serial.printf(fmt, __VA_ARGS__)

#else  // Host-side unit tests

struct HostHalState {
  uint32_t clockMs = 0;
  uint16_t pinDuty[32] = {};
  uint32_t pwmWriteCount = 0;
  long forcedRandom = -1;
  uint32_t rngState = 0x12345678u;
};

inline HostHalState& hostState() {
  static HostHalState state;
  return state;
}

inline void resetHostHal() { hostState() = HostHalState{}; }

inline void setMillis(uint32_t ms) { hostState().clockMs = ms; }

inline void advanceMillis(uint32_t deltaMs) { hostState().clockMs += deltaMs; }

inline void setForcedRandom(long value) { hostState().forcedRandom = value; }

inline uint16_t hostPinDuty(uint8_t pin) {
  return (pin < 32) ? hostState().pinDuty[pin] : 0;
}

inline uint32_t nowMs() { return hostState().clockMs; }

inline long randomRange(long minInclusive, long maxExclusive) {
  if (maxExclusive <= minInclusive) return minInclusive;
  const long span = maxExclusive - minInclusive;
  if (hostState().forcedRandom >= 0) {
    return minInclusive + (hostState().forcedRandom % span);
  }
  uint32_t& s = hostState().rngState;
  s ^= s << 13;
  s ^= s >> 17;
  s ^= s << 5;
  return minInclusive + static_cast<long>(s % static_cast<uint32_t>(span));
}

inline bool pwmAttach(uint8_t pin, uint8_t /*channel*/, uint32_t /*freqHz*/,
                      uint8_t /*resBits*/) {
  if (pin < 32) hostState().pinDuty[pin] = 0;
  return true;
}

inline void pwmWrite(uint8_t pin, uint8_t /*channel*/, uint16_t duty) {
  if (pin < 32) hostState().pinDuty[pin] = duty;
  ++hostState().pwmWriteCount;
}

#define FLOWERS_LOGLN(msg) ((void)(msg))
#define FLOWERS_LOGF(fmt, ...) ((void)(fmt))

#endif

}  // namespace hal
