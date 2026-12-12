// Admission and retention for write-back shadows on a discrete GPU with a small VRAM budget.
#pragma once

#include <algorithm>
#include <cstdint>

namespace mkwvk::wb_shadow_budget {

inline constexpr uint64_t kMiB = 1ull << 20;

enum class Admission { Deny, Normal, ExistingBlock };

inline bool within(uint64_t current, uint64_t more, uint64_t limit) {
    return current <= limit && more <= limit - current;
}

inline bool pressure_room(uint64_t used, uint64_t allowed, uint64_t block_free, uint64_t more) {
    if (!allowed || used >= allowed || allowed - used < std::max(64 * kMiB, allowed / 50)) return false;
    const uint64_t live = used - std::min(used, block_free);
    return within(live, more, allowed / 100 * 94);
}

inline uint64_t pressure_limit(uint64_t used, uint64_t allowed, uint64_t block_free, uint64_t cap, bool compact_device) {
    if (!compact_device || !pressure_room(used, allowed, block_free, 0)) return 0;
    return std::min({cap, 128 * kMiB, allowed / 40});
}

inline Admission admit(uint64_t used, uint64_t allowed, uint64_t block_free, uint64_t current,
                       uint64_t bytes, uint64_t cap, bool compact_device) {
    if (!bytes || !within(current, bytes, cap)) return Admission::Deny;
    if (!allowed || within(used, bytes, allowed / 100 * 85)) return Admission::Normal;
    const uint64_t limit = pressure_limit(used, allowed, block_free, cap, compact_device);
    return bytes <= block_free && within(current, bytes, limit) && pressure_room(used, allowed, block_free, bytes)
        ? Admission::ExistingBlock : Admission::Deny;
}

} // namespace mkwvk::wb_shadow_budget
