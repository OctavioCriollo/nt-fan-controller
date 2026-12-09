#pragma once

#include "ai-mock-telemetry-projection.h"

namespace nt_ai_mock {

// This describes the controller's last observed read, not verified DS18B20
// conversion freshness. Request acceptance does not certify completion.
inline ControlTemperatureSample observeControlTemperature(std::uint32_t readCompletedMs,
                                                           bool requestAccepted, float value,
                                                           bool temperatureAlarm) {
    const bool valid = requestAccepted && std::isfinite(value) &&
                       value >= -55.0f && value <= 125.0f && value != 85.0f;
    // Exactly 85 C can be real OR the power-on scratchpad default. Until the
    // two can be distinguished, the mock must not analyze this observation.
    return {readCompletedMs, valid, valid ? value : 0.0f, valid && temperatureAlarm};
}

#if defined(NT_AI_MOCK_CAPTURE) && NT_AI_MOCK_CAPTURE
// Copies the latest observation without waiting on the controller mutex.
// False clears out; true means copied, not that the observation is valid.
bool tryCopyControlTemperature(ControlTemperatureSample& out);
#endif

} // namespace nt_ai_mock
