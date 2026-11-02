// FramePacer test: paces a simulated game loop (random 0.5-4 ms of work per frame) at 144 fps for
// 3 s and checks the present-to-present intervals. For comparison it runs the same loop with a
// Sleep-based limiter like Unreal's t.MaxFPS (sleep for whole milliseconds measured from "now").

#include <windows.h>

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <random>
#include <vector>

#include "Common/FramePacer.h"

namespace {

double Seconds()
{
    static const double frequency = [] {
        LARGE_INTEGER f;
        QueryPerformanceFrequency(&f);
        return static_cast<double>(f.QuadPart);
    }();
    LARGE_INTEGER c;
    QueryPerformanceCounter(&c);
    return static_cast<double>(c.QuadPart) / frequency;
}

void Work(double seconds)
{
    const double end = Seconds() + seconds;
    while (Seconds() < end)
        YieldProcessor();
}

struct Stats {
    double mean, deviation, onePercentHigh, max;
};

Stats Measure(const std::vector<double>& presents)
{
    std::vector<double> ms;
    for (size_t i = 1; i < presents.size(); ++i)
        ms.push_back((presents[i] - presents[i - 1]) * 1000.0);
    double sum = 0, squares = 0;
    for (double v : ms) {
        sum += v;
        squares += v * v;
    }
    const double mean = sum / ms.size();
    std::sort(ms.begin(), ms.end());
    return { mean, std::sqrt(std::max(0.0, squares / ms.size() - mean * mean)), ms[ms.size() * 99 / 100], ms.back() };
}

template <typename Limit>
Stats Run(Limit limit)
{
    std::mt19937 random(42);
    std::uniform_real_distribution<double> work(0.5e-3, 4.0e-3);
    std::vector<double> presents;
    const double end = Seconds() + 3.0;
    while (Seconds() < end) {
        Work(work(random)); // the game's frame
        limit();
        presents.push_back(Seconds()); // Present
    }
    return Measure(presents);
}

void Print(const char* name, const Stats& s)
{
    std::printf("%-26s avg %.3f ms (%.1f fps), stddev %.3f ms, 1%% high %.3f ms, max %.3f ms\n", name, s.mean,
                1000.0 / s.mean, s.deviation, s.onePercentHigh, s.max);
}

} // namespace

int main()
{
    constexpr double Fps = 144.0, Interval = 1000.0 / Fps;

    TekkenOverlayCommon::FramePacer pacer;
    pacer.SetTargetFps(Fps);
    const Stats precise = Run([&] { pacer.Wait(); });

    double last = Seconds(); // Unreal-style: sleep the rest of the frame in whole milliseconds, from "now"
    const Stats engine = Run([&] {
        const double wait = 1.0 / Fps - (Seconds() - last);
        if (wait > 0)
            Sleep(static_cast<DWORD>(wait * 1000.0));
        last = Seconds();
    });

    std::printf("target %.0f fps = %.3f ms per frame\n", Fps, Interval);
    Print("FramePacer (precise):", precise);
    Print("Sleep-based (engine-like):", engine);

    int failures = 0;
    auto check = [&](bool ok, const char* what) {
        std::printf("%s %s\n", ok ? "PASS" : "FAIL", what);
        failures += !ok;
    };
    check(std::fabs(precise.mean - Interval) < Interval * 0.01, "average frame time within 1% of the target");
    check(precise.deviation < 0.25, "frame time stddev below 0.25 ms");
    check(precise.onePercentHigh < Interval + 0.5, "1% high frame time within 0.5 ms of the target");
    std::puts(failures ? "SOME TESTS FAILED" : "ALL TESTS PASSED");
    return failures ? 1 : 0;
}
