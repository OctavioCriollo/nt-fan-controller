#include "ai-manual-mock-session.h"

#include <cassert>
#include <cstdint>
#include <limits>

using namespace nt_ai_mock;

int main() {
    ManualAnalysis analysis;
    ControlTemperatureSample latest{100, true, 26.75f, true};
    bool available = true;
    unsigned copies = 0;
    auto tryCopy = [&](ControlTemperatureSample& out) {
        ++copies;
        out = latest; // Deliberately populate output even on failure.
        return available;
    };
    assert(requestManualAnalysis(analysis, tryCopy, 101) == Result::Queued);
    assert(copies == 1);
    latest.temperatureAlarm = false;
    assert(requestManualAnalysis(analysis, tryCopy, 102) == Result::Busy);
    assert(copies == 1);
    assert(analysis.poll(103) == Result::Ready);
    assert(analysis.finding() == Finding::TemperatureAlarmReported);
    assert(analysis.poll(104) == Result::Idle);

    available = false;
    assert(requestManualAnalysis(analysis, tryCopy, 105) == Result::Unavailable);
    assert(copies == 2 && analysis.finding() == Finding::None && !analysis.pending());
    available = true;
    latest.sampleValid = false;
    assert(requestManualAnalysis(analysis, tryCopy, 106) == Result::Unavailable);
    latest.sampleValid = true;
    assert(requestManualAnalysis(analysis, tryCopy, 99) == Result::Unavailable);
    assert(requestManualAnalysis(analysis, tryCopy, 5101) == Result::Unavailable);
    assert(requestManualAnalysis(analysis, tryCopy, 5100) == Result::Queued);
    assert(analysis.poll(5101) == Result::Unavailable);
    assert(analysis.finding() == Finding::None);

    latest.acquiredMs = 5200;
    assert(requestManualAnalysis(analysis, tryCopy, 5200) == Result::Queued);
    assert(analysis.poll(7200) == Result::Expired);
    assert(analysis.finding() == Finding::None);
    latest.acquiredMs = 7300;
    assert(requestManualAnalysis(analysis, tryCopy, 7300) == Result::Queued);
    assert(analysis.cancel() == Result::Cancelled);
    assert(analysis.poll(7301) == Result::Idle && !analysis.pending());
    latest.acquiredMs = std::numeric_limits<std::uint32_t>::max() - 20;
    assert(requestManualAnalysis(analysis, tryCopy, 10) == Result::Queued);
    assert(analysis.poll(11) == Result::Ready);
    assert(analysis.finding() == Finding::NoTemperatureAlarmReported);
    assert(copies == 9);
}
