#include "../gpu/vk/bc_ram_cache.h"

#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <string_view>
#include <vector>

using namespace mkwvk::bc_ram_cache;

struct Entry {
    uint64_t bytes;
    int64_t used_ns;
    uint64_t key;
};

void check(bool condition, const char* message) {
    if (!condition) {
        std::fprintf(stderr, "%s\n", message);
        std::exit(1);
    }
}

int main(int argc, char** argv) {
    if (argc > 1 && std::string_view(argv[1]) == "--bench") {
        std::puts("entries,scan_us,lru_us,checksum");
        for (const uint64_t count : {1024, 4096, 8192}) {
            constexpr uint64_t iterations = 20000, bytes = 64 * 1024;
            using Clock = std::chrono::steady_clock;
            Lru<Entry> cache;
            std::unordered_map<uint64_t, Entry> scan;
            const uint64_t cap = count * bytes;
            const auto entry = [](uint64_t key) { return Entry{bytes, (int64_t)key, key}; };
            for (uint64_t key = 0; key < count; ++key) {
                scan.emplace(key, entry(key));
                check(cache.reserve(bytes, cap) && cache.insert(key, entry(key), cap), "benchmark seeding failed");
            }
            uint64_t scan_sum = 0, lru_sum = 0;
            const auto start = Clock::now();
            for (uint64_t key = count; key < count + iterations; ++key) {
                scan.emplace(key, entry(key));
                auto victim = scan.begin();
                for (auto it = scan.begin(); it != scan.end(); ++it)
                    if (it->second.used_ns < victim->second.used_ns) victim = it;
                scan_sum += victim->first;
                scan.erase(victim);
            }
            const auto middle = Clock::now();
            for (uint64_t key = count; key < count + iterations; ++key) {
                check(cache.reserve(bytes, cap) && cache.insert(key, entry(key), cap), "benchmark insertion failed");
                cache.trim(cap, [&](const Entry& victim) {
                    lru_sum += victim.key;
                    cache.release(victim.bytes);
                });
            }
            const auto end = Clock::now();
            check(scan_sum == lru_sum, "policies returned different victims");
            using Us = std::chrono::duration<double, std::micro>;
            std::printf("%llu,%.4f,%.4f,%llu\n", (unsigned long long)count,
                        Us(middle - start).count() / iterations, Us(end - middle).count() / iterations,
                        (unsigned long long)lru_sum);
        }
        return 0;
    }

    check(configured_bytes(kGiB, 64 * kGiB, true) == 8 * kGiB, "64 GiB host target");
    check(configured_bytes(kGiB, 12 * kGiB, false) == kGiB, "unchanged on other cards");
    check(pressure_cap(8 * kGiB, 0, 24 * kGiB, 24 * kGiB, 4 * kGiB, 3 * kGiB, kGiB) == 8 * kGiB,
          "cap grows with free physical and committed memory");
    check(pressure_cap(8 * kGiB, 3 * kGiB, 2 * kGiB, 16 * kGiB, 4 * kGiB, 3 * kGiB, 8 * kGiB) == kGiB,
          "physical shortage reclaims live entries");
    check(pressure_cap(8 * kGiB, 2 * kGiB, 16 * kGiB, kGiB, 4 * kGiB, 3 * kGiB, 8 * kGiB) == 0,
          "commit shortage can empty the cache");
    check(pressure_cap(8 * kGiB, kGiB, 4 * kGiB + kMiB, 5 * kGiB, 4 * kGiB, 3 * kGiB, kGiB) == kGiB,
          "minor headroom movement does not grow the cache");

    Lru<Entry> cache;
    constexpr uint64_t cap = 16 * kMiB, bytes = kMiB;
    std::vector<uint64_t> retired;
    const auto retire = [&](const Entry& entry) { retired.push_back(entry.key); };
    const auto ready = [](const Entry&) { return true; };
    for (uint64_t key = 0; key < 16; ++key)
        check(cache.reserve(bytes, cap) && cache.insert(key, {bytes, (int64_t)key, key}, cap), "initial insertion");
    check(!cache.use(0, [](const Entry&) { return false; }), "unfinished entry is not used");
    if (auto* entry = cache.use(1, ready)) entry->used_ns = 30;
    check(cache.reserve(bytes, cap) && cache.insert(16, {bytes, 31, 16}, cap), "in-flight replacement");
    cache.trim(cap, retire);
    check(retired == std::vector<uint64_t>{0}, "oldest unused buffer must be retired first");
    check(cache.charged() == cap + bytes, "retired memory stays charged");
    check(cache.reserve(bytes, cap) && cache.insert(17, {bytes, 32, 17}, cap), "second concurrent replacement");
    check(!cache.reserve(bytes, cap), "GPU/IO-pinned retirements stop unbounded allocation");
    cache.trim(cap, retire);
    check(retired == std::vector<uint64_t>({0, 2}), "use moved key 1 to the end of the list");
    cache.release(2 * bytes);
    check(cache.charged() == cap, "destruction releases the budget");
    check(cache.expire(30, retire) == 13 && cache.size() == 3, "idle expiry stops at the touched entry");
    check(cache.use(1, ready) && cache.use(17, ready), "recent entries survive");
    check(!cache.insert(1, {bytes, 33, 1}, cap), "duplicate key is rejected");
    cache.trim(0, retire);
    check(cache.bytes() == 0 && !cache.reserve(bytes, 0), "zero cap drains and refuses allocations");
}
