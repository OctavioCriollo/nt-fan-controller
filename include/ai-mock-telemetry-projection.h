#pragma once

#include <cmath>

#include "ai-analysis-mock.h"

namespace nt_ai_mock {

// Value copied from one completed control cycle, not synthesized from HTTP
// uptime or from the time of the request. Zero is a valid clock tick.
struct ControlTemperatureSample {
    std::uint32_t acquiredMs;
    bool sampleValid;
    float temperatureC;
    bool temperatureAlarm;
};

// Pure host adapter. The control producer must establish validity; a value
// within range cannot, by itself, prove a completed sensor conversion.
inline Snapshot projectControlTemperature(const ControlTemperatureSample& sample) {
    if (!sample.sampleValid || !std::isfinite(sample.temperatureC) ||
        sample.temperatureC < -55.0f || sample.temperatureC > 125.0f) {
        return {sample.acquiredMs, false, 0, false};
    }
    return {sample.acquiredMs, true,
            static_cast<std::int16_t>(std::lround(static_cast<double>(sample.temperatureC) * 100.0)),
            sample.temperatureAlarm};
}

} // namespace nt_ai_mock
