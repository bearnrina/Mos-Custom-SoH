#pragma once

#include <array>
#include <cstdint>

// Identity only. No hooks, actor pointers, global save reads, or reward behavior.
namespace GregforceFragments {
enum class Group : uint8_t { Forest, Fire, Water };
enum class Status : uint8_t { Verified, Unresolved };

struct Position {
    float x = 0;
    float y = 0;
    float z = 0;
};

struct GrottoContext {
    // Must describe this interior's identity, not a stale previous entrance.
    bool known = false;
    int16_t parentScene = -1;
    uint8_t content = 0;
};

struct ActorIdentity {
    // Capture the generated En_Box spawn for En_Torch chests, and the original
    // En_Shopnuts spawn before conversion to En_Dns or merchant parameter changes.
    // Rotation and scene setup/age are not matching fields; no actors are created.
    int16_t scene = -1;
    int8_t room = -1;
    int16_t actorId = -1;
    uint16_t params = 0; // Original full spawn parameters, before actor mutation.
    Position spawnPosition; // Original placement, not a moving actor's world position.
    GrottoContext grotto;
};

struct Site {
    Group group;
    uint8_t savedIndex;
    uint8_t flagBit; // Contract metadata only; never read or written as progress.
    const char* approvedSite;
    Status status;
    const char* evidence;
    const char* unresolvedFields;
    // Meaningful ONLY for Verified rows. Unresolved rows have no usable criteria.
    ActorIdentity criteria;
};

const std::array<Site, 12>& GetSites();
const Site* GetSite(Group group, uint8_t savedIndex); // nullptr for invalid input.
bool MatchesSite(Group group, uint8_t index, bool gregforceActive, const ActorIdentity& actor);
// Selected-only callers must combine MatchesSite with IsSelected.
// A save choice can be selected even when its physical identity is unresolved.
// Caller supplies the existing group's gregForestLocation/gregFireLocation/
// gregWaterLocation and gregLocationsInitialized. No normalization or reroll.
bool IsSelected(Group group, uint8_t index, bool gregforceActive, bool locationsInitialized, uint8_t savedIndex);

struct Placement {
    Group group;
    uint8_t savedIndex;
    int16_t scene;
    int8_t room;
    Position position;
    int16_t yaw;
};

const std::array<Placement, 3>& GetPlacements();
const Site* GetAvailableSite(Group group, bool gregforceActive, bool locationsInitialized, bool unlocked,
                             uint8_t savedIndex, uint8_t acquiredFlags);
GrottoContext GetCurrentGrotto();
} // namespace GregforceFragments
