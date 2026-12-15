#pragma once

#include <array>
#include <cstdint>
#include <optional>
#include <span>
#include <string>
#include <vector>

namespace SOH {
class Scene;
}

// Phase 2A only: no hooks, CVars, save access, registration or gameplay activation.
namespace LocalEnemyShuffle {
inline constexpr uint32_t RulesVersion = 1; // Engine contract, NOT a save/backend ID.

struct OriginalSpawn {
    int16_t actorId = 0;
    int16_t params = 0;
    std::array<int16_t, 3> position{};
    std::array<int16_t, 3> rotation{};
};

struct RoomKey {
    uint32_t rules = RulesVersion;
    bool masterQuest = false;
    int16_t scene = 0;
    int16_t room = 0;
    std::string roomResource;   // Loaded root room resource path.
    std::string headerResource; // Actual resource containing the active actor list.
    uint32_t actorCommand = 0;  // Command ordinal in that header, not sceneLayer.
};

struct DestinationSlot {
    uint32_t originalIndex = 0;
    OriginalSpawn original;
    // Zero means UNVERIFIED, not unrestricted. No nonzero contracts defined yet.
    uint32_t environmentContract = 0;
    uint32_t progressionContract = 0;
    // Future audited policy must derive these from immutable source evidence.
};

struct DonorIdentity {
    int16_t actorId = 0;
    uint16_t combatVariant = 0; // Adapter-defined, never a raw cross-species params copy.
    uint32_t initializationContract = 0; // Unverified; no object/parameter adapter yet.
};

struct RoomPool {
    RoomKey key;
    std::vector<DestinationSlot> slots; // Owned snapshot, never live ActorEntry memory.
};

enum class GeographicScope { Local, Global };

enum class DonorGeography { Ineligible, SameRoom, SameScene, SameDungeon, SameRegion };

// Evaluate provenance before applying destination-specific compatibility.
DonorGeography ClassifyLocalDonor(const RoomKey& destination, const RoomKey& donor, uint32_t catalogVersion);

struct RequestedSetup {
    uint32_t layer;
    bool adult;
    bool night;
    bool operator==(const RequestedSetup&) const = default;
};

struct AuthoredReplacement {
    int16_t actorId;
    int16_t params;
    bool operator==(const AuthoredReplacement&) const = default;
};

enum class SameSpeciesChange { Parameter, Variant };

// One directional certification. The caller supplies only edges that have
// passed live admission for the current room (objects, terrain and mode).
struct CertifiedEdge {
    RoomKey destination;
    RequestedSetup setup;
    uint32_t actorCount;
    uint32_t slot;
    OriginalSpawn original;
    int16_t donorScene;
    AuthoredReplacement replacement;
    SameSpeciesChange sameSpeciesChange = SameSpeciesChange::Parameter;
    int16_t donorRoom = -1;
    std::optional<bool> donorMasterQuest;
};

// One optional replacement per authored slot. An empty entry retains the
// original tuple. Invalid snapshots and unknown policies fail closed.
std::vector<std::optional<AuthoredReplacement>> PlanAuthoredReplacements(
    const RoomPool& pool, RequestedSetup setup, uint32_t seed, GeographicScope scope,
    std::span<const CertifiedEdge> admittedEdges, uint32_t catalogVersion = 1,
    bool allowAuthoredRetention = false, bool preferDungeonCombatDiversity = false,
    bool balanceRoomFamilies = false,
    std::span<const std::optional<AuthoredReplacement>> finalized = {});

bool SelectNonvanillaEnemy(const RoomKey& key, const OriginalSpawn& original, uint32_t seed);

using SpawnPosition = std::array<int16_t, 3>;

// Choose among positions that passed the live compatibility checks for this replacement.
// Prefer the authored position and make alternative ordering immaterial.
std::optional<SpawnPosition> SelectEnemySpawnPosition(const RoomKey& key, const OriginalSpawn& original,
                                                      AuthoredReplacement replacement, uint32_t seed,
                                                      std::span<const SpawnPosition> positions);

uint64_t OrderedActorFingerprint(const RoomPool& pool);
bool HasAuthoredVariant(const RoomPool& pool, AuthoredReplacement variant);
bool HasResolvedAuthoredVariant(SOH::Scene& rootRoom, uint32_t sceneLayer, AuthoredReplacement variant);

struct Assignment {
    RoomKey key;
    std::vector<OriginalSpawn> originals; // Verification data for lookup.
    std::vector<uint32_t> donorForSlot;   // Includes unchanged, ineligible entries.
};

// Resolves the ORIGINAL current list by following the port's actual header selection.
// originalList/count must be the pending setupActorList/numSetupActors, BEFORE spawn.
// Pointer equality verifies provenance only; addresses NEVER enter keys/RNG.
// Missing metadata, unsupported/cyclic headers, mismatched lists/counts fail closed.
// Scene& is required by IResource::GetInitData's non-const API; nothing is modified.
// Resolve the stock actor list before the room executes its actor command.
std::optional<RoomPool> SnapshotResolvedRoom(SOH::Scene& rootRoom, int16_t scene, int16_t room,
                                             bool masterQuest, uint32_t sceneLayer);

std::optional<RoomPool> SnapshotRoom(SOH::Scene& rootRoom, int16_t scene, int16_t room,
                                     bool masterQuest, uint32_t sceneLayer,
                                     const void* originalList, uint32_t count);

// Empty production whitelist in rules 1. No actor/variant admitted without evidence.
std::optional<DonorIdentity> EligibleIdentity(const DestinationSlot& slot);
bool Compatible(const DestinationSlot& destination, const DonorIdentity& donor);

// Pure: caller supplies the persisted Local World seed as a VALUE; no save/RNG reads.
// Invalid rules/key/index data returns nullopt, not a guessed identity/context.
std::optional<Assignment> Assign(const RoomPool& pool, uint32_t localWorldSeed);

// Returns a donor identity, never a replacement ActorEntry or transferable raw params.
// Ineligible/unchanged entries, invalid indices or stale verification return nullopt.
std::optional<DonorIdentity> Lookup(const Assignment& assignment, const RoomKey& key,
                                  uint32_t originalIndex, const OriginalSpawn& original);

#ifdef LOCAL_ENEMY_SHUFFLE_PREPARED_TESTS
// Explicitly invoked only by a later authorized test runner. No static initializer.
bool RunPreparedTests();
#endif
} // namespace LocalEnemyShuffle
