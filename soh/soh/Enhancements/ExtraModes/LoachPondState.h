#pragma once
#include "LoachNames.h"
#include "LoachRules.h"
#include <atomic>

namespace LoachQuest {
// A failed save leaves live.state advanced for retry. Only the full writer and validated loads
// publish a mask. The writer can run on a worker thread and must never consult the live session.
inline std::atomic<Byte> published[3]{};
inline void PublishPond(int file, Byte mask) {
    if (file >= 0 && file < 3) published[file].store(mask);
}
// Rank within the full pair, even if only the second identity has been delivered.
inline int PondSlot(const State& state, int id) {
    const auto ids = NamedIds(state);
    return id == ids[1] || id == ids[3];
}
inline int PondMask(const State& state, int file, bool frozen, int time) {
    if (!frozen || !state.active || state.rule != 1 || file < 0 || file >= 3) return 0;
    int eligible = published[file].load() & state.delivered;
    int mask = 0;
    for (int id : NamedIds(state)) {
        if ((eligible & State::Bit(id)) && LH2::Open(static_cast<LH2::Window>(state.windows[id - 1]), time))
            mask |= State::Bit(id);
    }
    return mask;
}
}
