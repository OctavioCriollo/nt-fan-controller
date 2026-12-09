#pragma once

#include "ai-mock-telemetry-projection.h"

namespace nt_ai_mock {

// Manual, local-only entry point. The single owner calls request/poll/cancel;
// copyLatest copies one sample without waiting or starting a sensor read.
template<class CopyLatest>
Result requestManualAnalysis(ManualAnalysis& analysis, CopyLatest copyLatest, std::uint32_t nowMs) {
    if (analysis.pending()) return Result::Busy;
    ControlTemperatureSample observation{};
    if (!copyLatest(observation)) observation = {};
    return analysis.submit(projectControlTemperature(observation), nowMs);
}

} // namespace nt_ai_mock
