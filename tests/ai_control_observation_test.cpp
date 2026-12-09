#include "ai-control-observation.h"

#include <cassert>
#include <limits>

using namespace nt_ai_mock;

int main() {
    assert(!projectControlTemperature(ControlTemperatureSample{}).temperatureValid);
    const auto zero = observeControlTemperature(0, true, 0.0f, false);
    assert(zero.acquiredMs == 0 && zero.sampleValid && zero.temperatureC == 0.0f);
    const auto high = observeControlTemperature(50, true, 85.25f, true);
    assert(high.sampleValid && high.temperatureAlarm);
    assert(!observeControlTemperature(51, true, 85.0f, true).sampleValid);
    const auto failed = observeControlTemperature(52, false, 25.0f, true);
    assert(failed.acquiredMs == 52 && !failed.sampleValid && !failed.temperatureAlarm);
    const auto bad = std::numeric_limits<float>::quiet_NaN();
    assert(!observeControlTemperature(53, true, bad, false).sampleValid);
    assert(!observeControlTemperature(53, true, 126.0f, false).sampleValid);
    assert(!observeControlTemperature(53, true, -127.0f, false).sampleValid);
    assert(!observeControlTemperature(53, true, std::numeric_limits<float>::infinity(), false).sampleValid);

    ManualAnalysis analysis;
    assert(analysis.submit(projectControlTemperature(high), 51) == Result::Queued);
    assert(analysis.poll(52) == Result::Ready);
    assert(analysis.finding() == Finding::TemperatureAlarmReported);
    assert(analysis.submit(projectControlTemperature(failed), 53) == Result::Unavailable);
    assert(analysis.finding() == Finding::None);
    assert(analysis.submit(projectControlTemperature(high), 5051) == Result::Unavailable);
}
