#pragma once

#include <cstdint>
#include <limits>

namespace ntfan_ai {

// Single-owner accumulator. Feed samples outside control locks; no clock,
// heap, transport, budget, or synchronization is consulted here.
class DurationObservation {
 public:
  bool add(std::uint32_t us) {
    if (count_ == std::numeric_limits<std::uint32_t>::max()) return false;
    unsigned bucket = 0;
    for (std::uint32_t value = us; value != 0; value >>= 1) ++bucket;
    ++buckets_[bucket];
    ++count_;
    if (us > max_) max_ = us;
    return true;
  }

  std::uint32_t count() const { return count_; }
  std::uint32_t max_us() const { return max_; }

  // Nearest-rank percentile, reported as the lesser of its bucket's upper
  // bound and the exact window maximum. A false result leaves 'us' unchanged.
  bool percentile_upper_us(unsigned percentile, std::uint32_t& us) const {
    if (count_ == 0 || percentile == 0 || percentile > 100) return false;
    auto rank = (std::uint64_t{count_} * percentile + 99) / 100;
    for (unsigned bucket = 0; bucket < 33; ++bucket) {
      if (rank <= buckets_[bucket]) {
        const auto upper = (std::uint64_t{1} << bucket) - 1;
        us = upper > max_ ? max_ : static_cast<std::uint32_t>(upper);
        return true;
      }
      rank -= buckets_[bucket];
    }
    return false;
  }

 private:
  std::uint32_t buckets_[33] = {};
  std::uint32_t count_ = 0;
  std::uint32_t max_ = 0;
};

struct HeapObservation {
  std::uint32_t free_bytes;
  std::uint32_t minimum_ever_free_bytes;
  std::uint32_t largest_block_bytes;
};

class ResourceObservation {
 public:
  DurationObservation cycle_period;
  DurationObservation cycle_duration;
  DurationObservation lock_wait;
  DurationObservation job_duration;

  // All three readings must use identical capability masks. ESP-IDF readings
  // are not atomic; the caller can reject/retry a sample that spans a change.
  bool observe_heap(const HeapObservation& sample) {
    if (sample.minimum_ever_free_bytes > sample.free_bytes ||
        sample.largest_block_bytes > sample.free_bytes ||
        heap_count_ == std::numeric_limits<std::uint32_t>::max()) return false;
    if (heap_count_ == 0) {
      heap_min_ = sample;
    } else {
      if (sample.free_bytes < heap_min_.free_bytes)
        heap_min_.free_bytes = sample.free_bytes;
      if (sample.minimum_ever_free_bytes < heap_min_.minimum_ever_free_bytes)
        heap_min_.minimum_ever_free_bytes = sample.minimum_ever_free_bytes;
      if (sample.largest_block_bytes < heap_min_.largest_block_bytes)
        heap_min_.largest_block_bytes = sample.largest_block_bytes;
    }
    ++heap_count_;
    return true;
  }

  std::uint32_t heap_count() const { return heap_count_; }
  // Component-wise minima, not necessarily from the same sample.
  bool heap_minima(HeapObservation& sample) const {
    if (heap_count_ == 0) return false;
    sample = heap_min_;
    return true;
  }

 private:
  std::uint32_t heap_count_ = 0;
  HeapObservation heap_min_ = {};
};

}  // namespace ntfan_ai
