#pragma once
#include "LoachQuest.h"

namespace LoachQuest {
// One lease per identity. Actor pointers are comparison tokens only, never dereferenced here.
// A save snapshots the empty bottle, never a world position or a lease.
struct Releases {
    std::array<const void*,5> actors{};
    bool Has(int id) const { return State::Bit(id) && actors[id-1]; }
    template<class Availability> bool Acquire(const Availability& q, int id, const void* actor) {
        if (!actor || !State::Bit(id) || !q.Available(id) || Has(id)) return false;
        for (auto current : actors) if (current == actor) return false;
        actors[id-1] = actor;
        return true;
    }
    bool Owns(int id, const void* actor) const { return Has(id) && actors[id-1] == actor; }
    void Drop(const void* actor) {
        for (auto& current : actors) if (current == actor) current = nullptr;
    }
};
inline Releases released;
}
