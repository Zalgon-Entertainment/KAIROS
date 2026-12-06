// Count the replay's NVN barriers outside the shared lock for the defined flag bits.
#pragma once

#include "split_count.h"
#include <array>
#include <map>
#include <mutex>

namespace mkwvk {

class BarrierCounts {
    static constexpr uint32_t kFlags = 256;
    struct alignas(64) Slot {
        std::array<std::atomic<int64_t>, kFlags> counts{};
    };
    Slot slots[kSplitSlots];
    std::mutex extra_mu;
    std::map<int32_t, int64_t> extra;   // (keep unknown flag values in diagnostics)

public:
    void add(int32_t bits) {
        if (uint32_t(bits) < kFlags) {
            slots[split_slot()].counts[uint32_t(bits)].fetch_add(1, std::memory_order_relaxed);
        } else {
            std::lock_guard lk(extra_mu);
            ++extra[bits];
        }
    }

    std::map<int32_t, int64_t> take(int64_t& total) {
        std::map<int32_t, int64_t> out;
        {
            std::lock_guard lk(extra_mu);
            out.swap(extra);
        }
        for (uint32_t bits = 0; bits < kFlags; ++bits) {
            int64_t count = 0;
            for (auto& s : slots) {
                auto& slot = s.counts[bits];
                if (slot.load(std::memory_order_relaxed)) count += slot.exchange(0, std::memory_order_relaxed);
            }
            if (count) out.emplace(int32_t(bits), count);
        }
        total = 0;
        for (const auto& entry : out) total += entry.second;
        return out;
    }
};

} // namespace mkwvk
