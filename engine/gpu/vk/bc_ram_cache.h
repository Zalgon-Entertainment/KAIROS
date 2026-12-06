#pragma once

#include <algorithm>
#include <cstdint>
#include <iterator>
#include <list>
#include <unordered_map>

namespace mkwvk::bc_ram_cache {

constexpr uint64_t kMiB = 1ull << 20;
constexpr uint64_t kGiB = 1ull << 30;

inline uint64_t configured_bytes(uint64_t default_bytes, uint64_t installed, bool constrained_vram) {
    if (!constrained_vram) return default_bytes;
    return std::max(default_bytes, std::min(installed / 8, 8 * kGiB));
}

/// Reserve room for the rest of the process and keep half the remaining headroom available to the system.
/// Below either reserve, return up to the entire live BC cache to relieve its shortfall.
inline uint64_t pressure_cap(uint64_t maximum, uint64_t live, uint64_t physical, uint64_t commit,
                             uint64_t physical_reserve, uint64_t commit_reserve, uint64_t previous) {
    const uint64_t shortfall = std::max(physical_reserve - std::min(physical, physical_reserve),
                                        commit_reserve - std::min(commit, commit_reserve));
    if (shortfall) return std::min(maximum, live - std::min(live, shortfall));
    const uint64_t free = std::min(physical - physical_reserve, commit - commit_reserve);
    const uint64_t kept = std::min(live, maximum);
    const uint64_t next = kept + std::min(maximum - kept, free / 2);
    // Small increases are ignored. Contractions apply instantly.
    return next > previous && next - previous < 64 * kMiB ? previous : next;
}

/// Entries have a byte count and last-use time. Access is serialized by the caller.
/// Reservations remain charged until destruction, including GPU- or disk-pinned retired entries.
template<class Entry>
class Lru {
    struct Node { uint64_t key; Entry entry; };
    using Age = std::list<Node>;
    Age age_;
    std::unordered_map<uint64_t, typename Age::iterator> index_;
    uint64_t live_ = 0, charged_ = 0;

    template<class Retire>
    void retire_front(Retire& retire) {
        const Node& node = age_.front();
        retire(node.entry);
        live_ -= node.entry.bytes;
        index_.erase(node.key);
        age_.pop_front();
    }

public:
    uint64_t bytes() const { return live_; }
    uint64_t charged() const { return charged_; }
    std::size_t size() const { return index_.size(); }

    bool reserve(uint64_t bytes, uint64_t cap) {
        // The extra room lets a replacement be uploaded while its victim is still referenced.
        const uint64_t slack = std::min(cap / 8, 256 * kMiB);
        if (!bytes || bytes > cap || charged_ > cap - bytes + slack) return false;
        charged_ += bytes;
        return true;
    }

    void release(uint64_t bytes) { charged_ -= bytes; }

    bool insert(uint64_t key, const Entry& entry, uint64_t cap) {
        if (entry.bytes > cap || index_.contains(key)) return false;
        age_.push_back({key, entry});
        try {
            index_.emplace(key, std::prev(age_.end()));
        } catch (...) {
            age_.pop_back();
            throw;
        }
        live_ += entry.bytes;
        return true;
    }

    template<class Ready>
    Entry* use(uint64_t key, Ready ready) {
        const auto found = index_.find(key);
        if (found == index_.end() || !ready(found->second->entry)) return nullptr;
        auto& entry = found->second->entry;
        age_.splice(age_.end(), age_, found->second);
        return &entry;
    }

    template<class Retire>
    void trim(uint64_t cap, Retire retire) {
        while (live_ > cap) retire_front(retire);
    }

    template<class Retire>
    std::size_t expire(int64_t cutoff, Retire retire) {
        std::size_t expired = 0;
        while (!age_.empty() && age_.front().entry.used_ns < cutoff) {
            retire_front(retire);
            ++expired;
        }
        return expired;
    }
};

}  // namespace mkwvk::bc_ram_cache
