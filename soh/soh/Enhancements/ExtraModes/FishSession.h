#pragma once
#include "OrdinaryFish.h"
namespace OrdinaryFish {
inline Session live{};
inline int boundFile = -1;
inline bool writing = false;
inline uint64_t bindings = 0;
inline uint64_t requested = 0;
inline std::array<uint64_t,3> published{};
inline void Bind(int file, Session next = {}) {
    boundFile = file;
    next.lifetime = ++bindings;
    live = next;
    writing = false;
}
struct Snapshot {
    Session state{};
    uint64_t order{};
};
inline void Reconcile(const Contents& items) {
    for (unsigned i=0; i<items.size(); ++i) {
        Weight value = items[i]==Content::Ordinary && !live.rare[i] ? (live.held[i] ? live.held[i] : UnknownSize) : 0;
        if (value != live.held[i]) {
            live.held[i]=value;
            ++live.revision;
        }
    }
}
}
