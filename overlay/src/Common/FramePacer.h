#pragma once
// Frame limiter in the style of RTSS (rebuild-only; the original lets Unreal's t.MaxFPS limit).
//
// Wait() is called on the presenting thread right before the game's Present. Frames are scheduled
// on a fixed grid (next = previous target + interval) instead of "now + interval", so a late frame
// does not push every later frame back, and the error of one wait cannot accumulate. If a frame is
// more than one interval late the grid restarts from now instead of releasing a burst of frames.
//
// The wait sleeps in 1 ms steps while there is clearly enough time left, then busy-waits the rest on
// the performance counter. How long Sleep(1) really takes is measured (under Wine it is slightly over
// 1 ms), so the busy-wait tail stays short.
//
// With diagnostics enabled it also logs frame-time statistics of the present-to-present intervals.

#include <atomic>
#include <cstdint>

namespace TekkenOverlayCommon {

class FramePacer {
public:
    FramePacer();
    // 0 or less turns limiting off (Wait() then only measures). Any thread.
    void SetTargetFps(double fps) { m_targetFps.store(fps, std::memory_order_relaxed); }
    // Presenting thread, once per frame, right before Present.
    void Wait();

private:
    void SleepUntil(int64_t target);
    void RecordInterval(int64_t now);

    std::atomic<double> m_targetFps { 0.0 };
    double m_frequency;           // performance-counter ticks per second
    double m_activeFps = 0.0;     // target the grid was built for
    double m_next = 0.0;          // next present time on the grid, in ticks (fractional)
    double m_sleepOvershoot;      // how much longer than 1 ms a Sleep(1) takes, in ticks (worst recent)

    // Statistics (diagnostics only).
    int64_t m_lastPresent = 0;
    int64_t m_windowStart = 0;
    uint64_t m_samples = 0;
    double m_sum = 0.0, m_sumSquares = 0.0, m_max = 0.0;
    uint32_t m_histogram[512] {}; // frame times in 0.1 ms buckets (last bucket = 51.1 ms and above)
};

} // namespace TekkenOverlayCommon
