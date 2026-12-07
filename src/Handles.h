#pragma once
#include <cstdint>
#include <optional>
#include <unordered_map>

// AudioUtil IDs and Sound.Play IDs are unrelated. Never pass one to the other's API.
// Negative tokens are private to this adapter; vanilla's failure value -1 is excluded.
class Handles {
public:
    static constexpr std::int32_t first = -1073741824;
    static constexpr std::int32_t limit = -1342177280;
    // Intentional skips still receive Exhaustion's unconditional volume call.
    // Reserve an unallocated token so only our skips become harmless no-ops;
    // vanilla -1 and other mods' IDs must continue to the original functions.
    static constexpr std::int32_t skipped = limit;
    bool owns(std::int32_t token) const { return token == skipped || (token <= first && token > limit); }
    std::optional<std::int32_t> add(std::int32_t handle) {
        if (handle <= 0 || next <= limit) return {};
        const auto token = next--;
        entries.emplace(token, handle);
        return token;
    }
    std::int32_t get(std::int32_t token) const {
        auto it = entries.find(token);
        return it == entries.end() ? 0 : it->second;
    }
    template<class Alive> void prune(Alive alive) {
        for (auto it = entries.begin(); it != entries.end();) {
            if (!alive(it->second)) it = entries.erase(it); else ++it;
        }
    }
    void clear() { entries.clear(); } // do not reuse tokens during this process
private:
    std::int32_t next{first};
    std::unordered_map<std::int32_t, std::int32_t> entries;
};
