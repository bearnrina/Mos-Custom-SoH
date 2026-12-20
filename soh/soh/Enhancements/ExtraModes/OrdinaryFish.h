#pragma once
// FT1 game-thread rules. No SaveContext layout, reader, writer or global session.
#include <algorithm>
#include <array>
#include <cmath>
#include <string>
#include <cstdint>

namespace OrdinaryFish {
using Weight = uint8_t;
constexpr Weight UnknownSize = 5;
constexpr uint32_t Interval = 3u * 65536u;
enum class Model { Shore, Native, Excluded };

inline Weight Pounds(Model model, bool child, float scale) {
    if (!std::isfinite(scale) || scale <= 0) return 0;
    // En_Fish and the ordinary Hunt companion use gFishSkel at 0.01.
    if (model == Model::Native) return static_cast<Weight>(std::clamp(std::round(scale * 500.f), 1.f, child ? 10.f : 20.f));
    if (model != Model::Shore) return 0;
    const float length = std::clamp(scale / (.00015f * (child ? .73f : 1.f)), 33.f, 40.f);
    return static_cast<Weight>(1 + std::lround((length - 33) * (child ? 9 : 19) / 7));
}

// Route indices remain local to the original arrays. No actor list ordering.
enum class Habitat { Full, Lowered, Fountain, River, Falls, Valley, Field, Castle, Companion };
constexpr unsigned Shore(Habitat h, unsigned index, bool child) {
    unsigned base = 0, count = 0;
    switch (h) {
        case Habitat::Full:      base = 1; count = 30; break;
        case Habitat::Lowered:   base = 31; count = child ? 0 : 7; break;
        case Habitat::Fountain:  base = 38; count = child ? 6 : 10; break;
        case Habitat::River:     base = 48; count = 2; break;
        case Habitat::Falls:     base = 50; count = 1; break;
        case Habitat::Valley:    base = 51; count = child ? 2 : 4; break;
        case Habitat::Field:     base = 55; count = 3; break;
        case Habitat::Castle:    base = 58; count = child ? 1 : 0; break;
        case Habitat::Companion: base = 59; count = child ? 5 : 0; break;
    }
    return index < count ? base + index : 0;
}

// Match authored homes before movement. Restrict to verified layout and normal layers
// in the adapter. Zero means no depletion, including the Domain progression school.
struct School {
    int scene, room, x, y, z;
    unsigned params, first;
};
inline constexpr School Schools[] = {
    {0x57,0,-782,-1483,4233,0x2322,64}, {0x57,0,946,-1557,4343,0x3322,66},
    {0x59,0,-441,-151,2139,0xa322,69}, {0x59,0,-1247,-173,2406,0x5322,79},
    {0x5a,0,1658,-179,-118,0x5322,84},
    {0x3e,10,3006,-137,787,0x5322,89}, {0x3e,10,3010,-207,831,0x5322,94},
    {0x0b,9,2211,-709,-1545,0x8322,99}, {0x0b,9,2395,-894,-1378,0x8322,107}
};
constexpr unsigned Member(int scene, int room, int x, int y, int z, unsigned params, unsigned member) {
    for (auto s : Schools)
        if (scene == s.scene && room == s.room && x == s.x && y == s.y && z == s.z &&
            params == s.params && member < (params >> 12)) return s.first + member;
    return 0;
}
// Door_Ana content byte for the shared room-zero fixed fish. Zero is a real
// site, so an unverified return record must never be treated as a default.
constexpr unsigned Grotto(int room, int x, int y, int z, int params, int verifiedContent) {
    if (room != 0 || x != 95 || y != -60 || z != -314 || params != 1) return 0;
    constexpr int content[] = {0x2c, 0x14, 0x22, 0x03, 0x00, 0x28, 0x57, 0x7a, 0x29};
    for (unsigned i = 0; i < 9; ++i)
        if (verifiedContent == content[i]) return 115 + i;
    return 0;
}
constexpr unsigned Last = 123;

constexpr int LogicalSlot(int physical, bool bonusOwned) {
    if (physical >= 18 && physical <= 21) return physical - 18;
    return physical == 24 && bonusOwned ? 4 : -1;
}
enum class Content { Other, Ordinary, Named };
using Contents = std::array<Content, 5>;
constexpr std::array<Weight, 5> Historical(const Contents& items) {
    std::array<Weight, 5> result{};
    for (unsigned i = 0; i < items.size(); ++i)
        if (items[i] == Content::Ordinary) result[i] = UnknownSize;
    return result;
}

// Pass only the two samples bracketing Environment_AdvanceTime, never frame-to-frame time.
struct ClockStep {
    uint16_t speed, sceneSpeed;
    bool normal, song, scripted, frozen, sync;
    uint16_t Delta(uint16_t before, uint16_t after) const {
        return normal && speed && speed < 400 && speed == sceneSpeed && !song && !scripted && !frozen && !sync
                   ? static_cast<uint16_t>(after - before) : 0;
    }
};

struct Population {
    uint64_t elapsed{};
    std::array<uint64_t, Last + 1> due{};
    bool Available(unsigned id) const { return id && id <= Last && elapsed >= due[id]; }
    bool CanSpawn(unsigned id, bool live, bool safe) const { return safe && !live && Available(id); }
    void Advance(uint16_t ticks) {
        if (elapsed > UINT64_MAX - Interval - ticks) {
            for (auto& d : due) d = d > elapsed ? d - elapsed : 0;
            elapsed = 0;
        }
        elapsed += ticks;
    }
};

// A release is a one-use transfer of weight. It cannot carry a population key.
struct Released {
    uint64_t lifetime{};
    Weight pounds{};
    Released() = default;
    Released(const Released&) = delete;
    Released& operator=(const Released&) = delete;
};
struct Ticket {
    uint64_t lifetime, revision;
    unsigned slot;
};
struct Session {
    Population population{};
    std::array<uint8_t,5> rare{};
    uint8_t sold{};
    std::array<std::string,4> names{};
    std::array<Weight, 5> held{};
    uint64_t lifetime{}, revision{};
    // Use a fresh nonzero binding for each load, copy destination or new file.
    Ticket Begin(unsigned slot) const { return { lifetime, revision, slot }; }
    bool Matches(Ticket t, unsigned actual) const {
        return lifetime && t.lifetime == lifetime && t.revision == revision && t.slot == actual && actual < held.size();
    }
    // Called only for a verified empty -> ordinary fish transition. ID 0 is untracked.
    bool Catch(Ticket t, unsigned actual, bool committed, Weight pounds, unsigned source) {
        if (!committed || !Matches(t, actual) || held[actual] || rare[actual] || !pounds || pounds > 20 ||
            (source && !population.Available(source))) return false;
        held[actual] = pounds;
        if (source) population.due[source] = population.elapsed + Interval;
        ++revision;
        return true;
    }
    bool Remove(Ticket t, unsigned actual, bool committed, Released* drop = nullptr) {
        if (!committed || !Matches(t, actual) || !held[actual] || (drop && drop->pounds)) return false;
        if (drop) {
            drop->lifetime = lifetime;
            drop->pounds = held[actual];
        }
        held[actual] = 0;
        ++revision;
        return true;
    }
    bool Recapture(Ticket t, unsigned actual, bool committed, Released& drop) {
        if (drop.lifetime != lifetime || !Catch(t, actual, committed, drop.pounds, 0)) return false;
        drop.pounds = 0;
        return true;
    }
};
} // namespace OrdinaryFish
