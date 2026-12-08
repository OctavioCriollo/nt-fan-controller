#include "ai-analysis-mock.h"
#include <cassert>
#include <cstdio>

int main() {
    using namespace nt_ai_mock;
    ManualAnalysis worker;
    Snapshot normal{100, true, 2525, false};
    Snapshot alarm{100, true, 2800, true};
    assert(worker.poll(100) == Result::Idle);
    assert(worker.cancel() == Result::Idle);
    assert(worker.submit(normal, 101) == Result::Queued);
    assert(worker.submit(alarm, 102) == Result::Busy);
    normal.temperatureAlarm = true; // The captured snapshot is a private copy.
    assert(worker.poll(103) == Result::Ready);
    assert(worker.finding() == Finding::NoTemperatureAlarmReported);
    assert(worker.poll(104) == Result::Idle);
    assert(worker.submit(alarm, 105) == Result::Queued);
    assert(worker.poll(106) == Result::Ready);
    assert(worker.finding() == Finding::TemperatureAlarmReported);
    assert(worker.submit({107, false, 0, false}, 107) == Result::Unavailable);
    assert(worker.finding() == Finding::None);
    assert(worker.submit({108, true, -12700, false}, 108) == Result::Unavailable);
    assert(worker.submit({109, true, 12501, false}, 109) == Result::Unavailable);
    assert(worker.submit(alarm, 5101) == Result::Unavailable);
    assert(worker.submit(alarm, 5100) == Result::Queued);
    assert(worker.poll(5101) == Result::Unavailable);
    assert(worker.submit(alarm, 99) == Result::Unavailable);
    assert(worker.submit(alarm, 100) == Result::Queued);
    assert(worker.poll(2100) == Result::Expired);
    assert(worker.finding() == Finding::None);
    assert(worker.submit(alarm, 2200) == Result::Queued);
    assert(worker.cancel() == Result::Cancelled);
    assert(worker.poll(2201) == Result::Idle);
    assert(worker.finding() == Finding::None);
    assert(worker.submit({UINT32_MAX - 100, true, 2500, false}, 10) == Result::Queued);
    assert(worker.poll(11) == Result::Ready);
    std::puts("PASS: offline analysis mock, bounded single job, freshness, cancellation and clock wrap");
}

