// Copyright (C) 2026 Sacrappy

// tests/test_staging_burst.py puts vk_texture.cpp's staging() and trim_staging_arenas() where ACTUAL is and
// runs the cases below: frames that stage, then present, on a clock the fixture moves.
#include <vulkan/vulkan.h>
#include <algorithm>
#include <atomic>
#include <chrono>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <string>
#include <vector>

namespace fixture {
void require(bool ok, const char* why) {
    if (!ok) {
        fprintf(stderr, "FAIL: %s\n", why);
        std::exit(1);
    }
}
int64_t now_ns = 1'000'000'000;
struct Clock {   // (std::chrono::steady_clock in the code cut out)
    using duration = std::chrono::nanoseconds;
    using rep = duration::rep;
    using period = duration::period;
    using time_point = std::chrono::time_point<Clock, duration>;
    static constexpr bool is_steady = true;
    static time_point now() { return time_point(duration(now_ns)); }
};
struct VmaAllocation_T {};
using VmaAllocation = VmaAllocation_T*;
unsigned makes = 0, destroys = 0;
uint8_t mapped_stand_in;   // (never written: the cases only count arenas)
uint64_t rec_value = 1, completed_value = 0;
struct { VkPhysicalDeviceProperties props{}; } dev;
bool use_system_ram = false, ram_room = true, fail_system_ram = false, explicit_keep = false;
bool staging_ram_available() { return use_system_ram && ram_room; }
bool create_buffer(uint64_t, VkBufferUsageFlags, bool, VkBuffer& b, VmaAllocation& a, void** map,
                   bool = false, bool system_ram_only = false) {
    if (system_ram_only && fail_system_ram) return false;
    a = new VmaAllocation_T;
    b = reinterpret_cast<VkBuffer>(a);
    *map = &mapped_stand_in;
    makes++;
    return true;
}
void destroy_buffer(VkBuffer b, VmaAllocation a) {
    require(a && b == reinterpret_cast<VkBuffer>(a), "an arena is destroyed with its own allocation");
    delete a;
    destroys++;
}
void logf(const char*, ...) {}
enum LogLevel : int { log_error, log_warn, log_info, log_debug, log_trace };
void logf_at(LogLevel, const char*, ...) {}
// (texture_frame's: Linux memory pressure is on, and it has just begun; VRAM is near what the driver allows. The cases
// set them)
unsigned char pool_pressure = 0;
enum class MemKind { Staging };
struct MemKindScope { explicit MemKindScope(MemKind) {} };
// (staging()'s count of every arena it makes, and their time: the log's "staging ... made so far")
std::atomic<uint64_t> st_arena_makes{0};
std::atomic<int64_t> st_arena_make_ns{0};

/* ACTUAL */

constexpr uint64_t MB = 1ull << 20;
uint64_t keep = 64 * MB;   // (what a card of 6.5 GB or less keeps between loads; 256 MB above)
// One frame: a submission that stages the pieces, then the present. The GPU finishes a frame's submission between that
// frame's present and the next one (one frame in flight)
void frame(const std::vector<uint64_t>& pieces, int64_t ms = 33) {
    rec_value++;
    for (uint64_t n : pieces) require(staging(n).buffer != VK_NULL_HANDLE, "a piece is staged");
    completed_value = rec_value - 1;
    trim_staging_arenas(completed_value, keep, explicit_keep, staging_ram_available());
    now_ns += ms * 1'000'000;
}
uint64_t held() {
    uint64_t n = 0;
    for (const Arena& a : arenas) n += a.size;
    return n;
}

int run(int argc, char** argv) {
    require(argc == 2, "a case");
    const std::string test = argv[1];
    const bool off = getenv("RX_VK_STAGING_BURST_S") && atoll(getenv("RX_VK_STAGING_BURST_S")) == 0;
    dev.props.limits.nonCoherentAtomSize = 64;
    if (test == "consecutive") {
        // a little staged in each of 20 frames in a row: the frame before's arena is not the GPU's to give yet, so two take
        // turns. Kept to 64 MB, the idle one of the two went at every second present and was made again a frame later
        for (int i = 0; i < 20; i++) frame({1 * MB});
        if (off) require(makes >= 8, "RX_VK_STAGING_BURST_S=0: an arena made every second frame, as before");
        else require(makes == 2 && destroys == 0, "two arenas made for 20 frames in a row, none given back between");
        require(st_arena_makes.load() == makes, "every arena made is counted, for the log's line");
    } else if (test == "settles") {
        for (int i = 0; i < 20; i++) frame({1 * MB});
        for (int i = 0; i < 70; i++) frame({});   // (2.3 s with nothing staged)
        require(arenas.size() == 1 && held() == 64 * MB, "the load over, what is kept between loads is left");
        for (int i = 0; i < 31; i++) frame({}, 1000);
        require(arenas.empty() && destroys == makes, "nothing staged for 30 s: none kept");
    } else if (test == "cap") {
        frame({60 * MB, 60 * MB, 60 * MB, 60 * MB, 60 * MB, 60 * MB});   // (60 + 60 MB do not fit one arena: six)
        require(arenas.size() == 6, "six arenas for six pieces of 60 MB");
        frame({});
        if (off) require(held() == 64 * MB, "RX_VK_STAGING_BURST_S=0: 64 MB kept, as before");
        else require(held() == 256 * MB, "at most 256 MB of the arenas just used are kept");
    } else if (test == "big") {
        frame({100 * MB});
        require(arenas.size() == 1 && arenas[0].size == 100 * MB, "a piece over 64 MB has an arena of its size");
        frame({});
        require(arenas.empty(), "an arena over 64 MB goes once the GPU is done with it, used a moment ago or not");
    } else if (test == "keep256") {
        keep = 256 * MB;   // (a card over 6.5 GB: the rule adds nothing to what it keeps)
        for (int i = 0; i < 20; i++) frame({1 * MB});
        require(makes == 2 && destroys == 0, "256 MB kept between loads: two arenas for 20 frames, as before");
        frame({60 * MB, 60 * MB, 60 * MB, 60 * MB, 60 * MB, 60 * MB});
        frame({});
        require(held() == 256 * MB, "256 MB kept between loads: no more than that after a load");
    } else if (test == "short") {
        // VRAM near what the driver allows (over 90% of it, or Linux memory pressure on an integrated GPU): the rule is off,
        // and what stays is what the card keeps between loads, as before the rule. On a card of 6.5 GB or less the arenas are
        // VRAM behind the BAR: the 192 MB more would come off what a load's textures need
        pool_pressure = 1;
        frame({60 * MB, 60 * MB, 60 * MB, 60 * MB, 60 * MB, 60 * MB});
        require(arenas.size() == 6, "six arenas for six pieces of 60 MB");
        frame({});
        require(held() == 64 * MB, "VRAM short: 64 MB kept, not a burst's 256 MB");
        for (int i = 0; i < 20; i++) frame({1 * MB});
        require(makes >= 14, "VRAM short: an arena made every second frame, as before the rule");
        pool_pressure = 0;   // (room again: the rule is back)
        const unsigned before = makes;
        for (int i = 0; i < 20; i++) frame({1 * MB});
        require(makes <= before + 1, "room again: two arenas take turns, none made every second frame");
        frame({60 * MB, 60 * MB, 60 * MB, 60 * MB, 60 * MB, 60 * MB});
        frame({});
        require(held() == 256 * MB, "room again: at most 256 MB of the arenas just used are kept");
    } else if (test == "ram" || test == "legacy") {
        pool_pressure = 2;
        use_system_ram = test == "ram";
        for (int i = 0; i < 20; i++) frame({1 * MB});
        printf("20 upload frames at VRAM pressure (%s): %u arenas made, %u destroyed\n", argv[1], makes, destroys);
        frame({});
        if (use_system_ram) {
            require(makes == 2 && destroys == 0 && held() == 128 * MB, "two upload arenas survive VRAM pressure");
            require(arenas[0].system_ram && arenas[1].system_ram, "both retained arenas use system RAM");
        } else {
            require(makes > 2 && held() == 64 * MB, "legacy staging keeps one arena under VRAM pressure");
        }
    } else if (test == "ram_cap") {
        pool_pressure = 2;
        use_system_ram = true;
        frame({60 * MB, 60 * MB, 60 * MB, 60 * MB, 60 * MB, 60 * MB});
        frame({});
        require(held() == 256 * MB, "system RAM burst stays warm up to 256 MB during VRAM pressure");
        frame({}, 2300);
        frame({});
        require(held() == 128 * MB, "system RAM burst settles to 128 MB");
        frame({}, 31000);
        frame({});
        require(arenas.empty() && destroys == makes, "idle system RAM returned after 30 seconds");
    } else if (test == "ram_low") {
        use_system_ram = true;
        frame({1 * MB});
        ram_room = false;
        require(trim_staging_arenas(completed_value, keep, explicit_keep, staging_ram_available()) == 64 * MB,
                "low system RAM does not free an in-flight arena");
        frame({});
        require(arenas.empty() && destroys == 1, "low system RAM frees a completed arena");
        frame({1 * MB});
        require(!arenas.front().system_ram, "low system RAM uses legacy allocation");
    } else if (test == "ram_fallback") {
        use_system_ram = fail_system_ram = true;
        frame({1 * MB});
        require(makes == 1 && !arenas.front().system_ram, "system RAM allocation failure falls back to legacy allocation");
    } else if (test == "ram_keep_override") {
        use_system_ram = explicit_keep = true;
        frame({60 * MB, 60 * MB}, 2300);
        frame({});
        require(held() == 64 * MB, "explicit keep limit also applies to system RAM after the burst");
    } else {
        require(false, "a known case");
    }
    return 0;
}
} // namespace fixture
int main(int argc, char** argv) { return fixture::run(argc, argv); }
