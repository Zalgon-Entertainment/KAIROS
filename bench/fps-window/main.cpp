#include "perf_lows.h"

#include <algorithm>
#include <array>
#include <chrono>
#include <cstdint>
#include <cstdio>

using mkwvk::perflows::Ring;
using mkwvk::perflows::kCap;

#if defined(_MSC_VER)
__declspec(noinline)
#else
[[gnu::noinline]]
#endif
static int snapshot(const Ring& ring, int64_t now, float* out) {
    return ring.window(now, out);
}

int main() {
    constexpr int repetitions = 24000;
    using Clock = std::chrono::steady_clock;
    static Ring ring{};
    static float out[kCap];
    std::puts("fps,window_frames,median_ns_per_snapshot,checksum");
    for (int fps : {30, 60, 120, 240, 480}) {
        ring.clear();
        const int64_t period = 1000000000LL / fps;
        const int frames = 45 * fps;
        for (int i = 0; i < frames; ++i) {
            ring.add(1000.0f / fps + (i % 31) / 100.0f, period * i);
        }

        const int64_t now = period * (frames - 1);
        const int size = snapshot(ring, now, out);
        std::array<double, 9> trials{};
        double checksum = 0.0;
        for (double& trial : trials) {
            const auto start = Clock::now();
            for (int i = 0; i < repetitions; ++i) {
                const int count = snapshot(ring, now + (i % 1024) * 10000, out);
                checksum += out[count / 2];
            }
            trial = std::chrono::duration<double, std::nano>(Clock::now() - start).count() / repetitions;
        }
        std::sort(trials.begin(), trials.end());
        std::printf("%d,%d,%.3f,%.3f\n", fps, size, trials[trials.size() / 2], checksum);
    }
}
