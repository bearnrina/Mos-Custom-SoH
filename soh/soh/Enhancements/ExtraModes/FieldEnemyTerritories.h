#pragma once

#include <array>
#include <cstdint>

namespace FieldEnemyTerritories {

enum class Territory { Desert, Mountain, ForestCastleRanch, Lake };
enum class Enemy { Stalchild, Leever, BabyDodongo, Poe, Wolfos, Rare };

enum class RareEnemy { PurpleLeever, Dodongo, Stalfos, SkullKid, WhiteWolfos, IceKeese };
enum class AdultRareEnemy { Assassin, Dinolfos, IronKnuckle, QueenGohma, PhantomGanon, DarkLink };

inline constexpr std::array adultRareRoster{
    AdultRareEnemy::Assassin, AdultRareEnemy::Dinolfos, AdultRareEnemy::IronKnuckle,
    AdultRareEnemy::QueenGohma, AdultRareEnemy::PhantomGanon, AdultRareEnemy::DarkLink,
};

// Stalfos and WhiteWolfos are the Castle and Ranch territory keys.
constexpr AdultRareEnemy PickAdultRare(RareEnemy location, bool revisedRoster) {
    if (revisedRoster) {
        if (location == RareEnemy::Stalfos) return AdultRareEnemy::PhantomGanon;
        if (location == RareEnemy::WhiteWolfos) return AdultRareEnemy::IronKnuckle;
    }
    return adultRareRoster[static_cast<unsigned>(location)];
}

struct Ambush {
    std::int16_t x;
    std::int16_t y;
    std::int16_t z;
};

// Adult Poe markers serve both native variants. These ambushes sit away from their activation squares.
// Adult Link's standing scale is approximately 68 units. A 105-unit pass
// is about eight feet in gameplay terms. Keep space for the native rise.
inline constexpr float adultDayAmbushRadius = 105.0f;
inline constexpr float adultDayAmbushEmergenceClearance = 40.0f;
inline constexpr std::array adultDayAmbushes{
    Ambush{-4890, -300, 1829}, Ambush{-3840, -300, 3720}, Ambush{207, 0, 2492},
    Ambush{3384, -17, 1396}, Ambush{-121, -500, 11581}, Ambush{296, -500, 12938},
    Ambush{-6592, -500, 7460}, Ambush{-6471, -500, 8682},
    Ambush{-400, 100, 6850}, Ambush{-100, -500, 10450},
};

inline constexpr std::array nativePoeMarkers{
    Ambush{-5215, -273, 1504}, Ambush{-1933, 104, 5455}, Ambush{-118, 27, 2167},
    Ambush{3709, 164, 1721}, Ambush{1361, 421, 5869}, Ambush{679, -118, 8268},
    Ambush{-446, -417, 11256}, Ambush{-29, -473, 12613}, Ambush{-6267, -473, 7135},
    Ambush{-6146, -473, 9007},
};

struct Entrance {
    int x;
    int z;
    Territory territory;
    RareEnemy rare;
};

// Stock Field endpoints. Castle, Kokiri and Ranch share one probability row.
inline constexpr std::array entrances{
    Entrance{-9645, 6850, Territory::Desert, RareEnemy::PurpleLeever},
    Entrance{3759, 232, Territory::Mountain, RareEnemy::Dodongo},
    Entrance{-10, 1324, Territory::ForestCastleRanch, RareEnemy::Stalfos},
    Entrance{5137, 8467, Territory::ForestCastleRanch, RareEnemy::SkullKid},
    Entrance{-1850, 5956, Territory::ForestCastleRanch, RareEnemy::WhiteWolfos},
    Entrance{-5890, 15636, Territory::Lake, RareEnemy::IceKeese},
};

inline constexpr std::array<std::array<unsigned, 5>, 4> weights{{
    {{25, 60, 5, 5, 5}},
    {{25, 5, 60, 5, 5}},
    {{70, 5, 5, 10, 10}},
    {{25, 5, 5, 60, 5}},
}};

constexpr Entrance ClosestEntrance(std::int16_t x, std::int16_t z) {
    std::int64_t nearest = INT64_MAX;
    auto choice = entrances.front();
    for (auto entrance : entrances) {
        const std::int64_t dx = x - entrance.x;
        const std::int64_t dz = z - entrance.z;
        const auto distance = dx * dx + dz * dz;
        if (distance < nearest) {
            nearest = distance;
            choice = entrance;
        }
    }
    return choice;
}

constexpr Territory Classify(std::int16_t x, std::int16_t z) {
    return ClosestEntrance(x, z).territory;
}

inline constexpr std::array<std::array<unsigned, 6>, 4> rareWeights{{
    {{25, 59, 5, 5, 5, 1}},
    {{25, 5, 59, 5, 5, 1}},
    {{69, 5, 5, 10, 10, 1}},
    {{25, 5, 5, 59, 5, 1}},
}};

constexpr Enemy PickRareRules(Territory territory, unsigned roll) {
    const auto& row = rareWeights[static_cast<unsigned>(territory)];
    for (unsigned i = 0; i < row.size(); ++i) {
        if (roll < row[i]) return static_cast<Enemy>(i);
        roll -= row[i];
    }
    return Enemy::Stalchild;
}

constexpr Enemy Pick(Territory territory, unsigned roll) {
    const auto& row = weights[static_cast<unsigned>(territory)];
    for (unsigned i = 0; i < row.size(); ++i) {
        if (roll < row[i]) return static_cast<Enemy>(i);
        roll -= row[i];
    }
    return Enemy::Stalchild;
}

constexpr unsigned Roll(std::uint32_t seed, bool mq, std::uint32_t ordinal) {
    // Independent Rules 67 stream. Rejection eliminates modulo bias.
    std::uint64_t state = 0xb517f7372e746a67ULL ^
                          (static_cast<std::uint64_t>(seed) << 32) ^ ordinal ^
                          (mq ? 0x391736bd0c3025caULL : 0);
    for (;;) {
        std::uint64_t bits = (state += 0x9e3779b97f4a7c15ULL);
        bits = (bits ^ (bits >> 30)) * 0xbf58476d1ce4e5b9ULL;
        bits = (bits ^ (bits >> 27)) * 0x94d049bb133111ebULL;
        bits ^= bits >> 31;
        if (bits >= 16) return static_cast<unsigned>(bits % 100);
    }
}

constexpr bool IsAdultRareDraw(std::uint32_t seed, bool mq, std::uint32_t ordinal) {
    return Roll(seed ^ 0xC82DF48Bu, mq, ordinal) == 99;
}

// Rounded using the native CLOCK_TIME representation.
constexpr unsigned RareChance(std::uint16_t time) {
    if (time < 10923 || time >= 54613) return 1;
    if (time < 21845 || time >= 43691) return 5;
    return 0;
}

constexpr Enemy PickTimed(Territory territory, unsigned roll, unsigned chance) {
    auto row = weights[static_cast<unsigned>(territory)];
    constexpr std::array<unsigned, 4> dominant{1, 2, 0, 3};
    row[dominant[static_cast<unsigned>(territory)]] -= chance;
    for (unsigned i = 0; i < row.size(); ++i) {
        if (roll < row[i]) return static_cast<Enemy>(i);
        roll -= row[i];
    }
    return Enemy::Rare;
}

}
