#pragma once
#include "LoachRelease.h"
#include "OrdinaryFish.h"
#include <array>
#include <cstdint>
#include <random>
#include <string_view>

namespace ExceptionalFish {
// Transient game rules only. Regional actor parameters are local to a visit.
enum Id : uint8_t { None, Pearl, Red, Onyx, Goldie };
struct Specimen {
    std::string_view name;
    int scene;
    float adultMultiplier;
    uint8_t red, green, blue;
    constexpr float Scale(bool adultOverworld) const {
        return 33 * .00015f * .73f * (adultOverworld ? adultMultiplier : 3.f);
    }
};
inline constexpr Specimen Roster[] = {
    {"Pearl", 0x59, 15.f, 255, 253, 244}, {"Red", 0x54, 5.f, 248, 115, 54},
    {"Onyx", 0x5a, 15.f, 34, 37, 44}, {"Goldie", 0x51, 3.75f, 210, 176, 112}
};
constexpr unsigned Bit(unsigned id) { return id && id <= Goldie ? 1u << (id - 1) : 0; }
constexpr Id Source(int scene, bool exceptional) {
    if (exceptional) for (unsigned i = Pearl; i <= Goldie; ++i)
        if (Roster[i - 1].scene == scene) return static_cast<Id>(i);
    return None;
}
constexpr int Pounds = 20;
constexpr int Price = 100;
using Slots = std::array<uint8_t, 5>;
constexpr bool Unique(const Slots& slots, unsigned sold) {
    if (sold > 15) return false;
    for (auto id : slots) {
        if (!id) continue;
        if (!Bit(id) || (sold & Bit(id))) return false;
        sold |= Bit(id);
    }
    return true;
}
constexpr bool Available(unsigned id, const Slots& slots, unsigned sold, unsigned released) {
    if (!Bit(id) || released > 15 || (sold & released) || !Unique(slots, sold | released)) return false;
    for (auto held : slots) if (held == id) return false;
    return !((sold | released) & Bit(id));
}
// Reuse LH4-A's one-actor lease in a distinct namespace. Only the game thread
// owns this object. Reset on scene retirement and on every file binding.
struct Encounter {
    LoachQuest::Releases releases{};
    uint64_t generation{};
    struct Free {
        const Slots& slots;
        unsigned sold;
        bool Available(int id) const { return ExceptionalFish::Available(id,slots,sold,0); }
    };
    void Reset() { releases={}; ++generation; }
    bool Register(const Slots& slots, unsigned sold, unsigned id, const void* actor) {
        if (!Bit(id) || !releases.Acquire(Free{slots,sold},id,actor)) return false;
        ++generation;
        return true;
    }
    void Retire(const void* actor) { releases.Drop(actor); ++generation; }
    bool SourceAllowed(const Slots& slots, unsigned sold, unsigned id) const {
        return Available(id,slots,sold,0) && !releases.Has(id);
    }
    struct Offer {
        OrdinaryFish::Ticket ticket;
        uint64_t generation;
        unsigned id;
        const void* actor;
        bool released;
    };
    bool CanTake(const Offer& o, const OrdinaryFish::Session& fish, const Slots& slots, unsigned sold,
                 unsigned actual, const void* current, bool child, bool empty, bool reachable) const {
        if (!child || !empty || !reachable || !current || current!=o.actor || generation!=o.generation ||
            !fish.Matches(o.ticket,actual) || slots[actual] || fish.held[actual] ||
            !Available(o.id,slots,sold,0)) return false;
        return o.released ? releases.Owns(o.id,current) : !releases.Has(o.id);
    }
};
constexpr bool ValidName(std::string_view text) {
    if (text.empty() || text.size() > 8 || text.front() == ' ' || text.back() == ' ') return false;
    bool visible = false;
    for (unsigned char c : text) {
        if ((c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z') || (c >= '0' && c <= '9')) visible = true;
        else if (c != ' ' && c != '-') return false;
    }
    return visible;
}
// The File Select alphanumeric page has five rows of 13. Filter the period
// and translate by key position, so font glyph indices never enter messages.
struct Entry {
    std::array<char,8> buffer{};
    unsigned used{};
    static constexpr std::string_view keys="ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz1234567890.- ";
    bool Type(unsigned index) {
        if (index>=keys.size() || keys[index]=='.' || used==buffer.size()) return false;
        buffer[used++]=keys[index];
        return true;
    }
    void Backspace() { if (used) buffer[--used]=0; }
    std::string_view Value() const { return {buffer.data(),used}; }
    bool Acceptable() const { return ValidName(Value()); }
};
// One instance per genuine Pond load. Pass an independent random engine, never the game's RNG.
class Visit {
    Id chosen = None;
    bool drawn = false;
  public:
    template<class Engine> Id Select(unsigned sold, Engine& engine) {
        if (drawn) return chosen;
        drawn = true;
        if (!sold || sold > 15) return None;
        Id pool[4];
        int n = 0;
        for (unsigned id = Pearl; id <= Goldie; ++id)
            if (sold & Bit(id)) pool[n++] = static_cast<Id>(id);
        chosen = pool[std::uniform_int_distribution<int>(0, n - 1)(engine)];
        return chosen;
    }
};
}
