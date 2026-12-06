// Copyright (C) 2026 Sacrappy

// tests/test_renderer_new_handler.py's fixture: the real new_refused of gpu/vk/vk_main.cpp (included from new_handler.inc),
// with a fake host, a fake commit and its own log. Each case in its own process.
#include <atomic>
#include <chrono>
#include <cstdarg>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <new>
#include <string>

struct MkwVkHost {
    void (*log)(const char*);
    void (*out_of_memory)(const char*);
};
namespace mkwvk {
// Model the handler's retry delays independently of when Windows next schedules the fixture.
struct TestClock {
    using time_point = std::chrono::time_point<TestClock, std::chrono::milliseconds>;
    static inline thread_local time_point current{std::chrono::milliseconds(1)};
    static time_point now() { return current; }
    static void sleep_for(std::chrono::milliseconds delay) { current += delay; }
};
static void host_log(const char* s) { std::printf("  log: %s\n", s); }
static TestClock::time_point started;
static bool stopped;
[[noreturn]] static void host_out_of_memory(const char* what) {
    const long ms = (long)std::chrono::duration_cast<std::chrono::milliseconds>(TestClock::now() - started).count();
    std::printf("  the host's out_of_memory(\"%s\") after %ld ms\n", what, ms);
    stopped = true;
    std::fflush(stdout);
    if (ms != 5000) { std::printf("FAIL: expected 5 s of retries\n"); std::exit(1); }
    std::exit(0);
}
static MkwVkHost fake = {host_log, host_out_of_memory};
static MkwVkHost nohost = {host_log, nullptr};
const MkwVkHost* host = &fake;
static long long fake_left = 100;
static long long commit_left_mb() { return fake_left; }
void logf(const char* fmt, ...) {
    char b[1024];
    std::va_list a;
    va_start(a, fmt);
    std::vsnprintf(b, sizeof b, fmt, a);
    va_end(a);
    if (host) host->log(b);
}
#include "new_handler.inc"
}   // namespace mkwvk

int main(int argc, char** argv) {
    using namespace mkwvk;
    const std::string c = argc > 1 ? argv[1] : "";
    started = TestClock::now();
    if (c == "plenty") {   // (4 GB and more left: not the limit, the std::bad_alloc as before, at once)
        fake_left = 50000;
        try { new_refused(); } catch (const std::bad_alloc&) { std::printf("bad_alloc at once\n"); return 0; }
        std::printf("FAIL: no exception\n");
        return 1;
    }
    if (c == "unknown") {   // (the commit is not known: as plenty)
        fake_left = -1;
        try { new_refused(); } catch (const std::bad_alloc&) { std::printf("bad_alloc at once\n"); return 0; }
        std::printf("FAIL: no exception\n");
        return 1;
    }
    if (c == "limit") {   // (a real refusal: set_new_handler, and 1 PB asked of operator new, which no PC can give)
        std::set_new_handler(new_refused);
        std::printf("asking for 1 PB\n");
        std::fflush(stdout);
        void* volatile p = ::operator new((size_t)1 << 50);
        (void)p;
        std::printf("FAIL: allocated\n");
        return 1;
    }
    if (c == "recovers") {   // (refused twice, then the memory is there: no exception, the host not asked)
        int tries = 0;
        for (; tries < 2; tries++) new_refused();
        std::printf("returned %d times, the host not asked: %s\n", tries, stopped ? "FAIL" : "ok");
        return stopped ? 1 : 0;
    }
    if (c == "oldhost") {   // (a host with no out_of_memory: the exception after 5 s, as before)
        host = &nohost;
        try {
            for (;;) new_refused();
        } catch (const std::bad_alloc&) {
            const long ms = (long)std::chrono::duration_cast<std::chrono::milliseconds>(TestClock::now() - started).count();
            std::printf("bad_alloc after %ld ms\n", ms);
            return ms == 5000 ? 0 : 1;
        }
    }
    if (c == "budget") {   // (a thread's 5 s are counted from its first refusal; one after a pause starts again)
        for (int i = 0; i < 60; i++) new_refused();   // (about 3 s)
        TestClock::sleep_for(std::chrono::milliseconds(400));
        const auto again = TestClock::now();
        for (int i = 0; i < 60; i++) new_refused();   // (about 3 s more: under a new 5 s, but over the first's)
        const long ms = (long)std::chrono::duration_cast<std::chrono::milliseconds>(TestClock::now() - again).count();
        std::printf("3 s of tries after a pause: %ld ms, the host not asked: %s\n", ms, stopped ? "FAIL" : "ok");
        return !stopped && ms == 3000 ? 0 : 1;
    }
    std::printf("unknown case\n");
    return 2;
}
