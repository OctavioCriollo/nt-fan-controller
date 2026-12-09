#pragma once
#include <cstdint>

// Host prototype only. No device, control, persistence or transport bindings.
namespace nt_ai_mock {
struct Snapshot {
    std::uint32_t capturedMs; // Same monotonic clock as the caller.
    bool temperatureValid;
    std::int16_t temperatureCentiC;
    bool temperatureAlarm;
};

enum class Result { Idle, Queued, Busy, Unavailable, Expired, Cancelled, Ready };
enum class Finding { None, NoTemperatureAlarmReported, TemperatureAlarmReported };

class ManualAnalysis {
public:
    static constexpr std::uint32_t kMaxAgeMs = 5000; // Synthetic test policy.
    static constexpr std::uint32_t kDeadlineMs = 2000;

    Result submit(const Snapshot& snapshot, std::uint32_t nowMs) {
        if (pending_) return Result::Busy;
        finding_ = Finding::None;
        if (!usable(snapshot, nowMs)) return Result::Unavailable;
        snapshot_ = snapshot;
        requestedMs_ = nowMs;
        pending_ = true;
        return Result::Queued;
    }

    Result poll(std::uint32_t nowMs) {
        if (!pending_) return Result::Idle;
        pending_ = false;
        if (nowMs - requestedMs_ >= kDeadlineMs) return Result::Expired;
        if (!usable(snapshot_, nowMs)) return Result::Unavailable;
        finding_ = snapshot_.temperatureAlarm ? Finding::TemperatureAlarmReported
                                             : Finding::NoTemperatureAlarmReported;
        return Result::Ready;
    }

    Result cancel() {
        if (!pending_) return Result::Idle;
        pending_ = false;
        return Result::Cancelled;
    }

    Finding finding() const { return finding_; }
    bool pending() const { return pending_; }

private:
    static bool usable(const Snapshot& s, std::uint32_t nowMs) {
        // DS18B20 specified range; use validity explicitly, never a synthetic zero.
        return s.temperatureValid && s.temperatureCentiC >= -5500 &&
               s.temperatureCentiC <= 12500 && nowMs - s.capturedMs <= kMaxAgeMs;
    }
    Snapshot snapshot_{};
    std::uint32_t requestedMs_ = 0;
    bool pending_ = false;
    Finding finding_ = Finding::None;
};
}

