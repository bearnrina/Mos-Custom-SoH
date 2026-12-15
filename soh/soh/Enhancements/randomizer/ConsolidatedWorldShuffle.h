#pragma once

#include "GlobalWorldShuffle.h"

#include <algorithm>
#include <array>
#include <cstdint>
#include <random>

namespace ConsolidatedWorld {
enum Area : uint8_t {
    Field, Kokiri, Bridge, Woods, Goron, River, Meadow, Lake, Valley, MarketEntrance,
    Kakariko, Ranch, Domain, Fortress, Wasteland, Colossus, Market, Castle, Temple,
    Graveyard, Trail, Crater, Fountain, AreaCount
};

constexpr std::array<Area, 2 * GLOBAL_WORLD_MANIFEST_SIZE> owners{
    Kokiri, Bridge, Kokiri, Woods, Woods, Goron, Woods, River, Woods, Meadow, Bridge, Field,
    Field, Lake, Field, Valley, Field, MarketEntrance, Field, Kakariko, Field, River, Field, Ranch,
    Lake, Domain, Valley, Fortress, Fortress, Wasteland, Wasteland, Colossus, MarketEntrance, Market,
    Market, Castle, Market, Temple, Kakariko, Graveyard, Kakariko, Trail, Trail, Goron,
    Goron, Crater, Trail, Crater, River, Domain, Domain, Fountain,
};
constexpr std::array<int, 6> fieldPorts{11, 12, 14, 16, 18, 20};
constexpr int ranchPair = GLOBAL_PAIR_ENTR_LON_LON_RANCH_ENTRANCE;
constexpr int kokiriBridgePair = GLOBAL_PAIR_ENTR_LOST_WOODS_BRIDGE_EAST_EXIT;
constexpr int mountainPort = 18;
constexpr int desertPort = 14;
constexpr int unassigned = -1;
constexpr int portCount = static_cast<int>(owners.size());
using Map = std::array<uint8_t, GLOBAL_WORLD_MANIFEST_SIZE>;
using Matching = std::array<int, owners.size()>;
using Graph = std::array<uint32_t, AreaCount>;
static_assert(AreaCount < 32);

constexpr bool IsDeadEnd(Area a) {
    return a == Ranch || a == Lake || a == Graveyard || a == Meadow || a == Fountain ||
           a == Colossus || a == Castle || a == Temple;
}

constexpr bool RanchEligible(Area a) {
    return a == Ranch || a == Lake || a == Graveyard || a == Castle || a == Temple;
}

constexpr bool AreAreas(Area a, Area b, Area first, Area second) {
    return (a == first && b == second) || (a == second && b == first);
}

inline bool RequiresVanilla(int pair) {
    return pair == kokiriBridgePair || GlobalWorldPair_RequiresVanilla(pair);
}

inline bool Eligible(int a, int b) {
    if (((a ^ b) & 1) == 0) return false;
    if (RequiresVanilla(a / 2) || RequiresVanilla(b / 2)) return (a ^ b) == 1;
    const auto first = owners[a], second = owners[b];
    if (first == second || (IsDeadEnd(first) && IsDeadEnd(second))) return false;
    if (a == 2 * ranchPair) return RanchEligible(second);
    if (b == 2 * ranchPair) return RanchEligible(first);
    if ((first == Field && IsDeadEnd(second)) || (second == Field && IsDeadEnd(first))) return false;
    if (AreAreas(first, second, Bridge, Woods)) return false;
    if (first == Meadow || second == Meadow) {
        const auto other = first == Meadow ? second : first;
        return other == Woods || other == Kokiri;
    }
    if (first == Castle || second == Castle) return first == Market || second == Market;
    return true;
}

constexpr uint32_t Bit(Area a) { return uint32_t{1} << a; }

inline bool Linked(const Graph& graph, Area a, Area b) {
    return (graph[a] & Bit(b)) != 0;
}

inline std::array<int, AreaCount> Distances(const Graph& graph, Area start, bool excludeField) {
    std::array<int, AreaCount> distances{};
    distances.fill(AreaCount);
    std::array<Area, AreaCount> queue{};
    int size = 1;
    queue[0] = start;
    distances[start] = 0;
    for (int i = 0; i < size; ++i) {
        for (int neighbor = 0; neighbor < AreaCount; ++neighbor) {
            const auto area = static_cast<Area>(neighbor);
            if ((!excludeField || area != Field) && distances[area] == AreaCount && Linked(graph, queue[i], area)) {
                distances[area] = distances[queue[i]] + 1;
                queue[size++] = area;
            }
        }
    }
    return distances;
}

inline bool Validate(const uint8_t* assignment, int* preference = nullptr) {
    if (!GlobalWorldAssignments_Valid(assignment)) return false;
    Matching partners{};
    Graph graph{};
    int vanilla = 0;
    for (int i = 0; i < GLOBAL_WORLD_MANIFEST_SIZE; ++i) {
        const int from = 2 * i, to = 2 * assignment[i] + 1;
        if (!Eligible(from, to)) return false;
        partners[from] = to;
        partners[to] = from;
        if (GlobalWorldPair_RequiresVanilla(i)) continue;
        graph[owners[from]] |= Bit(owners[to]);
        graph[owners[to]] |= Bit(owners[from]);
        vanilla += i == assignment[i];
    }
    if (!Linked(graph, Trail, Crater) || !Linked(graph, Valley, Fortress) ||
        !Linked(graph, Wasteland, Colossus) || !Linked(graph, MarketEntrance, Market) ||
        !Linked(graph, Kokiri, Woods) || !Linked(graph, River, Domain) ||
        (!Linked(graph, River, Fountain) && !Linked(graph, Domain, Fountain))) return false;
    const auto distances = Distances(graph, Field, false);
    int score = 0;
    for (int distance : distances) {
        if (distance == AreaCount) return false;
        score += distance;
    }
    std::array<int, AreaCount> approved{}, other{};
    approved.fill(AreaCount);
    other.fill(AreaCount);
    uint32_t mouths = 0;
    int repeatedMouths = 0;
    for (int port : fieldPorts) {
        const auto destination = owners[partners[port]];
        repeatedMouths += (mouths & Bit(destination)) != 0;
        mouths |= Bit(destination);
        const auto branch = Distances(graph, destination, true);
        auto& nearest = port == mountainPort || port == desertPort ? approved : other;
        for (auto area : {Goron, Valley, Fortress}) nearest[area] = std::min(nearest[area], branch[area]);
    }
    for (auto area : {Goron, Valley, Fortress}) {
        if (approved[area] >= other[area]) return false;
    }
    if (preference) *preference = score * 100 + vanilla * 81 + repeatedMouths * 345;
    return true;
}

class Planner {
  public:
    explicit Planner(uint32_t seed) : rng(seed ^ 0x99B83AD1u) {
        for (int i = 0; i < portCount; ++i) order[i] = i;
        for (int i = 0; i < portCount; ++i) {
            for (int j = 0; j < portCount; ++j) {
                if (Eligible(i, j)) allowed[i] |= uint64_t{1} << j;
            }
        }
    }

    bool Propose(Map& map) {
        Matching partners{};
        partners.fill(unassigned);
        uint64_t free = (uint64_t{1} << owners.size()) - 1;
        const auto connect = [&](int a, int b) {
            partners[a] = b;
            partners[b] = a;
            free &= ~((uint64_t{1} << a) | (uint64_t{1} << b));
        };
        for (int i = 0; i < GLOBAL_WORLD_MANIFEST_SIZE; ++i) {
            if (RequiresVanilla(i)) connect(2 * i, 2 * i + 1);
        }
        Shuffle();
        int ranchDestination = unassigned;
        for (int port : order) {
            if (partners[port] == unassigned && Eligible(2 * ranchPair, port)) {
                ranchDestination = port;
                connect(2 * ranchPair, port);
                break;
            }
        }
        if (ranchDestination == unassigned) return false;
        const auto reserve = [&](Area a, Area b) {
            Shuffle();
            for (int i : order) {
                if (owners[i] != a || partners[i] != unassigned) continue;
                for (int j : order) {
                    if (owners[j] == b && partners[j] == unassigned && Eligible(i, j)) {
                        connect(i, j);
                        return true;
                    }
                }
            }
            return false;
        };
        const auto zoraCenter = Choose(2) == 0 ? River : Domain;
        if (!reserve(Kokiri, Woods) || !reserve(River, Domain) || !reserve(zoraCenter, Fountain) ||
            !reserve(Trail, Crater) || !reserve(Valley, Fortress) || !reserve(Wasteland, Colossus) ||
            !reserve(MarketEntrance, Market) || (owners[ranchDestination] != Castle && !reserve(Market, Castle))) {
            return false;
        }
        Shuffle();
        while (free) {
            int source = unassigned;
            int minimum = portCount;
            uint64_t options = 0;
            for (int port : order) {
                if (partners[port] != unassigned) continue;
                const auto choices = free & allowed[port];
                int count = 0;
                for (auto cursor = choices; cursor; cursor &= cursor - 1) ++count;
                if (!count) return false;
                if (count < minimum) {
                    minimum = count;
                    source = port;
                    options = choices;
                    if (count == 1) break;
                }
            }
            int choice = Choose(minimum);
            for (int port : order) {
                if ((options & (uint64_t{1} << port)) && choice-- == 0) {
                    connect(source, port);
                    break;
                }
            }
        }
        for (int i = 0; i < GLOBAL_WORLD_MANIFEST_SIZE; ++i) map[i] = static_cast<uint8_t>(partners[2 * i] / 2);
        return true;
    }

  private:
    int Choose(int count) { return static_cast<int>((uint64_t{rng()} * count) >> 32); }
    void Shuffle() {
        for (int i = static_cast<int>(order.size()) - 1; i > 0; --i) std::swap(order[i], order[Choose(i + 1)]);
    }

    std::mt19937 rng;
    std::array<int, owners.size()> order{};
    std::array<uint64_t, owners.size()> allowed{};
};
}



