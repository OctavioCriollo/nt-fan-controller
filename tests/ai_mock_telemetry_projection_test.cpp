#include "ai-mock-telemetry-projection.h"

#include <cassert>
#include <limits>

using namespace nt_ai_mock;

int main() {
    const Snapshot valid = projectControlTemperature({0, true, 26.75f, true});
    assert(valid.temperatureValid && valid.temperatureCentiC == 2675);
    assert(valid.capturedMs == 0 && valid.temperatureAlarm);
    const Snapshot low = projectControlTemperature({7, true, -4.625f, false});
    assert(low.capturedMs == 7 && low.temperatureValid && low.temperatureCentiC == -463);
    assert(!low.temperatureAlarm);
    assert(projectControlTemperature({1, true, -55.0f, false}).temperatureCentiC == -5500);
    assert(projectControlTemperature({1, true, 125.0f, false}).temperatureCentiC == 12500);
    assert(projectControlTemperature({1, true, 85.0f, false}).temperatureValid);
    assert(!projectControlTemperature({1, false, 85.0f, false}).temperatureValid);
    assert(!projectControlTemperature({1, true, 125.001f, false}).temperatureValid);
    assert(!projectControlTemperature({1, true, -55.001f, false}).temperatureValid);
    assert(!projectControlTemperature({1, true, -127.0f, false}).temperatureValid);
    assert(!projectControlTemperature({1, true, std::numeric_limits<float>::quiet_NaN(), false}).temperatureValid);
    assert(!projectControlTemperature({1, true, std::numeric_limits<float>::infinity(), false}).temperatureValid);

    ManualAnalysis analysis;
    assert(analysis.submit(projectControlTemperature({10, false, 26.75f, true}), 10) == Result::Unavailable);
    assert(analysis.submit(projectControlTemperature({10, true, 26.75f, true}), 5011) == Result::Unavailable);
    const std::uint32_t oldTick = std::numeric_limits<std::uint32_t>::max() - 100;
    ControlTemperatureSample input{oldTick, true, 26.75f, true};
    assert(analysis.submit(projectControlTemperature(input), 20) == Result::Queued);
    input.temperatureAlarm = false;
    assert(analysis.poll(30) == Result::Ready);
    assert(analysis.finding() == Finding::TemperatureAlarmReported);
    assert(analysis.submit(projectControlTemperature(input), 40) == Result::Queued);
    assert(analysis.poll(50) == Result::Ready);
    assert(analysis.finding() == Finding::NoTemperatureAlarmReported);
}
