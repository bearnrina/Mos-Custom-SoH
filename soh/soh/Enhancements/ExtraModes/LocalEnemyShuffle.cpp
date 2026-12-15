#include "LocalEnemyShuffle.h"

#include <algorithm>
#include <unordered_map>
#include <string_view>
#include <tuple>
#include <utility>

#include "soh/resource/type/Scene.h"
#include "soh/resource/type/scenecommand/SetActorList.h"
#include "soh/resource/type/scenecommand/SetAlternateHeaders.h"
#include "z64scene_enum.h"
#include "z64actor_enum.h"

namespace LocalEnemyShuffle {
namespace {
bool Same(const OriginalSpawn& a, const OriginalSpawn& b) {
    return a.actorId == b.actorId && a.params == b.params && a.position == b.position && a.rotation == b.rotation;
}

bool Same(const RoomKey& a, const RoomKey& b) {
    return a.rules == b.rules && a.masterQuest == b.masterQuest && a.scene == b.scene && a.room == b.room &&
           a.roomResource == b.roomResource && a.headerResource == b.headerResource && a.actorCommand == b.actorCommand;
}

bool ValidPath(const std::string& path) {
    return !path.empty() && path.size() <= UINT32_MAX && path.find('\0') == std::string::npos;
}

bool ValidKey(const RoomKey& key) {
    return key.rules == RulesVersion && key.scene >= 0 && key.room >= 0 &&
           ValidPath(key.roomResource) && ValidPath(key.headerResource);
}

// FNV-1a-64. Unsigned arithmetic wraps modulo 2^64. No native struct/padding bytes.
struct Encoding {
    uint64_t hash = UINT64_C(0xcbf29ce484222325);
    constexpr void Byte(uint8_t byte) {
        hash = (hash ^ byte) * UINT64_C(0x100000001b3);
    }
    constexpr void Integer(uint64_t value, unsigned bytes) {
        for (unsigned i = 0; i < bytes; ++i) {
            Byte(static_cast<uint8_t>(value >> (8 * i)));
        }
    }
    void String(const std::string& value) {
        Integer(value.size(), 4);
        for (unsigned char byte : value) Byte(byte);
    }
};

uint64_t Seed(const RoomKey& key, uint32_t seed) {
    Encoding e;
    // Fixed ASCII domain, no NUL and no string-length prefix for this constant.
    for (unsigned char byte : std::string("SoH.LocalEnemy.Room")) e.Byte(byte);
    e.Integer(key.rules, 4);
    e.Integer(seed, 4);
    e.Integer(key.masterQuest ? 1 : 0, 1);
    e.Integer(static_cast<uint16_t>(key.scene), 2);
    e.Integer(static_cast<uint16_t>(key.room), 2);
    e.String(key.roomResource);
    e.String(key.headerResource);
    e.Integer(key.actorCommand, 4);
    return e.hash;
}

struct Random {
    uint64_t state;
    constexpr uint64_t Next() {
        uint64_t z = (state += UINT64_C(0x9e3779b97f4a7c15));
        z = (z ^ (z >> 30)) * UINT64_C(0xbf58476d1ce4e5b9);
        z = (z ^ (z >> 27)) * UINT64_C(0x94d049bb133111eb);
        return z ^ (z >> 31);
    }
    // Uniform [0,bound), bound>0. Reject low remainder region before modulo.
    constexpr uint64_t Bounded(uint64_t bound) {
        const uint64_t threshold = (uint64_t{0} - bound) % bound;
        for (;;) {
            const uint64_t value = Next();
            if (value >= threshold) return value % bound;
        }
    }
};

constexpr bool PrimitiveVectors() {
    Encoding empty;
    if (empty.hash != UINT64_C(0xcbf29ce484222325)) return false;
    empty.Byte('a');
    if (empty.hash != UINT64_C(0xaf63dc4c8601ec8c)) return false;
    Random r{0};
    if (r.Next() != UINT64_C(0xe220a8397b1dcdaf)) return false;
    if (r.Next() != UINT64_C(0x6e789e6aa1b965f4)) return false;
    Random bounded{0};
    return bounded.Bounded(2) == 1 && bounded.Bounded(2) == 0;
}
static_assert(PrimitiveVectors(), "Rules-1 RNG/encoding primitive contract");

struct ActiveList {
    const SOH::SetActorList* list = nullptr;
    std::string header;
    uint32_t command = 0;
};

// Mirrors z_scene_otr.cpp command order, END, alternate selection and layer-3
// fallback. An alternate terminates its parent's remaining command processing.
// The last executed actor-list command wins, including a list preceding an alt.
bool Resolve(SOH::Scene& header, uint32_t layer, ActiveList& active,
             std::vector<const SOH::Scene*>& ancestors) {
    if (ancestors.size() >= 16 || !header.GetInitData() || !ValidPath(header.GetInitData()->Path)) return false;
    for (const auto* ancestor : ancestors) if (ancestor == &header) return false;
    ancestors.push_back(&header);
    bool valid = true;
    for (size_t i = 0; i < header.commands.size(); ++i) {
        const auto& command = header.commands[i];
        if (!command) continue; // The port skips null commands too.
        const auto id = command->cmdId;
        if (id == SOH::SceneCommandID::EndMarker) break;
        if (static_cast<uint8_t>(id) > 0x19) { valid = false; break; }
        if (id == SOH::SceneCommandID::SetActorList) {
            const auto* list = dynamic_cast<const SOH::SetActorList*>(command.get());
            if (!list || i > UINT32_MAX || list->numActors != list->actorList.size()) { valid = false; break; }
            active = {list, header.GetInitData()->Path, static_cast<uint32_t>(i)};
        } else if (id == SOH::SceneCommandID::SetAlternateHeaders && layer != 0) {
            const auto* alternate = dynamic_cast<const SOH::SetAlternateHeaders*>(command.get());
            if (!alternate || layer > alternate->headers.size()) { valid = false; break; }
            auto selected = alternate->headers[layer - 1];
            if (!selected && layer == 3) selected = alternate->headers[1];
            if (selected) {
                valid = Resolve(*selected, layer, active, ancestors);
                break;
            }
        }
    }
    ancestors.pop_back();
    return valid;
}

struct ProductionPolicy {
    std::optional<DonorIdentity> Identity(const DestinationSlot& slot) const { return EligibleIdentity(slot); }
    bool Allows(const DestinationSlot& slot, const DonorIdentity& identity) const { return Compatible(slot, identity); }
};

// Policy is internal: synthetic test fixtures cannot admit actors in production.
template <typename Policy>
std::optional<Assignment> MakeAssignment(const RoomPool& pool, uint32_t seed, const Policy& policy) {
    if (!ValidKey(pool.key) || pool.slots.size() > UINT32_MAX) return std::nullopt;
    Assignment result{pool.key, {}, {}};
    std::vector<uint32_t> eligible;
    std::vector<std::optional<DonorIdentity>> identities;
    for (size_t i = 0; i < pool.slots.size(); ++i) {
        const auto& slot = pool.slots[i];
        if (slot.originalIndex != i) return std::nullopt; // Canonical original order, never survivor order.
        result.originals.push_back(slot.original);
        result.donorForSlot.push_back(static_cast<uint32_t>(i));
        identities.push_back(policy.Identity(slot));
        if (identities.back()) {
            if (!policy.Allows(slot, *identities.back())) return std::nullopt;
            eligible.push_back(static_cast<uint32_t>(i));
        }
    }
    Random random{Seed(pool.key, seed)};
    // One descending Fisher-Yates-style proposal per eligible slot. Rejected
    // proposals leave the current bijection unchanged; this is NOT a uniform
    // sampler over all feasible permutations and never forces variety.
    for (size_t remaining = eligible.size(); remaining > 1; --remaining) {
        const uint32_t a = eligible[remaining - 1];
        const uint32_t b = eligible[static_cast<size_t>(random.Bounded(remaining))];
        const uint32_t donorA = result.donorForSlot[a];
        const uint32_t donorB = result.donorForSlot[b];
        if (policy.Allows(pool.slots[a], *identities[donorB]) &&
            policy.Allows(pool.slots[b], *identities[donorA])) {
            std::swap(result.donorForSlot[a], result.donorForSlot[b]);
        }
    }
    // Defensive postcondition: every source index used exactly once, and every
    // transferred identity accepted at its destination. Invalid results fail closed.
    std::vector<bool> seen(pool.slots.size(), false);
    for (size_t i = 0; i < result.donorForSlot.size(); ++i) {
        const uint32_t donor = result.donorForSlot[i];
        if (donor >= seen.size() || seen[donor]) return std::nullopt;
        seen[donor] = true;
        if (donor != i && (!identities[i] || !identities[donor] ||
                          !policy.Allows(pool.slots[i], *identities[donor]))) return std::nullopt;
    }
    return result;
}
} // namespace

static std::optional<RoomPool> BuildResolvedRoomPool(SOH::Scene& rootRoom, int16_t scene, int16_t room,
                                                    bool masterQuest, const ActiveList& active) {
    RoomPool pool{{RulesVersion, masterQuest, scene, room, rootRoom.GetInitData()->Path,
                   active.header, active.command}, {}};
    if (!ValidKey(pool.key)) return std::nullopt;
    for (uint32_t i = 0; i < active.list->numActors; ++i) {
        const auto& entry = active.list->actorList[i];
        pool.slots.push_back({i, {entry.id, entry.params, {entry.pos.x, entry.pos.y, entry.pos.z},
                                 {entry.rot.x, entry.rot.y, entry.rot.z}}});
    }
    return pool;
}

std::optional<RoomPool> SnapshotResolvedRoom(SOH::Scene& rootRoom, int16_t scene, int16_t room,
                                             bool masterQuest, uint32_t sceneLayer) {
    ActiveList active;
    std::vector<const SOH::Scene*> ancestors;
    if (!Resolve(rootRoom, sceneLayer, active, ancestors) || !active.list) return std::nullopt;
    return BuildResolvedRoomPool(rootRoom, scene, room, masterQuest, active);
}

std::optional<RoomPool> SnapshotRoom(SOH::Scene& rootRoom, int16_t scene, int16_t room,
                                     bool masterQuest, uint32_t sceneLayer,
                                     const void* originalList, uint32_t count) {
    ActiveList active;
    std::vector<const SOH::Scene*> ancestors;
    if (!Resolve(rootRoom, sceneLayer, active, ancestors) || !active.list ||
        active.list->numActors != count || active.list->actorList.data() != originalList) return std::nullopt;
    return BuildResolvedRoomPool(rootRoom, scene, room, masterQuest, active);
}

std::optional<DonorIdentity> EligibleIdentity(const DestinationSlot&) {
    // Intentionally empty. No actor has a complete cross-slot safety proof yet.
    return std::nullopt;
}

uint64_t OrderedActorFingerprint(const RoomPool& pool) {
    Encoding encoding;
    for (const auto& slot : pool.slots) {
        const auto& actor = slot.original;
        encoding.Integer(actor.actorId, 2);
        for (const auto component : actor.position) encoding.Integer(component, 2);
        for (const auto component : actor.rotation) encoding.Integer(component, 2);
        encoding.Integer(actor.params, 2);
    }
    return encoding.hash;
}

bool HasAuthoredVariant(const RoomPool& pool, AuthoredReplacement variant) {
    return std::any_of(pool.slots.begin(), pool.slots.end(), [variant](const auto& slot) {
        return variant == AuthoredReplacement{slot.original.actorId, slot.original.params};
    });
}

bool HasResolvedAuthoredVariant(SOH::Scene& rootRoom, uint32_t sceneLayer, AuthoredReplacement variant) {
    if (sceneLayer > 3) return false;
    ActiveList active;
    std::vector<const SOH::Scene*> ancestors;
    if (!Resolve(rootRoom, sceneLayer, active, ancestors) || !active.list) return false;
    return std::any_of(active.list->actorList.begin(), active.list->actorList.end(), [variant](const auto& entry) {
        return variant == AuthoredReplacement{entry.id, entry.params};
    });
}

DonorGeography ClassifyLocalDonor(const RoomKey& destination, const RoomKey& donor, uint32_t catalogVersion) {
    if (catalogVersion < 1 || catalogVersion > 16 || destination.masterQuest != donor.masterQuest ||
        destination.scene < 0 || destination.scene >= SCENE_ID_MAX || donor.scene < 0 ||
        donor.scene >= SCENE_ID_MAX || destination.room < 0 || donor.room < 0) {
        return DonorGeography::Ineligible;
    }
    if (destination.scene == donor.scene) {
        if (destination.room == donor.room) return DonorGeography::SameRoom;
        if (destination.scene <= SCENE_INSIDE_GANONS_CASTLE) return DonorGeography::SameDungeon;
        return DonorGeography::SameScene;
    }
    if (catalogVersion < 16) return DonorGeography::Ineligible;

    constexpr int16_t regions[][3] = {
        {SCENE_KOKIRI_FOREST, SCENE_LOST_WOODS, SCENE_SACRED_FOREST_MEADOW},
        {SCENE_HYRULE_FIELD, SCENE_LON_LON_RANCH, SCENE_HYRULE_CASTLE},
        {SCENE_DEATH_MOUNTAIN_TRAIL, SCENE_DEATH_MOUNTAIN_CRATER, SCENE_GORON_CITY},
        {SCENE_KAKARIKO_VILLAGE, SCENE_GRAVEYARD, -1},
        {SCENE_ZORAS_RIVER, SCENE_ZORAS_DOMAIN, SCENE_ZORAS_FOUNTAIN},
        {SCENE_LAKE_HYLIA, -1, -1},
        {SCENE_GERUDO_VALLEY, SCENE_GERUDOS_FORTRESS, -1},
        {SCENE_HAUNTED_WASTELAND, SCENE_DESERT_COLOSSUS, -1},
    };
    for (const auto& region : regions) {
        if (std::ranges::find(region, destination.scene) != std::end(region) &&
            std::ranges::find(region, donor.scene) != std::end(region)) return DonorGeography::SameRegion;
    }
    return DonorGeography::Ineligible;
}

bool SelectNonvanillaEnemy(const RoomKey& key, const OriginalSpawn& original, uint32_t seed) {
    // Physical identity is independent of setup, header, and actor-list ordering.
    Encoding encoding;
    for (const unsigned char byte : std::string_view("SoH.Enemy.Retention.v35")) encoding.Byte(byte);
    encoding.Integer(seed, 4);
    encoding.Integer(key.masterQuest, 1);
    encoding.Integer(key.scene, 2);
    encoding.Integer(key.room, 2);
    encoding.Integer(original.actorId, 2);
    encoding.Integer(original.params, 2);
    for (const auto coordinate : original.position) encoding.Integer(coordinate, 2);
    for (const auto angle : original.rotation) encoding.Integer(angle, 2);
    return Random{encoding.hash}.Bounded(4) != 0;
}

std::optional<SpawnPosition> SelectEnemySpawnPosition(const RoomKey& key, const OriginalSpawn& original,
                                                      AuthoredReplacement replacement, uint32_t seed,
                                                      std::span<const SpawnPosition> positions) {
    if (!ValidKey(key) || positions.empty()) return std::nullopt;
    if (std::ranges::find(positions, original.position) != positions.end()) return original.position;
    std::vector<SpawnPosition> alternatives(positions.begin(), positions.end());
    std::ranges::sort(alternatives);
    alternatives.erase(std::unique(alternatives.begin(), alternatives.end()), alternatives.end());

    Encoding encoding;
    for (const unsigned char byte : std::string_view("SoH.Enemy.SpawnPosition.v43")) encoding.Byte(byte);
    encoding.Integer(seed, 4);
    encoding.Integer(key.masterQuest, 1);
    encoding.Integer(key.scene, 2);
    encoding.Integer(key.room, 2);
    encoding.Integer(original.actorId, 2);
    encoding.Integer(original.params, 2);
    for (const auto coordinate : original.position) encoding.Integer(coordinate, 2);
    for (const auto angle : original.rotation) encoding.Integer(angle, 2);
    encoding.Integer(replacement.actorId, 2);
    encoding.Integer(replacement.params, 2);
    return alternatives[Random{encoding.hash}.Bounded(alternatives.size())];
}

namespace {
enum class ReplacementPriority { None, Parameter, Variant, SimilarSpecies, DifferentCombat };

ReplacementPriority RankDungeonReplacement(const CertifiedEdge& edge) {
    const auto source = edge.original.actorId;
    const auto target = edge.replacement.actorId;
    const auto matches = [source, target](int16_t a, int16_t b) {
        return (source == a && target == b) || (source == b && target == a);
    };

    // Both Baba implementations represent a form of the same plant.
    if (matches(ACTOR_EN_DEKUBABA, ACTOR_EN_KAREBABA)) return ReplacementPriority::Variant;
    if (source == target) {
        if (source == ACTOR_EN_ZF && (edge.original.params == -2) != (edge.replacement.params == -2)) {
            return ReplacementPriority::SimilarSpecies; // Dinolfos and Lizalfos share an actor.
        }
        return edge.sameSpeciesChange == SameSpeciesChange::Variant ? ReplacementPriority::Variant
                                                                    : ReplacementPriority::Parameter;
    }

    // Both pairs retain the basic aerial encounter, although the damage and attacks differ.
    if (matches(ACTOR_EN_BB, ACTOR_EN_FIREFLY) || matches(ACTOR_EN_BUBBLE, ACTOR_EN_BILI)) {
        return ReplacementPriority::SimilarSpecies;
    }
    return ReplacementPriority::DifferentCombat;
}
} // namespace

std::vector<std::optional<AuthoredReplacement>> PlanAuthoredReplacements(
    const RoomPool& pool, RequestedSetup setup, uint32_t seed, GeographicScope scope,
    std::span<const CertifiedEdge> admittedEdges, uint32_t catalogVersion, bool allowAuthoredRetention,
    bool preferDungeonCombatDiversity, bool balanceRoomFamilies,
    std::span<const std::optional<AuthoredReplacement>> finalized) {
    std::vector<std::optional<AuthoredReplacement>> result(pool.slots.size());
    if (!ValidKey(pool.key) || pool.slots.size() > UINT32_MAX || setup.layer > 3 ||
        finalized.size() > pool.slots.size() ||
        (catalogVersion < 1 || catalogVersion > 16) ||
        (catalogVersion != 1 && scope != GeographicScope::Local) ||
        (scope != GeographicScope::Local && scope != GeographicScope::Global)) {
        return result;
    }
    for (size_t index = 0; index < pool.slots.size(); ++index) {
        if (pool.slots[index].originalIndex != index) return result;
    }

    std::vector<std::vector<AuthoredReplacement>> candidates(pool.slots.size());
    std::vector<ReplacementPriority> priorities(pool.slots.size(), ReplacementPriority::None);
    for (const auto& edge : admittedEdges) {
        if (!Same(pool.key, edge.destination) || edge.setup != setup ||
            edge.actorCount != pool.slots.size() || edge.slot >= pool.slots.size() ||
            !Same(pool.slots[edge.slot].original, edge.original) ||
            edge.donorScene < 0 || edge.replacement.actorId < 0 ||
            (catalogVersion <= 15 && scope == GeographicScope::Local && edge.donorScene != pool.key.scene) ||
            edge.replacement == AuthoredReplacement{edge.original.actorId, edge.original.params}) {
            continue;
        }
        if (catalogVersion == 16 &&
            (!edge.donorMasterQuest ||
             ClassifyLocalDonor(pool.key, RoomKey{pool.key.rules, *edge.donorMasterQuest, edge.donorScene, edge.donorRoom},
                                catalogVersion) == DonorGeography::Ineligible)) {
            continue;
        }
        auto& outputs = candidates[edge.slot];
        if (catalogVersion >= 3) {
            const auto priority = preferDungeonCombatDiversity ? RankDungeonReplacement(edge)
                : edge.replacement.actorId != edge.original.actorId ? ReplacementPriority::DifferentCombat
                : edge.sameSpeciesChange == SameSpeciesChange::Variant ? ReplacementPriority::Variant
                                                                      : ReplacementPriority::Parameter;
            auto& best = priorities[edge.slot];
            if (priority < best) continue;
            if (priority > best) {
                outputs.clear();
                best = priority;
            }
        }
        outputs.push_back(edge.replacement);
    }

    std::unordered_map<int16_t, size_t> familyCounts;
    if (balanceRoomFamilies) {
        for (size_t index = 0; index < candidates.size(); ++index) {
            auto& outputs = candidates[index];
            const auto& original = pool.slots[index].original;
            if (index < finalized.size()) {
                result[index] = finalized[index];
                ++familyCounts[result[index] ? result[index]->actorId : original.actorId];
                outputs.clear();
            } else if (outputs.empty() ||
                       (allowAuthoredRetention && !SelectNonvanillaEnemy(pool.key, original, seed))) {
                ++familyCounts[original.actorId];
                outputs.clear();
            } else if (std::ranges::all_of(outputs, [&](const auto& target) {
                           return target.actorId == outputs.front().actorId;
                       })) {
                // Count unavoidable assignments before choosing for flexible slots.
                ++familyCounts[outputs.front().actorId];
            }
        }
    }
    for (size_t index = 0; index < candidates.size(); ++index) {
        auto& outputs = candidates[index];
        if (outputs.empty() ||
            (!balanceRoomFamilies && allowAuthoredRetention &&
             !SelectNonvanillaEnemy(pool.key, pool.slots[index].original, seed))) continue;
        std::sort(outputs.begin(), outputs.end(), [](const auto& a, const auto& b) {
            return std::tie(a.actorId, a.params) < std::tie(b.actorId, b.params);
        });
        outputs.erase(std::unique(outputs.begin(), outputs.end()), outputs.end());

        Encoding encoding{Seed(pool.key, seed)};
        constexpr std::array<std::string_view, 16> domains{
            "SoH.Enemy.Authored.v1", "SoH.Enemy.Authored.v2", "SoH.Enemy.Authored.v3", "SoH.Enemy.Authored.v4",
            "SoH.Enemy.Authored.v5",
            "SoH.Enemy.Authored.v6",
            "SoH.Enemy.Authored.v7",
            "SoH.Enemy.Authored.v8",
            "SoH.Enemy.Authored.v9",
            "SoH.Enemy.Authored.v10",
            "SoH.Enemy.Authored.v11",
            "SoH.Enemy.Authored.v12",
            "SoH.Enemy.Authored.v13",
            "SoH.Enemy.Authored.v14",
            "SoH.Enemy.Authored.v15",
            "SoH.Enemy.Authored.v16",
        };
        for (unsigned char byte : domains[catalogVersion - 1]) {
            encoding.Byte(byte);
        }
        encoding.Integer(setup.layer, 4);
        encoding.Integer(setup.adult, 1);
        encoding.Integer(setup.night, 1);
        encoding.Integer(index, 4);
        Random random{encoding.hash};
        if (!balanceRoomFamilies || outputs.front().actorId == outputs.back().actorId) {
            result[index] = outputs[static_cast<size_t>(random.Bounded(outputs.size()))];
            continue;
        }
        // One weight per overlay family. Separate parameter variants share that draw.
        const auto weight = [&](int16_t actorId) {
            return std::max<size_t>(1, 24 / (1 + familyCounts[actorId]));
        };
        size_t totalWeight = 0;
        for (size_t first = 0; first < outputs.size();) {
            const auto actorId = outputs[first].actorId;
            totalWeight += weight(actorId);
            do { ++first; } while (first < outputs.size() && outputs[first].actorId == actorId);
        }
        size_t pick = static_cast<size_t>(random.Bounded(totalWeight));
        for (size_t first = 0; first < outputs.size();) {
            const auto actorId = outputs[first].actorId;
            size_t end = first + 1;
            while (end < outputs.size() && outputs[end].actorId == actorId) ++end;
            const auto familyWeight = weight(actorId);
            if (pick < familyWeight) {
                result[index] = outputs[first + random.Bounded(end - first)];
                ++familyCounts[actorId];
                break;
            }
            pick -= familyWeight;
            first = end;
        }
    }
    return result;
}

bool Compatible(const DestinationSlot&, const DonorIdentity&) {
    return false; // No audited parameter/object/terrain/progression adapter in rules 1.
}

std::optional<Assignment> Assign(const RoomPool& pool, uint32_t localWorldSeed) {
    return MakeAssignment(pool, localWorldSeed, ProductionPolicy{});
}

std::optional<DonorIdentity> Lookup(const Assignment& assignment, const RoomKey& key,
                                  uint32_t originalIndex, const OriginalSpawn& original) {
    if (!ValidKey(key) || !Same(assignment.key, key) ||
        assignment.originals.size() != assignment.donorForSlot.size() ||
        originalIndex >= assignment.originals.size() || !Same(assignment.originals[originalIndex], original))
        return std::nullopt;
    std::vector<bool> seen(assignment.originals.size(), false);
    for (size_t i = 0; i < assignment.donorForSlot.size(); ++i) {
        const uint32_t source = assignment.donorForSlot[i];
        if (source >= seen.size() || seen[source]) return std::nullopt;
        seen[source] = true;
        if (source != i) {
            const auto identity = EligibleIdentity({source, assignment.originals[source]});
            const DestinationSlot slot{static_cast<uint32_t>(i), assignment.originals[i]};
            if (!identity || !EligibleIdentity(slot) || !Compatible(slot, *identity)) return std::nullopt;
        }
    }
    const uint32_t donor = assignment.donorForSlot[originalIndex];
    if (donor >= assignment.originals.size() || donor == originalIndex) return std::nullopt;
    auto identity = EligibleIdentity({donor, assignment.originals[donor]});
    if (!identity || !EligibleIdentity({originalIndex, original}) ||
        !Compatible({originalIndex, original}, *identity)) return std::nullopt;
    return identity;
}

#ifdef LOCAL_ENEMY_SHUFFLE_PREPARED_TESTS
bool RunPreparedTests() {
    // Synthetic IDs/variants below are test labels, not an actor whitelist.
    struct FixturePolicy {
        bool restricted = false;
        std::optional<DonorIdentity> Identity(const DestinationSlot& slot) const {
            if (slot.original.actorId < 0) return std::nullopt;
            return DonorIdentity{slot.original.actorId, 0};
        }
        bool Allows(const DestinationSlot& slot, const DonorIdentity& donor) const {
            return !restricted || slot.original.actorId == donor.actorId;
        }
    };
    RoomPool pool{{RulesVersion, false, 1, 2, "fixture/room", "fixture/header", 3}, {}};
    for (uint32_t i = 0; i < 4; ++i) pool.slots.push_back({i, {static_cast<int16_t>(i % 2), 0, {}, {}}});
    const auto first = MakeAssignment(pool, 0, FixturePolicy{});
    const auto again = MakeAssignment(pool, 0, FixturePolicy{});
    if (!first || !again || first->donorForSlot != again->donorForSlot) return false;
    const auto originalSlots = pool.slots;
    for (uint32_t seed = 0; seed < 32; ++seed) {
        const auto unrestricted = MakeAssignment(pool, seed, FixturePolicy{});
        const auto restricted = MakeAssignment(pool, seed, FixturePolicy{true});
        const auto production = Assign(pool, seed);
        if (!unrestricted || !restricted || !production) return false;
        for (size_t i = 0; i < pool.slots.size(); ++i) {
            if (production->donorForSlot[i] != i || !Same(pool.slots[i].original, originalSlots[i].original)) return false;
            if (pool.slots[restricted->donorForSlot[i]].original.actorId != pool.slots[i].original.actorId) return false;
            size_t occurrences = 0;
            for (uint32_t donor : unrestricted->donorForSlot) if (donor == i) ++occurrences;
            if (occurrences != 1) return false;
        }
    }
    auto key = pool.key;
    key.room++;
    if (Seed(key, 0) == Seed(pool.key, 0)) return false;
    key = pool.key; key.masterQuest = true;
    if (Seed(key, 0) == Seed(pool.key, 0)) return false;
    key = pool.key; key.headerResource += "/alternate";
    if (Seed(key, 0) == Seed(pool.key, 0)) return false;
    key = pool.key; key.actorCommand++;
    if (Seed(key, 0) == Seed(pool.key, 0)) return false;
    key = pool.key; key.scene++;
    if (Seed(key, 0) == Seed(pool.key, 0)) return false;
    if (Seed(pool.key, 0) == Seed(pool.key, 1)) return false;
    // All-distinct identities with identity-only compatibility: every cross-swap rejected.
    for (size_t i = 0; i < pool.slots.size(); ++i) pool.slots[i].original.actorId = static_cast<int16_t>(i);
    const auto noSwaps = MakeAssignment(pool, 0, FixturePolicy{true});
    if (!noSwaps || noSwaps->donorForSlot != std::vector<uint32_t>{0, 1, 2, 3}) return false;
    // Identical entries/coordinates remain distinct donor slots.
    for (auto& slot : pool.slots) slot.original.actorId = 1;
    const auto duplicates = MakeAssignment(pool, 0, FixturePolicy{});
    if (!duplicates) return false;
    for (uint32_t i = 0; i < 4; ++i) {
        size_t count = 0;
        for (uint32_t donor : duplicates->donorForSlot) if (donor == i) ++count;
        if (count != 1) return false;
    }
    pool.slots[1].original.actorId = -1; // Synthetic ineligible slot stays outside the pool.
    const auto mixed = MakeAssignment(pool, 0, FixturePolicy{});
    if (!mixed || mixed->donorForSlot[1] != 1) return false;
    pool.slots.clear();
    const auto empty = Assign(pool, 0);
    if (!empty || !empty->donorForSlot.empty()) return false;
    pool.slots.push_back({0, {1, 0, {}, {}}});
    const auto single = MakeAssignment(pool, 0, FixturePolicy{});
    if (!single || single->donorForSlot != std::vector<uint32_t>{0}) return false;
    pool.slots[0].originalIndex = 7;
    if (Assign(pool, 0)) return false;
    pool.slots[0].originalIndex = 0;
    pool.key.rules++;
    if (Assign(pool, 0) || !PrimitiveVectors()) return false;

    // Resource fixtures exercise actual header provenance without loading the game.
    auto rootData = std::make_shared<Ship::ResourceInitData>();
    rootData->Path = "fixture/root";
    SOH::Scene root(rootData);
    auto headerData = std::make_shared<Ship::ResourceInitData>();
    headerData->Path = "fixture/adult-day";
    auto header = std::make_shared<SOH::Scene>(headerData);
    auto list = std::make_shared<SOH::SetActorList>(headerData);
    list->cmdId = SOH::SceneCommandID::SetActorList;
    list->actorList.push_back({});
    list->actorList[0].id = 27;
    list->actorList[0].params = -2;
    list->numActors = 1;
    header->commands.push_back(list);
    auto alternate = std::make_shared<SOH::SetAlternateHeaders>(rootData);
    alternate->cmdId = SOH::SceneCommandID::SetAlternateHeaders;
    alternate->numHeaders = 3;
    alternate->headers = {nullptr, header, nullptr};
    root.commands.push_back(alternate);
    if (!HasResolvedAuthoredVariant(root, 2, {27, -2}) ||
        !HasResolvedAuthoredVariant(root, 3, {27, -2}) ||
        HasResolvedAuthoredVariant(root, 0, {27, -2}) ||
        HasResolvedAuthoredVariant(root, 1, {27, -2}) ||
        HasResolvedAuthoredVariant(root, 2, {27, -1}) ||
        HasResolvedAuthoredVariant(root, 4, {27, -2})) return false;
    const auto fallback = SnapshotRoom(root, 1, 2, false, 3, list->actorList.data(), 1);
    const auto direct = SnapshotRoom(root, 1, 2, false, 2, list->actorList.data(), 1);
    const auto preflight = SnapshotResolvedRoom(root, 1, 2, false, 3);
    if (!preflight || !fallback || !Same(preflight->key, fallback->key) ||
        OrderedActorFingerprint(*preflight) != OrderedActorFingerprint(*fallback) ||
        SnapshotResolvedRoom(root, 1, 2, false, 4)) return false;
    if (!fallback || !direct || !Same(fallback->key, direct->key) ||
        fallback->key.headerResource != "fixture/adult-day") return false;
    if (SnapshotRoom(root, 1, 2, false, 3, nullptr, 1) ||
        SnapshotRoom(root, 1, 2, false, 3, list->actorList.data(), 2) ||
        SnapshotRoom(root, 1, 2, false, 4, list->actorList.data(), 1)) return false;
    const auto assignment = Assign(*fallback, 0);
    if (!assignment || assignment->donorForSlot != std::vector<uint32_t>{0} ||
        Lookup(*assignment, fallback->key, 0, fallback->slots[0].original)) return false;
    list->actorList.clear();
    list->numActors = 0;
    const auto emptySnapshot = SnapshotRoom(root, 1, 2, false, 3, list->actorList.data(), 0);
    if (!emptySnapshot || !emptySnapshot->slots.empty()) return false;
    headerData->Path.clear();
    return !SnapshotRoom(root, 1, 2, false, 3, list->actorList.data(), 0);
}
#endif
} // namespace LocalEnemyShuffle

