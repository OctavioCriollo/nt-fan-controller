#include <cassert>
#include <cstdint>
#include <limits>

#include "ai-resource-observation.h"

int main() {
  using namespace ntfan_ai;
  ResourceObservation window;
  static_assert(sizeof(window) <= 600, "fixed collection footprint");
  auto& periods = window.cycle_period;
  std::uint32_t us = 42;
  assert(!periods.percentile_upper_us(50, us) && us == 42);
  for (std::uint32_t i = 0; i < 20; ++i) assert(periods.add(i));
  assert(periods.count() == 20 && periods.max_us() == 19);
  assert(periods.percentile_upper_us(1, us) && us == 0);
  assert(periods.percentile_upper_us(50, us) && us == 15);
  assert(periods.percentile_upper_us(95, us) && us == 19);
  assert(!periods.percentile_upper_us(0, us) && us == 19);
  assert(!periods.percentile_upper_us(101, us) && us == 19);

  auto& jobs = window.job_duration;
  const auto max = std::numeric_limits<std::uint32_t>::max();
  assert(jobs.add(max - 1) && jobs.add(max));
  assert(jobs.percentile_upper_us(95, us) && us == max);
  assert(window.cycle_duration.add(8));
  assert(window.lock_wait.add(2));
  assert(window.cycle_duration.max_us() == 8 && window.lock_wait.max_us() == 2);
  assert(jobs.count() == 2 && periods.count() == 20);

  HeapObservation minima{1, 1, 1};
  assert(!window.heap_minima(minima) && minima.free_bytes == 1);
  assert(!window.observe_heap({100, 101, 70}));
  assert(window.observe_heap({100, 90, 70}));
  assert(window.observe_heap({93, 83, 65}));
  assert(!window.observe_heap({60, 40, 61}));
  assert(window.observe_heap({105, 80, 59}));
  assert(window.heap_count() == 3 && window.heap_minima(minima));
  assert(minima.free_bytes == 93 && minima.minimum_ever_free_bytes == 80 &&
         minima.largest_block_bytes == 59);
  window = ResourceObservation{};
  assert(window.heap_count() == 0 && window.job_duration.count() == 0 &&
         window.cycle_period.count() == 0);
  assert(window.observe_heap({0, 0, 0}) && window.heap_minima(minima));
  assert(minima.free_bytes == 0 && minima.minimum_ever_free_bytes == 0 &&
         minima.largest_block_bytes == 0);
}
