// Copyright (C) 2026 Sacrappy

#include "../gpu/vk/split_count.h"
#include "../gpu/vk/barrier_counts.h"

#include <cstdio>
#include <thread>
#include <vector>

#define CHECK(name, condition) do { if (!(condition)) { std::fprintf(stderr, "FAIL %s at line %d\n", name, __LINE__); return 1; } } while (0)

mkwvk::SplitCount total, other;

int main() {
    CHECK("starts at 0", (int64_t)total == 0);
    total++;
    total += 41;
    CHECK("one thread", total.get() == 42);
    CHECK("a cache line a slot", sizeof(mkwvk::SplitCount::Slot) == 64 && alignof(mkwvk::SplitCount) == 64);
    // (more threads than slots: those past them share one, and nothing is lost)
    std::vector<std::thread> ts;
    for (int t = 0; t < mkwvk::kSplitSlots + 7; t++)
        ts.emplace_back([] {
            for (int i = 0; i < 100000; i++) total++, other += 2;
        });
    for (auto& t : ts) t.join();
    CHECK("threads: no count lost", total.get() == 42 + (int64_t)(mkwvk::kSplitSlots + 7) * 100000);
    CHECK("another counter apart", other.get() == 2 * (int64_t)(mkwvk::kSplitSlots + 7) * 100000);
    const int64_t as_int = total;
    CHECK("reads as an integer", as_int == total.get());
    mkwvk::BarrierCounts barriers;
    ts.clear();
    for (int t = 0; t < 8; t++)
        ts.emplace_back([&] {
            for (int i = 0; i < 20000; i++) barriers.add(0x12);
            barriers.add(0x97);
            barriers.add(-1);
        });
    int64_t first_count = 0, last_count = 0;
    const auto first = barriers.take(first_count);
    for (auto& t : ts) t.join();
    auto last = barriers.take(last_count);
    for (const auto& [flag, count] : first) last[flag] += count;
    CHECK("barrier report counts each flag exactly once", last[0x12] == 160000 && last[0x97] == 8 && last[-1] == 8);
    CHECK("barrier total is the sum of its flags", first_count + last_count == 160016);
    CHECK("taking a report drains the reported counts", barriers.take(last_count).empty() && last_count == 0);
    std::puts("split_count: ok");
    return 0;
}
