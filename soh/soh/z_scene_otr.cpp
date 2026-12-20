#include "soh/Enhancements/SkulltulaShuffleRules.h"
#include "objects/object_ny/object_ny.h"
#include "objects/object_sb/object_sb.h"
#include "objects/object_st/object_st.h"
#include <memory>
#include <list>
#include <algorithm>
#include <array>
#include <cassert>
#include <cmath>
#include <span>
#include <string_view>

#include <ship/Context.h>
#include <ship/resource/ResourceManager.h>
#include <ship/resource/archive/Archive.h>
#include <ship/resource/archive/ArchiveManager.h>
#include <ship/resource/type/Blob.h>
#include <spdlog/spdlog.h>

#ifdef SOH_ENABLE_LAKE_DIAGNOSTICS
#define SOH_ENCOUNTER_TRACE(...) SPDLOG_INFO(__VA_ARGS__)
#else
#define SOH_ENCOUNTER_TRACE(...) SPDLOG_DEBUG(__VA_ARGS__)
#endif
#include <fast/resource/type/Texture.h>
#include "soh/Enhancements/ExtraModes/FieldEnemyTerritories.h"

#include "soh/Enhancements/game-interactor/GameInteractor_Hooks.h"
#include "ResourceManagerHelpers.h"
#include "objects/object_tite/object_tite.h"
#include "objects/object_dekunuts/object_dekunuts.h"
#include "objects/object_dekubaba/object_dekubaba.h"
#include "objects/object_crow/object_crow.h"
#include "objects/object_firefly/object_firefly.h"
#include "objects/object_bw/object_bw.h"
#include "objects/object_fz/object_fz.h"
#include "objects/object_rd/object_rd.h"
#include "objects/object_wf/object_wf.h"
#include "objects/object_zf/object_zf.h"
#include "objects/object_Bb/object_Bb.h"
#include "objects/object_geldb/object_geldb.h"
#include "objects/object_ik/object_ik.h"
#include "objects/object_torch2/object_torch2.h"
#include "objects/object_okuta/object_okuta.h"
#include "objects/object_am/object_am.h"
#include "objects/object_dodongo/object_dodongo.h"
#include "objects/object_rr/object_rr.h"
#include "soh/Enhancements/ExtraModes/LocalEnemyShuffle.h"
#include "soh/Enhancements/NewGameConfig.h"
#include "soh/ObjectExtension/ActorListIndex.h"
#include <libultraship/bridge/consolevariablebridge.h>
#include "soh/cvar_prefixes.h"
#include "soh/resource/type/Scene.h"
#include "soh/resource/type/scenecommand/SetCameraSettings.h"
#include "soh/resource/type/scenecommand/SetCutscenes.h"
#include "soh/resource/type/scenecommand/SetStartPositionList.h"
#include "soh/resource/type/scenecommand/SetActorList.h"
#include "soh/resource/type/scenecommand/SetCollisionHeader.h"
#include "soh/resource/type/scenecommand/SetRoomList.h"
#include "soh/resource/type/scenecommand/SetEntranceList.h"
#include "soh/resource/type/scenecommand/SetSpecialObjects.h"
#include "soh/resource/type/scenecommand/SetRoomBehavior.h"
#include "soh/resource/type/scenecommand/SetMesh.h"
#include "soh/resource/type/scenecommand/SetObjectList.h"
#include "soh/resource/type/scenecommand/SetLightList.h"
#include "soh/resource/type/scenecommand/SetPathways.h"
#include "soh/resource/type/scenecommand/SetTransitionActorList.h"
#include "soh/resource/type/scenecommand/SetSkyboxSettings.h"
#include "soh/resource/type/scenecommand/SetSkyboxModifier.h"
#include "soh/resource/type/scenecommand/SetTimeSettings.h"
#include "soh/resource/type/scenecommand/SetWindSettings.h"
#include "soh/resource/type/scenecommand/SetSoundSettings.h"
#include "soh/resource/type/scenecommand/SetEchoSettings.h"
#include "soh/resource/type/scenecommand/SetAlternateHeaders.h"

extern "C" {
#include "functions.h"
#include "macros.h"
#include "variables.h"
#include "vt.h"
}

extern Ship::IResource* OTRPlay_LoadFile(PlayState* play, const char* fileName);

static std::vector<std::optional<LocalEnemyShuffle::AuthoredReplacement>> PlanFrozenEnemyReplacements(
    const LocalEnemyShuffle::RoomPool& pool, LocalEnemyShuffle::RequestedSetup setup, uint32_t seed,
    LocalEnemyShuffle::GeographicScope scope, std::span<const LocalEnemyShuffle::CertifiedEdge> edges,
    uint32_t catalogVersion,
    std::span<const std::optional<LocalEnemyShuffle::AuthoredReplacement>> finalized = {}) {
    using namespace LocalEnemyShuffle;
    const auto& config = gSaveContext.ship.newGameConfig;
    const s16 scene = pool.key.scene;
    const bool dungeon = (scene >= SCENE_DEKU_TREE && scene <= SCENE_ICE_CAVERN) ||
                         scene == SCENE_GERUDO_TRAINING_GROUND || scene == SCENE_INSIDE_GANONS_CASTLE;
    const bool balanced = config.enemyRulesVersion >= NEW_GAME_HYBRID_ENEMY_RULES_V85;
    const bool combatPriority = (dungeon && config.enemyRulesVersion == NEW_GAME_HYBRID_ENEMY_RULES_V84) ||
                                (balanced && scene == SCENE_FIRE_TEMPLE);
    return PlanAuthoredReplacements(pool, setup, seed, scope, edges, catalogVersion,
                                   config.enemyRulesVersion >= NEW_GAME_HYBRID_ENEMY_RULES_V35,
                                   combatPriority, balanced, finalized);
}

static bool UsesProductionEnemyCatalog(u16 rulesVersion) {
    return (rulesVersion == NEW_GAME_HYBRID_ENEMY_RULES_V33 || (rulesVersion >= NEW_GAME_HYBRID_ENEMY_RULES_V35 && rulesVersion <= NEW_GAME_HYBRID_ENEMY_RULES_CURRENT)) && !NewGameConfig_LakeDiagnostic();
}

static s32 Rules16CompatibleMode(u16 rulesVersion) {
    const s32 mode = NewGameConfig_LakeDiagnostic();
    if (rulesVersion >= NEW_GAME_HYBRID_ENEMY_RULES_V18 && rulesVersion <= NEW_GAME_HYBRID_ENEMY_RULES_V33) {
        if (mode == 38) return 33;
        if (mode == 39) return 34;
        if (mode == 40) return 32;
        return 0;
    }
    if (rulesVersion != NEW_GAME_HYBRID_ENEMY_RULES_V17) return mode;
    if (mode == 35) return 33;
    if (mode == 36) return 34;
    if (mode == 37) return 32;
    return 0;
}

static bool InheritedEnemyEncountersEnabled(u16 rulesVersion) {
    return UsesProductionEnemyCatalog(rulesVersion) || Rules16CompatibleMode(rulesVersion) != 0;
}

static u16 BaseEnemyRulesVersion(u16 rulesVersion) {
    return rulesVersion >= NEW_GAME_HYBRID_ENEMY_RULES_V17 && rulesVersion <= NEW_GAME_HYBRID_ENEMY_RULES_CURRENT
        ? NEW_GAME_HYBRID_ENEMY_RULES_V16 : rulesVersion;
}
static bool Rules5Diagnostic(s32 mode) {
    return mode == 8 || mode == 9;
}

static bool Rules6Diagnostic(s32 mode) {
    return mode == 10 || mode == 11;
}

extern "C" s32 H1Lake_PlanActorEntries(PlayState* play, ActorEntry* replacements) {
    using namespace LocalEnemyShuffle;
    if (gSaveContext.ship.newGameConfig.enemyRulesVersion >= NEW_GAME_HYBRID_ENEMY_RULES_V36) return false;
    if (play->sceneNum != SCENE_LAKE_HYLIA ||
        play->roomCtx.curRoom.num != 0 || play->numSetupActors != 56 ||
        !IS_LOCAL_WORLD_SHUFFLE || gSaveContext.gameMode != 0 || gSaveContext.sceneLayer != 0 || LINK_IS_ADULT || !IS_DAY ||
        ResourceMgr_IsSceneMasterQuest(play->sceneNum)) return false;
    const auto& config = gSaveContext.ship.newGameConfig;
    const bool production = UsesProductionEnemyCatalog(config.enemyRulesVersion);
    if (!production && !NewGameConfig_LakeDiagnostic()) return false;
    if ((config.sectionVersion < NEW_GAME_CONFIG_VERSION_V4 || config.sectionVersion > NEW_GAME_CONFIG_VERSION_V9) ||
        NewGameConfig_Validate(&config, gSaveContext.ship.quest.id)) {
        SPDLOG_INFO("H1 Lake retained authored actors due to configuration");
        return false;
    }
    const s32 diagnosticMode = Rules16CompatibleMode(config.enemyRulesVersion);
    const u16 rulesVersion = BaseEnemyRulesVersion(config.enemyRulesVersion);
    if (rulesVersion == NEW_GAME_HYBRID_ENEMY_RULES_V2 && diagnosticMode != 3) return false;
    if (rulesVersion == NEW_GAME_HYBRID_ENEMY_RULES_V3 && diagnosticMode != 4 && diagnosticMode != 5) {
        return false;
    }
    if (rulesVersion == NEW_GAME_HYBRID_ENEMY_RULES_V4 && diagnosticMode != 6 && diagnosticMode != 7) {
        return false;
    }
    if (rulesVersion == NEW_GAME_HYBRID_ENEMY_RULES_V5 && !Rules5Diagnostic(diagnosticMode)) {
        return false;
    }
    if (rulesVersion == NEW_GAME_HYBRID_ENEMY_RULES_V6 && !Rules6Diagnostic(diagnosticMode)) {
        return false;
    }
    if (rulesVersion == NEW_GAME_HYBRID_ENEMY_RULES_V7 && diagnosticMode != 12 && diagnosticMode != 13) {
        return false;
    }
    if (rulesVersion == NEW_GAME_HYBRID_ENEMY_RULES_V8 && diagnosticMode != 14 && diagnosticMode != 15) {
        return false;
    }
    if (rulesVersion == NEW_GAME_HYBRID_ENEMY_RULES_V9 && diagnosticMode != 16 && diagnosticMode != 17) {
        return false;
    }
    if (rulesVersion == NEW_GAME_HYBRID_ENEMY_RULES_V10 && diagnosticMode != 18 && diagnosticMode != 19) {
        return false;
    }
    if (rulesVersion == NEW_GAME_HYBRID_ENEMY_RULES_V11 && diagnosticMode != 20 && diagnosticMode != 21) {
        return false;
    }
    if (rulesVersion == NEW_GAME_HYBRID_ENEMY_RULES_V12 && diagnosticMode != 22 && diagnosticMode != 23) {
        return false;
    }
    if (rulesVersion == NEW_GAME_HYBRID_ENEMY_RULES_V13 && diagnosticMode != 24 && diagnosticMode != 25) {
        return false;
    }
    if (rulesVersion == NEW_GAME_HYBRID_ENEMY_RULES_V14 && diagnosticMode != 26 && diagnosticMode != 27) {
        return false;
    }
    if (rulesVersion == NEW_GAME_HYBRID_ENEMY_RULES_V15 && diagnosticMode != 29 && diagnosticMode != 30) {
        return false;
    }
    if (rulesVersion == NEW_GAME_HYBRID_ENEMY_RULES_V16 && !production && diagnosticMode != 32 && diagnosticMode != 33) {
        return false;
    }
    // These two water placements are certified at native size. Keep the pair
    // authored when random scaling could change its reach or collision.
    if (CVarGetInteger(CVAR_ENHANCEMENT("RandomizedEnemySizes"), 0)) {
        SPDLOG_INFO("H1 Lake retained authored actors due to randomized enemy sizes");
        return false;
    }
    auto* room = static_cast<SOH::Scene*>(play->roomCtx.roomToLoad);
    if (!room) return false;
    auto pool = SnapshotRoom(*room, play->sceneNum, 0, false, 0, play->setupActorList, play->numSetupActors);
    constexpr const char* resource = "scenes/shared/spot06_scene/spot06_room_0";
    if (!pool || pool->key.roomResource != resource || pool->key.headerResource != resource ||
        pool->key.actorCommand != 7) {
        SPDLOG_INFO("H1 Lake retained authored actors due to room provenance");
        return false;
    }
    if (OrderedActorFingerprint(*pool) != 0x650c74af6cba024aULL) {
        SPDLOG_INFO("H1 Lake retained authored actors due to the ordered actor list");
        return false;
    }
    const RequestedSetup setup{0, false, false};
    const std::array edges{
        CertifiedEdge{pool->key, setup, 56, 3, {ACTOR_EN_OKUTA, -256, {-3605, -1313, 4500}, {0, -32768, 0}},
                      SCENE_LAKE_HYLIA, {ACTOR_EN_TITE, -2}, SameSpeciesChange::Parameter, 0, false},
        CertifiedEdge{pool->key, setup, 56, 19, {ACTOR_EN_TITE, -2, {-2794, -1313, 4824}, {0, -21845, 0}},
                      SCENE_LAKE_HYLIA, {ACTOR_EN_OKUTA, -256}, SameSpeciesChange::Parameter, 0, false},
    };
    auto& collision = play->colCtx;
    if (Object_GetIndex(&play->objectCtx, OBJECT_OKUTA) < 0 || Object_GetIndex(&play->objectCtx, OBJECT_TITE) < 0 ||
        Object_GetIndex(&play->objectCtx, OBJECT_SPOT06_OBJECTS) < 0 || Flags_GetClear(play, 0) ||
        !collision.colHeader || !collision.lookupTbl || !collision.colHeader->waterBoxes ||
        collision.colHeader->numWaterBoxes != 4) {
        SPDLOG_INFO("H1 Lake retained authored actors due to bank or collision prerequisites");
        return false;
    }
    constexpr std::array expectedFloors{-1424.059f, -1587.033f};
    for (size_t i = 0; i < edges.size(); ++i) {
        const auto& edge = edges[i];
        const auto& pos = edge.original.position;
        f32 surface = 0;
        WaterBox* waterBox = nullptr;
        if (!WaterBox_GetSurfaceImpl(play, &collision, pos[0], pos[2], &surface, &waterBox) ||
            waterBox != &collision.colHeader->waterBoxes[2] || !std::isfinite(surface) ||
            std::abs(surface - pos[1]) > 0.5f) {
            SPDLOG_INFO("H1 Lake retained authored actors due to water at slot {}", edge.slot);
            return false;
        }
        Vec3f probe{static_cast<f32>(pos[0]), static_cast<f32>(pos[1]), static_cast<f32>(pos[2])};
        CollisionPoly* floorPoly = nullptr;
        s32 bgId = -1;
        const f32 floor = BgCheck_EntityRaycastFloor4(&collision, &floorPoly, &bgId, nullptr, &probe);
        if (!floorPoly || bgId != BGCHECK_SCENE || !std::isfinite(floor) ||
            std::abs(floor - expectedFloors[i]) > 2.0f || floor >= surface) {
            SPDLOG_INFO("H1 Lake retained authored actors due to floor {} at slot {}", floor, edge.slot);
            return false;
        }
    }
    const auto scope = config.enemyShuffle == NEW_GAME_CONFIG_LOCAL ? GeographicScope::Local : GeographicScope::Global;
    const u32 seed = config.itemShuffle == NEW_GAME_CONFIG_OFF ? config.enemySeed : gSaveContext.ship.localWorldShuffle.seed;
    const auto plan = PlanFrozenEnemyReplacements(*pool, setup, seed, scope, edges, rulesVersion);
    if (!plan[3] && !plan[19]) return false;
    for (size_t i = 0; i < edges.size(); ++i) {
        const auto slot = edges[i].slot;
        replacements[i] = play->setupActorList[slot];
        if (!plan[slot]) continue;
        replacements[i].id = plan[slot]->actorId;
        replacements[i].params = plan[slot]->params;
        SOH_ENCOUNTER_TRACE("H1 Lake slot {} replacement actor {} params {}", slot, plan[slot]->actorId, plan[slot]->params);
    }
    return true;
}

namespace {
using namespace LocalEnemyShuffle;

enum class EnemyTerrain { Water, Ground, JabuAir };

struct EnemyRoomRule {
    s16 scene;
    const char* root;
    const char* header;
    u32 actorCommand;
    u32 actorCount;
    u64 actorHash;
    RequestedSetup setup;
    std::span<const u8> slots;
    s16 room = 0;
    std::string_view alternateHeader{};
};

constexpr u8 riverV2Slots[]{4, 42};
constexpr u8 fountainSlots[]{18};
constexpr u8 meadowSlots[]{7, 10};
constexpr u8 cavernSlots[]{9};

// Rules 2 diagnostic candidates from the matching Original archive. Unlisted
// slots, alternate setups and MQ are intentionally left to native spawning.
constexpr std::array enemyRoomsV2{
    EnemyRoomRule{SCENE_ZORAS_RIVER, "scenes/shared/spot03_scene/spot03_room_0",
              "scenes/shared/spot03_scene/spot03_room_0", 7, 66, 0xbd0e322569b4e73fULL,
              {0, false, false}, riverV2Slots},
    EnemyRoomRule{SCENE_ZORAS_FOUNTAIN, "scenes/shared/spot08_scene/spot08_room_0",
              "scenes/shared/spot08_scene/spot08_room_0Set_000330", 6, 54, 0x6a84e2a9101a27faULL,
              {2, true, false}, fountainSlots},
    EnemyRoomRule{SCENE_SACRED_FOREST_MEADOW, "scenes/shared/spot05_scene/spot05_room_0",
              "scenes/shared/spot05_scene/spot05_room_0", 7, 27, 0x1bd213eea5fb0ea0ULL,
              {0, false, false}, meadowSlots},
    EnemyRoomRule{SCENE_DODONGOS_CAVERN, "scenes/nonmq/ddan_scene/ddan_room_0",
              "scenes/nonmq/ddan_scene/ddan_room_0", 6, 30, 0xaa69351ce872c943ULL,
              {0, false, false}, cavernSlots},
};

// Both archived Child Meadow setups resolve to this same ordered actor list.
// Mad Scrub's volley parameter does not change with time of day.
constexpr std::array enemyRoomsV3{
    enemyRoomsV2[0],
    enemyRoomsV2[1],
    enemyRoomsV2[2],
    enemyRoomsV2[3],
    EnemyRoomRule{SCENE_SACRED_FOREST_MEADOW, "scenes/shared/spot05_scene/spot05_room_0",
                  "scenes/shared/spot05_scene/spot05_room_0", 7, 27, 0x1bd213eea5fb0ea0ULL,
                  {1, false, true}, meadowSlots},
    EnemyRoomRule{SCENE_DODONGOS_CAVERN, "scenes/nonmq/ddan_scene/ddan_room_0",
                  "scenes/nonmq/ddan_scene/ddan_room_0", 6, 30, 0xaa69351ce872c943ULL,
                  {1, false, true}, cavernSlots},
};

constexpr u8 riverExpandedSlots[]{4, 42, 43};
constexpr u8 meadowExpandedSlots[]{7, 8, 9, 10};

constexpr auto WithSetupAndSlots(EnemyRoomRule room, RequestedSetup setup, std::span<const u8> slots) {
    room.setup = setup;
    room.slots = slots;
    return room;
}

constexpr std::array enemyRoomsV4{
    WithSetupAndSlots(enemyRoomsV3[0], {0, false, false}, riverExpandedSlots),
    WithSetupAndSlots(enemyRoomsV3[0], {1, false, true}, riverExpandedSlots),
    enemyRoomsV3[1],
    WithSetupAndSlots(enemyRoomsV3[2], {0, false, false}, meadowExpandedSlots),
    WithSetupAndSlots(enemyRoomsV3[2], {1, false, true}, meadowExpandedSlots),
    enemyRoomsV3[3],
    enemyRoomsV3[5],
    WithSetupAndSlots(enemyRoomsV3[3], {2, true, false}, cavernSlots),
    WithSetupAndSlots(enemyRoomsV3[3], {3, true, true}, cavernSlots),
};

// The shared River layout has exact archive and live water checks in each
// layout. MQ admission is isolated to the new combined diagnostic.
constexpr u8 mqDekuEntranceSlots[]{1};
constexpr u8 mqDekuBasementSlots[]{0};
constexpr std::array enemyRoomsV6Mq{
    WithSetupAndSlots(enemyRoomsV3[0], {0, false, false}, riverExpandedSlots),
    WithSetupAndSlots(enemyRoomsV3[0], {1, false, true}, riverExpandedSlots),
    EnemyRoomRule{SCENE_DEKU_TREE, "scenes/mq/ydan_scene/ydan_room_0",
                  "scenes/mq/ydan_scene/ydan_room_0", 6, 33, 0xefc8a664b5bd7954ULL,
                  {0, false, false}, mqDekuEntranceSlots},
    EnemyRoomRule{SCENE_DEKU_TREE, "scenes/mq/ydan_scene/ydan_room_5",
                  "scenes/mq/ydan_scene/ydan_room_5", 6, 18, 0x621f19fd990224efULL,
                  {0, false, false}, mqDekuBasementSlots, 5},
};

// Carry the reviewed destinations forward into the Rules 5 diagnostic.
// New destinations require their own room and encounter evidence.
constexpr u8 jabuRoomOneSlots[]{1};
constexpr u8 jabuRoomZeroSlots[]{3, 4};
constexpr u8 jabuRoomFourteenSlots[]{15};
constexpr auto enemyRoomsV5 = std::array{
    enemyRoomsV4[0], enemyRoomsV4[1], enemyRoomsV4[2], enemyRoomsV4[3], enemyRoomsV4[4],
    enemyRoomsV4[5], enemyRoomsV4[6], enemyRoomsV4[7], enemyRoomsV4[8],
    EnemyRoomRule{SCENE_JABU_JABU, "scenes/nonmq/bdan_scene/bdan_room_1",
                  "scenes/nonmq/bdan_scene/bdan_room_1", 7, 8, 0xbb7737c0ab245fb9ULL,
                  {0, false, false}, jabuRoomOneSlots, 1},
    EnemyRoomRule{SCENE_JABU_JABU, "scenes/nonmq/bdan_scene/bdan_room_0",
                  "scenes/nonmq/bdan_scene/bdan_room_0", 7, 5, 0x49485faeeaf0a57dULL,
                  {0, false, false}, jabuRoomZeroSlots},
    EnemyRoomRule{SCENE_JABU_JABU, "scenes/nonmq/bdan_scene/bdan_room_14",
                  "scenes/nonmq/bdan_scene/bdan_room_14", 7, 17, 0x014b5831e956098fULL,
                  {0, false, false}, jabuRoomFourteenSlots, 14},
};

constexpr u8 jabuRoomTwoSlots[]{6};
constexpr auto enemyRoomsV6 = [] {
    std::array<EnemyRoomRule, enemyRoomsV5.size() + 1> rooms{};
    std::copy(enemyRoomsV5.begin(), enemyRoomsV5.end(), rooms.begin());
    rooms.back() = EnemyRoomRule{SCENE_JABU_JABU, "scenes/nonmq/bdan_scene/bdan_room_2",
                                "scenes/nonmq/bdan_scene/bdan_room_2", 7, 8, 0x3137ee2f3d64ea70ULL,
                                {0, false, false}, jabuRoomTwoSlots, 2};
    return rooms;
}();

constexpr u8 originalDekuSlots[]{11, 13};
constexpr auto enemyRoomsV7 = [] {
    std::array<EnemyRoomRule, enemyRoomsV6.size() + 1> rooms{};
    std::copy(enemyRoomsV6.begin(), enemyRoomsV6.end(), rooms.begin());
    rooms.back() = EnemyRoomRule{SCENE_DEKU_TREE, "scenes/nonmq/ydan_scene/ydan_room_0",
                                "scenes/nonmq/ydan_scene/ydan_room_0", 6, 27, 0xb09c5ebed8302d17ULL,
                                {0, false, false}, originalDekuSlots};
    return rooms;
}();
constexpr u8 mqDekuFirstClimbSlots[]{3};
constexpr u8 mqDekuSideRoomSlots[]{2};
constexpr std::array enemyRoomsV7Mq{
    enemyRoomsV6Mq[0], enemyRoomsV6Mq[1], enemyRoomsV6Mq[2], enemyRoomsV6Mq[3],
    EnemyRoomRule{SCENE_DEKU_TREE, "scenes/mq/ydan_scene/ydan_room_1",
                  "scenes/mq/ydan_scene/ydan_room_1", 6, 12, 0x0ecbf61bf37dcd95ULL,
                  {0, false, false}, mqDekuFirstClimbSlots, 1},
    EnemyRoomRule{SCENE_DEKU_TREE, "scenes/mq/ydan_scene/ydan_room_8",
                  "scenes/mq/ydan_scene/ydan_room_8", 6, 11, 0x0daa03b2362940e8ULL,
                  {0, false, false}, mqDekuSideRoomSlots, 8},
};

constexpr u8 fireUpperMazeSlots[]{0, 1, 3};
constexpr auto enemyRoomsV8 = [] {
    std::array<EnemyRoomRule, enemyRoomsV7.size() + 1> rooms{};
    std::copy(enemyRoomsV7.begin(), enemyRoomsV7.end(), rooms.begin());
    rooms.back() = EnemyRoomRule{SCENE_FIRE_TEMPLE, "scenes/nonmq/HIDAN_scene/HIDAN_room_16",
                                "scenes/nonmq/HIDAN_scene/HIDAN_room_16", 6, 10, 0x8f29dfeeb80f04a3ULL,
                                {2, true, false}, fireUpperMazeSlots, 16};
    return rooms;
}();
constexpr u8 mqIceEntranceHallSlots[]{0};
constexpr u8 mqIceSideRoomSlots[]{3};
constexpr u8 mqIceBoulderHallSlots[]{0};
constexpr auto enemyRoomsV8Mq = [] {
    std::array<EnemyRoomRule, enemyRoomsV7Mq.size() + 3> rooms{};
    std::copy(enemyRoomsV7Mq.begin(), enemyRoomsV7Mq.end(), rooms.begin());
    rooms[enemyRoomsV7Mq.size()] = EnemyRoomRule{
        SCENE_ICE_CAVERN, "scenes/mq/ice_doukutu_scene/ice_doukutu_room_1",
        "scenes/mq/ice_doukutu_scene/ice_doukutu_room_1", 7, 12, 0x18612d172b974b07ULL,
        {2, true, false}, mqIceEntranceHallSlots, 1};
    rooms[enemyRoomsV7Mq.size() + 1] = EnemyRoomRule{
        SCENE_ICE_CAVERN, "scenes/mq/ice_doukutu_scene/ice_doukutu_room_5",
        "scenes/mq/ice_doukutu_scene/ice_doukutu_room_5", 7, 18, 0x84cfac07b2d3186dULL,
        {2, true, false}, mqIceSideRoomSlots, 5};
    rooms.back() = EnemyRoomRule{SCENE_ICE_CAVERN, "scenes/mq/ice_doukutu_scene/ice_doukutu_room_8",
                                "scenes/mq/ice_doukutu_scene/ice_doukutu_room_8", 7, 6, 0xc2b38765a2e1c676ULL,
                                {2, true, false}, mqIceBoulderHallSlots, 8};
    return rooms;
}();

constexpr auto enemyRoomsV9 = [] {
    std::array<EnemyRoomRule, enemyRoomsV8.size() + 1> rooms{};
    std::copy(enemyRoomsV8.begin(), enemyRoomsV8.end(), rooms.begin());
    rooms.back() = WithSetupAndSlots(enemyRoomsV8.back(), {3, true, true}, fireUpperMazeSlots);
    return rooms;
}();
constexpr u8 mqMeadowSlots[]{7, 9, 10};
constexpr auto enemyRoomsV9Mq = [] {
    std::array<EnemyRoomRule, enemyRoomsV8Mq.size() + 5> rooms{};
    std::copy(enemyRoomsV8Mq.begin(), enemyRoomsV8Mq.end(), rooms.begin());
    for (size_t i = 0; i < 3; ++i) {
        const auto& rule = enemyRoomsV8Mq[enemyRoomsV7Mq.size() + i];
        rooms[enemyRoomsV8Mq.size() + i] = WithSetupAndSlots(rule, {3, true, true}, rule.slots);
    }
    rooms[enemyRoomsV8Mq.size() + 3] = WithSetupAndSlots(enemyRoomsV3[2], {0, false, false}, mqMeadowSlots);
    rooms[enemyRoomsV8Mq.size() + 4] = WithSetupAndSlots(enemyRoomsV3[2], {1, false, true}, mqMeadowSlots);
    return rooms;
}();


constexpr u8 waterSideRoomSlots[]{2};
constexpr auto enemyRoomsV10 = [] {
    std::array<EnemyRoomRule, enemyRoomsV9.size() + 1> rooms{};
    std::copy(enemyRoomsV9.begin(), enemyRoomsV9.end(), rooms.begin());
    rooms.back() = EnemyRoomRule{SCENE_WATER_TEMPLE, "scenes/nonmq/MIZUsin_scene/MIZUsin_room_3",
                                "scenes/nonmq/MIZUsin_scene/MIZUsin_room_3", 6, 15, 0xbe6de535a28c27a8ULL,
                                {2, true, false}, waterSideRoomSlots, 3};
    return rooms;
}();
constexpr u8 mqIceUpperHallSlots[]{0};
constexpr auto enemyRoomsV10Mq = [] {
    std::array<EnemyRoomRule, enemyRoomsV9Mq.size() + 1> rooms{};
    std::copy(enemyRoomsV9Mq.begin(), enemyRoomsV9Mq.end(), rooms.begin());
    rooms.back() = EnemyRoomRule{SCENE_ICE_CAVERN, "scenes/mq/ice_doukutu_scene/ice_doukutu_room_9",
                                "scenes/mq/ice_doukutu_scene/ice_doukutu_room_9", 7, 19, 0x0d1e23c329e101f9ULL,
                                {2, true, false}, mqIceUpperHallSlots, 9};
    return rooms;
}();

constexpr u8 waterSideRoomSlotsV11[]{2, 3};
constexpr u8 waterShellBladeSlots[]{0};
constexpr u8 waterUpperShellBladeSlots[]{3};
constexpr u8 originalIceEntranceHallSlots[]{11};
constexpr auto enemyRoomsV11 = [] {
    std::array<EnemyRoomRule, enemyRoomsV10.size() + 3> rooms{};
    std::copy(enemyRoomsV10.begin(), enemyRoomsV10.end(), rooms.begin());
    for (auto& rule : rooms) {
        if (rule.scene == SCENE_WATER_TEMPLE && rule.room == 3) {
            rule.slots = waterSideRoomSlotsV11;
        }
    }
    rooms[enemyRoomsV10.size()] = EnemyRoomRule{
        SCENE_WATER_TEMPLE, "scenes/nonmq/MIZUsin_scene/MIZUsin_room_15",
        "scenes/nonmq/MIZUsin_scene/MIZUsin_room_15", 6, 6, 0xcfc1308a76f342b8ULL,
        {2, true, false}, waterShellBladeSlots, 15};
    rooms[enemyRoomsV10.size() + 1] = EnemyRoomRule{
        SCENE_WATER_TEMPLE, "scenes/nonmq/MIZUsin_scene/MIZUsin_room_6",
        "scenes/nonmq/MIZUsin_scene/MIZUsin_room_6", 6, 13, 0x7b74509d3a251a89ULL,
        {2, true, false}, waterUpperShellBladeSlots, 6};
    rooms.back() = EnemyRoomRule{
        SCENE_ICE_CAVERN, "scenes/nonmq/ice_doukutu_scene/ice_doukutu_room_1",
        "scenes/nonmq/ice_doukutu_scene/ice_doukutu_room_1", 7, 14, 0x70462222898563afULL,
        {2, true, false}, originalIceEntranceHallSlots, 1};
    return rooms;
}();

constexpr u8 mqIceFloorSlotsV11[]{0, 1};
constexpr u8 mqIceNightUpperHallSlotsV11[]{1};
constexpr auto enemyRoomsV11Mq = [] {
    std::array<EnemyRoomRule, enemyRoomsV10Mq.size() + 1> rooms{};
    std::copy(enemyRoomsV10Mq.begin(), enemyRoomsV10Mq.end(), rooms.begin());
    for (auto& rule : rooms) {
        if (rule.scene == SCENE_ICE_CAVERN &&
            (rule.room == 8 || (rule.room == 9 && rule.setup.layer == 2))) {
            rule.slots = mqIceFloorSlotsV11;
        }
    }
    rooms.back() = WithSetupAndSlots(enemyRoomsV10Mq.back(), {3, true, true}, mqIceNightUpperHallSlotsV11);
    return rooms;
}();

constexpr u8 waterStingerPoolSlots[]{3, 7};
constexpr u8 waterUpperShellBladeSlotsV12[]{0, 1};
constexpr u8 fireSlugHallSlots[]{0};
constexpr u8 fireKeeseHallSlots[]{0};
constexpr auto enemyRoomsV12 = [] {
    std::array<EnemyRoomRule, enemyRoomsV11.size() + 3> rooms{};
    std::copy(enemyRoomsV11.begin(), enemyRoomsV11.end(), rooms.begin());
    for (auto& rule : rooms) {
        if (rule.scene == SCENE_WATER_TEMPLE && rule.room == 15) rule.slots = waterUpperShellBladeSlotsV12;
    }
    rooms[enemyRoomsV11.size()] = EnemyRoomRule{
        SCENE_FIRE_TEMPLE, "scenes/nonmq/HIDAN_scene/HIDAN_room_4",
        "scenes/nonmq/HIDAN_scene/HIDAN_room_4", 6, 11, 0xdf4e16a6f1c64e50ULL,
        {2, true, false}, fireSlugHallSlots, 4};
    rooms[enemyRoomsV11.size() + 1] = EnemyRoomRule{
        SCENE_FIRE_TEMPLE, "scenes/nonmq/HIDAN_scene/HIDAN_room_21",
        "scenes/nonmq/HIDAN_scene/HIDAN_room_21", 6, 9, 0xc666f4cbe05d97f7ULL,
        {2, true, false}, fireKeeseHallSlots, 21};
    rooms.back() = EnemyRoomRule{
        SCENE_WATER_TEMPLE, "scenes/nonmq/MIZUsin_scene/MIZUsin_room_12",
        "scenes/nonmq/MIZUsin_scene/MIZUsin_room_12", 6, 12, 0x1ba1c4fba7bcb4e2ULL,
        {2, true, false}, waterStingerPoolSlots, 12};
    return rooms;
}();
constexpr u8 mqIceMapWolfosSlots[]{11};
constexpr auto enemyRoomsV12Mq = [] {
    std::array<EnemyRoomRule, enemyRoomsV11Mq.size() + 1> rooms{};
    std::copy(enemyRoomsV11Mq.begin(), enemyRoomsV11Mq.end(), rooms.begin());
    rooms.back() = EnemyRoomRule{
        SCENE_ICE_CAVERN, "scenes/mq/ice_doukutu_scene/ice_doukutu_room_11",
        "scenes/mq/ice_doukutu_scene/ice_doukutu_room_11", 7, 17, 0x9bc823ceac4ae142ULL,
        {2, true, false}, mqIceMapWolfosSlots, 11};
    return rooms;
}();

constexpr u8 fireSlugHallSlotsV13[]{0, 3};
constexpr u8 originalCavernBabyDodongoSlots[]{2, 4};
constexpr auto enemyRoomsV13 = [] {
    std::array<EnemyRoomRule, enemyRoomsV12.size() + 1> rooms{};
    std::copy(enemyRoomsV12.begin(), enemyRoomsV12.end(), rooms.begin());
    for (auto& room : rooms) {
        if (room.scene == SCENE_FIRE_TEMPLE && room.room == 4) room.slots = fireSlugHallSlotsV13;
    }
    rooms.back() = EnemyRoomRule{
        SCENE_DODONGOS_CAVERN, "scenes/nonmq/ddan_scene/ddan_room_1",
        "scenes/nonmq/ddan_scene/ddan_room_1", 6, 20, 0x82307b1d5881e49aULL,
        {2, true, false}, originalCavernBabyDodongoSlots, 1};
    return rooms;
}();

constexpr u8 originalCavernRules14Slots[]{4};
constexpr auto enemyRoomsV14 = [] {
    auto rooms = enemyRoomsV13;
    // The other anchor spawned, but the integrated combat replay could not
    // verify cleanup with the full room population present.
    for (auto& room : rooms) {
        if (room.scene == SCENE_DODONGOS_CAVERN && room.room == 1) room.slots = originalCavernRules14Slots;
    }
    return rooms;
}();

constexpr u8 mqSpiritSlugSlots[]{1};
constexpr u8 mqCastleSlugSlots[]{9};
constexpr u8 mqCavernLobbySlots[]{5, 6};
constexpr u8 mqCavernUpperHallSlots[]{8, 9};
constexpr auto enemyRoomsV13Mq = [] {
    std::array<EnemyRoomRule, enemyRoomsV12Mq.size() + 4> rooms{};
    std::copy(enemyRoomsV12Mq.begin(), enemyRoomsV12Mq.end(), rooms.begin());
    rooms[enemyRoomsV12Mq.size()] = EnemyRoomRule{
        SCENE_SPIRIT_TEMPLE, "scenes/mq/jyasinzou_scene/jyasinzou_room_23",
        "scenes/mq/jyasinzou_scene/jyasinzou_room_23", 6, 22, 0x2e254429a783452eULL,
        {2, true, false}, mqSpiritSlugSlots, 23};
    rooms[enemyRoomsV12Mq.size() + 1] = EnemyRoomRule{
        SCENE_INSIDE_GANONS_CASTLE, "scenes/mq/ganontika_scene/ganontika_room_17",
        "scenes/mq/ganontika_scene/ganontika_room_17", 6, 20, 0x205aa5b629fcc395ULL,
        {2, true, false}, mqCastleSlugSlots, 17};
    rooms[enemyRoomsV12Mq.size() + 2] = EnemyRoomRule{
        SCENE_DODONGOS_CAVERN, "scenes/mq/ddan_scene/ddan_room_1",
        "scenes/mq/ddan_scene/ddan_room_1", 6, 27, 0xca15dcf457afe68fULL,
        {2, true, false}, mqCavernLobbySlots, 1};
    rooms.back() = EnemyRoomRule{
        SCENE_DODONGOS_CAVERN, "scenes/mq/ddan_scene/ddan_room_10",
        "scenes/mq/ddan_scene/ddan_room_10", 6, 20, 0x10303674831c6494ULL,
        {2, true, false}, mqCavernUpperHallSlots, 10};
    return rooms;
}();

constexpr u8 kokiriScrubSlots[]{4, 5};
constexpr EnemyRoomRule kokiriAdultDayRule{
    SCENE_KOKIRI_FOREST, "scenes/shared/spot04_scene/spot04_room_0",
    "scenes/shared/spot04_scene/spot04_room_0Set_0005A0", 6, 36, 0x09a68054ca81718bULL,
    {2, true, false}, kokiriScrubSlots, 0};

constexpr auto enemyRoomsV15 = [] {
    std::array<EnemyRoomRule, enemyRoomsV14.size() + 1> rooms{};
    std::copy(enemyRoomsV14.begin(), enemyRoomsV14.end(), rooms.begin());
    rooms.back() = kokiriAdultDayRule;
    return rooms;
}();

constexpr auto enemyRoomsV15Mq = [] {
    std::array<EnemyRoomRule, enemyRoomsV13Mq.size() + 1> rooms{};
    std::copy(enemyRoomsV13Mq.begin(), enemyRoomsV13Mq.end(), rooms.begin());
    // The MQ-only archive uses a different path to the independently verified
    // shared actor list. With both archives installed the Original header wins.
    rooms.back() = kokiriAdultDayRule;
    rooms.back().alternateHeader = "scenes/shared/spot04_scene/spot04_room_0Set_0006B0";
    return rooms;
}();

constexpr u8 fireEntranceBubbleSlots[]{1, 5};
constexpr u8 fireUpperKeeseRules16Slots[]{0, 1};
constexpr u8 cavernChildFireKeeseSlots[]{2};
constexpr u8 cavernChildUpperHallSlots[]{1};
constexpr u8 originalIceEntranceRules16Slots[]{10, 11};
constexpr u8 shadowTrialFreezardSlots[]{3};
constexpr auto enemyRoomsV16 = [] {
    std::array<EnemyRoomRule, enemyRoomsV15.size() + 4> rooms{};
    std::copy(enemyRoomsV15.begin(), enemyRoomsV15.end(), rooms.begin());
    for (auto& room : rooms) {
        if (room.scene == SCENE_ICE_CAVERN && room.room == 1 && room.setup.layer == 2) {
            room.slots = originalIceEntranceRules16Slots;
        } else if (room.scene == SCENE_FIRE_TEMPLE && room.room == 21 && room.setup.layer == 2) {
            room.slots = fireUpperKeeseRules16Slots;
        }
    }
    rooms[enemyRoomsV15.size()] = EnemyRoomRule{
        SCENE_FIRE_TEMPLE, "scenes/nonmq/HIDAN_scene/HIDAN_room_1",
        "scenes/nonmq/HIDAN_scene/HIDAN_room_1", 6, 30, 0x36d1a229590f278cULL,
        {2, true, false}, fireEntranceBubbleSlots, 1};
    rooms[enemyRoomsV15.size() + 1] = EnemyRoomRule{
        SCENE_DODONGOS_CAVERN, "scenes/nonmq/ddan_scene/ddan_room_1",
        "scenes/nonmq/ddan_scene/ddan_room_1", 6, 20, 0x82307b1d5881e49aULL,
        {0, false, false}, cavernChildFireKeeseSlots, 1};
    rooms[enemyRoomsV15.size() + 2] = EnemyRoomRule{
        SCENE_DODONGOS_CAVERN, "scenes/nonmq/ddan_scene/ddan_room_10",
        "scenes/nonmq/ddan_scene/ddan_room_10", 6, 8, 0x5cb7cc29e0d3486aULL,
        {0, false, false}, cavernChildUpperHallSlots, 10};
    rooms.back() = EnemyRoomRule{
        SCENE_INSIDE_GANONS_CASTLE, "scenes/nonmq/ganontika_scene/ganontika_room_12",
        "scenes/nonmq/ganontika_scene/ganontika_room_12", 6, 37, 0xdc080f7c58f9ae57ULL,
        {2, true, false}, shadowTrialFreezardSlots, 12};
    return rooms;
}();

constexpr u8 mqCavernChildLobbySlots[]{5};
constexpr u8 shadowTemplePerchingKeeseSlots[]{3};
constexpr auto enemyRoomsV19 = [] {
    std::array<EnemyRoomRule, enemyRoomsV16.size() + 1> rooms{};
    std::copy(enemyRoomsV16.begin(), enemyRoomsV16.end(), rooms.begin());
    rooms.back() = EnemyRoomRule{
        SCENE_SHADOW_TEMPLE, "scenes/nonmq/HAKAdan_scene/HAKAdan_room_16",
        "scenes/nonmq/HAKAdan_scene/HAKAdan_room_16", 6, 13, 0xf4b1f10c5753d368ULL,
        {2, true, false}, shadowTemplePerchingKeeseSlots, 16};
    return rooms;
}();

constexpr auto WithFireEntranceSlots(std::span<const u8> slots) {
    auto rooms = enemyRoomsV19;
    for (auto& room : rooms) {
        if (room.scene == SCENE_FIRE_TEMPLE && room.room == 1 && room.setup.layer == 2) {
            room.slots = slots;
        }
    }
    return rooms;
}

constexpr u8 fireEntranceBubbleSlotsV21[]{1, 5, 12};
constexpr u8 fireEntranceBubbleSlotsV22[]{1, 5, 12, 16};
constexpr u8 fireEntranceBubbleSlotsV23[]{1, 5, 12, 16, 22};
constexpr auto enemyRoomsV21 = WithFireEntranceSlots(fireEntranceBubbleSlotsV21);
constexpr auto enemyRoomsV22 = WithFireEntranceSlots(fireEntranceBubbleSlotsV22);
constexpr auto enemyRoomsV23 = WithFireEntranceSlots(fireEntranceBubbleSlotsV23);
constexpr u8 originalCavernChildLobbySlotsV24[]{2, 3};
constexpr auto enemyRoomsV24 = [] {
    auto rooms = enemyRoomsV23;
    for (auto& room : rooms) {
        if (room.scene == SCENE_DODONGOS_CAVERN && room.room == 1 && room.setup.layer == 0) {
            room.slots = originalCavernChildLobbySlotsV24;
        }
    }
    return rooms;
}();

constexpr u8 mqCavernChildUpperHallSlots[]{8};
constexpr auto enemyRoomsV16Mq = [] {
    std::array<EnemyRoomRule, enemyRoomsV15Mq.size() + 2> rooms{};
    std::copy(enemyRoomsV15Mq.begin(), enemyRoomsV15Mq.end(), rooms.begin());
    for (const auto& room : enemyRoomsV15Mq) {
        if (room.scene != SCENE_DODONGOS_CAVERN || room.setup.layer != 2) continue;
        if (room.room == 1) {
            rooms[enemyRoomsV15Mq.size()] = WithSetupAndSlots(room, {0, false, false}, mqCavernChildLobbySlots);
        } else if (room.room == 10) {
            rooms.back() = WithSetupAndSlots(room, {0, false, false}, mqCavernChildUpperHallSlots);
        }
    }
    return rooms;
}();

constexpr u8 mqIceClearRoomSlotsV25[]{5};
constexpr auto enemyRoomsV25Mq = [] {
    std::array<EnemyRoomRule, enemyRoomsV16Mq.size() + 1> rooms{};
    std::copy(enemyRoomsV16Mq.begin(), enemyRoomsV16Mq.end(), rooms.begin());
    rooms.back() = EnemyRoomRule{
        SCENE_ICE_CAVERN, "scenes/mq/ice_doukutu_scene/ice_doukutu_room_3",
        "scenes/mq/ice_doukutu_scene/ice_doukutu_room_3", 7, 19, 0xc4c129e5c15fa234ULL,
        {2, true, false}, mqIceClearRoomSlotsV25, 3};
    return rooms;
}();

constexpr u8 mqCavernChildUpperHallSlotsV26[]{8, 10};
constexpr auto enemyRoomsV26Mq = [] {
    auto rooms = enemyRoomsV25Mq;
    for (auto& room : rooms) {
        if (room.scene == SCENE_DODONGOS_CAVERN && room.room == 10 && room.setup.layer == 0) {
            room = WithSetupAndSlots(room, room.setup, mqCavernChildUpperHallSlotsV26);
        }
    }
    return rooms;
}();

constexpr u8 forestEntranceSlotsV27[]{1};
constexpr auto enemyRoomsV27 = [] {
    std::array<EnemyRoomRule, enemyRoomsV24.size() + 1> rooms{};
    std::copy(enemyRoomsV24.begin(), enemyRoomsV24.end(), rooms.begin());
    rooms.back() = EnemyRoomRule{
        SCENE_FOREST_TEMPLE, "scenes/nonmq/Bmori1_scene/Bmori1_room_0",
        "scenes/nonmq/Bmori1_scene/Bmori1_room_0", 6, 4, 0x808cf68ef54ecd6cULL,
        {2, true, false}, forestEntranceSlotsV27, 0};
    return rooms;
}();

constexpr u8 originalIceEntranceHallSlotsV28[]{10, 11, 12};
constexpr auto enemyRoomsV28 = [] {
    auto rooms = enemyRoomsV27;
    for (auto& room : rooms) {
        if (room.scene == SCENE_ICE_CAVERN && room.room == 1 && room.setup.layer == 2) {
            room.slots = originalIceEntranceHallSlotsV28;
        }
    }
    return rooms;
}();

struct EnemyVariantRule {
    AuthoredReplacement source;
    AuthoredReplacement target;
    s16 sourceBank;
    s16 targetBank;
    EnemyTerrain terrain;
};

constexpr EnemyVariantRule shadowTrialFreezard{
    {ACTOR_EN_RR, -1}, {ACTOR_EN_FZ, -1}, OBJECT_RR, OBJECT_FZ, EnemyTerrain::Ground};

constexpr std::array enemyVariants{
    EnemyVariantRule{{ACTOR_EN_OKUTA, -256}, {ACTOR_EN_TITE, -2}, OBJECT_OKUTA, OBJECT_TITE, EnemyTerrain::Water},
    EnemyVariantRule{{ACTOR_EN_TITE, -2}, {ACTOR_EN_OKUTA, -256}, OBJECT_TITE, OBJECT_OKUTA, EnemyTerrain::Water},
    // The low bytes preserve the combat body, collider, native children and
    // death behavior. Only shots per round / beam sight range are reduced.
    EnemyVariantRule{{ACTOR_EN_DEKUNUTS, 0x300}, {ACTOR_EN_DEKUNUTS, -256}, OBJECT_DEKUNUTS, OBJECT_DEKUNUTS,
                     EnemyTerrain::Ground},
    EnemyVariantRule{{ACTOR_EN_VM, 0x501}, {ACTOR_EN_VM, 0x401}, OBJECT_VM, OBJECT_VM, EnemyTerrain::Ground},
};

constexpr std::array jabuVariants{
    EnemyVariantRule{{ACTOR_EN_BILI, -1}, {ACTOR_EN_BUBBLE, -1}, OBJECT_BL, OBJECT_BUBBLE, EnemyTerrain::JabuAir},
    EnemyVariantRule{{ACTOR_EN_BUBBLE, -1}, {ACTOR_EN_BILI, -1}, OBJECT_BUBBLE, OBJECT_BL, EnemyTerrain::JabuAir},
};

constexpr EnemyVariantRule biriToAirStinger{
    {ACTOR_EN_BILI, -1}, {ACTOR_EN_EIYER, 10}, OBJECT_BL, OBJECT_EI, EnemyTerrain::JabuAir};

constexpr EnemyVariantRule mqDekuEntranceVariant{
    {ACTOR_EN_KAREBABA, 1}, {ACTOR_EN_DEKUBABA, 1}, OBJECT_DEKUBABA, OBJECT_DEKUBABA, EnemyTerrain::Ground};
constexpr EnemyVariantRule mqDekuBasementVariant{
    {ACTOR_EN_KAREBABA, 1}, {ACTOR_EN_DEKUBABA, 0}, OBJECT_DEKUBABA, OBJECT_DEKUBABA, EnemyTerrain::Ground};
constexpr EnemyVariantRule originalDekuWitheredVariant{
    {ACTOR_EN_DEKUBABA, 0}, {ACTOR_EN_KAREBABA, 1}, OBJECT_DEKUBABA, OBJECT_DEKUBABA, EnemyTerrain::Ground};
constexpr EnemyVariantRule mqDekuWitheredVariant{
    {ACTOR_EN_DEKUBABA, 1}, {ACTOR_EN_KAREBABA, 1}, OBJECT_DEKUBABA, OBJECT_DEKUBABA, EnemyTerrain::Ground};
constexpr EnemyVariantRule kokiriScrubToBaba{
    {ACTOR_EN_DEKUNUTS, -256}, {ACTOR_EN_DEKUBABA, 1}, OBJECT_DEKUNUTS, OBJECT_DEKUBABA, EnemyTerrain::Ground};

constexpr EnemyVariantRule fireBubbleToKeese{
    {ACTOR_EN_BB, -2}, {ACTOR_EN_FIREFLY, 3}, OBJECT_BB, OBJECT_FIREFLY, EnemyTerrain::JabuAir};
constexpr std::array fireBubbleAdultDayAlternatives{
    fireBubbleToKeese,
    EnemyVariantRule{{ACTOR_EN_BB, -2}, {ACTOR_EN_BW, -1}, OBJECT_BB, OBJECT_BW, EnemyTerrain::Ground},
};
constexpr EnemyVariantRule freezardToWolfos{
    {ACTOR_EN_FZ, 0}, {ACTOR_EN_WF, -255}, OBJECT_FZ, OBJECT_WF, EnemyTerrain::Ground};
constexpr EnemyVariantRule wolfosToFreezard{
    {ACTOR_EN_WF, -255}, {ACTOR_EN_FZ, 0}, OBJECT_WF, OBJECT_FZ, EnemyTerrain::Ground};

constexpr EnemyVariantRule tektiteToSpike{
    {ACTOR_EN_TITE, -2}, {ACTOR_EN_NY, 0}, OBJECT_TITE, OBJECT_NY, EnemyTerrain::Ground};
constexpr EnemyVariantRule freezardToIceKeese{
    {ACTOR_EN_FZ, 0}, {ACTOR_EN_FIREFLY, 4}, OBJECT_FZ, OBJECT_FIREFLY, EnemyTerrain::JabuAir};

constexpr EnemyVariantRule tektiteToShellBlade{
    {ACTOR_EN_TITE, -2}, {ACTOR_EN_SB, -1}, OBJECT_TITE, OBJECT_SB, EnemyTerrain::Ground};
constexpr std::array dryTektiteAlternatives{tektiteToSpike, tektiteToShellBlade};

constexpr EnemyVariantRule torchSlugToPerchingKeese{
    {ACTOR_EN_BW, -1}, {ACTOR_EN_FIREFLY, 3}, OBJECT_BW, OBJECT_FIREFLY, EnemyTerrain::JabuAir};
constexpr EnemyVariantRule perchingKeeseToTorchSlug{
    {ACTOR_EN_FIREFLY, 3}, {ACTOR_EN_BW, -1}, OBJECT_FIREFLY, OBJECT_BW, EnemyTerrain::Ground};
constexpr EnemyVariantRule likeLikeToPerchingKeese{
    {ACTOR_EN_RR, -1}, {ACTOR_EN_FIREFLY, 3}, OBJECT_RR, OBJECT_FIREFLY, EnemyTerrain::JabuAir};

constexpr EnemyVariantRule tektiteToWaterStinger{
    {ACTOR_EN_TITE, -2}, {ACTOR_EN_WEIYER, 0}, OBJECT_TITE, OBJECT_EI, EnemyTerrain::Water};
constexpr EnemyVariantRule wolfosToTektite{
    {ACTOR_EN_WF, -256}, {ACTOR_EN_TITE, -2}, OBJECT_WF, OBJECT_TITE, EnemyTerrain::Ground};

constexpr EnemyVariantRule freezardToTektite{
    {ACTOR_EN_FZ, 0}, {ACTOR_EN_TITE, -2}, OBJECT_FZ, OBJECT_TITE, EnemyTerrain::Ground};

constexpr std::array mqIceDayFreezardAlternatives{freezardToIceKeese, freezardToTektite};
constexpr EnemyVariantRule cavernBabyDodongoToPerchingKeese{
    {ACTOR_EN_DODOJR, -1}, {ACTOR_EN_FIREFLY, 3}, OBJECT_DODOJR, OBJECT_FIREFLY, EnemyTerrain::JabuAir};
constexpr std::array mqCavernBabyDodongoAlternatives{
    cavernBabyDodongoToPerchingKeese,
    EnemyVariantRule{{ACTOR_EN_DODOJR, -1}, {ACTOR_EN_ST, 0}, OBJECT_DODOJR, OBJECT_ST, EnemyTerrain::Ground},
};
constexpr std::array mqCavernUpperHallAlternatives{
    EnemyVariantRule{{ACTOR_EN_DODOJR, -1}, {ACTOR_EN_FIREFLY, 0}, OBJECT_DODOJR, OBJECT_FIREFLY,
                     EnemyTerrain::JabuAir},
    EnemyVariantRule{{ACTOR_EN_DODOJR, -1}, {ACTOR_EN_ST, 1}, OBJECT_DODOJR, OBJECT_ST, EnemyTerrain::Ground},
};
constexpr EnemyVariantRule originalCavernBabyDodongoToKeese{
    {ACTOR_EN_DODOJR, 0}, {ACTOR_EN_FIREFLY, 0}, OBJECT_DODOJR, OBJECT_FIREFLY, EnemyTerrain::JabuAir};

bool RoomHasIndependentShutters(const PlayState* play, s16 room, s16 expectedCount) {
    const auto& transitions = play->transiActorCtx;
    if (!transitions.list || transitions.numActors != expectedCount) return false;
    for (int index = 0; index < transitions.numActors; ++index) {
        const auto& entry = transitions.list[index];
        if (std::abs(entry.id) != ACTOR_DOOR_SHUTTER) continue;
        const auto type = (entry.params >> 6) & 0xF;
        // A plain clear shutter opens freely from side 0. A switch/clear
        // shutter uses the clear state from side 0.
        if ((type == 1 && entry.sides[1].room == room) ||
            (type == 7 && entry.sides[0].room == room)) return false;
    }
    return true;
}

std::optional<f32> StaticFloor(PlayState* play, f32 x, f32 y, f32 z) {
    Vec3f probe{x, y, z};
    CollisionPoly* polygon = nullptr;
    s32 background = -1;
    const f32 height = BgCheck_EntityRaycastFloor4(&play->colCtx, &polygon, &background, nullptr, &probe);
    if (!polygon || background != BGCHECK_SCENE || !std::isfinite(height)) return std::nullopt;
    return height;
}

bool WaterFootprint(PlayState* play, const OriginalSpawn& slot) {
    if (!play->colCtx.colHeader->waterBoxes) return false;
    const auto& pos = slot.position;
    f32 surface = 0;
    WaterBox* box = nullptr;
    if (!WaterBox_GetSurfaceImpl(play, &play->colCtx, pos[0], pos[2], &surface, &box) ||
        !std::isfinite(surface) || std::abs(surface - pos[1]) > 1.0f) return false;
    // Probe the water around the native origin and require exposed static land
    // within the attack window of the stationary variant.
    constexpr std::array<std::array<f32, 2>, 8> directions{{
        {1, 0}, {-1, 0}, {0, 1}, {0, -1}, {0.7071f, 0.7071f}, {-0.7071f, 0.7071f},
        {0.7071f, -0.7071f}, {-0.7071f, -0.7071f},
    }};
    const auto floor = StaticFloor(play, pos[0], surface + 1.0f, pos[2]);
    if (!floor || *floor >= surface - 5.0f || surface - *floor > 280.0f) return false;
    bool shore = false;
    for (const auto& direction : directions) {
        f32 nearSurface = 0;
        WaterBox* nearBox = nullptr;
        const f32 nearX = pos[0] + direction[0] * 48.0f;
        const f32 nearZ = pos[2] + direction[1] * 48.0f;
        if (!WaterBox_GetSurfaceImpl(play, &play->colCtx, nearX, nearZ, &nearSurface, &nearBox) ||
            nearBox != box || std::abs(nearSurface - surface) > 1.0f) return false;
        for (const f32 distance : {230.0f, 320.0f, 420.0f}) {
            const f32 x = pos[0] + direction[0] * distance;
            const f32 z = pos[2] + direction[1] * distance;
            const auto land = StaticFloor(play, x, surface + 100.0f, z);
            f32 water = 0;
            WaterBox* landBox = nullptr;
            if (land && *land >= surface - 8.0f &&
                (!WaterBox_GetSurfaceImpl(play, &play->colCtx, x, z, &water, &landBox) || *land >= water)) {
                shore = true;
            }
        }
    }
    return shore;
}

bool DryFootprint(PlayState* play, const OriginalSpawn& slot) {
    const auto& pos = slot.position;
    constexpr std::array<std::array<f32, 2>, 5> samples{{{0, 0}, {24, 0}, {-24, 0}, {0, 24}, {0, -24}}};
    for (const auto& offset : samples) {
        const f32 x = pos[0] + offset[0];
        const f32 z = pos[2] + offset[1];
        const auto floor = StaticFloor(play, x, pos[1] + 16.0f, z);
        if (!floor || std::abs(*floor - pos[1]) > 12.0f) return false;
        f32 surface = 0;
        WaterBox* box = nullptr;
        if (play->colCtx.colHeader->waterBoxes &&
            WaterBox_GetSurfaceImpl(play, &play->colCtx, x, z, &surface, &box) && surface > *floor) return false;
    }
    return true;
}

bool JabuAirFootprint(PlayState* play, const OriginalSpawn& slot, f32 expectedFloor) {
    const auto& pos = slot.position;
    constexpr std::array<std::array<f32, 2>, 5> offsets{{{0, 0}, {32, 0}, {-32, 0}, {0, 32}, {0, -32}}};
    for (const auto& offset : offsets) {
        const f32 x = pos[0] + offset[0];
        const f32 z = pos[2] + offset[1];
        const auto floor = StaticFloor(play, x, pos[1] + 32.0f, z);
        if (!floor || std::abs(*floor - expectedFloor) > 4.0f) return false;
        f32 surface = 0;
        WaterBox* box = nullptr;
        if (play->colCtx.colHeader->waterBoxes &&
            WaterBox_GetSurfaceImpl(play, &play->colCtx, x, z, &surface, &box) && surface > *floor) return false;
        Vec3f lower{x, *floor + 16.0f, z};
        Vec3f upper{x, pos[1] + 48.0f, z};
        Vec3f hit{};
        CollisionPoly* polygon = nullptr;
        s32 background = -1;
        if (BgCheck_EntityLineTest1(&play->colCtx, &lower, &upper, &hit, &polygon, true, true, true, false,
                                    &background)) return false;
    }
    return true;
}

bool JabuHasAuthoredShutters(const PlayState* play, s16 room) {
    // Neither swap touches an enemy-clear encounter. The entrance shutter
    // still uses the tall switch at 0x3B.
    constexpr std::array<std::array<s16, 3>, 5> roomOne{{
        {1, 0, 187}, {2, 1, 63}, {4, 1, 63}, {5, 1, 186}, {1, 14, 188},
    }};
    constexpr std::array<std::array<s16, 3>, 1> roomZero{{{1, 0, 187}}};
    constexpr std::array<std::array<s16, 3>, 2> roomFourteen{{{14, 3, 63}, {1, 14, 188}}};
    const std::span<const std::array<s16, 3>> expected = room == 0
        ? std::span<const std::array<s16, 3>>{roomZero}
        : room == 1 ? std::span<const std::array<s16, 3>>{roomOne}
                    : std::span<const std::array<s16, 3>>{roomFourteen};
    const auto& transitions = play->transiActorCtx;
    if (!transitions.list || transitions.numActors != 22 || play->roomCtx.curRoom.behaviorType1 != 1 ||
        play->roomCtx.curRoom.behaviorType2 != 0) return false;
    size_t next = 0;
    for (int i = 0; i < transitions.numActors; ++i) {
        const auto& entry = transitions.list[i];
        if (entry.sides[0].room != room && entry.sides[1].room != room) continue;
        if (next == expected.size() || std::abs(entry.id) != ACTOR_DOOR_SHUTTER ||
            expected[next] != std::array<s16, 3>{entry.sides[0].room, entry.sides[1].room, entry.params}) return false;
        ++next;
    }
    return next == expected.size();
}

bool JabuRoomTwoHasAuthoredTransitions(const PlayState* play) {
    // The ordinary shutters and floor passages do not use room clear.
    constexpr std::array<std::array<s16, 4>, 8> expected{{
        {2, 1, ACTOR_DOOR_SHUTTER, 63}, {7, 2, ACTOR_DOOR_SHUTTER, 63},
        {2, 3, ACTOR_EN_HOLL, 191}, {2, 3, ACTOR_EN_HOLL, 191},
        {2, 3, ACTOR_EN_HOLL, 191}, {2, 3, ACTOR_EN_HOLL, 191},
        {2, 3, ACTOR_EN_HOLL, 191}, {2, 3, ACTOR_EN_HOLL, 191},
    }};
    const auto& transitions = play->transiActorCtx;
    if (!transitions.list || transitions.numActors != 22 || play->roomCtx.curRoom.behaviorType1 != 1 ||
        play->roomCtx.curRoom.behaviorType2 != 0) return false;
    size_t next = 0;
    for (int index = 0; index < transitions.numActors; ++index) {
        const auto& entry = transitions.list[index];
        if (entry.sides[0].room != 2 && entry.sides[1].room != 2) continue;
        if (next == expected.size() ||
            expected[next] != std::array<s16, 4>{entry.sides[0].room, entry.sides[1].room,
                                                static_cast<s16>(std::abs(entry.id)), entry.params}) return false;
        ++next;
    }
    return next == expected.size();
}

std::optional<s16> FindSceneDonorRoom(PlayState* play, const RoomPool& destination, RequestedSetup setup,
                                     AuthoredReplacement variant) {
    if (HasAuthoredVariant(destination, variant)) return destination.key.room;
    if (!play->roomList) return std::nullopt;
    for (s32 room = 0; room < play->numRooms; ++room) {
        if (room == destination.key.room || !play->roomList[room].fileName) continue;
        const auto donor = std::dynamic_pointer_cast<SOH::Scene>(
            ResourceMgr_GetResourceByNameHandlingMQ(play->roomList[room].fileName));
        if (donor && HasResolvedAuthoredVariant(*donor, setup.layer, variant)) return static_cast<s16>(room);
    }
    return std::nullopt;
}
}

constexpr u8 rules50WaterEntrySlots[]{12, 13};
constexpr u8 rules50WaterUpperSlots[]{1};
constexpr auto enemyRoomsV50 = [] {
    std::array<EnemyRoomRule, enemyRoomsV28.size() + 2> rooms{};
    std::copy(enemyRoomsV28.begin(), enemyRoomsV28.end(), rooms.begin());
    rooms[enemyRoomsV28.size()] = {SCENE_WATER_TEMPLE,
        "scenes/nonmq/MIZUsin_scene/MIZUsin_room_0", "scenes/nonmq/MIZUsin_scene/MIZUsin_room_0",
        6, 28, 0x30d7c09f724c6dc2ULL, {2, true, false}, rules50WaterEntrySlots, 0};
    rooms.back() = {SCENE_WATER_TEMPLE,
        "scenes/nonmq/MIZUsin_scene/MIZUsin_room_10", "scenes/nonmq/MIZUsin_scene/MIZUsin_room_10",
        6, 7, 0xa3bca364e7e735d5ULL, {2, true, false}, rules50WaterUpperSlots, 10};
    return rooms;
}();

static std::span<const EnemyRoomRule> EnemyDiagnosticCatalog(u16 rulesVersion, bool masterQuest = false) {
    const s32 diagnosticMode = Rules16CompatibleMode(rulesVersion);
    if (UsesProductionEnemyCatalog(rulesVersion)) {
        if (!masterQuest && rulesVersion >= NEW_GAME_HYBRID_ENEMY_RULES_V50) return enemyRoomsV50;
        return masterQuest ? std::span<const EnemyRoomRule>{enemyRoomsV26Mq}
                           : std::span<const EnemyRoomRule>{enemyRoomsV28};
    }
    if (rulesVersion >= NEW_GAME_HYBRID_ENEMY_RULES_V19 && rulesVersion <= NEW_GAME_HYBRID_ENEMY_RULES_CURRENT &&
        !masterQuest && diagnosticMode == 33) {
        if (rulesVersion >= NEW_GAME_HYBRID_ENEMY_RULES_V28) return enemyRoomsV28;
        if (rulesVersion == NEW_GAME_HYBRID_ENEMY_RULES_V27) return enemyRoomsV27;
        if (rulesVersion >= NEW_GAME_HYBRID_ENEMY_RULES_V24) return enemyRoomsV24;
        if (rulesVersion == NEW_GAME_HYBRID_ENEMY_RULES_V23) return enemyRoomsV23;
        if (rulesVersion == NEW_GAME_HYBRID_ENEMY_RULES_V22) return enemyRoomsV22;
        return rulesVersion == NEW_GAME_HYBRID_ENEMY_RULES_V21 ? enemyRoomsV21 : enemyRoomsV19;
    }
    if (masterQuest && rulesVersion >= NEW_GAME_HYBRID_ENEMY_RULES_V25 &&
        rulesVersion <= NEW_GAME_HYBRID_ENEMY_RULES_CURRENT &&
        (diagnosticMode == 32 || diagnosticMode == 34)) {
        if (rulesVersion >= NEW_GAME_HYBRID_ENEMY_RULES_V26) return enemyRoomsV26Mq;
        return enemyRoomsV25Mq;
    }
    rulesVersion = BaseEnemyRulesVersion(rulesVersion);
    if (masterQuest) {
        if (rulesVersion == NEW_GAME_HYBRID_ENEMY_RULES_V6 && diagnosticMode == 11) return enemyRoomsV6Mq;
        if (rulesVersion == NEW_GAME_HYBRID_ENEMY_RULES_V7 && diagnosticMode == 13) return enemyRoomsV7Mq;
        if (rulesVersion == NEW_GAME_HYBRID_ENEMY_RULES_V8 && diagnosticMode == 15) return enemyRoomsV8Mq;
        if (rulesVersion == NEW_GAME_HYBRID_ENEMY_RULES_V9 && diagnosticMode == 17) return enemyRoomsV9Mq;
        if (rulesVersion == NEW_GAME_HYBRID_ENEMY_RULES_V10 && diagnosticMode == 19) return enemyRoomsV10Mq;
        if (rulesVersion == NEW_GAME_HYBRID_ENEMY_RULES_V11 && diagnosticMode == 21) return enemyRoomsV11Mq;
        if (rulesVersion == NEW_GAME_HYBRID_ENEMY_RULES_V12 && diagnosticMode == 23) return enemyRoomsV12Mq;
        if (rulesVersion == NEW_GAME_HYBRID_ENEMY_RULES_V13 && diagnosticMode == 25) return enemyRoomsV13Mq;
        if (rulesVersion == NEW_GAME_HYBRID_ENEMY_RULES_V14 && (diagnosticMode == 27 || diagnosticMode == 28)) {
            return enemyRoomsV13Mq;
        }
        if (rulesVersion == NEW_GAME_HYBRID_ENEMY_RULES_V16 && (diagnosticMode == 32 || diagnosticMode == 34)) {
            return enemyRoomsV16Mq;
        }
        if (rulesVersion == NEW_GAME_HYBRID_ENEMY_RULES_V15 && (diagnosticMode == 29 || diagnosticMode == 31)) {
            return enemyRoomsV15Mq;
        }
        return {};
    }
    if (rulesVersion == NEW_GAME_HYBRID_ENEMY_RULES_V2 && diagnosticMode == 3) {
        return enemyRoomsV2;
    }
    if (rulesVersion == NEW_GAME_HYBRID_ENEMY_RULES_V3 && (diagnosticMode == 4 || diagnosticMode == 5)) {
        return enemyRoomsV3;
    }
    if (rulesVersion == NEW_GAME_HYBRID_ENEMY_RULES_V4 && (diagnosticMode == 6 || diagnosticMode == 7)) {
        return enemyRoomsV4;
    }
    if (rulesVersion == NEW_GAME_HYBRID_ENEMY_RULES_V5 && Rules5Diagnostic(diagnosticMode)) {
        return enemyRoomsV5;
    }
    if (rulesVersion == NEW_GAME_HYBRID_ENEMY_RULES_V6 && Rules6Diagnostic(diagnosticMode)) {
        return enemyRoomsV6;
    }
    if (rulesVersion == NEW_GAME_HYBRID_ENEMY_RULES_V7 && (diagnosticMode == 12 || diagnosticMode == 13)) {
        return enemyRoomsV7;
    }
    if (rulesVersion == NEW_GAME_HYBRID_ENEMY_RULES_V8 && (diagnosticMode == 14 || diagnosticMode == 15)) {
        return enemyRoomsV8;
    }
    if (rulesVersion == NEW_GAME_HYBRID_ENEMY_RULES_V9 && (diagnosticMode == 16 || diagnosticMode == 17)) {
        return enemyRoomsV9;
    }
    if (rulesVersion == NEW_GAME_HYBRID_ENEMY_RULES_V10 && (diagnosticMode == 18 || diagnosticMode == 19)) {
        return enemyRoomsV10;
    }
    if (rulesVersion == NEW_GAME_HYBRID_ENEMY_RULES_V11 && (diagnosticMode == 20 || diagnosticMode == 21)) {
        return enemyRoomsV11;
    }
    if (rulesVersion == NEW_GAME_HYBRID_ENEMY_RULES_V12 && (diagnosticMode == 22 || diagnosticMode == 23)) {
        return enemyRoomsV12;
    }
    if (rulesVersion == NEW_GAME_HYBRID_ENEMY_RULES_V13 && (diagnosticMode == 24 || diagnosticMode == 25)) {
        return enemyRoomsV13;
    }
    if (rulesVersion == NEW_GAME_HYBRID_ENEMY_RULES_V14 && (diagnosticMode == 26 || diagnosticMode == 27)) {
        return enemyRoomsV14;
    }
    if (rulesVersion == NEW_GAME_HYBRID_ENEMY_RULES_V16 && (diagnosticMode == 32 || diagnosticMode == 33)) {
        return enemyRoomsV16;
    }
    if (rulesVersion == NEW_GAME_HYBRID_ENEMY_RULES_V15 && (diagnosticMode == 29 || diagnosticMode == 30)) {
        return enemyRoomsV15;
    }
    return {};
}

extern "C" PlayState* gPlayState;
static bool IsExpandedRoomDiagnosticSlot(s16 scene, s16 room, s16 slot);

extern "C" s32 H2Enemy_IsDiagnosticSlot(s16 scene, s16 room, s16 slot) {
    if (IsExpandedRoomDiagnosticSlot(scene, room, slot)) return true;
    const u16 rulesVersion = gSaveContext.ship.newGameConfig.enemyRulesVersion;
    if (rulesVersion >= NEW_GAME_HYBRID_ENEMY_RULES_V77 && scene == SCENE_KOKIRI_FOREST &&
        room == 1 && slot >= 1 && slot <= 5) return true;
    const bool masterQuest = rulesVersion >= NEW_GAME_HYBRID_ENEMY_RULES_V6 &&
                             ResourceMgr_IsSceneMasterQuest(scene);
    for (const auto& rule : EnemyDiagnosticCatalog(rulesVersion, masterQuest)) {
        if (rule.scene != scene || rule.room != room) continue;
        if (std::find(rule.slots.begin(), rule.slots.end(), slot) != rule.slots.end()) return true;
    }
    return false;
}

static bool HasStockEligibilityCollision(const PlayState* play, bool masterQuest);

static bool IsBaseGameResource(const std::string& path) {
    const auto context = Ship::Context::GetRawInstance();
    const auto archives = context->GetResourceManager()->GetArchiveManager();
    if (!archives->HasFile(path)) return false;
    const auto archive = archives->GetArchiveFromFile(path);
    return archive &&
           (archive->GetPath() == Ship::Context::LocateFileAcrossAppDirs("oot.o2r", context->GetShortName()) ||
            archive->GetPath() == Ship::Context::LocateFileAcrossAppDirs("oot-mq.o2r", context->GetShortName()));
}

static bool CraterTektiteEnabled(const PlayState* play) {
    const auto& config = gSaveContext.ship.newGameConfig;
    return play->sceneNum == SCENE_DEATH_MOUNTAIN_CRATER && IS_LOCAL_WORLD_SHUFFLE && gSaveContext.gameMode == 0 &&
           config.enemyRulesVersion >= NEW_GAME_HYBRID_ENEMY_RULES_V17 &&
           config.enemyRulesVersion <= NEW_GAME_HYBRID_ENEMY_RULES_CURRENT &&
           InheritedEnemyEncountersEnabled(config.enemyRulesVersion) &&
           gSaveContext.sceneLayer == 2 && LINK_IS_ADULT && IS_DAY &&
           (config.enemyRulesVersion >= NEW_GAME_HYBRID_ENEMY_RULES_V39
                ? HasStockEligibilityCollision(play, false)
                : !ResourceMgr_IsAltAssetsEnabled()) &&
           !CVarGetInteger(CVAR_ENHANCEMENT("RandomizedEnemySizes"), 0) &&
           !NewGameConfig_Validate(&config, gSaveContext.ship.quest.id);
}

static bool SafeGroundFootprint(PlayState* play, const Vec3s& pos, bool allowSlipperyPerch = false) {
    for (const float dx : {-36.0f, 0.0f, 36.0f}) {
        for (const float dz : {-36.0f, 0.0f, 36.0f}) {
            Vec3f sample{pos.x + dx, pos.y + 24.0f, pos.z + dz};
            CollisionPoly* polygon = nullptr;
            s32 bgId = -1;
            const float floor = BgCheck_EntityRaycastFloor4(&play->colCtx, &polygon, &bgId, nullptr, &sample);
            if (!polygon || bgId != BGCHECK_SCENE || !std::isfinite(floor) || std::abs(floor - pos.y) > 8.0f) {
                return false;
            }
            const u32 type = SurfaceType_GetFloorType(&play->colCtx, polygon, bgId);
            if ((type != FLOOR_TYPE_0 && !(allowSlipperyPerch && type == FLOOR_TYPE_5)) ||
                SurfaceType_GetSceneExitIndex(&play->colCtx, polygon, bgId) != 0 ||
                SurfaceType_IsWallDamage(&play->colCtx, polygon, bgId)) return false;
            f32 waterY = 0;
            WaterBox* water = nullptr;
            if (play->colCtx.colHeader->waterBoxes &&
                WaterBox_GetSurfaceImpl(play, &play->colCtx, sample.x, sample.z, &waterY, &water) &&
                waterY >= floor) return false;
        }
    }
    return true;
}
static bool PlanCraterTektite(PlayState* play, ActorEntry* replacements, LocalEnemyShuffle::RequestedSetup setup,
                              bool masterQuest) {
    using namespace LocalEnemyShuffle;
    constexpr s16 room = 1;
    constexpr u32 slot = 8;
    const auto& config = gSaveContext.ship.newGameConfig;
    const u32 actorCount = play->numSetupActors;
    // The MQ archive carries one additional authored Wonder Item. Preserve
    // the historical 48-entry admission and recognize the MQ list in Rules 19.
    const bool mqHeader = masterQuest && config.enemyRulesVersion >= NEW_GAME_HYBRID_ENEMY_RULES_V19 && actorCount == 49;
    if (!CraterTektiteEnabled(play) || play->roomCtx.curRoom.num != room || (actorCount != 48 && !mqHeader) ||
        Flags_GetClear(play, room) || !play->colCtx.colHeader || !play->colCtx.lookupTbl ||
        !RoomHasIndependentShutters(play, room, 1)) return false;
    const auto bank = Object_GetIndex(&play->objectCtx, OBJECT_TITE);
    if (bank < 0 || bank >= play->objectCtx.unk_09 || Object_GetIndex(&play->objectCtx, OBJECT_BB) < 0) return false;
    auto* root = static_cast<SOH::Scene*>(play->roomCtx.roomToLoad);
    if (!root) return false;
    auto pool = SnapshotRoom(*root, play->sceneNum, room, masterQuest, setup.layer, play->setupActorList, actorCount);
    constexpr std::string_view roomPath = "scenes/shared/spot17_scene/spot17_room_1";
    constexpr std::string_view headerPath = "scenes/shared/spot17_scene/spot17_room_1Set_0004C0";
    const auto fingerprint = mqHeader ? UINT64_C(0xcd3a30ff7415ff39) : UINT64_C(0x6eaa55b6fc8c7111);
    if (!pool || pool->key.roomResource != roomPath || pool->key.headerResource != headerPath ||
        pool->key.actorCommand != 6 || OrderedActorFingerprint(*pool) != fingerprint) return false;
    if (config.enemyRulesVersion >= NEW_GAME_HYBRID_ENEMY_RULES_V39 &&
        (!IsBaseGameResource(std::string(roomPath)) || !IsBaseGameResource(std::string(headerPath)))) return false;
    const auto& source = pool->slots[slot].original;
    const bool corrected = config.enemyRulesVersion >= NEW_GAME_HYBRID_ENEMY_RULES_V18;
    constexpr Vec3s safeCraterStart{-1584, 722, -264};
    if (source.actorId != ACTOR_EN_BB || source.params != -2 ||
        !(corrected ? SafeGroundFootprint(play, safeCraterStart) : DryFootprint(play, source))) return false;
    const CertifiedEdge edge{pool->key, setup, actorCount, slot, source, SCENE_DEATH_MOUNTAIN_TRAIL,
                             {ACTOR_EN_TITE, -1}, SameSpeciesChange::Parameter, 0, masterQuest};
    const u32 seed = config.itemShuffle == NEW_GAME_CONFIG_OFF ? config.enemySeed : gSaveContext.ship.localWorldShuffle.seed;
    const auto plan = PlanFrozenEnemyReplacements(*pool, setup, seed, GeographicScope::Local,
                                               std::span{&edge, 1u}, NEW_GAME_HYBRID_ENEMY_RULES_V16);
    if (!plan[slot]) return false;
    std::copy_n(play->setupActorList, actorCount, replacements);
    replacements[slot].id = plan[slot]->actorId;
    replacements[slot].params = plan[slot]->params;
    if (corrected) replacements[slot].pos = safeCraterStart;
    SOH_ENCOUNTER_TRACE("H2 scene {} slot {} replacement actor {} params {}", play->sceneNum, slot,
                replacements[slot].id, replacements[slot].params);
    return true;
}
static bool TypedTextureOverridesConflict(const std::list<std::string>& scope);

static bool KokiriScrubAssetsCompatible(const PlayState* play) {
    if (!ResourceMgr_IsAltAssetsEnabled()) return true;
    const auto rules = gSaveContext.ship.newGameConfig.enemyRulesVersion;
    return rules >= NEW_GAME_HYBRID_ENEMY_RULES_V77 &&
           HasStockEligibilityCollision(play, ResourceMgr_IsSceneMasterQuest(play->sceneNum)) &&
           !TypedTextureOverridesConflict({"alt/scenes/shared/spot04_scene/*", "alt/scenes/shared/spot05_scene/*",
                                           "alt/objects/object_dekubaba/*", "alt/objects/object_dekunuts/*"});
}

static bool KokiriScrubEnabled(const PlayState* play) {
    const auto& config = gSaveContext.ship.newGameConfig;
    return play->sceneNum == SCENE_KOKIRI_FOREST && IS_LOCAL_WORLD_SHUFFLE && gSaveContext.gameMode == 0 &&
           config.enemyRulesVersion >= NEW_GAME_HYBRID_ENEMY_RULES_V20 &&
           config.enemyRulesVersion <= NEW_GAME_HYBRID_ENEMY_RULES_CURRENT &&
           InheritedEnemyEncountersEnabled(config.enemyRulesVersion) &&
           LINK_IS_CHILD && ((gSaveContext.sceneLayer == 0 && IS_DAY) ||
            (config.enemyRulesVersion >= NEW_GAME_HYBRID_ENEMY_RULES_V42 && gSaveContext.sceneLayer == 1 && !IS_DAY)) &&
           Flags_GetEventChkInf(EVENTCHKINF_OBTAINED_KOKIRI_EMERALD_DEKU_TREE_DEAD) &&
           KokiriScrubAssetsCompatible(play) && !CVarGetInteger(CVAR_ENHANCEMENT("RandomizedEnemySizes"), 0) &&
           !NewGameConfig_Validate(&config, gSaveContext.ship.quest.id);
}

static bool PlanKokiriScrub(PlayState* play, ActorEntry* replacements, LocalEnemyShuffle::RequestedSetup setup,
                            bool masterQuest) {
    using namespace LocalEnemyShuffle;
    constexpr s16 roomNumber = 1;
    constexpr u32 slot = 2;
    constexpr u32 actorCount = 9;
    if (!KokiriScrubEnabled(play) || play->roomCtx.curRoom.num != roomNumber || play->numSetupActors != actorCount ||
        !play->colCtx.colHeader || !play->colCtx.lookupTbl ||
        Object_GetIndex(&play->objectCtx, OBJECT_DEKUNUTS) < 0 ||
        Object_GetIndex(&play->objectCtx, OBJECT_DEKUBABA) < 0) return false;
    auto* room = static_cast<SOH::Scene*>(play->roomCtx.roomToLoad);
    if (!room) return false;
    const auto pool = SnapshotRoom(*room, play->sceneNum, roomNumber, masterQuest, setup.layer,
                                   play->setupActorList, actorCount);
    constexpr std::string_view path = "scenes/shared/spot04_scene/spot04_room_1";
    if (!pool || pool->key.roomResource != path || pool->key.headerResource != path ||
        pool->key.actorCommand != 7 || OrderedActorFingerprint(*pool) != UINT64_C(0x3f32850e761f836e)) return false;
    const auto& config = gSaveContext.ship.newGameConfig;
    const bool expanded = config.enemyRulesVersion >= NEW_GAME_HYBRID_ENEMY_RULES_V42 &&
                          IsBaseGameResource(std::string(path)) && HasStockEligibilityCollision(play, masterQuest);
    if (setup.layer != 0 && !expanded) return false;
    std::vector<CertifiedEdge> edges;
    for (u32 candidate = 1; candidate <= 5; ++candidate) {
        if (candidate != slot && !expanded) continue;
        const auto& source = pool->slots[candidate].original;
        if (source.actorId != ACTOR_EN_KAREBABA || source.params != 1 ||
            !SafeGroundFootprint(play, play->setupActorList[candidate].pos)) continue;
        edges.push_back({pool->key, setup, actorCount, candidate, source, SCENE_SACRED_FOREST_MEADOW,
                         {ACTOR_EN_DEKUNUTS, -256}, SameSpeciesChange::Parameter, 0, masterQuest});
    }
    if (edges.empty()) return false;
    const u32 seed = config.itemShuffle == NEW_GAME_CONFIG_OFF ? config.enemySeed : gSaveContext.ship.localWorldShuffle.seed;
    const auto plan = PlanFrozenEnemyReplacements(*pool, setup, seed, GeographicScope::Local,
                                                  edges, NEW_GAME_HYBRID_ENEMY_RULES_V16);
    bool changed = false;
    for (const auto& edge : edges) {
        const auto candidate = edge.slot;
        if (!plan[candidate]) continue;
        if (!changed) std::copy_n(play->setupActorList, actorCount, replacements);
        changed = true;
        replacements[candidate].id = plan[candidate]->actorId;
        replacements[candidate].params = plan[candidate]->params;
        SOH_ENCOUNTER_TRACE("H2 scene {} slot {} replacement actor {} params {}", play->sceneNum, candidate,
                    replacements[candidate].id, replacements[candidate].params);
    }
    return changed;
}

static bool FieldGuayHasIncompatibleAssets(u16 rulesVersion) {
    if (!ResourceMgr_IsAltAssetsEnabled()) return false;
    if (!UsesProductionEnemyCatalog(rulesVersion)) return true;

    // The toggle is on by default. Only veto when a loaded alternate archive
    // can change the signed encounter, its donor, or either actor's assets.
    auto archives = Ship::Context::GetRawInstance()->GetResourceManager()->GetArchiveManager();
    const auto overrides = archives->ListFiles(
        {"alt/scenes/shared/spot00_scene/*", "alt/scenes/shared/spot20_scene/*",
         "alt/objects/object_crow/*", "alt/objects/object_peehat/*"}, {});
    return !overrides->empty();
}

static bool FieldGuayEnabled(const PlayState* play) {
    const auto& config = gSaveContext.ship.newGameConfig;
    return play->sceneNum == SCENE_HYRULE_FIELD && IS_LOCAL_WORLD_SHUFFLE && gSaveContext.gameMode == 0 &&
           config.enemyRulesVersion >= NEW_GAME_HYBRID_ENEMY_RULES_V29 && InheritedEnemyEncountersEnabled(config.enemyRulesVersion) &&
           gSaveContext.sceneLayer == 1 && !LINK_IS_ADULT && !IS_DAY &&
           !FieldGuayHasIncompatibleAssets(config.enemyRulesVersion) &&
           !NewGameConfig_Validate(&config, gSaveContext.ship.quest.id);
}

static bool PlanFieldGuay(PlayState* play, ActorEntry* replacements, LocalEnemyShuffle::RequestedSetup setup,
                          bool masterQuest) {
    using namespace LocalEnemyShuffle;
    constexpr s16 roomNumber = 0;
    constexpr u32 slot = 4;
    constexpr u32 actorCount = 71;
    const int guayBank = Object_GetIndex(&play->objectCtx, OBJECT_CROW);
    if (!FieldGuayEnabled(play) || play->roomCtx.curRoom.num != roomNumber || play->numSetupActors != actorCount ||
        !play->colCtx.colHeader || !play->colCtx.lookupTbl ||
        guayBank < 0 || guayBank >= play->objectCtx.unk_09 || Object_GetIndex(&play->objectCtx, OBJECT_PEEHAT) < 0) {
        return false;
    }
    auto* root = static_cast<SOH::Scene*>(play->roomCtx.roomToLoad);
    if (!root) return false;
    auto pool = SnapshotRoom(*root, play->sceneNum, roomNumber, masterQuest, setup.layer,
                             play->setupActorList, actorCount);
    constexpr std::string_view room = "scenes/shared/spot00_scene/spot00_room_0";
    constexpr std::string_view header = "scenes/shared/spot00_scene/spot00_room_0Set_000C50";
    if (!pool || pool->key.roomResource != room || pool->key.headerResource != header ||
        pool->key.actorCommand != 7 || OrderedActorFingerprint(*pool) != UINT64_C(0x72d699344aa3480c)) return false;
    const auto& source = pool->slots[slot].original;
    if (source.actorId != ACTOR_EN_PEEHAT || source.params != -1 || !DryFootprint(play, source)) return false;
    const CertifiedEdge edge{pool->key, setup, actorCount, slot, source, SCENE_LON_LON_RANCH,
                             {ACTOR_EN_CROW, 0}, SameSpeciesChange::Parameter, 0, masterQuest};
    const auto& config = gSaveContext.ship.newGameConfig;
    const u32 seed = config.itemShuffle == NEW_GAME_CONFIG_OFF ? config.enemySeed : gSaveContext.ship.localWorldShuffle.seed;
    const auto plan = PlanFrozenEnemyReplacements(*pool, setup, seed, GeographicScope::Local,
                                               std::span{&edge, 1u}, NEW_GAME_HYBRID_ENEMY_RULES_V16);
    if (!plan[slot]) return false;
    std::copy_n(play->setupActorList, actorCount, replacements);
    replacements[slot].id = plan[slot]->actorId;
    replacements[slot].params = plan[slot]->params;
    SOH_ENCOUNTER_TRACE("H2 scene {} slot {} replacement actor {} params {}", play->sceneNum, slot,
                replacements[slot].id, replacements[slot].params);
    return true;
}



static bool GraveyardPoeEnabled(const PlayState* play) {
    const auto& config = gSaveContext.ship.newGameConfig;
    return play->sceneNum == SCENE_GRAVEYARD && IS_LOCAL_WORLD_SHUFFLE && gSaveContext.gameMode == 0 &&
           config.enemyRulesVersion >= NEW_GAME_HYBRID_ENEMY_RULES_V30 && InheritedEnemyEncountersEnabled(config.enemyRulesVersion) &&
           gSaveContext.sceneLayer == 2 && LINK_IS_ADULT && IS_DAY && !ResourceMgr_IsAltAssetsEnabled() &&
           !CVarGetInteger(CVAR_ENHANCEMENT("RandomizedEnemySizes"), 0) &&
           !NewGameConfig_Validate(&config, gSaveContext.ship.quest.id);
}

static bool PlanGraveyardPoe(PlayState* play, ActorEntry* replacements,
                             LocalEnemyShuffle::RequestedSetup setup, bool masterQuest) {
    using namespace LocalEnemyShuffle;
    const auto bank = Object_GetIndex(&play->objectCtx, OBJECT_FIREFLY);
    if (!GraveyardPoeEnabled(play) || play->roomCtx.curRoom.num != 1 || play->numSetupActors != 57 ||
        Object_GetIndex(&play->objectCtx, OBJECT_POH) < 0 ||
        bank < 0 || bank >= play->objectCtx.unk_09 || !play->colCtx.lookupTbl) return false;
    auto* room = static_cast<SOH::Scene*>(play->roomCtx.roomToLoad);
    if (!room) return false;
    const auto pool = SnapshotRoom(*room, play->sceneNum, 1, masterQuest, 2,
                                   play->setupActorList, play->numSetupActors);
    if (!pool || pool->key.roomResource != "scenes/shared/spot02_scene/spot02_room_1" ||
        (pool->key.headerResource != "scenes/shared/spot02_scene/spot02_room_1Set_000360" &&
         pool->key.headerResource != "scenes/shared/spot02_scene/spot02_room_1Set_000490") ||
        pool->key.actorCommand != 6 || OrderedActorFingerprint(*pool) != UINT64_C(0x7267bab6f04843c7)) return false;
    const auto& source = pool->slots[13].original;
    if (source.actorId != ACTOR_EN_POH || source.params != 0 ||
        !HasAuthoredVariant(*pool, {ACTOR_EN_FIREFLY, 3}) || !DryFootprint(play, source)) return false;
    const auto& config = gSaveContext.ship.newGameConfig;
    const u32 seed = config.itemShuffle == NEW_GAME_CONFIG_OFF ? config.enemySeed
                                                               : gSaveContext.ship.localWorldShuffle.seed;
    const CertifiedEdge edge{pool->key, setup, 57, 13, source, SCENE_GRAVEYARD,
                             {ACTOR_EN_FIREFLY, 3}, SameSpeciesChange::Parameter, 1, masterQuest};
    const auto plan = PlanFrozenEnemyReplacements(*pool, setup, seed, GeographicScope::Local,
                                               std::span{&edge, 1u}, NEW_GAME_HYBRID_ENEMY_RULES_V16);
    if (!plan[13]) return false;
    std::copy_n(play->setupActorList, play->numSetupActors, replacements);
    replacements[13].id = plan[13]->actorId;
    replacements[13].params = plan[13]->params;
    SOH_ENCOUNTER_TRACE("H2 scene {} slot 13 replacement actor {} params {}", play->sceneNum,
                replacements[13].id, replacements[13].params);
    return true;
}

static bool TrailBubbleEnabled(const PlayState* play) {
    const auto& config = gSaveContext.ship.newGameConfig;
    return play->sceneNum == SCENE_DEATH_MOUNTAIN_TRAIL && IS_LOCAL_WORLD_SHUFFLE && gSaveContext.gameMode == 0 &&
           config.enemyRulesVersion >= NEW_GAME_HYBRID_ENEMY_RULES_V31 &&
           gSaveContext.sceneLayer == 2 && LINK_IS_ADULT && IS_DAY && !ResourceMgr_IsAltAssetsEnabled() &&
           !CVarGetInteger(CVAR_ENHANCEMENT("RandomizedEnemySizes"), 0) &&
           !NewGameConfig_Validate(&config, gSaveContext.ship.quest.id);
}

static bool PlanTrailBubble(PlayState* play, ActorEntry* replacements,
                                LocalEnemyShuffle::RequestedSetup setup, bool mq) {
    using namespace LocalEnemyShuffle;
    if (!TrailBubbleEnabled(play) || play->roomCtx.curRoom.num != 0 ||
        play->numSetupActors != 54 || !play->roomCtx.roomToLoad || !play->colCtx.lookupTbl || !play->colCtx.colHeader ||
        Object_GetIndex(&play->objectCtx, OBJECT_TITE) < 0 || Object_GetIndex(&play->objectCtx, OBJECT_BB) < 0) return false;
    auto& room = *static_cast<SOH::Scene*>(play->roomCtx.roomToLoad);
    auto pool = SnapshotRoom(room, play->sceneNum, 0, mq, setup.layer, play->setupActorList, 54);
    if (!pool || pool->key.roomResource != "scenes/shared/spot16_scene/spot16_room_0" ||
        (pool->key.headerResource != "scenes/shared/spot16_scene/spot16_room_0Set_0003F0" &&
         pool->key.headerResource != "scenes/shared/spot16_scene/spot16_room_0Set_000470") ||
        pool->key.actorCommand != 7 || OrderedActorFingerprint(*pool) != UINT64_C(0xa0f2b65fbd6de9e5)) return false;
    const auto& from = pool->slots[6].original;
    if (from.actorId != ACTOR_EN_TITE || from.params != -1 || !DryFootprint(play, from)) return false;
    const auto& config = gSaveContext.ship.newGameConfig;
    const u32 seed = config.itemShuffle == NEW_GAME_CONFIG_OFF ? config.enemySeed
                                                               : gSaveContext.ship.localWorldShuffle.seed;
    const CertifiedEdge edge{pool->key, setup, 54, 6, from, SCENE_DEATH_MOUNTAIN_CRATER,
                             {ACTOR_EN_BB, -2}, SameSpeciesChange::Parameter, 1, mq};
    const auto plan = PlanFrozenEnemyReplacements(*pool, setup, seed, GeographicScope::Local,
                                               std::span{&edge, 1u}, NEW_GAME_HYBRID_ENEMY_RULES_V16);
    if (!plan[6]) return false;
    std::copy_n(play->setupActorList, 54, replacements);
    replacements[6].id = plan[6]->actorId;
    replacements[6].params = plan[6]->params;
    SOH_ENCOUNTER_TRACE("H2 scene {} slot 6 replacement actor {} params {}", play->sceneNum,
                replacements[6].id, replacements[6].params);
    return true;
}

static bool HasWaterRoom19Shutter(const PlayState* play) {
    const auto& transitions = play->transiActorCtx;
    if (!transitions.list || transitions.numActors != 27 ||
        play->roomCtx.curRoom.behaviorType1 != 1 || play->roomCtx.curRoom.behaviorType2 != 0) return false;
    for (int index = 0; index < transitions.numActors; ++index) {
        const auto& door = transitions.list[index];
        if (door.sides[0].room != 19 && door.sides[1].room != 19) continue;
        return door.sides[0].room == 17 && door.sides[1].room == 19 &&
               std::abs(door.id) == ACTOR_DOOR_SHUTTER && door.params == 127 && door.rotY == 0x4000 &&
               door.pos.x == 1170 && door.pos.y == 780 && door.pos.z == 180;
    }
    return false;
}

static bool Rules32EncounterEnabled(const PlayState* play, s16 scene) {
    return play->sceneNum == scene && IS_LOCAL_WORLD_SHUFFLE && gSaveContext.gameMode == 0 &&
           gSaveContext.ship.newGameConfig.enemyRulesVersion >= NEW_GAME_HYBRID_ENEMY_RULES_V32 &&
           gSaveContext.ship.newGameConfig.enemyRulesVersion <= NEW_GAME_HYBRID_ENEMY_RULES_CURRENT &&
           gSaveContext.sceneLayer == 2 && LINK_IS_ADULT && IS_DAY &&
           !ResourceMgr_IsAltAssetsEnabled() && !CVarGetInteger(CVAR_ENHANCEMENT("RandomizedEnemySizes"), 0);
}

static bool PlanRules32Encounter(PlayState* play, ActorEntry* replacements,
                           LocalEnemyShuffle::RequestedSetup setup, bool mq) {
    using namespace LocalEnemyShuffle;
    const bool lake = Rules32EncounterEnabled(play, SCENE_LAKE_HYLIA);
    const bool water = !mq && Rules32EncounterEnabled(play, SCENE_WATER_TEMPLE) &&
                       !Flags_GetClear(play, 19);
    if ((!lake && !water) || !play->colCtx.lookupTbl || !play->colCtx.colHeader || !play->roomCtx.roomToLoad) return false;
    const int room = lake ? 0 : 19;
    const int count = lake ? 44 : 5;
    const int slot = lake ? 22 : 0;
    if (play->roomCtx.curRoom.num != room || play->numSetupActors != count ||
        (water && !HasWaterRoom19Shutter(play))) return false;
    auto& resource = *static_cast<SOH::Scene*>(play->roomCtx.roomToLoad);
    auto pool = SnapshotRoom(resource, play->sceneNum, room, mq, setup.layer, play->setupActorList, count);
    const std::string_view root = lake ? "scenes/shared/spot06_scene/spot06_room_0"
                                       : "scenes/nonmq/MIZUsin_scene/MIZUsin_room_19";
    const std::string_view header = lake ? "scenes/shared/spot06_scene/spot06_room_0Set_000520" : root;
    const auto signature = lake ? UINT64_C(0x21921dad14d99ced) : UINT64_C(0xc36c8e22868b3ff1);
    if (!pool || pool->key.roomResource != root || pool->key.headerResource != header ||
        pool->key.actorCommand != 6 || OrderedActorFingerprint(*pool) != signature) return false;
    const auto& from = pool->slots[slot].original;
    const AuthoredReplacement expected = lake ? AuthoredReplacement{ACTOR_EN_TITE,-2}
                                               : AuthoredReplacement{ACTOR_EN_NY,0};
    const AuthoredReplacement to = lake ? AuthoredReplacement{ACTOR_EN_CROW,0}
                                         : AuthoredReplacement{ACTOR_EN_SB,-1};
    if (AuthoredReplacement{from.actorId,from.params} != expected || !DryFootprint(play,from) ||
        Object_GetIndex(&play->objectCtx,lake ? OBJECT_TITE : OBJECT_NY) < 0 ||
        Object_GetIndex(&play->objectCtx,lake ? OBJECT_CROW : OBJECT_SB) < 0) return false;
    const auto donor = FindSceneDonorRoom(play,*pool,setup,to);
    if (!donor) return false;
    const auto& config = gSaveContext.ship.newGameConfig;
    const u32 seed = config.itemShuffle == NEW_GAME_CONFIG_OFF ? config.enemySeed
                                                               : gSaveContext.ship.localWorldShuffle.seed;
    std::array<CertifiedEdge, 2> edges{};
    edges[0] = {pool->key, setup, static_cast<u32>(count), static_cast<u32>(slot), from,
                play->sceneNum, to, SameSpeciesChange::Parameter, *donor, mq};
    size_t edgeCount = 1;
    if (water && (config.enemyRulesVersion == NEW_GAME_HYBRID_ENEMY_RULES_V33 || config.enemyRulesVersion >= NEW_GAME_HYBRID_ENEMY_RULES_V35) &&
        Object_GetIndex(&play->objectCtx, OBJECT_TITE) >= 0) {
        constexpr AuthoredReplacement blueTektite{ACTOR_EN_TITE, -2};
        if (const auto blueDonor = FindSceneDonorRoom(play, *pool, setup, blueTektite)) {
            edges[edgeCount++] = {pool->key, setup, static_cast<u32>(count), static_cast<u32>(slot), from,
                                  play->sceneNum, blueTektite, SameSpeciesChange::Parameter, *blueDonor, mq};
        }
    }
    const auto plan = PlanFrozenEnemyReplacements(*pool, setup, seed, GeographicScope::Local,
                                               std::span<const CertifiedEdge>{edges.data(), edgeCount},
                                               NEW_GAME_HYBRID_ENEMY_RULES_V16);
    if (!plan[slot]) return false;
    std::copy_n(play->setupActorList, count, replacements);
    replacements[slot].id = plan[slot]->actorId;
    replacements[slot].params = plan[slot]->params;
    SOH_ENCOUNTER_TRACE("H2 scene {} slot {} replacement actor {} params {}", play->sceneNum, slot,
                replacements[slot].id, replacements[slot].params);
    return true;
}

// These inherited room contracts already require independent transitions.
static bool HasStockEligibilityCollision(const PlayState* play, bool masterQuest) {
    auto* scene = static_cast<SOH::Scene*>(play->sceneSegment);
    if (!scene || !scene->GetInitData() || scene->GetInitData()->Path.starts_with("alt/")) return false;
    const char* collisionPath = nullptr;
    switch (play->sceneNum) {
        case SCENE_DEATH_MOUNTAIN_CRATER:
            collisionPath = "scenes/shared/spot17_scene/spot17_sceneCollisionHeader_0045A4";
            if (!IsBaseGameResource(scene->GetInitData()->Path) || !IsBaseGameResource(collisionPath)) return false;
            break;
        case SCENE_KOKIRI_FOREST:
            if (gSaveContext.ship.newGameConfig.enemyRulesVersion < NEW_GAME_HYBRID_ENEMY_RULES_V42) return false;
            collisionPath = "scenes/shared/spot04_scene/spot04_sceneCollisionHeader_008918";
            if (!IsBaseGameResource(scene->GetInitData()->Path) || !IsBaseGameResource(collisionPath)) return false;
            break;
        case SCENE_LAKE_HYLIA:
            collisionPath = "scenes/shared/spot06_scene/spot06_sceneCollisionHeader_0055AC";
            break;
        case SCENE_ZORAS_RIVER:
            collisionPath = "scenes/shared/spot03_scene/spot03_sceneCollisionHeader_006580";
            break;
        case SCENE_ZORAS_FOUNTAIN:
            if (gSaveContext.ship.newGameConfig.enemyRulesVersion < NEW_GAME_HYBRID_ENEMY_RULES_V45) return false;
            collisionPath = "scenes/shared/spot08_scene/spot08_sceneCollisionHeader_002CE0";
            if (!IsBaseGameResource(collisionPath)) return false;
            break;
        case SCENE_HYRULE_FIELD:
            if (gSaveContext.ship.newGameConfig.enemyRulesVersion < NEW_GAME_HYBRID_ENEMY_RULES_V45) return false;
            collisionPath = "scenes/shared/spot00_scene/spot00_sceneCollisionHeader_008464";
            if (!IsBaseGameResource(collisionPath)) return false;
            break;
        case SCENE_GRAVEYARD:
            if (gSaveContext.ship.newGameConfig.enemyRulesVersion < NEW_GAME_HYBRID_ENEMY_RULES_V45) return false;
            collisionPath = "scenes/shared/spot02_scene/spot02_sceneCollisionHeader_003C4C";
            if (!IsBaseGameResource(collisionPath)) return false;
            break;
        case SCENE_DEATH_MOUNTAIN_TRAIL:
            if (gSaveContext.ship.newGameConfig.enemyRulesVersion < NEW_GAME_HYBRID_ENEMY_RULES_V45) return false;
            collisionPath = "scenes/shared/spot16_scene/spot16_sceneCollisionHeader_003D10";
            if (!IsBaseGameResource(collisionPath)) return false;
            break;
        case SCENE_SACRED_FOREST_MEADOW:
            if (gSaveContext.ship.newGameConfig.enemyRulesVersion < NEW_GAME_HYBRID_ENEMY_RULES_V43) return false;
            collisionPath = "scenes/shared/spot05_scene/spot05_sceneCollisionHeader_003F4C";
            if (!IsBaseGameResource(collisionPath)) return false;
            break;
        case SCENE_INSIDE_GANONS_CASTLE:
            if (masterQuest) {
                if (gSaveContext.ship.newGameConfig.enemyRulesVersion < NEW_GAME_HYBRID_ENEMY_RULES_V54 ||
                    scene->GetInitData()->Path != "scenes/mq/ganontika_scene/ganontika_scene") return false;
                collisionPath = "scenes/mq/ganontika_scene/ganontika_sceneCollisionHeader_019EAC";
            } else {
                if (gSaveContext.ship.newGameConfig.enemyRulesVersion < NEW_GAME_HYBRID_ENEMY_RULES_V77 ||
                    scene->GetInitData()->Path != "scenes/nonmq/ganontika_scene/ganontika_scene") return false;
                collisionPath = "scenes/nonmq/ganontika_scene/ganontika_sceneCollisionHeader_019E9C";
            }
            if (!IsBaseGameResource(scene->GetInitData()->Path) || !IsBaseGameResource(collisionPath)) return false;
            break;
        case SCENE_FIRE_TEMPLE:
            collisionPath = masterQuest ? "scenes/mq/HIDAN_scene/HIDAN_sceneCollisionHeader_01895C"
                                        : "scenes/nonmq/HIDAN_scene/HIDAN_sceneCollisionHeader_018AFC";
            break;
        case SCENE_SHADOW_TEMPLE:
            if (gSaveContext.ship.newGameConfig.enemyRulesVersion < NEW_GAME_HYBRID_ENEMY_RULES_V42) return false;
            collisionPath = masterQuest ? "scenes/mq/HAKAdan_scene/HAKAdan_sceneCollisionHeader_016394"
                                        : "scenes/nonmq/HAKAdan_scene/HAKAdan_sceneCollisionHeader_016394";
            break;
        case SCENE_SPIRIT_TEMPLE:
            if (gSaveContext.ship.newGameConfig.enemyRulesVersion < NEW_GAME_HYBRID_ENEMY_RULES_V41) return false;
            collisionPath = masterQuest ? "scenes/mq/jyasinzou_scene/jyasinzou_sceneCollisionHeader_01680C"
                                        : "scenes/nonmq/jyasinzou_scene/jyasinzou_sceneCollisionHeader_016834";
            break;
        case SCENE_FOREST_TEMPLE:
            collisionPath = masterQuest ? "scenes/mq/Bmori1_scene/Bmori1_sceneCollisionHeader_014054"
                                        : "scenes/nonmq/Bmori1_scene/Bmori1_sceneCollisionHeader_014054";
            break;
        case SCENE_DEKU_TREE:
            collisionPath = masterQuest ? "scenes/mq/ydan_scene/ydan_sceneCollisionHeader_00B618"
                                        : "scenes/nonmq/ydan_scene/ydan_sceneCollisionHeader_00B610";
            break;
        case SCENE_WATER_TEMPLE:
            collisionPath = masterQuest ? "scenes/mq/MIZUsin_scene/MIZUsin_sceneCollisionHeader_013C04"
                                        : "scenes/nonmq/MIZUsin_scene/MIZUsin_sceneCollisionHeader_013CC4";
            break;
        case SCENE_JABU_JABU:
            collisionPath = masterQuest ? "scenes/mq/bdan_scene/bdan_sceneCollisionHeader_013074"
                                        : "scenes/nonmq/bdan_scene/bdan_sceneCollisionHeader_013054";
            break;
        case SCENE_ICE_CAVERN:
            collisionPath = masterQuest ? "scenes/mq/ice_doukutu_scene/ice_doukutu_sceneCollisionHeader_00F668"
                                        : "scenes/nonmq/ice_doukutu_scene/ice_doukutu_sceneCollisionHeader_00F5C4";
            break;
        case SCENE_DODONGOS_CAVERN:
            if (gSaveContext.ship.newGameConfig.enemyRulesVersion < NEW_GAME_HYBRID_ENEMY_RULES_V62) return false;
            collisionPath = masterQuest ? "scenes/mq/ddan_scene/ddan_sceneCollisionHeader_011D40"
                                        : "scenes/nonmq/ddan_scene/ddan_sceneCollisionHeader_011D38";
            break;
        case SCENE_BOTTOM_OF_THE_WELL:
            if (gSaveContext.ship.newGameConfig.enemyRulesVersion < NEW_GAME_HYBRID_ENEMY_RULES_V62) return false;
            collisionPath = masterQuest ? "scenes/mq/HAKAdanCH_scene/HAKAdanCH_sceneCollisionHeader_00A558"
                                        : "scenes/nonmq/HAKAdanCH_scene/HAKAdanCH_sceneCollisionHeader_00A528";
            break;
        case SCENE_GERUDO_TRAINING_GROUND:
            if (gSaveContext.ship.newGameConfig.enemyRulesVersion < NEW_GAME_HYBRID_ENEMY_RULES_V77 ||
                scene->GetInitData()->Path != (masterQuest ? "scenes/mq/men_scene/men_scene"
                                                          : "scenes/nonmq/men_scene/men_scene")) return false;
            collisionPath = masterQuest ? "scenes/mq/men_scene/men_sceneCollisionHeader_00F690"
                                        : "scenes/nonmq/men_scene/men_sceneCollisionHeader_00F700";
            break;
        case SCENE_ROYAL_FAMILYS_TOMB:
            if (gSaveContext.ship.newGameConfig.enemyRulesVersion < NEW_GAME_HYBRID_ENEMY_RULES_V62) return false;
            collisionPath = "scenes/shared/hakaana_ouke_scene/hakaana_ouke_sceneCollisionHeader_002250";
            break;
        case SCENE_MARKET_RUINS:
            if (gSaveContext.ship.newGameConfig.enemyRulesVersion < NEW_GAME_HYBRID_ENEMY_RULES_V68) return false;
            collisionPath = "scenes/shared/market_ruins_scene/market_ruins_sceneCollisionHeader_0015F8";
            break;
        case SCENE_GERUDO_VALLEY:
            collisionPath = "scenes/shared/spot09_scene/spot09_sceneCollisionHeader_002128";
            break;
        case SCENE_DESERT_COLOSSUS:
            collisionPath = "scenes/shared/spot11_scene/spot11_sceneCollisionHeader_004EE4";
            break;
        case SCENE_LON_LON_RANCH:
            collisionPath = "scenes/shared/spot20_scene/spot20_sceneCollisionHeader_002948";
            break;
        default:
            return false;
    }
    if (gSaveContext.ship.newGameConfig.enemyRulesVersion >= NEW_GAME_HYBRID_ENEMY_RULES_V62 &&
        !IsBaseGameResource(collisionPath)) return false;
    const auto resource = std::dynamic_pointer_cast<SOH::CollisionHeader>(
        Ship::Context::GetRawInstance()->GetResourceManager()->LoadResource(collisionPath));
    if (gSaveContext.ship.newGameConfig.enemyRulesVersion >= NEW_GAME_HYBRID_ENEMY_RULES_V41 &&
        (play->sceneNum == SCENE_FIRE_TEMPLE || play->sceneNum == SCENE_SPIRIT_TEMPLE ||
         play->sceneNum == SCENE_SHADOW_TEMPLE) &&
        (!IsBaseGameResource(scene->GetInitData()->Path) || !IsBaseGameResource(collisionPath))) return false;
    if (gSaveContext.ship.newGameConfig.enemyRulesVersion >= NEW_GAME_HYBRID_ENEMY_RULES_V43 &&
        (play->sceneNum == SCENE_LAKE_HYLIA || play->sceneNum == SCENE_ZORAS_RIVER ||
         play->sceneNum == SCENE_ICE_CAVERN) && !IsBaseGameResource(collisionPath)) return false;
    if (gSaveContext.ship.newGameConfig.enemyRulesVersion >= NEW_GAME_HYBRID_ENEMY_RULES_V44 &&
        play->sceneNum == SCENE_DEKU_TREE &&
        !IsBaseGameResource(collisionPath)) return false;
    return resource && resource->GetInitData() && resource->GetInitData()->Path == collisionPath &&
           static_cast<const void*>(resource->GetPointer()) == play->colCtx.colHeader;
}

static bool SupportsSignedRoomEquivalence(s16 scene) {
    switch (scene) {
        case SCENE_FIRE_TEMPLE:
        case SCENE_FOREST_TEMPLE:
        case SCENE_ICE_CAVERN:
            return true;
        default:
            return false;
    }
}

static bool SharesReachableFloor(PlayState* play, const LocalEnemyShuffle::OriginalSpawn& anchor,
                                const LocalEnemyShuffle::OriginalSpawn& candidate, f32 range = 192.0f) {
    const auto& a = anchor.position;
    const auto& b = candidate.position;
    if (anchor.actorId != candidate.actorId || anchor.params != candidate.params ||
        anchor.rotation[0] != candidate.rotation[0] || anchor.rotation[2] != candidate.rotation[2] ||
        std::abs(a[1] - b[1]) > 12 || std::hypot(a[0] - b[0], a[2] - b[2]) > range) return false;
    const int steps = static_cast<int>(range / 24.0f);
    for (int step = 0; step <= steps; ++step) {
        auto probe = candidate;
        for (size_t axis = 0; axis < 3; ++axis) {
            probe.position[axis] = static_cast<s16>(a[axis] + (b[axis] - a[axis]) * step / steps);
        }
        if (!DryFootprint(play, probe)) return false;
    }
    Vec3f start{static_cast<f32>(a[0]), a[1] + 24.0f, static_cast<f32>(a[2])};
    Vec3f end{static_cast<f32>(b[0]), b[1] + 24.0f, static_cast<f32>(b[2])};
    Vec3f hit{};
    CollisionPoly* poly = nullptr;
    s32 bgId = -1;
    return !BgCheck_EntityLineTest1(&play->colCtx, &start, &end, &hit, &poly, true, true, true, false, &bgId);
}

struct SignedRoomTransfer {
    std::string_view root;
    std::string_view header;
    u64 fingerprint;
    u32 count;
    u32 command;
    bool masterQuest;
    u32 layer;
    u32 anchor;
    u32 slot;
    EnemyVariantRule contract;
};

#include "Enhancements/ExtraModes/LocalEnemyEligibilityV37.inc"

static bool MatchesSignedRoomTransfer(const SignedRoomTransfer& transfer,
                                      const LocalEnemyShuffle::RoomPool& pool, u64 fingerprint,
                                      LocalEnemyShuffle::RequestedSetup setup) {
    return transfer.root == pool.key.roomResource && transfer.header == pool.key.headerResource &&
           transfer.fingerprint == fingerprint && transfer.count == pool.slots.size() &&
           transfer.command == pool.key.actorCommand && transfer.masterQuest == pool.key.masterQuest &&
           transfer.layer == setup.layer && transfer.anchor < pool.slots.size() && transfer.slot < pool.slots.size();
}

static bool SharesFlightCorridor(PlayState* play, const LocalEnemyShuffle::OriginalSpawn& anchor,
                                 const LocalEnemyShuffle::OriginalSpawn& candidate, f32 floor) {
    if (!JabuAirFootprint(play, anchor, floor) || !JabuAirFootprint(play, candidate, floor)) return false;
    const auto& a = anchor.position;
    const auto& b = candidate.position;
    Vec3f start{static_cast<f32>(a[0]), a[1] + 24.0f, static_cast<f32>(a[2])};
    Vec3f end{static_cast<f32>(b[0]), b[1] + 24.0f, static_cast<f32>(b[2])};
    Vec3f hit{};
    CollisionPoly* poly = nullptr;
    s32 bgId = -1;
    return !BgCheck_EntityLineTest1(&play->colCtx, &start, &end, &hit, &poly, true, true, true, false, &bgId);
}

static bool HasRootedCombatFootprint(PlayState* play, const LocalEnemyShuffle::OriginalSpawn& source);

static bool PlanExistingEnemyEncounters(PlayState* play, ActorEntry* replacements) {
    using namespace LocalEnemyShuffle;
    const auto& config = gSaveContext.ship.newGameConfig;
    const bool masterQuest = ResourceMgr_IsSceneMasterQuest(play->sceneNum);
    const auto catalog = EnemyDiagnosticCatalog(config.enemyRulesVersion, masterQuest);
    const u16 rulesVersion = BaseEnemyRulesVersion(config.enemyRulesVersion);
    const bool lockedMasterQuest = NewGameConfig_HasMixedLayout(&config)
        ? NewGameConfig_SceneUsesMq(config.dungeonMqMask, play->sceneNum) != 0
        : gSaveContext.ship.localWorldShuffle.masterQuest &&
                                   (config.itemShuffle == NEW_GAME_CONFIG_LOCAL ||
                                    NewGameConfig_UsesEnemyOnlyBaseLayout(&config));
    if (!IS_LOCAL_WORLD_SHUFFLE || catalog.empty() || gSaveContext.gameMode != 0) return false;
    if (NewGameConfig_Validate(&config, gSaveContext.ship.quest.id)) return false;
    if (rulesVersion >= NEW_GAME_HYBRID_ENEMY_RULES_V6 && masterQuest != lockedMasterQuest) {
        SPDLOG_INFO("H2 scene {} retained authored actors (live MQ layout {}, saved MQ layout {})",
                    play->sceneNum, masterQuest, lockedMasterQuest);
        return false;
    }
    const RequestedSetup setup{static_cast<u32>(gSaveContext.sceneLayer), LINK_IS_ADULT != 0, !IS_DAY};
    if (PlanRules32Encounter(play, replacements, setup, masterQuest) ||
        PlanCraterTektite(play, replacements, setup, masterQuest) ||
        PlanKokiriScrub(play, replacements, setup, masterQuest) ||
        PlanFieldGuay(play, replacements, setup, masterQuest) ||
        PlanGraveyardPoe(play, replacements, setup, masterQuest) ||
        PlanTrailBubble(play, replacements, setup, masterQuest)) return true;
    for (const auto& rule : catalog) {
        if (play->sceneNum != rule.scene || play->roomCtx.curRoom.num != rule.room || setup != rule.setup ||
            play->numSetupActors != rule.actorCount) continue;
        auto* room = static_cast<SOH::Scene*>(play->roomCtx.roomToLoad);
        if (!room || Flags_GetClear(play, rule.room) || !play->colCtx.colHeader || !play->colCtx.lookupTbl ||
            CVarGetInteger(CVAR_ENHANCEMENT("RandomizedEnemySizes"), 0)) {
            SPDLOG_INFO("H2 scene {} room {} retained authored actors (room state or randomized sizes)",
                        rule.scene, rule.room);
            return false;
        }
        const bool sameSceneRules = rulesVersion >= NEW_GAME_HYBRID_ENEMY_RULES_V5;
        // Native bomb, nut projectile and ordinary drop actors use the persistent keep.
        if (sameSceneRules &&
            (play->objectCtx.num > OBJECT_EXCHANGE_BANK_MAX ||
             Object_GetIndex(&play->objectCtx, OBJECT_GAMEPLAY_KEEP) < 0)) {
            SPDLOG_INFO("H2 scene {} room {} retained authored actors (persistent object bank)",
                        rule.scene, rule.room);
            return false;
        }
        auto pool = SnapshotRoom(*room, play->sceneNum, rule.room, masterQuest, setup.layer,
                                 play->setupActorList, play->numSetupActors);
        if (!pool || pool->key.roomResource != rule.root ||
            (pool->key.headerResource != rule.header && pool->key.headerResource != rule.alternateHeader) ||
            pool->key.actorCommand != rule.actorCommand || OrderedActorFingerprint(*pool) != rule.actorHash) {
            SPDLOG_INFO("H2 scene {} room {} retained authored actors (room provenance)", rule.scene, rule.room);
            return false;
        }
        std::span<const EnemyVariantRule> variants = enemyVariants;
        const bool mqSlugHall = masterQuest &&
            (rule.scene == SCENE_SPIRIT_TEMPLE || rule.scene == SCENE_INSIDE_GANONS_CASTLE);
        const bool cavernBabyDodongo = rule.scene == SCENE_DODONGOS_CAVERN && rule.room != 0;
        if (rule.scene == SCENE_KOKIRI_FOREST) {
            if (!RoomHasIndependentShutters(play, rule.room, 2)) return false;
            variants = std::span<const EnemyVariantRule>{&kokiriScrubToBaba, 1};
        } else if (rule.scene == SCENE_JABU_JABU) {
            const bool transitionsMatch = rule.room == 2 ? JabuRoomTwoHasAuthoredTransitions(play)
                                                        : JabuHasAuthoredShutters(play, rule.room);
            if (!transitionsMatch) return false;
            variants = jabuVariants;
            if (rulesVersion >= NEW_GAME_HYBRID_ENEMY_RULES_V11 && rule.room == 2 && setup.layer == 0) {
                variants = std::span<const EnemyVariantRule>{&biriToAirStinger, 1};
            }
        } else if (rule.scene == SCENE_DEKU_TREE) {
            if (play->roomCtx.curRoom.behaviorType1 != 1 || play->roomCtx.curRoom.behaviorType2 != 0) return false;
            const auto* variant = &originalDekuWitheredVariant;
            if (masterQuest) {
                if (rule.room == 0) variant = &mqDekuEntranceVariant;
                else if (rule.room == 5) variant = &mqDekuBasementVariant;
                else variant = &mqDekuWitheredVariant;
            }
            if (variant->target.actorId == ACTOR_EN_KAREBABA && !RoomHasIndependentShutters(play, rule.room, 12)) {
                return false;
            }
            variants = std::span<const EnemyVariantRule>{variant, 1};
        } else if (rule.scene == SCENE_FIRE_TEMPLE) {
            const auto roomBehavior = rule.room == 4 ? 2 : 3;
            if (play->roomCtx.curRoom.behaviorType1 != 1 || play->roomCtx.curRoom.behaviorType2 != roomBehavior ||
                !RoomHasIndependentShutters(play, rule.room, 37)) return false;
            const auto& variant = rule.room == 4 ? torchSlugToPerchingKeese
                : rule.room == 21 ? perchingKeeseToTorchSlug : fireBubbleToKeese;
            variants = std::span<const EnemyVariantRule>{&variant, 1};
        } else if (rule.scene == SCENE_FOREST_TEMPLE) {
            if (masterQuest || !RoomHasIndependentShutters(play, rule.room, 29)) return false;
            static constexpr EnemyVariantRule wolfosToBlueBubble{
                {ACTOR_EN_WF, -256}, {ACTOR_EN_BB, -1}, OBJECT_WF, OBJECT_BB, EnemyTerrain::JabuAir};
            variants = std::span<const EnemyVariantRule>{&wolfosToBlueBubble, 1};
        } else if (rule.scene == SCENE_SHADOW_TEMPLE) {
            if (ResourceMgr_IsAltAssetsEnabled() || play->roomCtx.curRoom.behaviorType1 != 1 ||
                play->roomCtx.curRoom.behaviorType2 != 0 || !RoomHasIndependentShutters(play, rule.room, 23)) return false;
            variants = std::span<const EnemyVariantRule>{&likeLikeToPerchingKeese, 1};
        } else if (!masterQuest && rule.scene == SCENE_INSIDE_GANONS_CASTLE && rule.room == 12) {
            if (!RoomHasIndependentShutters(play, rule.room, 21)) return false;
            variants = std::span<const EnemyVariantRule>{&shadowTrialFreezard, 1};
        } else if (mqSlugHall) {
            const auto transitionCount = rule.scene == SCENE_SPIRIT_TEMPLE ? 33 : 21;
            if (play->roomCtx.curRoom.behaviorType1 != 1 || play->roomCtx.curRoom.behaviorType2 != 0 ||
                !RoomHasIndependentShutters(play, rule.room, transitionCount)) return false;
            variants = std::span<const EnemyVariantRule>{&torchSlugToPerchingKeese, 1};
        } else if (cavernBabyDodongo) {
            if (play->roomCtx.curRoom.behaviorType1 != 1 || play->roomCtx.curRoom.behaviorType2 != 0 ||
                !RoomHasIndependentShutters(play, rule.room, 23)) return false;
            if (!masterQuest) {
                const auto& variant = rule.room == 10 ? cavernBabyDodongoToPerchingKeese
                                                      : originalCavernBabyDodongoToKeese;
                variants = std::span<const EnemyVariantRule>{&variant, 1};
            } else {
                variants = rule.room == 1 ? mqCavernBabyDodongoAlternatives : mqCavernUpperHallAlternatives;
                if (rulesVersion == NEW_GAME_HYBRID_ENEMY_RULES_V16 && setup.layer == 0) {
                    variants = variants.first(1);
                }
            }
        } else if (rule.scene == SCENE_WATER_TEMPLE) {
            if (config.enemyRulesVersion >= NEW_GAME_HYBRID_ENEMY_RULES_V50 &&
                (rule.room == 0 || rule.room == 10) &&
                (ResourceMgr_IsAltAssetsEnabled() || !HasStockEligibilityCollision(play, false) ||
                 !IsBaseGameResource(pool->key.roomResource) || !IsBaseGameResource(pool->key.headerResource))) return false;

            if (play->roomCtx.curRoom.behaviorType1 != 1 || play->roomCtx.curRoom.behaviorType2 != 0 ||
                !RoomHasIndependentShutters(play, rule.room, 27)) return false;
            const auto* variant = &tektiteToSpike;
            if (rule.room == 12) variant = &tektiteToWaterStinger;
            else if (rule.room == 6 || rule.room == 15) variant = &tektiteToShellBlade;
            variants = std::span<const EnemyVariantRule>{variant, 1};
        } else if (rule.scene == SCENE_ICE_CAVERN) {
            if (play->roomCtx.curRoom.behaviorType1 != 1 || play->roomCtx.curRoom.behaviorType2 != 1 ||
                !RoomHasIndependentShutters(play, rule.room, 12)) return false;
            const bool useIceKeese = rulesVersion >= NEW_GAME_HYBRID_ENEMY_RULES_V10 &&
                                    setup.layer == 2 && (rule.room == 1 || rule.room == 8 || rule.room == 9);
            const auto& variant = useIceKeese ? freezardToIceKeese
                : rule.room == 11 ? wolfosToTektite
                : (rule.room == 3 || rule.room == 5) ? wolfosToFreezard : freezardToWolfos;
            variants = std::span<const EnemyVariantRule>{&variant, 1};
        }
        std::vector<CertifiedEdge> admitted;
        std::vector<std::pair<u32, u32>> destinations;
        for (const auto anchor : rule.slots) {
            destinations.emplace_back(anchor, anchor);
            if (config.enemyRulesVersion != NEW_GAME_HYBRID_ENEMY_RULES_V36 ||
                !SupportsSignedRoomEquivalence(rule.scene) || !HasStockEligibilityCollision(play, masterQuest)) continue;
            for (const auto& candidate : pool->slots) {
                if (std::ranges::find(rule.slots, candidate.originalIndex) != rule.slots.end()) continue;
                if (SharesReachableFloor(play, pool->slots[anchor].original, candidate.original)) {
                    destinations.emplace_back(anchor, candidate.originalIndex);
                }
            }
        }
        const bool generated = config.enemyRulesVersion >= NEW_GAME_HYBRID_ENEMY_RULES_V37;
        if (generated) {
            const auto digest = OrderedActorFingerprint(*pool);
            for (const auto& transfer : rules37Transfers) {
                if (!MatchesSignedRoomTransfer(transfer, *pool, digest, setup) ||
                    std::ranges::find(rule.slots, transfer.anchor) == rule.slots.end() ||
                    !HasStockEligibilityCollision(play, masterQuest)) continue;
                const auto destination = std::pair{transfer.anchor, transfer.slot};
                if (std::ranges::find(destinations, destination) == destinations.end()) {
                    destinations.push_back(destination);
                }
            }
        }
        for (const auto& [anchor, slot] : destinations) {
            const auto& source = pool->slots[slot].original;
            auto slotVariants = variants;
            // The neighboring Baby Dodongo passed the Keese trial only.
            if (cavernBabyDodongo && masterQuest && rule.room == 1 && anchor == 6) {
                slotVariants = std::span<const EnemyVariantRule>{&cavernBabyDodongoToPerchingKeese, 1};
            }
            if (rulesVersion >= NEW_GAME_HYBRID_ENEMY_RULES_V15 && rule.scene == SCENE_WATER_TEMPLE &&
                (rule.room == 3 || rule.room == 6 ||
                 (rulesVersion == NEW_GAME_HYBRID_ENEMY_RULES_V16 && rule.room == 15))) {
                slotVariants = dryTektiteAlternatives;
            } else if (rulesVersion >= NEW_GAME_HYBRID_ENEMY_RULES_V11 && rule.scene == SCENE_WATER_TEMPLE &&
                       rule.room == 3 && anchor == 3) {
                slotVariants = std::span<const EnemyVariantRule>{&tektiteToShellBlade, 1};
            }
            if (rulesVersion >= NEW_GAME_HYBRID_ENEMY_RULES_V15 && rule.scene == SCENE_FIRE_TEMPLE &&
                rule.room == 16 && anchor == 0 && setup.layer == 2) {
                slotVariants = fireBubbleAdultDayAlternatives;
            }
            if (rulesVersion >= NEW_GAME_HYBRID_ENEMY_RULES_V11 && rule.scene == SCENE_ICE_CAVERN &&
                masterQuest && ((anchor == 1 && (rule.room == 8 || rule.room == 9)) ||
                    (rulesVersion == NEW_GAME_HYBRID_ENEMY_RULES_V16 && setup.layer == 2 &&
                     rule.room == 8 && anchor == 0))) {
                if (rulesVersion >= NEW_GAME_HYBRID_ENEMY_RULES_V12 && rule.room == 8 && setup.layer == 2) {
                    slotVariants = mqIceDayFreezardAlternatives;
                } else if (config.enemyRulesVersion >= NEW_GAME_HYBRID_ENEMY_RULES_V48 &&
                           rule.room == 9 && setup.layer == 2 && anchor == 1 && slot == 1 &&
                           !ResourceMgr_IsAltAssetsEnabled() && HasStockEligibilityCollision(play, masterQuest) &&
                           IsBaseGameResource(pool->key.roomResource) && IsBaseGameResource(pool->key.headerResource) &&
                           HasRootedCombatFootprint(play, source)) {
                    const auto keeseBank = Object_GetIndex(&play->objectCtx, OBJECT_FIREFLY);
                    slotVariants = keeseBank >= 0 && keeseBank < play->objectCtx.unk_09
                                       ? std::span<const EnemyVariantRule>{mqIceDayFreezardAlternatives}
                                       : std::span<const EnemyVariantRule>{&freezardToTektite, 1};
                } else {
                    slotVariants = std::span<const EnemyVariantRule>{&freezardToTektite, 1};
                }
            }
            if (config.enemyRulesVersion >= NEW_GAME_HYBRID_ENEMY_RULES_V29 && masterQuest &&
                rule.scene == SCENE_ICE_CAVERN && rule.room == 3 && setup.layer == 2 && anchor == 5) {
                static constexpr std::array candidates{
                    wolfosToFreezard,
                    EnemyVariantRule{{ACTOR_EN_WF, -255}, {ACTOR_EN_TITE, -2}, OBJECT_WF, OBJECT_TITE,
                                     EnemyTerrain::Ground},
                };
                slotVariants = candidates;
            }
            if (config.enemyRulesVersion >= NEW_GAME_HYBRID_ENEMY_RULES_V30 && masterQuest &&
                rule.scene == SCENE_ICE_CAVERN && rule.room == 8 && setup.layer == 2 && anchor == 0) {
                static constexpr std::array candidates{freezardToIceKeese, freezardToTektite, freezardToWolfos};
                slotVariants = candidates;
            }
            if (config.enemyRulesVersion >= NEW_GAME_HYBRID_ENEMY_RULES_V31 && !masterQuest && setup.layer == 2 &&
                rule.scene == SCENE_WATER_TEMPLE && rule.room == 6 && anchor == 3 &&
                (!ResourceMgr_IsAltAssetsEnabled() || (generated && HasStockEligibilityCollision(play, masterQuest)))) {
                static constexpr std::array candidates{
                    tektiteToSpike,
                    tektiteToShellBlade,
                    EnemyVariantRule{{ACTOR_EN_TITE, -2}, {ACTOR_EN_RR, 3}, OBJECT_TITE, OBJECT_RR, EnemyTerrain::Ground},
                };
                slotVariants = candidates;
            }
            for (const auto& variant : slotVariants) {
                if (variant.source != AuthoredReplacement{source.actorId, source.params}) continue;
                const f32 airFloor = (rule.scene == SCENE_ICE_CAVERN || rule.scene == SCENE_SHADOW_TEMPLE ||
                                      rule.scene == SCENE_FOREST_TEMPLE ||
                                      mqSlugHall || cavernBabyDodongo) ? source.position[1]
                    : rule.scene == SCENE_FIRE_TEMPLE ? (rule.room == 1 || rule.room == 4 ? source.position[1] : 2740.0f)
                    : rule.room == 14 ? -1153.0f : rule.room == 2 ? -340.0f : -320.0f;
                const bool hasFootprint = variant.terrain == EnemyTerrain::Water ? WaterFootprint(play, source)
                    : variant.terrain == EnemyTerrain::Ground ? DryFootprint(play, source)
                    : JabuAirFootprint(play, source, airFloor);
                if (generated && anchor != slot) {
                    const auto transfer = std::ranges::find_if(rules37Transfers, [&](const SignedRoomTransfer& candidate) {
                        return MatchesSignedRoomTransfer(candidate, *pool, rule.actorHash, setup) &&
                               candidate.anchor == anchor && candidate.slot == slot &&
                               candidate.contract.source == variant.source && candidate.contract.target == variant.target &&
                               candidate.contract.sourceBank == variant.sourceBank &&
                               candidate.contract.targetBank == variant.targetBank && candidate.contract.terrain == variant.terrain;
                    });
                    if (transfer == std::end(rules37Transfers)) continue;
                    if (!hasFootprint) {
                        SPDLOG_INFO("Rules 37 scene {} room {} slot {} retained authored actor (destination footprint)",
                                    rule.scene, rule.room, slot);
                        continue;
                    }
                    const auto& origin = pool->slots[anchor].original;
                    const bool reachable = variant.terrain == EnemyTerrain::JabuAir
                        ? SharesFlightCorridor(play, origin, source, airFloor)
                        : SharesReachableFloor(play, origin, source,
                                              rule.scene == SCENE_DEKU_TREE ? 384.0f : 192.0f);
                    if (!reachable) {
                        SPDLOG_INFO("Rules 37 scene {} room {} slot {} retained authored actor (shared terrain)",
                                    rule.scene, rule.room, slot);
                        continue;
                    }
                }
                const auto donorRoom = sameSceneRules ? FindSceneDonorRoom(play, *pool, setup, variant.target)
                    : HasAuthoredVariant(*pool, variant.target) ? std::optional<s16>{rule.room} : std::nullopt;
                if (!donorRoom || Object_GetIndex(&play->objectCtx, variant.sourceBank) < 0 ||
                    Object_GetIndex(&play->objectCtx, variant.targetBank) < 0 || !hasFootprint) {
                    SPDLOG_INFO("H2 scene {} slot {} retained authored enemy (bank or footprint)", rule.scene, slot);
                    continue;
                }
                admitted.push_back({pool->key, setup, rule.actorCount, slot, source, rule.scene, variant.target,
                                    SameSpeciesChange::Parameter, *donorRoom, masterQuest});
            }
        }
        const u32 seed = config.itemShuffle == NEW_GAME_CONFIG_OFF ? config.enemySeed
                                                                  : gSaveContext.ship.localWorldShuffle.seed;
        const auto plan = PlanFrozenEnemyReplacements(*pool, setup, seed, GeographicScope::Local, admitted, rulesVersion);
        if (admitted.empty()) return false;
        for (size_t slot = 0; slot < plan.size(); ++slot) {
            replacements[slot] = play->setupActorList[slot];
            if (!plan[slot]) continue;
            replacements[slot].id = plan[slot]->actorId;
            replacements[slot].params = plan[slot]->params;
            SOH_ENCOUNTER_TRACE("H2 scene {} slot {} replacement actor {} params {}", rule.scene, slot,
                        plan[slot]->actorId, plan[slot]->params);
        }
        return true;
    }
    return false;
}
static bool Rules33ChildEncounterEnabled(const PlayState* play, s16 scene) {
    const auto& config = gSaveContext.ship.newGameConfig;
    return play->sceneNum == scene && (config.enemyRulesVersion == NEW_GAME_HYBRID_ENEMY_RULES_V33 || config.enemyRulesVersion >= NEW_GAME_HYBRID_ENEMY_RULES_V35) &&
           IS_LOCAL_WORLD_SHUFFLE && gSaveContext.gameMode == 0 && !LINK_IS_ADULT && IS_DAY &&
           gSaveContext.sceneLayer == 0 && !gSaveContext.ship.localWorldShuffle.masterQuest &&
           !ResourceMgr_IsSceneMasterQuest(scene) &&
           !ResourceMgr_IsAltAssetsEnabled() && !CVarGetInteger(CVAR_ENHANCEMENT("RandomizedEnemySizes"), 0) &&
           !NewGameConfig_Validate(&config, gSaveContext.ship.quest.id);
}

enum class EligibilityTerrain { WaterTektite, WaterOctorok, ShoreGuay };

struct EligibilityContract {
    LocalEnemyShuffle::AuthoredReplacement source;
    LocalEnemyShuffle::AuthoredReplacement target;
    s16 sourceBank;
    s16 targetBank;
    EligibilityTerrain terrain;
};

struct EligibilityCandidate {
    u32 slot;
    size_t contract;
    s16 certifiedFloor;
};

struct EligibilityHeader {
    std::string_view room;
    bool masterQuest;
    u32 layer;
    std::string_view resource;
    u32 command;
    u32 count;
    u64 fingerprint;
    std::span<const EligibilityCandidate> candidates;
};

#include "Enhancements/ExtraModes/LocalEnemyEligibilityV36.inc"

static bool Rules36ShoreFlight(PlayState* play, const LocalEnemyShuffle::OriginalSpawn& source) {
    if (!DryFootprint(play, source)) return false;
    const auto& pos = source.position;
    // A Guay needs a clear flight corridor and dry firing positions beneath it.
    for (const auto& offset : std::array<std::array<f32, 2>, 4>{{{120, 0}, {-120, 0}, {0, 120}, {0, -120}}}) {
        const f32 x = pos[0] + offset[0];
        const f32 z = pos[2] + offset[1];
        const auto floor = StaticFloor(play, x, pos[1] + 48.0f, z);
        if (!floor || std::abs(*floor - pos[1]) > 32.0f) return false;
        f32 water = 0;
        WaterBox* box = nullptr;
        if (play->colCtx.colHeader->waterBoxes &&
            WaterBox_GetSurfaceImpl(play, &play->colCtx, x, z, &water, &box) && water > *floor) return false;
        Vec3f start{static_cast<f32>(pos[0]), pos[1] + 48.0f, static_cast<f32>(pos[2])};
        Vec3f end{x, start.y, z};
        Vec3f hit{};
        CollisionPoly* poly = nullptr;
        s32 bgId = -1;
        Vec3f below{x, *floor + 8.0f, z};
        if (BgCheck_EntityLineTest1(&play->colCtx, &start, &end, &hit, &poly, true, true, true, false, &bgId) ||
            BgCheck_EntityLineTest1(&play->colCtx, &below, &end, &hit, &poly, true, true, true, false, &bgId)) {
            return false;
        }
    }
    return true;
}

static bool Rules36DestinationMatches(PlayState* play, const LocalEnemyShuffle::OriginalSpawn& source,
                                      EligibilityTerrain terrain) {
    if (terrain == EligibilityTerrain::ShoreGuay) return Rules36ShoreFlight(play, source);
    if (!WaterFootprint(play, source)) return false;
    if (terrain == EligibilityTerrain::WaterOctorok) return true;
    // Keep the mobile Tektite in the shallow-water class certified for the Octorok swap.
    const auto& pos = source.position;
    for (const auto& offset : std::array<std::array<f32, 2>, 5>{{{0, 0}, {48, 0}, {-48, 0}, {0, 48}, {0, -48}}}) {
        const f32 x = pos[0] + offset[0];
        const f32 z = pos[2] + offset[1];
        const auto floor = StaticFloor(play, x, pos[1] + 1.0f, z);
        if (!floor || pos[1] - *floor > 115.0f || *floor >= pos[1] - 5.0f) return false;
    }
    return true;
}

static bool Rules36CertifiedWater(PlayState* play, const LocalEnemyShuffle::OriginalSpawn& source, s16 floorHeight) {
    const auto& pos = source.position;
    auto& collision = play->colCtx;
    if (!collision.colHeader->waterBoxes || collision.colHeader->numWaterBoxes != 4) return false;
    f32 surface = 0;
    WaterBox* box = nullptr;
    if (!WaterBox_GetSurfaceImpl(play, &collision, pos[0], pos[2], &surface, &box) ||
        box != &collision.colHeader->waterBoxes[2] || std::abs(surface - pos[1]) > 0.5f) return false;
    const auto floor = StaticFloor(play, pos[0], pos[1], pos[2]);
    return floor && *floor < surface && std::abs(*floor - floorHeight) < 2.0f;
}

static bool PlanRules36Eligibility(PlayState* play, ActorEntry* replacements, bool existing) {
    using namespace LocalEnemyShuffle;
    const auto& config = gSaveContext.ship.newGameConfig;
    if (!IS_LOCAL_WORLD_SHUFFLE || gSaveContext.gameMode != 0 ||
        NewGameConfig_Validate(&config, gSaveContext.ship.quest.id) ||
        NewGameConfig_LakeDiagnostic() || !HasStockEligibilityCollision(play, false) ||
        CVarGetInteger(CVAR_ENHANCEMENT("RandomizedEnemySizes"), 0) ||
        play->roomCtx.curRoom.num != 0 || !play->roomCtx.roomToLoad ||
        !play->colCtx.lookupTbl || !play->colCtx.colHeader ||
        play->roomCtx.curRoom.behaviorType1 != 0 || play->roomCtx.curRoom.behaviorType2 != 0 ||
        Flags_GetClear(play, 0) || Object_GetIndex(&play->objectCtx, OBJECT_GAMEPLAY_KEEP) < 0 ||
        (play->sceneNum == SCENE_LAKE_HYLIA && Object_GetIndex(&play->objectCtx, OBJECT_SPOT06_OBJECTS) < 0)) {
        return existing;
    }

    const u32 layer = gSaveContext.sceneLayer;
    const bool adult = LINK_IS_ADULT != 0;
    if (layer > 3 || adult != (layer >= 2)) return existing;
    // The signed outdoor rooms are shared assets. Use the frozen layout for seed identity.
    const bool mq = gSaveContext.ship.localWorldShuffle.masterQuest;
    auto& room = *static_cast<SOH::Scene*>(play->roomCtx.roomToLoad);
    const auto pool = SnapshotRoom(room, play->sceneNum, 0, mq, layer, play->setupActorList, play->numSetupActors);
    if (!pool) return existing;
    const auto signature = OrderedActorFingerprint(*pool);
    const auto header = std::ranges::find_if(eligibilityHeaders, [&](const EligibilityHeader& candidate) {
        return candidate.room == pool->key.roomResource && candidate.masterQuest == mq && candidate.layer == layer &&
               candidate.resource == pool->key.headerResource && candidate.command == pool->key.actorCommand &&
               candidate.count == pool->slots.size() && candidate.fingerprint == signature;
    });
    if (header == std::end(eligibilityHeaders)) return existing;

    // The generated day/night entries resolve to the same actor lists within each age.
    const RequestedSetup stableSetup{layer & ~1u, adult, false};
    std::vector<CertifiedEdge> admitted;
    for (const auto& candidate : header->candidates) {
        if (candidate.slot >= pool->slots.size() || candidate.contract >= std::size(eligibilityContracts)) continue;
        const auto& source = pool->slots[candidate.slot].original;
        const auto& contract = eligibilityContracts[candidate.contract];
        if (contract.source != AuthoredReplacement{source.actorId, source.params} ||
            !HasAuthoredVariant(*pool, contract.target) ||
            Object_GetIndex(&play->objectCtx, contract.sourceBank) < 0 ||
            Object_GetIndex(&play->objectCtx, contract.targetBank) < 0 ||
            !(candidate.certifiedFloor ? Rules36CertifiedWater(play, source, candidate.certifiedFloor)
                                        : Rules36DestinationMatches(play, source, contract.terrain))) continue;
        admitted.push_back({pool->key, stableSetup, header->count, candidate.slot, source, play->sceneNum,
                            contract.target, SameSpeciesChange::Parameter, 0, mq});
    }
    if (admitted.empty()) {
        SPDLOG_INFO("Rules 36 scene {} setup {} retained all {} signed candidates after live checks",
                    play->sceneNum, layer, header->candidates.size());
        return existing;
    }
    const u32 seed = config.itemShuffle == NEW_GAME_CONFIG_OFF ? config.enemySeed
                                                               : gSaveContext.ship.localWorldShuffle.seed;
    const auto plan = PlanFrozenEnemyReplacements(*pool, stableSetup, seed, GeographicScope::Local, admitted,
                                                 NEW_GAME_HYBRID_ENEMY_RULES_V16);
    const auto selected = std::ranges::count_if(plan, [](const auto& replacement) { return replacement.has_value(); });
    SOH_ENCOUNTER_TRACE("Rules 36 scene {} setup {} signed {} live {} selected {}",
                play->sceneNum, layer, header->candidates.size(), admitted.size(), selected);
    if (!existing) std::copy_n(play->setupActorList, header->count, replacements);
    for (size_t slot = 0; slot < plan.size(); ++slot) {
        if (!plan[slot]) continue;
        replacements[slot].id = plan[slot]->actorId;
        replacements[slot].params = plan[slot]->params;
    }
    return true;
}

struct IndependentDestination {
    std::string_view root;
    std::string_view header;
    u64 fingerprint;
    u32 count;
    u32 command;
    bool masterQuest;
    u32 layer;
    u32 slot;
};

#include "Enhancements/ExtraModes/LocalEnemyEligibilityV38.inc"
#include "Enhancements/ExtraModes/LocalEnemyEligibilityV40.inc"
#include "Enhancements/ExtraModes/LocalEnemyEligibilityV41.inc"
#include "Enhancements/ExtraModes/LocalEnemyEligibilityV42.inc"

static std::span<const char* const> PerchingKeeseAssets();

static bool IndependentFlightScene(const PlayState* play) {
    const auto& config = gSaveContext.ship.newGameConfig;
    const bool expanded = config.enemyRulesVersion >= NEW_GAME_HYBRID_ENEMY_RULES_V42;
    return config.enemyRulesVersion >= NEW_GAME_HYBRID_ENEMY_RULES_V41 &&
           (play->sceneNum == SCENE_FIRE_TEMPLE || play->sceneNum == SCENE_SPIRIT_TEMPLE ||
            (expanded && play->sceneNum == SCENE_SHADOW_TEMPLE)) &&
           IS_LOCAL_WORLD_SHUFFLE && gSaveContext.gameMode == 0 && LINK_IS_ADULT &&
           !NewGameConfig_LakeDiagnostic() && !ResourceMgr_IsAltAssetsEnabled() &&
           !CVarGetInteger(CVAR_ENHANCEMENT("RandomizedEnemySizes"), 0) &&
           !NewGameConfig_Validate(&config, gSaveContext.ship.quest.id);
}

static bool HasRootedCombatFootprint(PlayState* play, const LocalEnemyShuffle::OriginalSpawn& source) {
    if (!DryFootprint(play, source)) return false;
    const auto& p = source.position;
    // The native head travels up to 60 units above home and its attack cylinder is 25 units tall.
    constexpr std::array<std::array<f32, 3>, 5> offsets{{
        {0, 60, 0}, {48, 0, 0}, {-48, 0, 0}, {0, 0, 48}, {0, 0, -48},
    }};
    for (const auto& offset : offsets) {
        Vec3f start{static_cast<f32>(p[0]), p[1] + 25.0f, static_cast<f32>(p[2])};
        Vec3f end{start.x + offset[0], start.y + offset[1], start.z + offset[2]};
        Vec3f hit{};
        CollisionPoly* polygon = nullptr;
        s32 background = -1;
        if (BgCheck_EntityLineTest1(&play->colCtx, &start, &end, &hit, &polygon, true, true, true, false,
                                    &background)) return false;
    }
    return true;
}

static bool PlanIndependentEnemyDestinations(PlayState* play, ActorEntry* replacements, bool existing) {
    using namespace LocalEnemyShuffle;
    const auto& config = gSaveContext.ship.newGameConfig;
    const bool flight = IndependentFlightScene(play);
    if ((config.enemyRulesVersion != NEW_GAME_HYBRID_ENEMY_RULES_V38 &&
         config.enemyRulesVersion != NEW_GAME_HYBRID_ENEMY_RULES_V39 &&
         config.enemyRulesVersion != NEW_GAME_HYBRID_ENEMY_RULES_V40 &&
         config.enemyRulesVersion != NEW_GAME_HYBRID_ENEMY_RULES_V41 &&
         config.enemyRulesVersion != NEW_GAME_HYBRID_ENEMY_RULES_V42 &&
         config.enemyRulesVersion != NEW_GAME_HYBRID_ENEMY_RULES_V43 &&
         config.enemyRulesVersion != NEW_GAME_HYBRID_ENEMY_RULES_V44 &&
         config.enemyRulesVersion != NEW_GAME_HYBRID_ENEMY_RULES_V45 &&
         config.enemyRulesVersion != NEW_GAME_HYBRID_ENEMY_RULES_V46 &&
         config.enemyRulesVersion != NEW_GAME_HYBRID_ENEMY_RULES_V47 &&
         config.enemyRulesVersion != NEW_GAME_HYBRID_ENEMY_RULES_V48 &&
         config.enemyRulesVersion != NEW_GAME_HYBRID_ENEMY_RULES_V49 &&
         config.enemyRulesVersion != NEW_GAME_HYBRID_ENEMY_RULES_V50 &&
         config.enemyRulesVersion != NEW_GAME_HYBRID_ENEMY_RULES_V51 &&
         config.enemyRulesVersion != NEW_GAME_HYBRID_ENEMY_RULES_V52 &&
         config.enemyRulesVersion != NEW_GAME_HYBRID_ENEMY_RULES_V53 &&
         config.enemyRulesVersion != NEW_GAME_HYBRID_ENEMY_RULES_V54 &&
         config.enemyRulesVersion != NEW_GAME_HYBRID_ENEMY_RULES_V55 &&
         config.enemyRulesVersion != NEW_GAME_HYBRID_ENEMY_RULES_V56 &&
         config.enemyRulesVersion != NEW_GAME_HYBRID_ENEMY_RULES_V57 &&
         config.enemyRulesVersion != NEW_GAME_HYBRID_ENEMY_RULES_V58 &&
         config.enemyRulesVersion != NEW_GAME_HYBRID_ENEMY_RULES_V59 &&
         config.enemyRulesVersion != NEW_GAME_HYBRID_ENEMY_RULES_V60 &&
         config.enemyRulesVersion != NEW_GAME_HYBRID_ENEMY_RULES_V61 &&
         config.enemyRulesVersion != NEW_GAME_HYBRID_ENEMY_RULES_V62 &&
         config.enemyRulesVersion != NEW_GAME_HYBRID_ENEMY_RULES_V63 &&
         config.enemyRulesVersion != NEW_GAME_HYBRID_ENEMY_RULES_V64 &&
         config.enemyRulesVersion != NEW_GAME_HYBRID_ENEMY_RULES_V65 &&
         config.enemyRulesVersion != NEW_GAME_HYBRID_ENEMY_RULES_V66 &&
         config.enemyRulesVersion != NEW_GAME_HYBRID_ENEMY_RULES_V67 &&
         config.enemyRulesVersion < NEW_GAME_HYBRID_ENEMY_RULES_V68) || !IS_LOCAL_WORLD_SHUFFLE ||
        gSaveContext.gameMode != 0 || NewGameConfig_LakeDiagnostic() ||
        NewGameConfig_Validate(&config, gSaveContext.ship.quest.id) ||
        (!flight && play->sceneNum != SCENE_DEKU_TREE) ||
        !play->colCtx.lookupTbl || !play->colCtx.colHeader ||
        CVarGetInteger(CVAR_ENHANCEMENT("RandomizedEnemySizes"), 0)) return existing;
    const auto& roomState = play->roomCtx.curRoom;
    auto* room = static_cast<SOH::Scene*>(play->roomCtx.roomToLoad);
    const bool mq = ResourceMgr_IsSceneMasterQuest(play->sceneNum);
    const bool fire = play->sceneNum == SCENE_FIRE_TEMPLE;
    const bool shadow = play->sceneNum == SCENE_SHADOW_TEMPLE;
    const bool spiritBubbleRoom = play->sceneNum == SCENE_SPIRIT_TEMPLE && mq && roomState.num == 8;
    const bool expanded = config.enemyRulesVersion >= NEW_GAME_HYBRID_ENEMY_RULES_V42 &&
                          (shadow || spiritBubbleRoom);
    const auto* contract = flight ? &torchSlugToPerchingKeese : &originalDekuWitheredVariant;
    if (expanded && shadow) contract = &likeLikeToPerchingKeese;
    if (expanded && spiritBubbleRoom) contract = &fireBubbleToKeese;
    const s16 transitionCount = shadow ? 23 : fire ? 37 : flight ? 33 : 12;
    const u8 expectedRoomBehavior = fire ? ROOM_BEHAVIOR_TYPE2_2 : 0;
    const auto targetBank = Object_GetIndex(&play->objectCtx, contract->targetBank);
    if (!room || (!NewGameConfig_HasMixedLayout(&gSaveContext.ship.newGameConfig) &&
        mq != (gSaveContext.ship.localWorldShuffle.masterQuest != 0)) || roomState.behaviorType1 != 1 ||
        roomState.behaviorType2 != expectedRoomBehavior || Flags_GetClear(play, roomState.num) ||
        !RoomHasIndependentShutters(play, roomState.num, transitionCount) ||
        !HasStockEligibilityCollision(play, mq) ||
        Object_GetIndex(&play->objectCtx, OBJECT_GAMEPLAY_KEEP) < 0 ||
        Object_GetIndex(&play->objectCtx, contract->sourceBank) < 0 || targetBank < 0 ||
        (flight && targetBank >= play->objectCtx.unk_09)) return existing;
    const RequestedSetup setup{static_cast<u32>(gSaveContext.sceneLayer), LINK_IS_ADULT != 0, !IS_DAY};
    const auto pool = SnapshotRoom(*room, play->sceneNum, roomState.num, mq, setup.layer,
                                   play->setupActorList, play->numSetupActors);
    if (!pool) return existing;
    const auto digest = OrderedActorFingerprint(*pool);
    if (flight && (!IsBaseGameResource(std::string(pool->key.roomResource)) ||
                   !IsBaseGameResource(std::string(pool->key.headerResource)) ||
                   !std::ranges::all_of(PerchingKeeseAssets(), [](const char* asset) {
                       return IsBaseGameResource(asset + 7);
                   }))) return existing;
    const auto donor = FindSceneDonorRoom(play, *pool, setup, contract->target);
    if (!donor) return existing;
    std::vector<CertifiedEdge> admitted;
    std::span<const IndependentDestination> destinations = rules38Destinations;
    if (expanded) {
        destinations = rules42FlightDestinations;
    } else if (flight) {
        destinations = rules41FlightDestinations;
    } else if (config.enemyRulesVersion >= NEW_GAME_HYBRID_ENEMY_RULES_V40 && !ResourceMgr_IsAltAssetsEnabled() &&
        IsBaseGameResource(std::string(pool->key.roomResource)) &&
        IsBaseGameResource(std::string(pool->key.headerResource)) &&
        std::ranges::any_of(rules40Destinations, [&](const IndependentDestination& destination) {
            return destination.root == pool->key.roomResource;
        })) {
        destinations = rules40Destinations;
    }
    for (const auto& destination : destinations) {
        if (destination.root != pool->key.roomResource || destination.header != pool->key.headerResource ||
            destination.command != pool->key.actorCommand || destination.fingerprint != digest ||
            destination.count != pool->slots.size() || destination.masterQuest != mq ||
            destination.layer != setup.layer || destination.slot >= pool->slots.size()) continue;
        const auto& source = pool->slots[destination.slot].original;
        if (AuthoredReplacement{source.actorId, source.params} != contract->source ||
            (!shadow && !HasRootedCombatFootprint(play, source)) ||
            (flight && !JabuAirFootprint(play, source, source.position[1]))) {
            SPDLOG_INFO("Rules {} room {} slot {} retained authored actor (combat footprint)",
                        config.enemyRulesVersion, roomState.num, destination.slot);
            continue;
        }
        admitted.push_back({pool->key, setup, destination.count, destination.slot, source, play->sceneNum,
                            contract->target, SameSpeciesChange::Parameter, *donor, mq});
    }
    if (admitted.empty()) return existing;
    const u32 seed = config.itemShuffle == NEW_GAME_CONFIG_OFF ? config.enemySeed
                                                               : gSaveContext.ship.localWorldShuffle.seed;
    const auto plan = PlanFrozenEnemyReplacements(*pool, setup, seed, GeographicScope::Local, admitted,
                                                  BaseEnemyRulesVersion(config.enemyRulesVersion));
    if (!existing) std::copy_n(play->setupActorList, pool->slots.size(), replacements);
    for (size_t slot = 0; slot < plan.size(); ++slot) {
        if (!plan[slot]) continue;
        replacements[slot].id = plan[slot]->actorId;
        replacements[slot].params = plan[slot]->params;
        SOH_ENCOUNTER_TRACE("Rules {} room {} slot {} replacement actor {}", config.enemyRulesVersion, roomState.num, slot,
                    plan[slot]->actorId);
    }
    return true;
}

enum class SpawnProfile {
    ShallowHopper, WaterTurret, PerchingFlight, GroundCrawler, LandHopper, OpenFlight, ResidentKeesePerch,
    ResidentKeeseFlight, ElevatedIceKeese, AuthoredKeeseFlight, OpenKeeseFlight, JabuRoomAir, CeilingSkulltula, StandingRedead,
};

struct RegionalSpawnDonor {
    s16 scene;
    s16 room;
    const char* resource;
    std::optional<u8> setupLayer{};
};

struct FlexibleSlot {
    u32 slot;
    EnemyVariantRule contract;
    SpawnProfile profile;
    std::span<const LocalEnemyShuffle::SpawnPosition> zone;
    std::optional<RegionalSpawnDonor> regionalDonor{};
    bool nativeResident = false;
    bool nativeRegional = false;
    bool independentCombatBank = false;
    bool inheritedFootprint = false;
};

struct FlexibleRoomExit {
    s8 frontRoom;
    s8 backRoom;
    s16 actorId;
    Vec3s position;
    s16 rotation;
    s16 params;
};

struct FlexibleRoom {
    s16 scene;
    std::string_view root;
    std::optional<bool> masterQuest;
    u32 setupLayer;
    u8 behavior;
    s16 transitionCount;
    u32 command;
    u32 count;
    u64 fingerprint;
    std::span<const FlexibleSlot> candidates;
    std::string_view alternateHeader{};
    bool exactLayer = false;
    std::string_view equivalentHeader{};
    std::optional<u8> roomBehaviorType1{};
    std::span<const FlexibleRoomExit> exits{};
    std::optional<s16> supplementalRoom{};
    std::optional<s16> floodSwitch{};
    u8 minimumRules = 0;
    std::optional<s16> requiredSwitch{};
    u8 bothAgesSince = 0;
};

#include "Enhancements/ExtraModes/LocalEnemyEligibilityV43.inc"
#include "Enhancements/ExtraModes/LocalEnemyEligibilityV44.inc"
#include "Enhancements/ExtraModes/LocalEnemyEligibilityV45.inc"
#include "Enhancements/ExtraModes/LocalEnemyEligibilityV46.inc"
#include "Enhancements/ExtraModes/LocalEnemyEligibilityV47.inc"
#include "Enhancements/ExtraModes/LocalEnemyEligibilityV49.inc"
#include "Enhancements/ExtraModes/LocalEnemyEligibilityV50.inc"
#include "Enhancements/ExtraModes/LocalEnemyEligibilityV51.inc"
#include "Enhancements/ExtraModes/LocalEnemyEligibilityV52.inc"
#include "Enhancements/ExtraModes/LocalEnemyEligibilityV53.inc"
#include "Enhancements/ExtraModes/LocalEnemyEligibilityV54.inc"
#include "Enhancements/ExtraModes/LocalEnemyEligibilityV55.inc"
#include "Enhancements/ExtraModes/LocalEnemyEligibilityV56.inc"
#include "Enhancements/ExtraModes/LocalEnemyEligibilityV57.inc"
#include "Enhancements/ExtraModes/LocalEnemyEligibilityV58.inc"
#include "Enhancements/ExtraModes/LocalEnemyEligibilityV59.inc"
#include "Enhancements/ExtraModes/LocalEnemyEligibilityV60.inc"
#include "Enhancements/ExtraModes/LocalEnemyEligibilityV61.inc"
#include "Enhancements/ExtraModes/LocalEnemyEligibilityV62.inc"
#include "Enhancements/ExtraModes/LocalEnemyEligibilityV63.inc"
#include "Enhancements/ExtraModes/LocalEnemyEligibilityV64.inc"
#include "Enhancements/ExtraModes/LocalEnemyEligibilityV65.inc"
#include "Enhancements/ExtraModes/LocalEnemyEligibilityV66.inc"

// Retain the historical Ranch slot table. Rules 67 can try alternate ground
// approaches when the original vertical relocation fails the native checks.
constexpr SpawnPosition rules67RanchGround17[]{{-708, 0, -2159}, {-744, 0, -2159},
                                               {-708, 0, -2195}, {-708, 0, -2123}};
constexpr auto rules67RanchSlots = [] {
    auto slots = std::to_array(rules66Slots2);
    for (auto& slot : slots) {
        if (slot.slot == 17 && slot.contract.target.actorId == ACTOR_EN_TITE) slot.zone = rules67RanchGround17;
    }
    return slots;
}();
constexpr auto rules67Rooms = [] {
    auto rooms = std::to_array(rules66Rooms);
    for (auto& room : rooms) {
        if (room.scene == SCENE_LON_LON_RANCH) room.candidates = rules67RanchSlots;
    }
    return rooms;
}();

#include "Enhancements/ExtraModes/LocalEnemyEligibilityV68.inc"
#include "Enhancements/ExtraModes/LocalEnemyEligibilityV69.inc"
#include "Enhancements/ExtraModes/LocalEnemyEligibilityV70.inc"
#include "Enhancements/ExtraModes/LocalEnemyEligibilityV71.inc"
#include "Enhancements/ExtraModes/LocalEnemyEligibilityV72.inc"
#include "Enhancements/ExtraModes/LocalEnemyEligibilityV73.inc"
#include "Enhancements/ExtraModes/LocalEnemyEligibilityV74.inc"
#include "Enhancements/ExtraModes/LocalEnemyEligibilityV75.inc"
#include "Enhancements/ExtraModes/LocalEnemyEligibilityV76.inc"
#include "Enhancements/ExtraModes/LocalEnemyEligibilityV77.inc"

// The caller still authenticates the resolved stock header and actor list,
// the authored exits, and the current banks and terrain.
static bool MatchesFlexibleRoomLayer(const FlexibleRoom& rule, u32 layer, u16 enemyRules, bool groupedCombat) {
    if (rule.setupLayer == (rule.exactLayer ? layer : layer & ~1u)) return true;
    if (!groupedCombat || enemyRules < NEW_GAME_HYBRID_ENEMY_RULES_V87) return false;
    if (rule.bothAgesSince != 0 && enemyRules >= rule.bothAgesSince) return true;
    return rule.exactLayer && (rule.setupLayer & ~1u) == (layer & ~1u);
}

static bool IsExpandedRoomDiagnosticSlot(s16 scene, s16 room, s16 slot) {
    if (gSaveContext.ship.newGameConfig.enemyRulesVersion < NEW_GAME_HYBRID_ENEMY_RULES_V72 ||
        !gPlayState || gPlayState->roomCtx.curRoom.num != room) return false;
    auto* resource = static_cast<SOH::Scene*>(gPlayState->roomCtx.roomToLoad);
    if (!resource || !resource->GetInitData()) return false;
    const auto& root = resource->GetInitData()->Path;
    const auto layer = gSaveContext.sceneLayer;
    const auto matchesSlot = [&](const FlexibleRoom& candidate, bool groupedCombat) {
        const auto rules = gSaveContext.ship.newGameConfig.enemyRulesVersion;
        return rules >= candidate.minimumRules && candidate.scene == scene && candidate.root == root &&
               MatchesFlexibleRoomLayer(candidate, layer, rules, groupedCombat) &&
               std::ranges::any_of(candidate.candidates, [slot](const auto& entry) { return entry.slot == slot; });
    };
    const auto matches = [&](const FlexibleRoom& candidate) { return matchesSlot(candidate, false); };
    return std::ranges::any_of(rules72ResidentRooms, matches) || std::ranges::any_of(rules72JabuRooms, matches) ||
           (gSaveContext.ship.newGameConfig.enemyRulesVersion >= NEW_GAME_HYBRID_ENEMY_RULES_V73 &&
            (std::ranges::any_of(rules73CeilingRooms, matches) || std::ranges::any_of(rules73AquaticRooms, matches))) ||
           (gSaveContext.ship.newGameConfig.enemyRulesVersion >= NEW_GAME_HYBRID_ENEMY_RULES_V74 &&
            (std::ranges::any_of(rules74ClearRooms, matches) || std::ranges::any_of(rules74WallRooms, matches) ||
             std::ranges::any_of(rules74AquaticRooms, matches))) ||
           (gSaveContext.ship.newGameConfig.enemyRulesVersion >= NEW_GAME_HYBRID_ENEMY_RULES_V75 &&
            std::ranges::any_of(rules75ResidentRooms, matches)) ||
           (gSaveContext.ship.newGameConfig.enemyRulesVersion >= NEW_GAME_HYBRID_ENEMY_RULES_V76 &&
            (std::ranges::any_of(rules76IceRooms, matches) || std::ranges::any_of(rules76JabuRooms, matches))) ||
           (gSaveContext.ship.newGameConfig.enemyRulesVersion >= NEW_GAME_HYBRID_ENEMY_RULES_V77 &&
            std::ranges::any_of(rules77CombatRooms, [&](const auto& rule) { return matchesSlot(rule, true); }));
}

#include "soh/Enhancements/ExtraModes/FieldEnemyTerritoryBanks.inc"
#include "soh/Enhancements/ExtraModes/FieldRareBanks.inc"
#include "soh/Enhancements/ExtraModes/FieldMiniboss.h"
#include "soh/Enhancements/ExtraModes/FieldMinibossBanks.inc"

static bool HasElevatedFlightClearance(PlayState* play, const LocalEnemyShuffle::OriginalSpawn& proposed) {
    const auto& point = proposed.position;
    const f32 x = point[0], y = point[1], z = point[2];
    constexpr std::array<std::array<f32, 2>, 5> footprint{{{0, 0}, {32, 0}, {-32, 0}, {0, 32}, {0, -32}}};
    for (const auto& offset : footprint) {
        Vec3f upper{x + offset[0], y + 28.0f, z + offset[1]};
        Vec3f lower{upper.x, y - 28.0f, upper.z};
        const auto floor = StaticFloor(play, upper.x, y + 32.0f, upper.z);
        if (!floor || y - *floor < 35.0f || y - *floor > 145.0f) return false;
        f32 surface = 0;
        WaterBox* box = nullptr;
        if (play->colCtx.colHeader->waterBoxes &&
            WaterBox_GetSurfaceImpl(play, &play->colCtx, upper.x, upper.z, &surface, &box) && surface >= *floor) {
            return false;
        }
        Vec3f hit{};
        CollisionPoly* polygon = nullptr;
        s32 background = -1;
        if (BgCheck_EntityLineTest1(&play->colCtx, &lower, &upper, &hit, &polygon, true, true, true, false,
                                    &background)) return false;
        Vec3f center{x, y, z};
        Vec3f edge{upper.x, y, upper.z};
        if (BgCheck_EntityLineTest1(&play->colCtx, &center, &edge, &hit, &polygon, true, true, true, false,
                                    &background)) return false;
    }
    return true;
}

static bool HasSkulltulaDropShaft(PlayState* play, const LocalEnemyShuffle::OriginalSpawn& spawn) {
    if (spawn.rotation[0] || spawn.rotation[2]) return false;
    const auto& p = spawn.position;
    const auto centerFloor = StaticFloor(play, p[0], p[1] + 8.0f, p[2]);
    if (!centerFloor || p[1] - *centerFloor <= 50.0f || p[1] - *centerFloor > 400.0f) return false;

    // The larger native variant uses a 1.4x collider. Both sizes must fit the same
    // drop column and retain dry ground where Link can meet the descending actor.
    for (const auto& offset : std::array<std::array<f32, 2>, 9>{{{0, 0}, {48, 0}, {-48, 0}, {0, 48}, {0, -48},
                                                               {34, 34}, {-34, 34}, {34, -34}, {-34, -34}}}) {
        const f32 x = p[0] + offset[0], z = p[2] + offset[1];
        const auto floor = StaticFloor(play, x, p[1] + 8.0f, z);
        if (!floor || std::abs(*floor - *centerFloor) > 20.0f) return false;
        f32 surface = 0;
        WaterBox* box = nullptr;
        if (play->colCtx.colHeader->waterBoxes &&
            WaterBox_GetSurfaceImpl(play, &play->colCtx, x, z, &surface, &box) && surface > *floor) return false;
        Vec3f start{x, *floor + 8.0f, z}, end{x, p[1] + 1000.0f, z}, hit{};
        CollisionPoly* polygon = nullptr;
        s32 background = -1;
        if (!BgCheck_EntityLineTest1(&play->colCtx, &start, &end, &hit, &polygon, true, false, true, true,
                                     &background) ||
            background != BGCHECK_SCENE || !polygon || polygon->normal.y > -0x4000 ||
            hit.y < std::max(p[1] + 8.0f, *floor + 100.0f)) return false;
        if (offset[0] == 0.0f && offset[1] == 0.0f) continue;
        for (const f32 height : {*centerFloor + 48.0f, static_cast<f32>(p[1])}) {
            Vec3f center{static_cast<f32>(p[0]), height, static_cast<f32>(p[2])};
            Vec3f edge{x, height, z};
            if (BgCheck_EntityLineTest1(&play->colCtx, &center, &edge, &hit, &polygon, true, false, false,
                                         true, &background)) return false;
        }
    }
    return true;
}

// The standing ReDead and Gibdo share the native 20-by-70 cylinder.
static bool HasStandingRedeadFootprint(PlayState* play, const LocalEnemyShuffle::OriginalSpawn& spawn) {
    if (spawn.rotation[0] || spawn.rotation[2] || !DryFootprint(play, spawn)) return false;
    const auto& p = spawn.position;
    const f32 x = p[0], y = p[1], z = p[2];
    Vec3f center{x, y + 35.0f, z};
    for (const auto& offset : std::array<std::array<f32, 3>, 5>{{
             {0, 35, 0}, {21, 0, 0}, {-21, 0, 0}, {0, 0, 21}, {0, 0, -21}}}) {
        Vec3f end{x + offset[0], center.y + offset[1], z + offset[2]};
        Vec3f hit{};
        CollisionPoly* polygon = nullptr;
        s32 background = -1;
        if (BgCheck_EntityLineTest1(&play->colCtx, &center, &end, &hit, &polygon, true, true, true, false,
                                    &background)) return false;
    }
    return true;
}

static bool MatchesSpawnProfile(PlayState* play, const LocalEnemyShuffle::OriginalSpawn& spawn,
                                SpawnProfile profile) {
    switch (profile) {
        case SpawnProfile::CeilingSkulltula:
            return HasSkulltulaDropShaft(play, spawn);
        case SpawnProfile::ShallowHopper:
            return Rules36DestinationMatches(play, spawn, EligibilityTerrain::WaterTektite);
        case SpawnProfile::WaterTurret:
            return Rules36DestinationMatches(play, spawn, EligibilityTerrain::WaterOctorok);
        case SpawnProfile::GroundCrawler:
            return HasRootedCombatFootprint(play, spawn);
        case SpawnProfile::StandingRedead:
            return HasStandingRedeadFootprint(play, spawn);
        case SpawnProfile::PerchingFlight:
            return HasRootedCombatFootprint(play, spawn) && JabuAirFootprint(play, spawn, spawn.position[1]);
        case SpawnProfile::ResidentKeesePerch:
            return SafeGroundFootprint(play, {spawn.position[0], spawn.position[1], spawn.position[2]}, true) &&
                   HasRootedCombatFootprint(play, spawn) && JabuAirFootprint(play, spawn, spawn.position[1]);
        case SpawnProfile::ResidentKeeseFlight:
        case SpawnProfile::AuthoredKeeseFlight:
            return spawn.rotation[0] == 0 && spawn.rotation[2] == 0;
        case SpawnProfile::ElevatedIceKeese:
        case SpawnProfile::OpenKeeseFlight:
            return HasElevatedFlightClearance(play, spawn);
        case SpawnProfile::LandHopper:
            return SafeGroundFootprint(play, {spawn.position[0], spawn.position[1], spawn.position[2]}) &&
                   HasRootedCombatFootprint(play, spawn);
        case SpawnProfile::JabuRoomAir: {
            const auto& p = spawn.position;
            const auto floor = StaticFloor(play, p[0], p[1] + 32.0f, p[2]);
            return floor && p[1] - *floor >= -4.0f && p[1] - *floor <= 95.0f &&
                   JabuAirFootprint(play, spawn, *floor);
        }
        case SpawnProfile::OpenFlight:
            return Rules36ShoreFlight(play, spawn);
    }
    return false;
}

static bool IsFlexiblePositionClear(PlayState* play, const LocalEnemyShuffle::RoomPool& pool,
                                    const FlexibleRoom& rule, u32 slot,
                                    LocalEnemyShuffle::SpawnPosition position, bool water) {
    const auto& source = pool.slots[slot].original.position;
    const f32 dx = static_cast<f32>(position[0]) - source[0];
    const f32 dz = static_cast<f32>(position[2]) - source[2];
    if (dx * dx + dz * dz > 400.0f * 400.0f || std::abs(position[1] - source[1]) > 420) return false;
    for (const auto& other : pool.slots) {
        if (other.originalIndex == slot || std::abs(position[1] - other.original.position[1]) >= 120) continue;
        const f32 x = static_cast<f32>(position[0]) - other.original.position[0];
        const f32 z = static_cast<f32>(position[2]) - other.original.position[2];
        if (x * x + z * z < 120.0f * 120.0f) return false;
    }
    for (const auto& other : rule.candidates) {
        if (other.slot == slot) continue;
        for (const auto& point : other.zone) {
            const f32 x = static_cast<f32>(position[0]) - point[0];
            const f32 z = static_cast<f32>(position[2]) - point[2];
            if (std::abs(position[1] - point[1]) < 120 && x * x + z * z < 120.0f * 120.0f) return false;
        }
    }
    if (water) {
        f32 y = 0;
        WaterBox* origin = nullptr;
        WaterBox* destination = nullptr;
        if (!WaterBox_GetSurfaceImpl(play, &play->colCtx, source[0], source[2], &y, &origin) ||
            !WaterBox_GetSurfaceImpl(play, &play->colCtx, position[0], position[2], &y, &destination) ||
            origin != destination) return false;
    }
    Vec3f start{static_cast<f32>(source[0]), source[1] + 24.0f, static_cast<f32>(source[2])};
    Vec3f end{static_cast<f32>(position[0]), position[1] + 24.0f, static_cast<f32>(position[2])};
    Vec3f hit{};
    CollisionPoly* polygon = nullptr;
    s32 background = -1;
    return !BgCheck_EntityLineTest1(&play->colCtx, &start, &end, &hit, &polygon, true, true, true, false, &background);
}

static std::span<const char* const> NativeDekuScrubAssets() {
    static constexpr const char* assets[] = {
        gDekuNutsSkel,
        gDekuNutsSpitAnim,
        gDekuNutsDamageAnim,
        gDekuNutsBurrowAnim,
        gDekuNutsDieAnim,
        gDekuNutsUnburrowAnim,
        gDekuNutsLookAroundAnim,
        gDekuNutsUpAnim,
        gDekuNutsStandAnim,
        gDekuNutsGaspAnim,
        gDekuNutsRunAnim,
        gDekuNutsLeafTex,
        gDekuNutsBodyTex,
        gDekuNutsEyeTex,
        gDekuNutsSnoutTex,
        gDekuNutsMouthTex,
        gDekuNutsFlowerDL,
        gDekuNutsDekuNutDL,
        gDekuNutsDekuNutTex,
        gDekuNutsSkelLimbsLimb_00310CDL_0018C0,
        gDekuNutsSkelLimbsLimb_003130DL_001BF0,
        gDekuNutsSkelLimbsLimb_003154DL_001E58,
        gDekuNutsSkelLimbsLimb_003178DL_001F50,
        gDekuNutsSkelLimbsLimb_003184DL_001B48,
        gDekuNutsSkelLimbsLimb_0031B4DL_0019F8,
        gDekuNutsSkelLimbsLimb_0031C0DL_001AA8,
        gDekuNutsSkelLimbsLimb_0031F0DL_001DA8,
        gDekuNutsSkelLimbsLimb_0031FCDL_001D08,
    };
    return assets;
}

static std::span<const char* const> NativeVariantAssets(s16 actor, s16 params) {
    if (actor == ACTOR_EN_AM && params == -1) {
        static constexpr const char* assets[]{
            gArmosSkel, gArmosCol, gArmosRicochetAnim, gArmosHopAnim, gArmosDamagedAnim,
        };
        return assets;
    }
    if (actor == ACTOR_EN_DODONGO && params == -1) {
        static constexpr const char* assets[]{
            gDodongoSkel, gDodongoWalkAnim, gDodongoWaitAnim, gDodongoBreatheFireAnim,
            gDodongoAfterBreatheFireAnim, gDodongoSweepTailLeftAnim, gDodongoSweepTailRightAnim,
            gDodongoDamageAnim, gDodongoDieAnim,
        };
        return assets;
    }
    const bool groupedRules = gSaveContext.ship.newGameConfig.enemyRulesVersion >= NEW_GAME_HYBRID_ENEMY_RULES_V77;
    if (groupedRules && actor == ACTOR_EN_DEKUNUTS && params == -256) return NativeDekuScrubAssets();
    if (actor == ACTOR_EN_OKUTA && params == -256) {
        static constexpr const char* assets[]{
            gOctorokSkel, gOctorokAppearAnim, gOctorokShootAnim, gOctorokDieAnim,
            gOctorokHideAnim, gOctorokFloatAnim, gOctorokHitAnim, gOctorokProjectileDL,
        };
        return assets;
    }
    if (actor == ACTOR_EN_RR && params == -1) {
        static constexpr const char* assets[]{
            gLikeLikeDL, gLikeLikeBodyPattern1Tex, gLikeLikeBodyPattern2Tex, gLikeLikeHoleTex,
        };
        return assets;
    }
    if (actor == ACTOR_EN_BW && params == -1) {
        static constexpr const char* assets[]{
            gTorchSlugSkel, gTorchSlugEyestalkWaveAnim, gTorchSlugEyestalkRaiseAnim, gTorchSlugEyestalkFlailAnim,
        };
        return assets;
    }
    if (actor == ACTOR_EN_ZF && (params == -1 || params == -2)) {
        static constexpr const char* lizalfos[]{
            gZfLizalfosSkel, gZfCryingAnim, gZfWalkingAnim, gZfSlashAnim, gZfJumpingAnim,
        };
        static constexpr const char* dinolfos[]{
            gZfDinolfosSkel, gZfCryingAnim, gZfWalkingAnim, gZfSlashAnim, gZfJumpingAnim,
        };
        return params == -1 ? std::span<const char* const>{lizalfos} : std::span<const char* const>{dinolfos};
    }
    if (actor == ACTOR_EN_FIREFLY) return PerchingKeeseAssets();
    if (actor == ACTOR_EN_ST && (params == 0 || params == 1)) {
        static constexpr const char* assets[] = {
            "__OTR__objects/object_st/object_st_Skel_005298",
            "__OTR__objects/object_st/object_st_Anim_000304",
            "__OTR__objects/object_st/object_st_Anim_0055A8",
            "__OTR__objects/object_st/object_st_Anim_005B98",
        };
        return assets;
    }
    if (actor == ACTOR_EN_DEKUBABA) {
        static constexpr const char* assets[] = {
            gDekuBabaSkel, gDekuBabaPauseChompAnim, gDekuBabaFastChompAnim, gDekuBabaBaseLeavesDL,
            gDekuBabaLowerJawDL, gDekuBabaUpperJawDL, gDekuBabaStemBaseDL, gDekuBabaStemMiddleDL,
            gDekuBabaStemTopDL, gDekuBabaStickDropDL,
        };
        return assets;
    }
    if (actor == ACTOR_EN_TITE) {
        static constexpr const char* assets[] = {
            object_tite_Skel_003A20, object_tite_Anim_0012E4, object_tite_Anim_000A14,
            object_tite_Anim_00083C, object_tite_Tex_001300, object_tite_Tex_001700, object_tite_Tex_001900,
        };
        return assets;
    }
    if (actor == ACTOR_EN_WF) {
        if (groupedRules && params == -256) {
            static constexpr const char* assets[]{
                gWolfosNormalSkel, gWolfosWaitingAnim, gWolfosRunningAnim, gWolfosSlashingAnim,
                gWolfosNormalEyeOpenTex, gWolfosNormalEyeHalfTex, gWolfosNormalEyeNarrowTex,
            };
            return assets;
        }
        static constexpr const char* assets[] = {
            gWolfosWhiteSkel, gWolfosWaitingAnim, gWolfosRunningAnim, gWolfosSlashingAnim,
            gWolfosWhiteEyeOpenTex, gWolfosWhiteEyeHalfTex, gWolfosWhiteEyeNarrowTex,
        };
        return assets;
    }
    if (actor == ACTOR_EN_RD) {
        static constexpr const char* assets[] = {
            gRedeadSkel, gGibdoRedeadIdleAnim, gGibdoRedeadWalkAnim, gGibdoRedeadDeathAnim,
        };
        static constexpr const char* gibdoAssets[] = {
            gGibdoSkel, gGibdoRedeadIdleAnim, gGibdoRedeadWalkAnim, gGibdoRedeadDeathAnim,
        };
        return static_cast<u8>(params) == 0xFE ? std::span<const char* const>{gibdoAssets} : std::span<const char* const>{assets};
    }
    return {};
}

static std::span<const char* const> TektiteAssets();

static std::span<const char* const> NativeRegionalAssets(s16 scene, const FlexibleSlot& slot) {
    if (!slot.nativeRegional) return {};
    if (scene == SCENE_JABU_JABU && slot.profile == SpawnProfile::JabuRoomAir &&
        gSaveContext.ship.newGameConfig.enemyRulesVersion >= NEW_GAME_HYBRID_ENEMY_RULES_V69) {
        const auto& c = slot.contract;
        const auto matches = [&](const EnemyVariantRule& native) {
            return c.source == native.source && c.target == native.target &&
                   c.sourceBank == native.sourceBank && c.targetBank == native.targetBank;
        };
        static constexpr const char* bubble[]{"__OTR__objects/object_bubble/gBubbleTex",
                                              "__OTR__objects/object_bubble/gBubbleDL"};
        static constexpr const char* biri[]{"__OTR__objects/object_bl/gBiriTentaclesDL",
                                           "__OTR__objects/object_bl/gBiriInnerHoodDL",
                                           "__OTR__objects/object_bl/gBiriOuterHoodDL"};
        static constexpr const char* stinger[]{"__OTR__objects/object_ei/gStingerSkel",
                                              "__OTR__objects/object_ei/gStingerBodyDL"};
        if (matches(jabuVariants[0]) || matches(stingerToBubble69)) return bubble;
        if (matches(jabuVariants[1]) || matches(stingerToBiri69)) return biri;
        if (matches(biriToAirStinger)) return stinger;
        return {};
    }
    if (scene == SCENE_LON_LON_RANCH &&
        gSaveContext.ship.newGameConfig.enemyRulesVersion >= NEW_GAME_HYBRID_ENEMY_RULES_V69 &&
        slot.profile == SpawnProfile::LandHopper && slot.contract.source == guayToPoe69.source &&
        slot.contract.target == guayToPoe69.target && slot.contract.sourceBank == OBJECT_CROW &&
        slot.contract.targetBank == OBJECT_POH) return fieldTerritoryPOHAssets;
    if (scene == SCENE_LON_LON_RANCH &&
        gSaveContext.ship.newGameConfig.enemyRulesVersion >= NEW_GAME_HYBRID_ENEMY_RULES_V70 &&
        slot.profile == SpawnProfile::LandHopper && slot.contract.source == guayToWolfos70.source &&
        slot.contract.target == guayToWolfos70.target && slot.contract.sourceBank == OBJECT_CROW &&
        slot.contract.targetBank == OBJECT_WF) return fieldTerritoryWFAssets;
    // The signed destination supplies geographic provenance. Each relationship
    // below supplies a native behavior and bank contract for that specific scene.
    if (scene == SCENE_GERUDO_VALLEY && slot.profile == SpawnProfile::ShallowHopper &&
        slot.contract.source == LocalEnemyShuffle::AuthoredReplacement{ACTOR_EN_OKUTA, -256} &&
        slot.contract.target == LocalEnemyShuffle::AuthoredReplacement{ACTOR_EN_TITE, -2} &&
        slot.contract.sourceBank == OBJECT_OKUTA && slot.contract.targetBank == OBJECT_TITE) return TektiteAssets();
    if ((scene == SCENE_LON_LON_RANCH || scene == SCENE_DESERT_COLOSSUS) &&
        slot.profile == SpawnProfile::OpenKeeseFlight &&
        slot.contract.source == LocalEnemyShuffle::AuthoredReplacement{ACTOR_EN_CROW, 0} &&
        slot.contract.target == LocalEnemyShuffle::AuthoredReplacement{ACTOR_EN_FIREFLY, 2} &&
        slot.contract.sourceBank == OBJECT_CROW && slot.contract.targetBank == OBJECT_FIREFLY) return PerchingKeeseAssets();
    if (gSaveContext.ship.newGameConfig.enemyRulesVersion >= NEW_GAME_HYBRID_ENEMY_RULES_V66 &&
        (scene == SCENE_LON_LON_RANCH || scene == SCENE_DESERT_COLOSSUS) &&
        slot.profile == SpawnProfile::LandHopper &&
        slot.contract.source == LocalEnemyShuffle::AuthoredReplacement{ACTOR_EN_CROW, 0} &&
        slot.contract.target == LocalEnemyShuffle::AuthoredReplacement{ACTOR_EN_TITE, -2} &&
        slot.contract.sourceBank == OBJECT_CROW && slot.contract.targetBank == OBJECT_TITE) return TektiteAssets();
    return {};
}

static bool Rules66AltAssetsConflict(s16 scene) {
    if (!ResourceMgr_IsAltAssetsEnabled()) return false;
    const char* scenePattern = nullptr;
    switch (scene) {
        case SCENE_HYRULE_FIELD: scenePattern = "alt/scenes/shared/spot00_scene/*"; break;
        case SCENE_GERUDO_VALLEY: scenePattern = "alt/scenes/shared/spot09_scene/*"; break;
        case SCENE_DESERT_COLOSSUS: scenePattern = "alt/scenes/shared/spot11_scene/*"; break;
        case SCENE_LON_LON_RANCH: scenePattern = "alt/scenes/shared/spot20_scene/*"; break;
        default: return true;
    }
    const auto archives = Ship::Context::GetRawInstance()->GetResourceManager()->GetArchiveManager();
    return !archives->ListFiles({scenePattern, "alt/objects/object_crow/*", "alt/objects/object_firefly/*",
                                "alt/objects/object_tite/*", "alt/objects/object_okuta/*",
                                "alt/objects/object_skb/*"}, {})->empty();
}

static bool TypedTextureOverridesConflict(const std::list<std::string>& scope) {
    if (!ResourceMgr_IsAltAssetsEnabled()) return false;
    const auto resources = Ship::Context::GetRawInstance()->GetResourceManager();
    const auto overrides = resources->GetArchiveManager()->ListFiles(scope, {});
    return std::ranges::any_of(*overrides, [&](const auto& path) {
        if (!path.starts_with("alt/")) return true;
        const auto base = path.substr(4);
        return !IsBaseGameResource(base) ||
               !std::dynamic_pointer_cast<Fast::Texture>(resources->LoadResource(base, true)) ||
               !std::dynamic_pointer_cast<Fast::Texture>(resources->LoadResource(path, true));
    });
}

static bool Rules67TextureOverridesConflict(s16 scene) {
    if (!ResourceMgr_IsAltAssetsEnabled()) return false;
    std::list<std::string> scope;
    switch (scene) {
        case SCENE_HYRULE_FIELD:
            scope = {"alt/scenes/shared/spot00_scene/*", "alt/objects/object_reeba/*", "alt/objects/object_dodojr/*",
                     "alt/objects/object_poh/*", "alt/objects/object_wf/*", "alt/objects/object_skb/*"};
            break;
        case SCENE_LON_LON_RANCH:
            scope = {"alt/scenes/shared/spot20_scene/*", "alt/objects/object_crow/*",
                     "alt/objects/object_firefly/*", "alt/objects/object_tite/*"};
            if (gSaveContext.ship.newGameConfig.enemyRulesVersion >= NEW_GAME_HYBRID_ENEMY_RULES_V69) {
                scope.push_back("alt/objects/object_poh/*");
            }
            break;
        case SCENE_DESERT_COLOSSUS:
            if (gSaveContext.ship.newGameConfig.enemyRulesVersion < NEW_GAME_HYBRID_ENEMY_RULES_V68) return true;
            scope = {"alt/scenes/shared/spot11_scene/*", "alt/objects/object_crow/*",
                     "alt/objects/object_firefly/*", "alt/objects/object_tite/*"};
            break;
        case SCENE_GERUDO_VALLEY:
            if (gSaveContext.ship.newGameConfig.enemyRulesVersion < NEW_GAME_HYBRID_ENEMY_RULES_V68) return true;
            scope = {"alt/scenes/shared/spot09_scene/*", "alt/objects/object_okuta/*", "alt/objects/object_tite/*"};
            break;
        case SCENE_MARKET_RUINS:
            if (gSaveContext.ship.newGameConfig.enemyRulesVersion < NEW_GAME_HYBRID_ENEMY_RULES_V68) return true;
            scope = {"alt/scenes/shared/market_ruins_scene/*", "alt/objects/object_rd/*"};
            break;
        case SCENE_DEATH_MOUNTAIN_TRAIL:
            if (gSaveContext.ship.newGameConfig.enemyRulesVersion < NEW_GAME_HYBRID_ENEMY_RULES_V68) return true;
            scope = {"alt/scenes/shared/spot16_scene/*", "alt/objects/object_tite/*"};
            break;
        case SCENE_JABU_JABU:
            if (gSaveContext.ship.newGameConfig.enemyRulesVersion < NEW_GAME_HYBRID_ENEMY_RULES_V69) return true;
            scope = {ResourceMgr_IsSceneMasterQuest(scene) ? "alt/scenes/mq/bdan_scene/*" :
                                                            "alt/scenes/nonmq/bdan_scene/*",
                     "alt/objects/object_bl/*", "alt/objects/object_bubble/*", "alt/objects/object_ei/*"};
            break;
        default: return true;
    }
    return TypedTextureOverridesConflict(scope);
}

static bool ResidentRoomTextureOverridesConflict(const PlayState* play,
                                                 std::span<const FlexibleSlot> slots = {},
                                                 bool includeAuthoredCombatants = false) {
    if (!ResourceMgr_IsAltAssetsEnabled()) return false;
    auto* scene = static_cast<SOH::Scene*>(play->sceneSegment);
    if (!scene || !scene->GetInitData()) return true;
    const std::string_view header = scene->GetInitData()->Path;
    const auto separator = header.rfind('/');
    if (separator == std::string_view::npos) return true;
    const auto scenePattern = "alt/" + std::string(header.substr(0, separator)) + "/*";
    if (slots.empty()) return TypedTextureOverridesConflict({scenePattern, "alt/objects/object_firefly/*"});
    std::list<std::string> patterns{scenePattern};
    const auto addBank = [&](s16 bank) {
        if (!includeAuthoredCombatants) {
            switch (bank) {
                case OBJECT_ST:
                case OBJECT_FIREFLY:
                case OBJECT_TITE:
                case OBJECT_DEKUBABA:
                case OBJECT_RD:
                case OBJECT_WF: break;
                default: return false;
            }
        }
        if (bank <= OBJECT_INVALID || bank >= OBJECT_ID_MAX) return false;
        const auto* name = gObjectTable[bank].fileName;
        if (!name || !*name) return false;
        auto pattern = "alt/objects/" + std::string(name) + "/*";
        if (std::ranges::find(patterns, pattern) == patterns.end()) patterns.emplace_back(std::move(pattern));
        return true;
    };
    for (const auto& slot : slots) {
        if (!addBank(slot.contract.targetBank) ||
            (includeAuthoredCombatants && !addBank(slot.contract.sourceBank))) return true;
    }
    return TypedTextureOverridesConflict(patterns);
}

// Authenticate every exit touching this room. Native shutters still evaluate
// their own clear and switch requirements.
static bool MatchesFlexibleRoomExits(const PlayState* play, s16 room, s16 transitionCount,
                                     std::span<const FlexibleRoomExit> expectedExits) {
    const auto& transitions = play->transiActorCtx;
    if (!transitions.list || transitions.numActors != transitionCount) return false;
    const auto exits = std::span{transitions.list, static_cast<size_t>(transitions.numActors)};
    const auto touchesRoom = [room](const auto& entry) {
        return entry.sides[0].room == room || entry.sides[1].room == room;
    };
    const auto matches = [](const auto& entry, const FlexibleRoomExit& expected) {
        return entry.sides[0].room == expected.frontRoom && entry.sides[1].room == expected.backRoom &&
               std::abs(entry.id) == expected.actorId && entry.params == expected.params &&
               entry.rotY == expected.rotation && entry.pos.x == expected.position.x &&
               entry.pos.y == expected.position.y && entry.pos.z == expected.position.z;
    };
    return std::ranges::count_if(exits, touchesRoom) == static_cast<ptrdiff_t>(expectedExits.size()) &&
           std::ranges::all_of(exits, [&](const auto& entry) {
               return !touchesRoom(entry) || std::ranges::count_if(expectedExits, [&](const auto& expected) {
                          return matches(entry, expected);
                      }) == 1;
           }) &&
           std::ranges::all_of(expectedExits, [&](const auto& expected) {
               return std::ranges::count_if(exits, [&](const auto& entry) {
                   return touchesRoom(entry) && matches(entry, expected);
               }) == 1;
           });
}

static bool HasOrdinarySkullwalltulaSurface(PlayState* play, const LocalEnemyShuffle::OriginalSpawn& spawn) {
    if (spawn.actorId != ACTOR_EN_SW || spawn.params != 0) return false;
    const auto& p = spawn.position;
    const auto yaw = spawn.rotation[1];
    Vec3f front{p[0] + 16.0f * Math_SinS(yaw), static_cast<f32>(p[1]), p[2] + 16.0f * Math_CosS(yaw)};
    Vec3f back{p[0] - 60.0f * Math_SinS(yaw), static_cast<f32>(p[1]), p[2] - 60.0f * Math_CosS(yaw)};
    Vec3f hit{};
    CollisionPoly* polygon = nullptr;
    s32 background = -1;
    return BgCheck_EntityLineTest1(&play->colCtx, &front, &back, &hit, &polygon, true, false, false, true, &background) &&
           background == BGCHECK_SCENE && polygon &&
           !(SurfaceType_GetWallFlags(&play->colCtx, polygon, background) & (WALL_FLAG_LADDER | WALL_FLAG_LADDER_TOP | WALL_FLAG_CLIMBABLE | WALL_FLAG_CRAWLSPACE));
}

struct IndependentGroundVariant {
    LocalEnemyShuffle::AuthoredReplacement target;
    s16 bank;
};

// Resource eligibility is supplied by the existing scene bank reservation.
// Limit destinations to signed encounters with comparable dry melee space.
static std::optional<IndependentGroundVariant> GetIndependentGroundVariant(const FlexibleRoom& rule) {
    if (rule.scene == SCENE_FIRE_TEMPLE && rule.supplementalRoom == 15 && rule.masterQuest == false) {
        return IndependentGroundVariant{{ACTOR_EN_DODONGO, -1}, OBJECT_DODONGO};
    }
    if (rule.scene == SCENE_WATER_TEMPLE && rule.supplementalRoom == 14 && rule.masterQuest == true) {
        return IndependentGroundVariant{{ACTOR_EN_BW, -1}, OBJECT_BW};
    }
    return std::nullopt;
}

static bool CanShareGroundContract(const FlexibleRoom& rule) {
    return (rule.scene == SCENE_WATER_TEMPLE && rule.supplementalRoom == 14) ||
           (rule.scene == SCENE_SPIRIT_TEMPLE && rule.supplementalRoom == 18) ||
           (rule.scene == SCENE_DODONGOS_CAVERN && rule.supplementalRoom == 8);
}

static bool PlanFlexibleEnemyRoom(PlayState* play, ActorEntry* replacements, bool existing,
                                  std::span<const FlexibleRoom> expansionRooms = {}) {
    using namespace LocalEnemyShuffle;
    const bool expansion = !expansionRooms.empty();
    const bool groupedCombat = expansionRooms.data() == rules77CombatRooms;
    const bool highYield = expansionRooms.data() == rules63Rooms;
    const bool aquaticExpansion73 = expansion && expansionRooms.data() == rules73AquaticRooms.data();
    const bool aquaticExpansion74 = expansion && expansionRooms.data() == rules74AquaticRooms.data();
    const bool aquatic = expansionRooms.data() == rules64Rooms || aquaticExpansion73 || aquaticExpansion74;
    const bool jabuExpansion72 = expansion && expansionRooms.data() == rules72JabuRooms.data();
    const bool jabuBreadth = expansion && expansionRooms.data() == rules76JabuRooms.data();
    const bool jabuExpansion = expansionRooms.data() == rules69Rooms || jabuExpansion72 || jabuBreadth;
    const bool regional = jabuExpansion || expansionRooms.data() == rules65Rooms || expansionRooms.data() == rules66Rooms ||
                          expansionRooms.data() == rules67Rooms.data() ||
                          expansionRooms.data() == rules68RegionalRooms.data() ||
                          expansionRooms.data() == rules69RegionalRooms.data() ||
                          expansionRooms.data() == rules70RegionalRooms.data();
    const bool residentExpansion72 = expansion && expansionRooms.data() == rules72ResidentRooms.data();
    const bool breadthExpansion = expansion && expansionRooms.data() == rules76IceRooms.data();
    const bool residentExpansion75 = expansion && expansionRooms.data() == rules75ResidentRooms.data();
    const bool ceilingExpansion = expansion && expansionRooms.data() == rules73CeilingRooms.data();
    const bool clearExpansion74 = expansion && expansionRooms.data() == rules74ClearRooms.data();
    const bool wallExpansion74 = expansion && expansionRooms.data() == rules74WallRooms.data();
    const bool residentExpansion74 = clearExpansion74 || wallExpansion74;
    const bool keeseExpansion = expansionRooms.data() == rules71Rooms || residentExpansion72;
    if ((keeseExpansion || jabuExpansion72 || ceilingExpansion || residentExpansion74 || residentExpansion75 || breadthExpansion) && std::ranges::none_of(expansionRooms, [&](const auto& room) {
            return room.scene == play->sceneNum;
        })) return existing;
    const bool batch = groupedCombat || regional || aquatic || highYield || keeseExpansion || ceilingExpansion ||
                       residentExpansion74 || residentExpansion75 || breadthExpansion || expansionRooms.data() == rules62Rooms;
    const auto& config = gSaveContext.ship.newGameConfig;
    const u32 layer = gSaveContext.sceneLayer;
    if (config.enemyRulesVersion < NEW_GAME_HYBRID_ENEMY_RULES_V43 ||
        !IS_LOCAL_WORLD_SHUFFLE || gSaveContext.gameMode != 0 || layer > 3 ||
        (LINK_IS_ADULT != 0) != (layer >= 2) ||
        NewGameConfig_LakeDiagnostic() ||
        (!groupedCombat && !residentExpansion72 && !ceilingExpansion && !residentExpansion74 && !residentExpansion75 && !breadthExpansion &&
         (keeseExpansion ? ResidentRoomTextureOverridesConflict(play) :
         (expansionRooms.data() == rules67Rooms.data() ||
          expansionRooms.data() == rules68RegionalRooms.data() || expansionRooms.data() == rules69RegionalRooms.data() ||
          expansionRooms.data() == rules68Rooms || jabuExpansion ||
          expansionRooms.data() == rules70RegionalRooms.data()) ?
             Rules67TextureOverridesConflict(play->sceneNum) :
         expansionRooms.data() == rules66Rooms ? Rules66AltAssetsConflict(play->sceneNum) :
                                                 ResourceMgr_IsAltAssetsEnabled())) ||
        CVarGetInteger(CVAR_ENHANCEMENT("RandomizedEnemySizes"), 0) ||
        NewGameConfig_Validate(&config, gSaveContext.ship.quest.id)) return existing;

    const auto& current = play->roomCtx.curRoom;
    const bool mq = NewGameConfig_HasMixedLayout(&config) ? ResourceMgr_IsSceneMasterQuest(play->sceneNum)
                                                        : gSaveContext.ship.localWorldShuffle.masterQuest;
    auto* room = static_cast<SOH::Scene*>(play->roomCtx.roomToLoad);
    if (!room || !room->GetInitData() || !play->colCtx.colHeader || !play->colCtx.lookupTbl ||
        (ResourceMgr_IsSceneMasterQuest(play->sceneNum) != 0) != mq || Flags_GetClear(play, current.num)) return existing;
    const auto matchesRoom = [&](const FlexibleRoom& candidate) {
        return config.enemyRulesVersion >= candidate.minimumRules &&
               candidate.scene == play->sceneNum && candidate.root == room->GetInitData()->Path &&
               (!candidate.masterQuest || *candidate.masterQuest == mq) &&
               MatchesFlexibleRoomLayer(candidate, layer, config.enemyRulesVersion, groupedCombat);
    };
    const auto findRoom = [&](std::span<const FlexibleRoom> rules) -> const FlexibleRoom* {
        const auto match = std::ranges::find_if(rules, matchesRoom);
        return match != rules.end() ? &*match : nullptr;
    };
    const auto* expansionRule = expansion ? findRoom(expansionRooms) : nullptr;
    if (expansion && !expansionRule) return existing;
    if (expansionRule && expansionRule->requiredSwitch && !Flags_GetSwitch(play, *expansionRule->requiredSwitch)) {
        return existing;
    }
    if (groupedCombat && ResidentRoomTextureOverridesConflict(play, expansionRule->candidates, true)) {
        return existing;
    }
    if (groupedCombat && expansionRule->floodSwitch && Flags_GetSwitch(play, *expansionRule->floodSwitch)) {
        return existing;
    }
    if ((residentExpansion72 || ceilingExpansion || residentExpansion74 || residentExpansion75 || breadthExpansion) &&
        ResidentRoomTextureOverridesConflict(play, expansionRule->candidates)) return existing;
    if (breadthExpansion && TypedTextureOverridesConflict({
            "alt/objects/object_fz/*"})) {
        return existing;
    }
    const FlexibleRoom* rule = config.enemyRulesVersion >= NEW_GAME_HYBRID_ENEMY_RULES_V47 ? findRoom(rules47Rooms)
                                                                                           : nullptr;
    if (!rule && config.enemyRulesVersion >= NEW_GAME_HYBRID_ENEMY_RULES_V53) rule = findRoom(rules53Rooms);
    const FlexibleRoom* residentRule = config.enemyRulesVersion >= NEW_GAME_HYBRID_ENEMY_RULES_V57
        ? findRoom(rules57Rooms) : nullptr;
    if (!residentRule && config.enemyRulesVersion >= NEW_GAME_HYBRID_ENEMY_RULES_V58) {
        residentRule = findRoom(rules58Rooms);
    }
    if (!residentRule && config.enemyRulesVersion >= NEW_GAME_HYBRID_ENEMY_RULES_V59) {
        residentRule = findRoom(rules59Rooms);
    }
    if (!residentRule && config.enemyRulesVersion >= NEW_GAME_HYBRID_ENEMY_RULES_V60) {
        residentRule = findRoom(rules60Rooms);
    }
    if (!rule) rule = residentRule;
    if (!rule && config.enemyRulesVersion >= NEW_GAME_HYBRID_ENEMY_RULES_V56) rule = findRoom(rules56Rooms);
    if (!rule && config.enemyRulesVersion >= NEW_GAME_HYBRID_ENEMY_RULES_V54) rule = findRoom(rules54Rooms);
    if (!rule && config.enemyRulesVersion >= NEW_GAME_HYBRID_ENEMY_RULES_V55) rule = findRoom(rules55Rooms);
    if (!rule && config.enemyRulesVersion >= NEW_GAME_HYBRID_ENEMY_RULES_V52) rule = findRoom(rules52Rooms);
    if (!rule && config.enemyRulesVersion >= NEW_GAME_HYBRID_ENEMY_RULES_V51) rule = findRoom(rules51Rooms);
    if (!rule && config.enemyRulesVersion >= NEW_GAME_HYBRID_ENEMY_RULES_V50) rule = findRoom(rules50Rooms);
    if (!rule && config.enemyRulesVersion >= NEW_GAME_HYBRID_ENEMY_RULES_V49) rule = findRoom(rules49Rooms);
    if (!rule && config.enemyRulesVersion >= NEW_GAME_HYBRID_ENEMY_RULES_V46) rule = findRoom(rules46Rooms);
    if (!rule && config.enemyRulesVersion >= NEW_GAME_HYBRID_ENEMY_RULES_V45) rule = findRoom(rules45Rooms);
    if (!rule && config.enemyRulesVersion >= NEW_GAME_HYBRID_ENEMY_RULES_V44) rule = findRoom(rules44Rooms);
    if (!rule) rule = findRoom(rules43Rooms);
    if (expansion) rule = expansionRule;
    const bool reservePositions = rule && (expansion || rule == residentRule);
    const bool shuttersMatch = !rule || !rule->transitionCount ||
        (!rule->exits.empty() ? MatchesFlexibleRoomExits(play, current.num, rule->transitionCount, rule->exits) :
         RoomHasIndependentShutters(play, current.num, rule->transitionCount));
    auto* scene = static_cast<SOH::Scene*>(play->sceneSegment);
    if (!rule ||
        current.behaviorType1 != rule->roomBehaviorType1.value_or(rule->transitionCount ? 1 : 0) || current.behaviorType2 != rule->behavior ||
        !shuttersMatch ||
        Object_GetIndex(&play->objectCtx, OBJECT_GAMEPLAY_KEEP) < 0 ||
        !scene || !scene->GetInitData() || !IsBaseGameResource(scene->GetInitData()->Path) ||
        !HasStockEligibilityCollision(play, mq)) {
        if (reservePositions) SPDLOG_INFO("Rules {} room gate rejected scene {} room {}", config.enemyRulesVersion,
                                          play->sceneNum, current.num);
        return existing;
    }
    const auto pool = SnapshotRoom(*room, play->sceneNum, current.num, mq, layer,
                                   play->setupActorList, play->numSetupActors);
    const auto expectedHeader = rule->alternateHeader.empty() ? rule->root : rule->alternateHeader;
    if (!pool || pool->key.roomResource != rule->root ||
        (pool->key.headerResource != expectedHeader &&
         (rule->equivalentHeader.empty() || pool->key.headerResource != rule->equivalentHeader)) ||
        rule->count != pool->slots.size() || rule->command != pool->key.actorCommand ||
        rule->fingerprint != OrderedActorFingerprint(*pool) ||
        !IsBaseGameResource(pool->key.roomResource) || !IsBaseGameResource(pool->key.headerResource)) {
        if (reservePositions) SPDLOG_INFO("Rules {} stock actor list rejected scene {} room {}", config.enemyRulesVersion,
                                          play->sceneNum, current.num);
        return existing;
    }

    if (groupedCombat && (layer & 1u)) {
        SOH_ENCOUNTER_TRACE("Rules {} scene {} room {} authenticated night setup {}", config.enemyRulesVersion,
                    play->sceneNum, current.num, layer);
    }
    const RequestedSetup setup{rule->setupLayer & ~1u, layer >= 2, false};
    const u32 seed = config.itemShuffle == NEW_GAME_CONFIG_OFF ? config.enemySeed : gSaveContext.ship.localWorldShuffle.seed;
    struct AdmittedPlacement {
        const FlexibleSlot* candidate;
        std::vector<SpawnPosition> positions;
    };
    std::vector<CertifiedEdge> edges;
    std::vector<AdmittedPlacement> placements;
    // Donor provenance is shared by all occurrences of a variant in this setup.
    // Limit the cache to this call so room, layout and resource changes are rechecked.
    struct SceneDonorLookup {
        AuthoredReplacement variant;
        std::optional<s16> room;
    };
    std::vector<SceneDonorLookup> sceneDonors;
    const RequestedSetup donorSetup{layer, layer >= 2, (layer & 1u) != 0};
    std::vector<FlexibleSlot> expandedCandidates;
    std::span<const FlexibleSlot> activeCandidates = rule->candidates;
    if (groupedCombat && layer >= 2 && config.enemyRulesVersion >= NEW_GAME_HYBRID_ENEMY_RULES_V88 &&
        (CanShareGroundContract(*rule) || GetIndependentGroundVariant(*rule))) {
        expandedCandidates.assign(rule->candidates.begin(), rule->candidates.end());
        if (CanShareGroundContract(*rule)) {
            for (const auto& slot : pool->slots) {
                if (std::ranges::any_of(rule->candidates, [&](const auto& edge) {
                        return edge.slot == slot.originalIndex;
                    })) continue;
                for (const auto& edge : rule->candidates) {
                    if (edge.profile != SpawnProfile::GroundCrawler ||
                        edge.contract.source != AuthoredReplacement{slot.original.actorId, slot.original.params}) continue;
                    auto transferable = edge;
                    transferable.slot = slot.originalIndex;
                    transferable.zone = {};
                    transferable.inheritedFootprint = true;
                    expandedCandidates.push_back(transferable);
                }
            }
        }
        if (const auto alternate = ResourceMgr_IsAltAssetsEnabled()
                ? std::nullopt : GetIndependentGroundVariant(*rule)) {
            for (const auto& edge : rule->candidates) {
                if (edge.profile != SpawnProfile::GroundCrawler ||
                    edge.contract.source.actorId == alternate->target.actorId) continue;
                auto foreign = edge;
                foreign.contract.target = alternate->target;
                foreign.contract.targetBank = alternate->bank;
                foreign.regionalDonor.reset();
                foreign.independentCombatBank = true;
                expandedCandidates.push_back(foreign);
            }
        }
        activeCandidates = expandedCandidates;
    }
    for (const auto& candidate : activeCandidates) {
        if (candidate.slot >= pool->slots.size()) continue;
        const auto& original = pool->slots[candidate.slot].original;
        // An expansion can add an authored slot, but cannot displace a successful inherited assignment.
        if (batch && existing && (replacements[candidate.slot].id != original.actorId ||
                                  replacements[candidate.slot].params != original.params ||
                                  replacements[candidate.slot].pos.x != original.position[0] ||
                                  replacements[candidate.slot].pos.y != original.position[1] ||
                                  replacements[candidate.slot].pos.z != original.position[2])) continue;
        const auto& contract = candidate.contract;
        if (aquatic && play->sceneNum == SCENE_LAKE_HYLIA && contract.target.actorId == ACTOR_EN_OKUTA &&
            !Flags_GetEventChkInf(EVENTCHKINF_RAISED_LAKE_HYLIA_WATER)) continue;
        if (residentExpansion75 &&
            (candidate.profile != SpawnProfile::StandingRedead || contract.source != gibdoToStandingRedead75.source ||
             contract.target != gibdoToStandingRedead75.target || !candidate.zone.empty() ||
             contract.sourceBank != OBJECT_RD || contract.targetBank != OBJECT_RD)) continue;
        const auto targetBank = Object_GetIndex(&play->objectCtx, contract.targetBank);
        if (aquaticExpansion73 || aquaticExpansion74) {
            f32 surface = 0;
            WaterBox* box = nullptr;
            const auto& position = original.position;
            if (targetBank < 0 || targetBank >= play->objectCtx.unk_09 || !play->colCtx.colHeader->waterBoxes ||
                !WaterBox_GetSurfaceImpl(play, &play->colCtx, position[0], position[2], &surface, &box) ||
                !std::isfinite(surface) || surface - position[1] <= 48.0f || surface - position[1] > 280.0f) continue;
        }
        const bool residentPerch = candidate.profile == SpawnProfile::ResidentKeesePerch;
        const bool residentFlight = candidate.profile == SpawnProfile::ResidentKeeseFlight;
        const bool elevatedFlight = candidate.profile == SpawnProfile::ElevatedIceKeese;
        // These exact variants use their source's ordinary room-owned bank.
        // Native actor lifetime and deferred initialization apply on both sides of a transition.
        const bool jabuRoomBank = jabuExpansion && candidate.nativeRegional &&
                                  candidate.profile == SpawnProfile::JabuRoomAir;
        const bool keeseRoomBank = keeseExpansion && candidate.nativeResident &&
                                  contract.sourceBank == OBJECT_FIREFLY && contract.targetBank == OBJECT_FIREFLY;
        const bool groundRoomBank72 = residentExpansion72 && candidate.nativeResident &&
                                      contract.sourceBank == OBJECT_DEKUBABA && contract.targetBank == OBJECT_DEKUBABA &&
                                      candidate.profile == SpawnProfile::GroundCrawler;
        const bool ceilingRoomBank73 = ceilingExpansion && candidate.nativeResident &&
                                       contract.sourceBank == OBJECT_ST && contract.targetBank == OBJECT_ST &&
                                       candidate.profile == SpawnProfile::CeilingSkulltula;
        const bool wallToCeiling = wallExpansion74 && candidate.nativeResident &&
                                   contract.source == wallToCeiling74.source && contract.target == wallToCeiling74.target &&
                                   contract.sourceBank == OBJECT_ST && contract.targetBank == OBJECT_ST &&
                                   candidate.profile == SpawnProfile::CeilingSkulltula;
        if (wallExpansion74 && (!wallToCeiling || !HasOrdinarySkullwalltulaSurface(play, original))) continue;
        // The authenticated setup already enlists this donor's bank for its
        // authored combatants. Native room ownership also applies to the swaps.
        const auto combatAssets = groupedCombat ? NativeVariantAssets(contract.target.actorId, contract.target.params)
                                                : std::span<const char* const>{};
        const bool combatDonorBank = candidate.regionalDonor && candidate.regionalDonor->scene == play->sceneNum &&
                                    targetBank >= 0 && targetBank < play->objectCtx.unk_09;
        const bool combatRoomBank = groupedCombat && !combatAssets.empty() &&
            (HasAuthoredVariant(*pool, contract.target) ||
             (rule->supplementalRoom && (combatDonorBank ||
                 (candidate.independentCombatBank && targetBank >= 0 && targetBank < play->objectCtx.unk_09)))) &&
            std::ranges::all_of(combatAssets, [](const char* asset) { return IsBaseGameResource(asset + 7); });
        if (groupedCombat && !combatRoomBank) continue;
        const bool roomOwnedBank = combatRoomBank || wallToCeiling || ceilingRoomBank73 || jabuRoomBank || keeseRoomBank || groundRoomBank72 || (candidate.nativeResident && contract.sourceBank == contract.targetBank &&
                                   (contract.source.actorId == ACTOR_EN_WF || contract.source.actorId == ACTOR_EN_RD ||
                                    (highYield && contract.source == AuthoredReplacement{ACTOR_EN_DEKUBABA, 1} &&
                                     contract.target == AuthoredReplacement{ACTOR_EN_DEKUBABA, 0}) ||
                                    (batch && candidate.profile == SpawnProfile::AuthoredKeeseFlight &&
                                     contract.source == AuthoredReplacement{ACTOR_EN_FIREFLY, 0} &&
                                     contract.target == AuthoredReplacement{ACTOR_EN_FIREFLY, 2})));
        if (contract.source != AuthoredReplacement{original.actorId, original.params} ||
            Object_GetIndex(&play->objectCtx, contract.sourceBank) < 0 || targetBank < 0 ||
            (rule->transitionCount && targetBank >= play->objectCtx.unk_09 && !roomOwnedBank)) continue;
        if (elevatedFlight &&
            (contract.source != AuthoredReplacement{ACTOR_EN_FZ, 0} ||
             contract.target != AuthoredReplacement{ACTOR_EN_FIREFLY, 4} || contract.sourceBank != OBJECT_FZ ||
             contract.targetBank != OBJECT_FIREFLY || targetBank >= play->objectCtx.unk_09 ||
             original.rotation[0] != 0 || original.rotation[2] != 0)) continue;
        s16 donorScene = play->sceneNum;
        std::optional<s16> donorRoom;
        if (candidate.independentCombatBank) {
            // Geographic provenance is the destination of this explicit
            // secondary pool, not a fabricated vanilla actor instance.
            donorRoom = current.num;
        } else if (residentPerch || residentFlight) {
            // An authenticated authored source establishes Local room provenance.
            // The exact variant and persistent bank establish compatibility.
            // Native actor initialization waits for that bank to finish loading.
            const bool variantSupported = residentFlight
                ? contract.source == AuthoredReplacement{ACTOR_EN_FIREFLY, 4} &&
                  contract.target == AuthoredReplacement{ACTOR_EN_FIREFLY, 2} && candidate.zone.empty() &&
                  std::ranges::none_of(pool->slots, [](const DestinationSlot& slot) {
                      return slot.original.actorId == ACTOR_OBJ_SYOKUDAI;
                  })
                : contract.source.actorId == ACTOR_EN_FIREFLY &&
                  (contract.source.params == 0 || contract.source.params == 4) &&
                  contract.target == AuthoredReplacement{ACTOR_EN_FIREFLY, 3};
            if (!variantSupported ||
                contract.sourceBank != OBJECT_FIREFLY || contract.targetBank != OBJECT_FIREFLY ||
                targetBank >= play->objectCtx.unk_09 ||
                !std::ranges::all_of(PerchingKeeseAssets(), [](const char* asset) {
                    return IsBaseGameResource(asset + 7);
                })) {
                SPDLOG_INFO("Rules {} resident Keese contract rejected scene {} room {} slot {} bank {}",
                            config.enemyRulesVersion, play->sceneNum, current.num, candidate.slot, targetBank);
                continue;
            }
            donorRoom = current.num;
        } else if (candidate.nativeResident) {
            // The stock setup above authenticates the source and its Local scope.
            // Each listed directional contract shares the source's native bank.
            if ((!wallToCeiling && contract.source.actorId != contract.target.actorId) ||
                contract.sourceBank != contract.targetBank) continue;
            const auto assets = NativeVariantAssets(contract.target.actorId, contract.target.params);
            if (assets.empty() || !std::ranges::all_of(assets, [](const char* asset) {
                    return IsBaseGameResource(asset + 7);
                })) continue;
            if (contract.target.actorId == ACTOR_EN_FIREFLY &&
                std::ranges::any_of(pool->slots, [](const DestinationSlot& slot) {
                    return slot.original.actorId == ACTOR_OBJ_SYOKUDAI;
                })) continue;
            donorRoom = current.num;
        } else if (candidate.nativeRegional) {
            const auto assets = NativeRegionalAssets(play->sceneNum, candidate);
            if (!regional || (!jabuRoomBank && targetBank >= play->objectCtx.unk_09) || assets.empty() ||
                !std::ranges::all_of(assets, [](const char* asset) { return IsBaseGameResource(asset + 7); }) ||
                (candidate.profile == SpawnProfile::OpenKeeseFlight &&
                 std::ranges::any_of(pool->slots, [](const DestinationSlot& slot) {
                     return slot.original.actorId == ACTOR_OBJ_SYOKUDAI;
                 }))) continue;
            donorRoom = current.num;
        } else if (candidate.regionalDonor) {
            const auto& donor = *candidate.regionalDonor;
            const auto resource = std::dynamic_pointer_cast<SOH::Scene>(
                ResourceMgr_GetResourceByNameHandlingMQ(donor.resource));
            const auto donorLayer = groupedCombat ? layer : donor.setupLayer.value_or(layer);
            if (!resource || !resource->GetInitData() || !IsBaseGameResource(resource->GetInitData()->Path) ||
                !HasResolvedAuthoredVariant(*resource, donorLayer, contract.target)) continue;
            donorScene = donor.scene;
            donorRoom = donor.room;
        } else {
            const auto prior = std::ranges::find(sceneDonors, contract.target, &SceneDonorLookup::variant);
            if (prior != sceneDonors.end()) {
                donorRoom = prior->room;
            } else {
                donorRoom = FindSceneDonorRoom(play, *pool, donorSetup, contract.target);
                sceneDonors.push_back({contract.target, donorRoom});
            }
        }
        if (!donorRoom) continue;
        std::vector<SpawnPosition> positions;
        const bool requiresVettedPosition = groupedCombat && !candidate.zone.empty();
        if (!requiresVettedPosition && !wallToCeiling && !elevatedFlight &&
            candidate.profile != SpawnProfile::OpenKeeseFlight &&
            (!candidate.inheritedFootprint ||
             (!original.rotation[0] && !original.rotation[2] &&
              SafeGroundFootprint(play, {original.position[0], original.position[1], original.position[2]}) &&
              IsFlexiblePositionClear(play, *pool, *rule, candidate.slot, original.position, false))) &&
            MatchesSpawnProfile(play, original, candidate.profile)) {
            positions.push_back(original.position);
        } else if (candidate.inheritedFootprint && !original.rotation[0] && !original.rotation[2]) {
            // Deterministic same-floor search. The existing planner reserves
            // the final position against the other selected replacements.
            constexpr std::array<std::array<s16, 2>, 12> offsets{{
                {128, 0}, {-128, 0}, {0, 128}, {0, -128},
                {128, 128}, {128, -128}, {-128, 128}, {-128, -128},
                {192, 0}, {-192, 0}, {0, 192}, {0, -192},
            }};
            for (const auto& offset : offsets) {
                const int x = original.position[0] + offset[0];
                const int z = original.position[2] + offset[1];
                if (x < INT16_MIN || x > INT16_MAX || z < INT16_MIN || z > INT16_MAX) continue;
                auto proposed = original;
                proposed.position[0] = static_cast<s16>(x);
                proposed.position[2] = static_cast<s16>(z);
                if (IsFlexiblePositionClear(play, *pool, *rule, candidate.slot, proposed.position, false) &&
                    SafeGroundFootprint(play, {proposed.position[0], proposed.position[1], proposed.position[2]}) &&
                    SharesReachableFloor(play, original, proposed) &&
                    MatchesSpawnProfile(play, proposed, candidate.profile)) positions.push_back(proposed.position);
            }
        } else {
            const bool water = candidate.profile == SpawnProfile::ShallowHopper ||
                               candidate.profile == SpawnProfile::WaterTurret;
            for (const auto& point : candidate.zone) {
                auto proposed = original;
                proposed.position = point;
                if (wallToCeiling) {
                    proposed.rotation[0] = 0;
                    proposed.rotation[2] = 0;
                }
                if (IsFlexiblePositionClear(play, *pool, *rule, candidate.slot, point, water) &&
                    (water || residentPerch || elevatedFlight || candidate.profile == SpawnProfile::OpenKeeseFlight ||
                     candidate.profile == SpawnProfile::JabuRoomAir || wallToCeiling ||
                     SafeGroundFootprint(play, {point[0], point[1], point[2]})) &&
                    MatchesSpawnProfile(play, proposed, candidate.profile)) positions.push_back(point);
            }
        }
        if (positions.empty()) {
            if (reservePositions) SPDLOG_INFO("Rules {} terrain rejected scene {} room {} slot {}",
                                               config.enemyRulesVersion, play->sceneNum, current.num, candidate.slot);
            continue;
        }
        placements.push_back({&candidate, std::move(positions)});
        edges.push_back({pool->key, setup, rule->count, candidate.slot, original, donorScene,
                         contract.target, SameSpeciesChange::Parameter, *donorRoom, mq});
    }
    if (edges.empty()) return existing;
    auto plan = PlanFrozenEnemyReplacements(*pool, setup, seed, GeographicScope::Local, edges,
                                            NEW_GAME_HYBRID_ENEMY_RULES_V16);
    if (!existing) std::copy_n(play->setupActorList, rule->count, replacements);
    if (reservePositions) {
        // Process the authenticated actor-list order. Retained actors and any
        // earlier replacement occupy their positions throughout this pass.
        for (u32 slot = 0; slot < rule->count; ++slot) {
            const auto& original = pool->slots[slot].original;
            while (plan[slot]) {
                const auto target = *plan[slot];
                std::vector<SpawnPosition> available;
                for (const auto& placement : placements) {
                    if (placement.candidate->slot != slot || placement.candidate->contract.target != target) continue;
                    for (const auto& point : placement.positions) {
                        // These exact authored variants keep the same collision
                        // envelope and claim no additional space.
                        if (((ceilingExpansion && placement.candidate->profile == SpawnProfile::CeilingSkulltula) ||
                             (residentExpansion75 && placement.candidate->profile == SpawnProfile::StandingRedead) ||
                             placement.candidate->profile == SpawnProfile::ResidentKeeseFlight ||
                             (jabuExpansion && placement.candidate->profile == SpawnProfile::JabuRoomAir) ||
                             (keeseExpansion && placement.candidate->profile == SpawnProfile::OpenKeeseFlight) ||
                             (expansion && placement.candidate->nativeResident &&
                              (placement.candidate->profile == SpawnProfile::AuthoredKeeseFlight ||
                               placement.candidate->profile == SpawnProfile::LandHopper ||
                               ((expansionRooms.data() == rules68Rooms || residentExpansion72) &&
                                placement.candidate->profile == SpawnProfile::GroundCrawler)))) &&
                            point == original.position) {
                            available.push_back(point);
                            continue;
                        }
                        bool clear = true;
                        for (u32 other = 0; other < rule->count; ++other) {
                            if (other == slot) continue;
                            if (expansion && point == original.position &&
                                (replacements[other].id == ACTOR_EN_OKARINA_TAG ||
                                 replacements[other].id == ACTOR_EN_WONDER_TALK2)) continue;
                            const auto& pos = replacements[other].pos;
                            if (std::abs(point[1] - pos.y) >= 120) continue;
                            const double dx = static_cast<double>(point[0]) - pos.x;
                            const double dz = static_cast<double>(point[2]) - pos.z;
                            if (dx * dx + dz * dz >= 120.0 * 120.0) continue;
                            clear = false;
                            break;
                        }
                        if (clear) available.push_back(point);
                    }
                }
                const auto position = SelectEnemySpawnPosition(pool->key, original, target, seed, available);
                if (position) {
                    const auto& p = *position;
                    replacements[slot].id = target.actorId;
                    replacements[slot].params = target.params;
                    replacements[slot].pos = {p[0], p[1], p[2]};
                    if (wallExpansion74) {
                        replacements[slot].rot.x = 0;
                        replacements[slot].rot.z = 0;
                    }
                    SOH_ENCOUNTER_TRACE("Rules {} scene {} room {} slot {} replacement actor {} at {},{},{}",
                                config.enemyRulesVersion, play->sceneNum, current.num, slot, target.actorId, p[0], p[1], p[2]);
                    if (residentExpansion74 || aquaticExpansion74) {
                        SOH_ENCOUNTER_TRACE("Rules 74 scene {} room {} slot {} selected native variant {}:{} layer {}",
                                    play->sceneNum, current.num, slot, target.actorId, target.params, layer);
                    }
                    if (breadthExpansion || jabuBreadth) {
                        SOH_ENCOUNTER_TRACE("Rules 76 scene {} room {} slot {} selected native variant {}:{} layer {}",
                                    play->sceneNum, current.num, slot, target.actorId, target.params, layer);
                    }
                    if (residentExpansion75) {
                        SOH_ENCOUNTER_TRACE("Rules 75 scene {} room {} slot {} selected native variant {}:{} layer {}",
                                    play->sceneNum, current.num, slot, target.actorId, target.params, layer);
                    } else if (ceilingExpansion || aquaticExpansion73) {
                        SOH_ENCOUNTER_TRACE("Rules 73 scene {} room {} slot {} selected native variant {}:{} layer {}",
                                    play->sceneNum, current.num, slot, target.actorId, target.params, layer);
                    }
                    if (residentExpansion72 || jabuExpansion72) {
                        SOH_ENCOUNTER_TRACE("Rules 72 scene {} room {} slot {} selected native variant {}:{} layer {}",
                                    play->sceneNum, current.num, slot, target.actorId, target.params, layer);
                    }
                    break;
                }
                std::erase_if(edges, [&](const CertifiedEdge& edge) {
                    return edge.slot == slot && edge.replacement == target;
                });
                const auto frozen = config.enemyRulesVersion >= NEW_GAME_HYBRID_ENEMY_RULES_V85
                    ? std::span<const std::optional<AuthoredReplacement>>{plan}.first(slot)
                    : std::span<const std::optional<AuthoredReplacement>>{};
                plan = PlanFrozenEnemyReplacements(*pool, setup, seed, GeographicScope::Local, edges,
                                                   NEW_GAME_HYBRID_ENEMY_RULES_V16, frozen);
            }
        }
        return true;
    }
    for (const auto& placement : placements) {
        const auto& candidate = *placement.candidate;
        const auto slot = candidate.slot;
        if (plan[slot] != candidate.contract.target) continue;
        const auto p = *SelectEnemySpawnPosition(pool->key, pool->slots[slot].original, *plan[slot], seed,
                                                 placement.positions);
        replacements[slot].id = plan[slot]->actorId;
        replacements[slot].params = plan[slot]->params;
        replacements[slot].pos = {p[0], p[1], p[2]};
        SOH_ENCOUNTER_TRACE("Rules {} scene {} room {} slot {} replacement actor {} at {},{},{}",
                    config.enemyRulesVersion, play->sceneNum, current.num, slot, replacements[slot].id, p[0], p[1], p[2]);
    }
    return true;
}

static bool PlanFlexibleEnemyDestinations(PlayState* play, ActorEntry* replacements, bool existing) {
    existing = PlanFlexibleEnemyRoom(play, replacements, existing);
    const auto rules = gSaveContext.ship.newGameConfig.enemyRulesVersion;
    if (rules >= NEW_GAME_HYBRID_ENEMY_RULES_V61 && rules <= NEW_GAME_HYBRID_ENEMY_RULES_CURRENT) {
        existing = PlanFlexibleEnemyRoom(play, replacements, existing, rules61Rooms);
    }
    if (rules >= NEW_GAME_HYBRID_ENEMY_RULES_V62 && rules <= NEW_GAME_HYBRID_ENEMY_RULES_CURRENT) {
        existing = PlanFlexibleEnemyRoom(play, replacements, existing, rules62Rooms);
    }
    if (rules >= NEW_GAME_HYBRID_ENEMY_RULES_V63 && rules <= NEW_GAME_HYBRID_ENEMY_RULES_CURRENT) {
        existing = PlanFlexibleEnemyRoom(play, replacements, existing, rules63Rooms);
    }
    if (rules >= NEW_GAME_HYBRID_ENEMY_RULES_V68) {
        existing = PlanFlexibleEnemyRoom(play, replacements, existing, rules68Rooms);
    }
    if (rules == NEW_GAME_HYBRID_ENEMY_RULES_V65) {
        existing = PlanFlexibleEnemyRoom(play, replacements, existing, rules65Rooms);
    } else if (rules == NEW_GAME_HYBRID_ENEMY_RULES_V66) {
        existing = PlanFlexibleEnemyRoom(play, replacements, existing, rules66Rooms);
    } else if (rules == NEW_GAME_HYBRID_ENEMY_RULES_V67) {
        existing = PlanFlexibleEnemyRoom(play, replacements, existing, rules67Rooms);
    } else if (rules == NEW_GAME_HYBRID_ENEMY_RULES_V68) {
        existing = PlanFlexibleEnemyRoom(play, replacements, existing, rules68RegionalRooms);
    } else if (rules == NEW_GAME_HYBRID_ENEMY_RULES_V69) {
        existing = PlanFlexibleEnemyRoom(play, replacements, existing, rules69RegionalRooms);
    } else if (rules >= NEW_GAME_HYBRID_ENEMY_RULES_V70) {
        existing = PlanFlexibleEnemyRoom(play, replacements, existing, rules70RegionalRooms);
    }
    if (rules >= NEW_GAME_HYBRID_ENEMY_RULES_V69) {
        existing = PlanFlexibleEnemyRoom(play, replacements, existing, rules69Rooms);
    }
    if (rules >= NEW_GAME_HYBRID_ENEMY_RULES_V71) {
        existing = PlanFlexibleEnemyRoom(play, replacements, existing, rules71Rooms);
    }
    if (rules >= NEW_GAME_HYBRID_ENEMY_RULES_V72) {
        if (!rules72ResidentRooms.empty()) existing = PlanFlexibleEnemyRoom(play, replacements, existing, rules72ResidentRooms);
        if (!rules72JabuRooms.empty()) existing = PlanFlexibleEnemyRoom(play, replacements, existing, rules72JabuRooms);
    }
    if (rules >= NEW_GAME_HYBRID_ENEMY_RULES_V73 && !rules73CeilingRooms.empty()) {
        existing = PlanFlexibleEnemyRoom(play, replacements, existing, rules73CeilingRooms);
    }
    if (rules >= NEW_GAME_HYBRID_ENEMY_RULES_V74) {
        if (!rules74ClearRooms.empty()) existing = PlanFlexibleEnemyRoom(play, replacements, existing, rules74ClearRooms);
        if (!rules74WallRooms.empty()) existing = PlanFlexibleEnemyRoom(play, replacements, existing, rules74WallRooms);
    }
    if (rules >= NEW_GAME_HYBRID_ENEMY_RULES_V75 && !rules75ResidentRooms.empty()) {
        existing = PlanFlexibleEnemyRoom(play, replacements, existing, rules75ResidentRooms);
    }
    if (rules >= NEW_GAME_HYBRID_ENEMY_RULES_V76) {
        existing = PlanFlexibleEnemyRoom(play, replacements, existing, rules76IceRooms);
        existing = PlanFlexibleEnemyRoom(play, replacements, existing, rules76JabuRooms);
    }
    if (rules >= NEW_GAME_HYBRID_ENEMY_RULES_V77) {
        existing = PlanFlexibleEnemyRoom(play, replacements, existing, rules77CombatRooms);
    }
    return existing;
}

extern "C" s32 H2Enemy_PlanActorEntries(PlayState* play, ActorEntry* replacements) {
    using namespace LocalEnemyShuffle;
    const bool eligibility = gSaveContext.ship.newGameConfig.enemyRulesVersion >= NEW_GAME_HYBRID_ENEMY_RULES_V36;
    if (eligibility && play->sceneNum == SCENE_LAKE_HYLIA) {
        const bool existing = PlanFlexibleEnemyDestinations(play, replacements,
                                                             PlanRules36Eligibility(play, replacements, false));
        const auto rules = gSaveContext.ship.newGameConfig.enemyRulesVersion;
        const bool withAquatic = rules >= NEW_GAME_HYBRID_ENEMY_RULES_V64
            ? PlanFlexibleEnemyRoom(play, replacements, existing, rules64Rooms) : existing;
        const bool withSubmerged = rules >= NEW_GAME_HYBRID_ENEMY_RULES_V73 && !rules73AquaticRooms.empty()
            ? PlanFlexibleEnemyRoom(play, replacements, withAquatic, rules73AquaticRooms) : withAquatic;
        return rules >= NEW_GAME_HYBRID_ENEMY_RULES_V74 && !rules74AquaticRooms.empty()
            ? PlanFlexibleEnemyRoom(play, replacements, withSubmerged, rules74AquaticRooms) : withSubmerged;
    }
    const bool inherited = PlanExistingEnemyEncounters(play, replacements);
    const bool existing = PlanFlexibleEnemyDestinations(
        play, replacements, PlanIndependentEnemyDestinations(play, replacements, inherited));
    if (eligibility && play->sceneNum == SCENE_ZORAS_RIVER) {
        const bool inheritedWater = PlanRules36Eligibility(play, replacements, existing);
        return gSaveContext.ship.newGameConfig.enemyRulesVersion >= NEW_GAME_HYBRID_ENEMY_RULES_V64
            ? PlanFlexibleEnemyRoom(play, replacements, inheritedWater, rules64Rooms) : inheritedWater;
    }
    const bool meadow = Rules33ChildEncounterEnabled(play, SCENE_SACRED_FOREST_MEADOW);
    const bool cavern = Rules33ChildEncounterEnabled(play, SCENE_DODONGOS_CAVERN);
    if ((!meadow && !cavern) || !play->roomCtx.roomToLoad || !play->colCtx.colHeader || !play->colCtx.lookupTbl)
        return existing;

    const int roomIndex = meadow ? 0 : 1;
    const int actorCount = meadow ? 27 : 20;
    const auto sourceBank = meadow ? OBJECT_DEKUNUTS : OBJECT_DODOJR;
    const auto targetBank = meadow ? OBJECT_DEKUBABA : OBJECT_AM;
    if (play->roomCtx.curRoom.num != roomIndex || play->numSetupActors != actorCount ||
        Object_GetIndex(&play->objectCtx, sourceBank) < 0 || Object_GetIndex(&play->objectCtx, targetBank) < 0)
        return existing;

    constexpr RequestedSetup setup{0, false, false};
    constexpr u32 slot = 5;
    auto& room = *static_cast<SOH::Scene*>(play->roomCtx.roomToLoad);
    const auto pool = SnapshotRoom(room, play->sceneNum, roomIndex, false, setup.layer, play->setupActorList, actorCount);
    const std::string_view roomName = meadow ? "scenes/shared/spot05_scene/spot05_room_0"
                                            : "scenes/nonmq/ddan_scene/ddan_room_1";
    const auto fingerprint = meadow ? UINT64_C(0x1bd213eea5fb0ea0) : UINT64_C(0x82307b1d5881e49a);
    if (!pool || pool->key.roomResource != roomName || pool->key.headerResource != roomName ||
        pool->key.actorCommand != (meadow ? 7 : 6) || OrderedActorFingerprint(*pool) != fingerprint) return existing;

    const auto& source = pool->slots[slot].original;
    const AuthoredReplacement expected = meadow ? AuthoredReplacement{ACTOR_EN_DEKUNUTS, -256}
                                                : AuthoredReplacement{ACTOR_EN_DODOJR, 0};
    const AuthoredReplacement target = meadow ? AuthoredReplacement{ACTOR_EN_KAREBABA, 1}
                                              : AuthoredReplacement{ACTOR_EN_AM, -1};
    if (AuthoredReplacement{source.actorId, source.params} != expected || !DryFootprint(play, source)) return existing;

    const auto donor = meadow ? std::optional<s16>{1} : FindSceneDonorRoom(play, *pool, setup, target);
    if (!donor) return existing;
    const auto& config = gSaveContext.ship.newGameConfig;
    const u32 seed = config.itemShuffle == NEW_GAME_CONFIG_OFF ? config.enemySeed : gSaveContext.ship.localWorldShuffle.seed;
    const s16 donorScene = meadow ? SCENE_KOKIRI_FOREST : play->sceneNum;
    const CertifiedEdge edge{pool->key, setup, static_cast<u32>(actorCount), slot, source, donorScene, target,
                             SameSpeciesChange::Parameter, *donor, false};
    const auto plan = PlanFrozenEnemyReplacements(*pool, setup, seed, GeographicScope::Local, std::span{&edge, 1u},
                                               NEW_GAME_HYBRID_ENEMY_RULES_V16);
    if (!plan[slot]) return existing;
    if (!existing) std::copy_n(play->setupActorList, actorCount, replacements);
    replacements[slot].id = plan[slot]->actorId;
    replacements[slot].params = plan[slot]->params;
    SOH_ENCOUNTER_TRACE("H2 scene {} slot {} replacement actor {} params {}", play->sceneNum, slot, replacements[slot].id,
                replacements[slot].params);
    return true;
}

extern "C" s32 Object_Spawn(ObjectContext* objectCtx, s16 objectId);
extern "C" RomFile sNaviMsgFiles[];
s32 OTRScene_ExecuteCommands(PlayState* play, SOH::Scene* scene);

bool Scene_CommandSpawnList(PlayState* play, SOH::ISceneCommand* cmd) {
    // SOH::SetStartPositionList* cmdStartPos = std::static_pointer_cast<SOH::SetStartPositionList>(cmd);
    SOH::SetStartPositionList* cmdStartPos = (SOH::SetStartPositionList*)cmd;
    ActorEntry* entries = (ActorEntry*)cmdStartPos->GetRawPointer();

    play->linkActorEntry = &entries[play->setupEntranceList[play->curSpawn].spawn];
    play->linkAgeOnLoad = gSaveContext.linkAge;
    s16 linkObjectId = gLinkObjectIds[gSaveContext.linkAge];

    Object_Spawn(&play->objectCtx, linkObjectId);

    return false;
}

bool Scene_CommandActorList(PlayState* play, SOH::ISceneCommand* cmd) {
    // SOH::SetActorList* cmdActor = std::static_pointer_cast<SOH::SetActorList>(cmd);
    SOH::SetActorList* cmdActor = (SOH::SetActorList*)cmd;

    play->numSetupActors = cmdActor->numActors;
    play->setupActorList = (ActorEntry*)cmdActor->GetRawPointer();

    return false;
}

bool Scene_CommandUnused2(PlayState* play, SOH::ISceneCommand* cmd) {
    // OTRTODO: Do we need to implement this?
    // play->unk_11DFC = SEGMENTED_TO_VIRTUAL(cmd->unused02.segment);

    return false;
}

bool Scene_CommandCollisionHeader(PlayState* play, SOH::ISceneCommand* cmd) {
    // SOH::SetCollisionHeader* cmdCol = std::static_pointer_cast<SOH::SetCollisionHeader>(cmd);
    SOH::SetCollisionHeader* cmdCol = (SOH::SetCollisionHeader*)cmd;
    BgCheck_Allocate(&play->colCtx, play, (CollisionHeader*)cmdCol->GetRawPointer());

    return false;
}

bool Scene_CommandRoomList(PlayState* play, SOH::ISceneCommand* cmd) {
    // SOH::SetRoomList* cmdRoomList = std::static_pointer_cast<SOH::SetRoomList>(cmd);
    SOH::SetRoomList* cmdRoomList = (SOH::SetRoomList*)cmd;

    play->numRooms = cmdRoomList->numRooms;
    play->roomList = (RomFile*)cmdRoomList->GetRawPointer();

    return false;
}

bool Scene_CommandEntranceList(PlayState* play, SOH::ISceneCommand* cmd) {
    // SOH::SetEntranceList* otrEntrance = std::static_pointer_cast<SOH::SetEntranceList>(cmd);
    SOH::SetEntranceList* otrEntrance = (SOH::SetEntranceList*)cmd;
    play->setupEntranceList = (EntranceEntry*)otrEntrance->GetRawPointer();

    return false;
}

bool Scene_CommandSpecialFiles(PlayState* play, SOH::ISceneCommand* cmd) {
    // SOH::SetSpecialObjects* specialCmd = std::static_pointer_cast<SOH::SetSpecialObjects>(cmd);
    SOH::SetSpecialObjects* specialCmd = (SOH::SetSpecialObjects*)cmd;

    if (specialCmd->specialObjects.globalObject != 0) {
        play->objectCtx.subKeepIndex = Object_Spawn(&play->objectCtx, specialCmd->specialObjects.globalObject);
    }

    if (specialCmd->specialObjects.elfMessage != 0) {
        auto res =
            (Ship::Blob*)OTRPlay_LoadFile(play, sNaviMsgFiles[specialCmd->specialObjects.elfMessage - 1].fileName);
        play->cUpElfMsgs = (ElfMessage*)res->Data.data();
    }

    return false;
}

bool Scene_CommandRoomBehavior(PlayState* play, SOH::ISceneCommand* cmd) {
    // SOH::SetRoomBehavior* cmdRoom = std::static_pointer_cast<SOH::SetRoomBehavior>(cmd);
    SOH::SetRoomBehavior* cmdRoom = (SOH::SetRoomBehavior*)cmd;

    play->roomCtx.curRoom.behaviorType1 = cmdRoom->roomBehavior.gameplayFlags;
    play->roomCtx.curRoom.behaviorType2 = cmdRoom->roomBehavior.gameplayFlags2 & 0xFF;
    play->roomCtx.curRoom.lensMode = (cmdRoom->roomBehavior.gameplayFlags2 >> 8) & 1;
    play->msgCtx.disableWarpSongs = (cmdRoom->roomBehavior.gameplayFlags2 >> 0xA) & 1;

    return false;
}

bool Scene_CommandMeshHeader(PlayState* play, SOH::ISceneCommand* cmd) {
    // SOH::SetMesh* otrMesh = static_pointer_cast<SOH::SetMesh>(cmd);
    SOH::SetMesh* otrMesh = (SOH::SetMesh*)cmd;
    play->roomCtx.curRoom.meshHeader = (MeshHeader*)otrMesh->GetRawPointer();

    return false;
}

extern "C" void* func_800982FC(ObjectContext* objectCtx, s32 bankIndex, s16 objectId);

bool OTRfunc_800982FC(ObjectContext* objectCtx, s32 bankIndex, s16 objectId) {

    objectCtx->status[bankIndex].id = -objectId;

    return false;
}

static bool RoomBanksFit(const SOH::Scene& header, size_t budget, int sceneLayer, int depth) {
    if (depth >= 8) return false;
    for (const auto& command : header.commands) {
        if (!command) continue;
        if (command->cmdId == SOH::SceneCommandID::EndMarker) break;
        if (command->cmdId == SOH::SceneCommandID::SetObjectList) {
            const auto* objects = dynamic_cast<const SOH::SetObjectList*>(command.get());
            if (!objects || objects->objects.size() > budget) return false;
        } else if (command->cmdId == SOH::SceneCommandID::SetAlternateHeaders && sceneLayer > 0) {
            const auto* alternatives = dynamic_cast<const SOH::SetAlternateHeaders*>(command.get());
            if (!alternatives || alternatives->headers.size() < static_cast<size_t>(sceneLayer)) return false;
            auto resolved = alternatives->headers[sceneLayer - 1];
            if (!resolved && sceneLayer == 3) resolved = alternatives->headers[1];
            if (resolved) return RoomBanksFit(*resolved, budget, sceneLayer, depth + 1);
        }
    }
    return true;
}

struct SupplementalObjectBank {
    s16 objectId;
    std::span<const char* const> assets;
};

// Room commands own the suffix. Reserve the complete batch in the scene prefix
// before processing any room, so both rooms continue to see the same indices.
static bool ReserveSupplementalObjectBanks(PlayState* play, int sceneLayer,
                                           std::span<const SupplementalObjectBank> requested,
                                           bool requireStockAssets = false, bool exactBaseResources = false) {
    auto& banks = play->objectCtx;
    constexpr size_t roomOverlapHeadroom = 1;
    constexpr size_t prefixLimit = OBJECT_EXCHANGE_BANK_MAX - roomOverlapHeadroom;
    if (play->roomCtx.prevRoom.num >= 0 || !play->roomList || play->numRooms <= 0 ||
        banks.num != banks.unk_09 || static_cast<size_t>(banks.num) >= prefixLimit) {
        return false;
    }

    std::array<s16, prefixLimit> pending{};
    size_t count = 0;
    for (const auto& bank : requested) {
        if (bank.objectId <= 0 || bank.assets.empty()) return false;
        const auto end = pending.begin() + count;
        if (Object_GetIndex(&banks, bank.objectId) >= 0 || std::find(pending.begin(), end, bank.objectId) != end) {
            continue;
        }
        if (count == prefixLimit - banks.num) return false;
        pending[count++] = bank.objectId;
    }
    if (count == 0) return true;

    const size_t roomBudget = prefixLimit - banks.num - count;
    for (s32 room = 0; room < play->numRooms; ++room) {
        const auto header = std::dynamic_pointer_cast<SOH::Scene>(
            ResourceMgr_GetResourceByNameHandlingMQ(play->roomList[room].fileName));
        if (!header || !RoomBanksFit(*header, roomBudget, sceneLayer, 0)) return false;
    }
    for (const auto& bank : requested) {
        if (Object_GetIndex(&banks, bank.objectId) >= 0) continue;
        for (const auto* asset : bank.assets) {
            const auto resource = exactBaseResources
                ? Ship::Context::GetRawInstance()->GetResourceManager()->LoadResource(asset + 7, true)
                : ResourceMgr_GetResourceByNameHandlingMQ(asset + 7);
            if (!resource || !resource->GetRawPointer() ||
                (requireStockAssets && (!resource->GetInitData() || resource->GetInitData()->Path != asset + 7 ||
                                        !IsBaseGameResource(asset + 7)))) {
                return false;
            }
        }
    }

    std::sort(pending.begin(), pending.begin() + count);
    for (size_t index = 0; index < count; ++index) {
        const auto slot = banks.num++;
        OTRfunc_800982FC(&banks, slot, pending[index]);
    }
    banks.unk_09 = banks.num;
    return true;
}

static bool OverworldBankExpansionEnabled(PlayState* play, s16 scene) {
    const auto& config = gSaveContext.ship.newGameConfig;
    return config.enemyRulesVersion >= NEW_GAME_HYBRID_ENEMY_RULES_V45 && play->sceneNum == scene &&
           LINK_IS_ADULT && (gSaveContext.sceneLayer == 2 || gSaveContext.sceneLayer == 3) &&
           IS_LOCAL_WORLD_SHUFFLE && gSaveContext.gameMode == 0 && !NewGameConfig_LakeDiagnostic() &&
           !ResourceMgr_IsAltAssetsEnabled() && !CVarGetInteger(CVAR_ENHANCEMENT("RandomizedEnemySizes"), 0) &&
           !NewGameConfig_Validate(&config, gSaveContext.ship.quest.id) &&
           HasStockEligibilityCollision(play, ResourceMgr_IsSceneMasterQuest(scene));
}

static void PrepareTrailBubbleBank(PlayState* play) {
    using namespace LocalEnemyShuffle;
    const bool expanded = OverworldBankExpansionEnabled(play, SCENE_DEATH_MOUNTAIN_TRAIL);
    if (!TrailBubbleEnabled(play) && !expanded) return;
    const s32 layer = expanded ? gSaveContext.sceneLayer : 2;
    const auto donor = std::dynamic_pointer_cast<SOH::Scene>(ResourceMgr_GetResourceByNameHandlingMQ(
        "scenes/shared/spot17_scene/spot17_room_1"));
    if (!donor || !HasResolvedAuthoredVariant(*donor, layer, {ACTOR_EN_BB,-2})) return;
    static constexpr const char* assets[] = {
    "__OTR__objects/object_Bb/object_Bb_Anim_000184",
    "__OTR__objects/object_Bb/object_Bb_Anim_0002AC",
    "__OTR__objects/object_Bb/object_Bb_Anim_000444",
    "__OTR__objects/object_Bb/object_Bb_DL_000C20",
    "__OTR__objects/object_Bb/object_Bb_DL_000CB0",
    "__OTR__objects/object_Bb/object_Bb_DL_000D40",
    "__OTR__objects/object_Bb/object_Bb_DL_000E08",
    "__OTR__objects/object_Bb/object_Bb_DL_001100",
    "__OTR__objects/object_Bb/object_Bb_DL_001190",
    "__OTR__objects/object_Bb/object_Bb_Tex_001220",
    "__OTR__objects/object_Bb/object_Bb_Tex_001420",
    "__OTR__objects/object_Bb/object_Bb_Tex_0014A0",
    "__OTR__objects/object_Bb/object_Bb_Tex_0014C0",
    "__OTR__objects/object_Bb/object_Bb_Tex_001540",
    "__OTR__objects/object_Bb/object_Bb_Tex_0015C0",
    "__OTR__objects/object_Bb/object_Bb_Tex_001640",
    "__OTR__objects/object_Bb/object_Bb_Tex_001740",
    "__OTR__objects/object_Bb/object_Bb_Skel_001A30",
    };
    const SupplementalObjectBank bank{OBJECT_BB, assets};
    ReserveSupplementalObjectBanks(play, layer, std::span{&bank, 1u}, expanded);
}

static std::span<const char* const> PerchingKeeseAssets() {
    static constexpr const char* assets[] = {
        gKeeseFlyAnim,
        gKeeseSkeleton,
        gKeeseEyesDL,
        gKeeseEyeTex,
        gKeeseBodyTex,
        gKeeseTalonTex,
        gKeeseWingTex,
        gKeeseEarTex,
        gFireKeeseBodyTex,
        gFireKeeseEyeTex,
        gFireKeeseEarTex,
        gFireKeeseTalonTex,
        gFireKeeseWingTex,
        gKeeseSkeletonLimbsLimb_001744DL_001100,
        gKeeseSkeletonLimbsLimb_001768DL_001038,
        gKeeseSkeletonLimbsLimb_001774DL_000F40,
        gKeeseSkeletonLimbsLimb_0017B0DL_001420,
        gKeeseSkeletonLimbsLimb_0017BCDL_0014E8,
        gKeeseSkeletonLimbsLimb_0017C8DL_0015B0,
        gKeeseSkeletonLimbsLimb_001804DL_001358,
        gKeeseSkeletonLimbsLimb_001810DL_001290,
        gKeeseSkeletonLimbsLimb_00181CDL_0011C8,
        gKeeseSkeletonLimbsLimb_001840DL_000D30,
    };
    return assets;
}

static void PrepareGraveyardPoeBank(PlayState* play) {
    const bool expanded = OverworldBankExpansionEnabled(play, SCENE_GRAVEYARD);
    if (!GraveyardPoeEnabled(play) && !expanded) return;
    const SupplementalObjectBank bank{OBJECT_FIREFLY, PerchingKeeseAssets()};
    ReserveSupplementalObjectBanks(play, expanded ? gSaveContext.sceneLayer : 2, std::span{&bank, 1u}, expanded);
}

static void PrepareIndependentFlightBank(PlayState* play) {
    const auto& config = gSaveContext.ship.newGameConfig;
    const bool mq = ResourceMgr_IsSceneMasterQuest(play->sceneNum);
    const bool expanded = config.enemyRulesVersion >= NEW_GAME_HYBRID_ENEMY_RULES_V44;
    const bool ice = config.enemyRulesVersion >= NEW_GAME_HYBRID_ENEMY_RULES_V43 &&
                     play->sceneNum == SCENE_ICE_CAVERN && (!mq || config.enemyRulesVersion >= NEW_GAME_HYBRID_ENEMY_RULES_V47) &&
                     IS_LOCAL_WORLD_SHUFFLE && gSaveContext.gameMode == 0 && LINK_IS_ADULT &&
                     !NewGameConfig_LakeDiagnostic() && !ResourceMgr_IsAltAssetsEnabled() &&
                     !CVarGetInteger(CVAR_ENHANCEMENT("RandomizedEnemySizes"), 0) &&
                     !NewGameConfig_Validate(&config, gSaveContext.ship.quest.id);
    if ((!IndependentFlightScene(play) && !ice) || !HasStockEligibilityCollision(play, mq)) return;
    const SupplementalObjectBank bank{OBJECT_FIREFLY, PerchingKeeseAssets()};
    if ((config.enemyRulesVersion >= NEW_GAME_HYBRID_ENEMY_RULES_V43 && mq && play->sceneNum == SCENE_SPIRIT_TEMPLE) ||
        (expanded && !mq && play->sceneNum == SCENE_FIRE_TEMPLE)) {
        static constexpr const char* slugAssets[]{
            gTorchSlugEyestalkWaveAnim, gTorchSlugLeftLowerEyestalkDL, gTorchSlugLeftUpperEyestalkDL,
            gTorchSlugRightLowerEyestalkDL, gTorchSlugRightUpperEyestalkDL, gTorchSlugBodyDL,
            gTorchSlugEyestalkTex, gTorchSlugEyeTex, gTorchSlugBodyTLUT, gTorchSlugBody1Tex,
            gTorchSlugBody2Tex, gTorchSlugSkel, gTorchSlugEyestalkRaiseAnim, gTorchSlugEyestalkFlailAnim,
        };
        const SupplementalObjectBank banks[]{bank, {OBJECT_BW, slugAssets}};
        if (ReserveSupplementalObjectBanks(play, gSaveContext.sceneLayer, banks, true)) return;
    }
    if (ice && expanded) {
        static constexpr const char* freezardAssets[]{
            gFreezardIntactDL, gFreezardTopRightHornChippedDL, gFreezardHeadChippedDL,
            gFreezardSteamStartDL, gFreezardSteamDL, gFreezardIceTriangleDL,
            gFreezardIceRockDL, gFreezardSteamTex,
        };
        const SupplementalObjectBank banks[]{bank, {OBJECT_FZ, freezardAssets}};
        if (ReserveSupplementalObjectBanks(play, gSaveContext.sceneLayer, banks, true)) return;
    }
    if (Object_GetIndex(&play->objectCtx, OBJECT_FIREFLY) < 0 &&
        ReserveSupplementalObjectBanks(play, gSaveContext.sceneLayer, std::span{&bank, 1u}, true)) {
        SOH_ENCOUNTER_TRACE("Rules {} scene {} reserved Perching Keese bank at scene slot {}",
                    gSaveContext.ship.newGameConfig.enemyRulesVersion, play->sceneNum, play->objectCtx.unk_09 - 1);
    }
}

static void PrepareFieldGuayBank(PlayState* play) {
    using namespace LocalEnemyShuffle;
    if (!FieldGuayEnabled(play)) return;
    const auto donor = std::dynamic_pointer_cast<SOH::Scene>(ResourceMgr_GetResourceByNameHandlingMQ(
        "scenes/shared/spot20_scene/spot20_room_0"));
    if (!donor || !HasResolvedAuthoredVariant(*donor, 1, {ACTOR_EN_CROW,0})) return;
    static constexpr const char* assets[] = {gGuayFlyAnim, gGuayEyeTex, gGuayBodyTex, gGuayTailTex, gGuaySkel, gGuaySkelLimbsLimb_00104CDL_000490, gGuaySkelLimbsLimb_001058DL_0006B0, gGuaySkelLimbsLimb_001064DL_0005E0, gGuaySkelLimbsLimb_001070DL_000840, gGuaySkelLimbsLimb_00107CDL_000770, gGuaySkelLimbsLimb_001088DL_0009A0, gGuaySkelLimbsLimb_001094DL_000900};
    const SupplementalObjectBank bank{OBJECT_CROW, assets};
    const bool expanded = gSaveContext.ship.newGameConfig.enemyRulesVersion >= NEW_GAME_HYBRID_ENEMY_RULES_V45;
    const bool reserved = ReserveSupplementalObjectBanks(play, 1, std::span{&bank, 1u}, expanded);
    SPDLOG_INFO("Field Guay supplemental reservation: {}, object index {}", reserved,
                Object_GetIndex(&play->objectCtx, OBJECT_CROW));
}

static void PrepareMeadowBabaBank(PlayState* play) {
    using namespace LocalEnemyShuffle;
    const s32 layer = gSaveContext.sceneLayer;
    const auto& config = gSaveContext.ship.newGameConfig;
    const bool expanded = config.enemyRulesVersion >= NEW_GAME_HYBRID_ENEMY_RULES_V43 &&
                          play->sceneNum == SCENE_SACRED_FOREST_MEADOW && IS_LOCAL_WORLD_SHUFFLE &&
                          gSaveContext.gameMode == 0 && LINK_IS_CHILD && (layer == 0 || layer == 1) &&
                          !ResourceMgr_IsAltAssetsEnabled() && !NewGameConfig_LakeDiagnostic() &&
                          !CVarGetInteger(CVAR_ENHANCEMENT("RandomizedEnemySizes"), 0) &&
                          !NewGameConfig_Validate(&config, gSaveContext.ship.quest.id);
    if ((!Rules33ChildEncounterEnabled(play, SCENE_SACRED_FOREST_MEADOW) && !expanded) ||
        play->roomCtx.curRoom.num != 0) return;
    const auto donor = std::dynamic_pointer_cast<SOH::Scene>(ResourceMgr_GetResourceByNameHandlingMQ(
        "scenes/shared/spot04_scene/spot04_room_1"));
    if (!donor || !HasResolvedAuthoredVariant(*donor, layer, {ACTOR_EN_KAREBABA,1})) return;
    static constexpr const char* assets[]{
        gDekuBabaPauseChompAnim, gDekuBabaFastChompAnim, gDekuBabaLowerJawDL, gDekuBabaUpperJawDL,
        gDekuBabaBaseLeavesDL, gDekuBabaStemTopDL, gDekuBabaStemMiddleDL, gDekuBabaStemBaseDL,
        gDekuBabaJawOuterTex, gDekuBabaJawInnerTex, gDekuBabaLeafTex, gDekuBabaBulbTex,
        gDekuBabaStemTex, gDekuBabaSkel, gDekuBabaStickDropDL, gDekuBabaStickDropTex,
    };
    const SupplementalObjectBank bank{OBJECT_DEKUBABA, assets};
    ReserveSupplementalObjectBanks(play, layer, std::span{&bank, 1u}, expanded);
}

struct SignedEnemyBankScope {
    s16 scene;
    std::optional<bool> masterQuest;
    bool adult;
    u8 layerMask;
    std::span<const SupplementalObjectBank> banks;
};

static void PrepareRules53EnemyBanks(PlayState* play) {
    const auto& config = gSaveContext.ship.newGameConfig;
    const auto layer = gSaveContext.sceneLayer;
    if (!IS_LOCAL_WORLD_SHUFFLE || config.enemyRulesVersion < NEW_GAME_HYBRID_ENEMY_RULES_V53 || config.enemyRulesVersion > NEW_GAME_HYBRID_ENEMY_RULES_CURRENT ||
        gSaveContext.gameMode != 0 || play->roomCtx.prevRoom.num >= 0 || layer < 0 || layer > 3 ||
        (!LINK_IS_ADULT && !LINK_IS_CHILD) ||
        ResourceMgr_IsAltAssetsEnabled() || NewGameConfig_LakeDiagnostic() ||
        CVarGetInteger(CVAR_ENHANCEMENT("RandomizedEnemySizes"), 0) ||
        NewGameConfig_Validate(&config, gSaveContext.ship.quest.id)) {
        return;
    }

    static constexpr const char* spikeAssets[]{
        gEnNyRockBodyTex,
        gEnNySpikeTex,
        gEnNyMetalBodyTex,
        gEnNyRockBodyDL,
        gEnNyMetalBodyDL,
        gEnNySpikeDL,
    };
    static constexpr const char* shellBladeAssets[]{
        object_sb_Anim_00004C,
        object_sb_Anim_0000B4,
        object_sb_Anim_000124,
        object_sb_Anim_000194,
        object_sb_Blob_0001A4,
        object_sb_Blob_000840,
        object_sb_DL_000D80,
        object_sb_DL_000E70,
        object_sb_Tex_001020,
        object_sb_Tex_001820,
        object_sb_Tex_001920,
        object_sb_Tex_0019A0,
        object_sb_Tex_001A20,
        object_sb_DL_0025B0,
        object_sb_DL_002858,
        object_sb_Tex_002AF0,
        object_sb_Skel_002BF0,
        object_sb_Anim_002C8C,
    };
    static constexpr const char* babaAssets[]{
        gDekuBabaPauseChompAnim,
        gDekuBabaFastChompAnim,
        gDekuBabaLowerJawDL,
        gDekuBabaUpperJawDL,
        gDekuBabaBaseLeavesDL,
        gDekuBabaStemTopDL,
        gDekuBabaStemMiddleDL,
        gDekuBabaStemBaseDL,
        gDekuBabaJawOuterTex,
        gDekuBabaJawInnerTex,
        gDekuBabaLeafTex,
        gDekuBabaBulbTex,
        gDekuBabaStemTex,
        gDekuBabaSkel,
        gDekuBabaStickDropDL,
        gDekuBabaStickDropTex,
    };
    static constexpr const char* wolfosAssets[]{
        "__OTR__objects/object_wf/gWolfosBackflippingAnim",
        "__OTR__objects/object_wf/gWolfosBlockingAnim",
        "__OTR__objects/object_wf/gWolfosDamagedAnim",
        "__OTR__objects/object_wf/gWolfosNormalEyeHalfTex",
        "__OTR__objects/object_wf/gWolfosNormalEyeNarrowTex",
        "__OTR__objects/object_wf/gWolfosNormalEyeOpenTex",
        "__OTR__objects/object_wf/gWolfosNormalSkel",
        "__OTR__objects/object_wf/gWolfosRearingUpFallingOverAnim",
        "__OTR__objects/object_wf/gWolfosRunningAnim",
        "__OTR__objects/object_wf/gWolfosSidesteppingAnim",
        "__OTR__objects/object_wf/gWolfosSlashingAnim",
        "__OTR__objects/object_wf/gWolfosWaitingAnim",
        "__OTR__objects/object_wf/gWolfosWhiteEyeHalfTex",
        "__OTR__objects/object_wf/gWolfosWhiteEyeNarrowTex",
        "__OTR__objects/object_wf/gWolfosWhiteEyeOpenTex",
        "__OTR__objects/object_wf/gWolfosWhiteSkel",
    };

    static constexpr const char* octorokAssets[]{
        "__OTR__objects/object_okuta/gOctorokAppearAnim",
        "__OTR__objects/object_okuta/gOctorokDieAnim",
        "__OTR__objects/object_okuta/gOctorokFloatAnim",
        "__OTR__objects/object_okuta/gOctorokHideAnim",
        "__OTR__objects/object_okuta/gOctorokHitAnim",
        "__OTR__objects/object_okuta/gOctorokProjectileDL",
        "__OTR__objects/object_okuta/gOctorokShootAnim",
        "__OTR__objects/object_okuta/gOctorokSkel",
    };

    static constexpr SupplementalObjectBank waterBanks[]{
        {OBJECT_NY, spikeAssets},
        {OBJECT_SB, shellBladeAssets},
    };
    static constexpr SupplementalObjectBank rootedBanks[]{{OBJECT_DEKUBABA, babaAssets}};
    static constexpr SignedEnemyBankScope scopes[]{
        {SCENE_WATER_TEMPLE, false, true, 1u << 2, waterBanks},
        {SCENE_DEKU_TREE, std::nullopt, false, (1u << 0) | (1u << 1), rootedBanks},
    };
    const bool mq = ResourceMgr_IsSceneMasterQuest(play->sceneNum);
    const bool adult = LINK_IS_ADULT != 0;
    const auto scope = std::ranges::find_if(scopes, [&](const auto& candidate) {
        return candidate.scene == play->sceneNum && candidate.adult == adult &&
               (!candidate.masterQuest || *candidate.masterQuest == mq) && (candidate.layerMask & (1u << layer));
    });
    if (play->sceneNum == SCENE_INSIDE_GANONS_CASTLE && config.enemyRulesVersion >= NEW_GAME_HYBRID_ENEMY_RULES_V54 &&
        adult && mq && layer == 2 && HasStockEligibilityCollision(play, true)) {
        const SupplementalObjectBank bank{OBJECT_FIREFLY, PerchingKeeseAssets()};
        ReserveSupplementalObjectBanks(play, layer, std::span{&bank, 1u}, true);
    }

    if (config.enemyRulesVersion >= NEW_GAME_HYBRID_ENEMY_RULES_V55 && play->sceneNum == SCENE_ICE_CAVERN &&
        adult && mq && layer == 2 && HasStockEligibilityCollision(play, true) &&
        IsBaseGameResource("scenes/mq/ice_doukutu_scene/ice_doukutu_sceneCollisionHeader_00F668")) {
        const SupplementalObjectBank bank{OBJECT_WF, wolfosAssets};
        ReserveSupplementalObjectBanks(play, layer, std::span{&bank, 1u}, true);
    }

    if (config.enemyRulesVersion >= NEW_GAME_HYBRID_ENEMY_RULES_V55 && play->sceneNum == SCENE_ZORAS_FOUNTAIN &&
        adult && mq && layer == 2 && HasStockEligibilityCollision(play, true) &&
        IsBaseGameResource("scenes/shared/spot08_scene/spot08_sceneCollisionHeader_002CE0")) {
        const SupplementalObjectBank bank{OBJECT_OKUTA, octorokAssets};
        ReserveSupplementalObjectBanks(play, layer, std::span{&bank, 1u}, true);
    }
    if (scope != std::end(scopes) && HasStockEligibilityCollision(play, mq)) {
        ReserveSupplementalObjectBanks(play, layer, scope->banks, true);
    }
}

static void PrepareKokiriScrubBank(PlayState* play) {
    const auto& config = gSaveContext.ship.newGameConfig;
    const auto layer = gSaveContext.sceneLayer;
    const bool deku = config.enemyRulesVersion >= NEW_GAME_HYBRID_ENEMY_RULES_V44 &&
                      play->sceneNum == SCENE_DEKU_TREE && layer <= 1 && LINK_IS_CHILD &&
                      IS_LOCAL_WORLD_SHUFFLE && gSaveContext.gameMode == 0 &&
                      ResourceMgr_IsSceneMasterQuest(play->sceneNum) && !NewGameConfig_LakeDiagnostic() &&
                      !ResourceMgr_IsAltAssetsEnabled() &&
                      !CVarGetInteger(CVAR_ENHANCEMENT("RandomizedEnemySizes"), 0) &&
                      !NewGameConfig_Validate(&config, gSaveContext.ship.quest.id) &&
                      HasStockEligibilityCollision(play, true);
    if ((!KokiriScrubEnabled(play) && !deku) || play->roomCtx.prevRoom.num >= 0) return;
    const bool forestHD = !deku && ResourceMgr_IsAltAssetsEnabled();
    if (!deku) {
        const auto donor = std::dynamic_pointer_cast<SOH::Scene>(
            ResourceMgr_GetResourceByNameHandlingMQ("scenes/shared/spot05_scene/spot05_room_0"));
        if (!donor || !LocalEnemyShuffle::HasResolvedAuthoredVariant(*donor, layer, {ACTOR_EN_DEKUNUTS, -256}) ||
            ((layer != 0 || forestHD) && (!donor->GetInitData() || !IsBaseGameResource(donor->GetInitData()->Path)))) {
            return;
        }
    }
    const SupplementalObjectBank request[] = {{OBJECT_DEKUNUTS, NativeDekuScrubAssets()}};
    ReserveSupplementalObjectBanks(play, layer, request, deku || layer != 0 || forestHD, forestHD);
}

static std::span<const char* const> TektiteAssets() {
    static constexpr const char* assets[] = {
        object_tite_Anim_0001D4,
        object_tite_Anim_0004F8,
        object_tite_Anim_00069C,
        object_tite_Anim_00083C,
        object_tite_Anim_000A14,
        object_tite_Anim_000C70,
        object_tite_Anim_000F50,
        object_tite_Anim_0012E4,
        object_tite_Blob_0012F4,
        object_tite_Tex_001300,
        object_tite_Tex_001700,
        object_tite_Tex_001900,
        object_tite_Tex_001A00,
        object_tite_Tex_001A80,
        object_tite_Tex_001B00,
        object_tite_Tex_001F00,
        object_tite_Tex_002100,
        object_tite_DL_002FF0,
        object_tite_DL_003160,
        object_tite_DL_003290,
        object_tite_DL_003330,
        object_tite_DL_003460,
        object_tite_DL_003500,
        object_tite_DL_003630,
        object_tite_DL_0036D0,
        object_tite_DL_003800,
        object_tite_Skel_003A20,
    };
    return assets;
}

static void PrepareCraterTektiteBank(PlayState* play) {
    if (!CraterTektiteEnabled(play) || play->roomCtx.prevRoom.num >= 0 || play->numRooms != 2 || !play->roomList) return;

    const auto donor = std::dynamic_pointer_cast<SOH::Scene>(ResourceMgr_GetResourceByNameHandlingMQ(
        "scenes/shared/spot16_scene/spot16_room_0"));
    if (!donor || !LocalEnemyShuffle::HasResolvedAuthoredVariant(*donor, 2, {ACTOR_EN_TITE, -1})) return;

    // Preflight every named resource in the stock Tektite object before making its bank selectable.
    const SupplementalObjectBank request[] = {{OBJECT_TITE, TektiteAssets()}};
    const bool requireStockAssets =
        gSaveContext.ship.newGameConfig.enemyRulesVersion >= NEW_GAME_HYBRID_ENEMY_RULES_V39;
    if (Object_GetIndex(&play->objectCtx, OBJECT_TITE) < 0 &&
        ReserveSupplementalObjectBanks(play, 2, request, requireStockAssets)) {
        SOH_ENCOUNTER_TRACE("H5B Crater reserved Tektite bank at scene slot {}", Object_GetIndex(&play->objectCtx, OBJECT_TITE));
    }
}
static void PrepareRiverTektiteBank(PlayState* play) {
    if (gSaveContext.ship.newGameConfig.enemyRulesVersion < NEW_GAME_HYBRID_ENEMY_RULES_V46 ||
        !OverworldBankExpansionEnabled(play, SCENE_ZORAS_RIVER)) return;
    const auto donor = std::dynamic_pointer_cast<SOH::Scene>(
        ResourceMgr_GetResourceByNameHandlingMQ(fountainTektiteDonor.resource));
    const auto layer = gSaveContext.sceneLayer;
    if (!donor || !donor->GetInitData() || !IsBaseGameResource(donor->GetInitData()->Path) ||
        !LocalEnemyShuffle::HasResolvedAuthoredVariant(*donor, layer, {ACTOR_EN_TITE, -2})) return;
    const SupplementalObjectBank bank{OBJECT_TITE, TektiteAssets()};
    ReserveSupplementalObjectBanks(play, layer, std::span{&bank, 1u}, true);
}

// Apply a scene-owned reservation only to authenticated stock aquatic setups.
static void PrepareRules64AquaticBanks(PlayState* play) {
    using namespace LocalEnemyShuffle;
    const auto& config = gSaveContext.ship.newGameConfig;
    const u32 layer = gSaveContext.sceneLayer;
    const bool mq = ResourceMgr_IsSceneMasterQuest(play->sceneNum);
    if (config.enemyRulesVersion < NEW_GAME_HYBRID_ENEMY_RULES_V64 || config.enemyRulesVersion > NEW_GAME_HYBRID_ENEMY_RULES_CURRENT ||
        (play->sceneNum != SCENE_LAKE_HYLIA && play->sceneNum != SCENE_ZORAS_RIVER) ||
        !OverworldBankExpansionEnabled(play, play->sceneNum) ||
        play->numRooms != 1 || play->roomCtx.curRoom.num != 0 ||
        (play->sceneNum == SCENE_LAKE_HYLIA && !Flags_GetEventChkInf(EVENTCHKINF_RAISED_LAKE_HYLIA_WATER)) ||
        (!NewGameConfig_HasMixedLayout(&gSaveContext.ship.newGameConfig) &&
        mq != (gSaveContext.ship.localWorldShuffle.masterQuest != 0))) return;
    auto* room = static_cast<SOH::Scene*>(play->roomCtx.roomToLoad);
    if (!room || !room->GetInitData() || !IsBaseGameResource(room->GetInitData()->Path)) return;
    const auto match = std::ranges::find_if(rules64Rooms, [&](const FlexibleRoom& rule) {
        return rule.scene == play->sceneNum && rule.masterQuest == mq && rule.setupLayer == layer &&
               rule.root == room->GetInitData()->Path;
    });
    if (match == std::end(rules64Rooms) || match->candidates.empty()) return;
    const auto pool = SnapshotResolvedRoom(*room, play->sceneNum, 0, mq, layer);
    const auto expectedHeader = match->alternateHeader.empty() ? match->root : match->alternateHeader;
    if (!pool || pool->key.actorCommand != match->command || pool->slots.size() != match->count ||
        (pool->key.headerResource != expectedHeader && pool->key.headerResource != match->equivalentHeader) ||
        !IsBaseGameResource(pool->key.headerResource) || OrderedActorFingerprint(*pool) != match->fingerprint) return;
    const s16 targetBank = play->sceneNum == SCENE_LAKE_HYLIA ? OBJECT_OKUTA : OBJECT_TITE;
    const auto aquatic = std::ranges::find_if(match->candidates, [&](const FlexibleSlot& slot) {
        return slot.contract.targetBank == targetBank && slot.regionalDonor.has_value();
    });
    if (aquatic == match->candidates.end()) return;
    const auto& candidate = *aquatic;
    if (!candidate.regionalDonor) return;
    const auto& donor = *candidate.regionalDonor;
    const auto resource = std::dynamic_pointer_cast<SOH::Scene>(
        ResourceMgr_GetResourceByNameHandlingMQ(donor.resource));
    if (!resource || !resource->GetInitData() || !IsBaseGameResource(resource->GetInitData()->Path) ||
        !HasResolvedAuthoredVariant(*resource, donor.setupLayer.value_or(layer), candidate.contract.target)) return;
    static constexpr const char* octorokAssets[] = {
        "__OTR__objects/object_okuta/gOctorokAppearAnim", "__OTR__objects/object_okuta/gOctorokDieAnim",
        "__OTR__objects/object_okuta/gOctorokFloatAnim", "__OTR__objects/object_okuta/gOctorokHideAnim",
        "__OTR__objects/object_okuta/gOctorokHitAnim", "__OTR__objects/object_okuta/gOctorokProjectileDL",
        "__OTR__objects/object_okuta/gOctorokShootAnim", "__OTR__objects/object_okuta/gOctorokSkel",
    };
    const SupplementalObjectBank bank{candidate.contract.targetBank,
        play->sceneNum == SCENE_LAKE_HYLIA ? std::span<const char* const>{octorokAssets} : TektiteAssets()};
    if (ReserveSupplementalObjectBanks(play, layer, std::span{&bank, 1u}, true)) {
        SOH_ENCOUNTER_TRACE("Rules 64 scene {} aquatic bank {} index {}", play->sceneNum, bank.objectId,
                    Object_GetIndex(&play->objectCtx, bank.objectId));
    }
}

static void PrepareRules65RegionalBank(PlayState* play) {
    using namespace LocalEnemyShuffle;
    const auto& config = gSaveContext.ship.newGameConfig;
    const u32 layer = gSaveContext.sceneLayer;
    if (config.enemyRulesVersion < NEW_GAME_HYBRID_ENEMY_RULES_V65 || config.enemyRulesVersion > NEW_GAME_HYBRID_ENEMY_RULES_CURRENT || layer > 3 ||
        (LINK_IS_ADULT != 0) != (layer >= 2) || !IS_LOCAL_WORLD_SHUFFLE || gSaveContext.gameMode != 0 ||
        NewGameConfig_LakeDiagnostic() ||
        (config.enemyRulesVersion >= NEW_GAME_HYBRID_ENEMY_RULES_V67 ? Rules67TextureOverridesConflict(play->sceneNum) :
         config.enemyRulesVersion == NEW_GAME_HYBRID_ENEMY_RULES_V66 ? Rules66AltAssetsConflict(play->sceneNum) :
                                                                     ResourceMgr_IsAltAssetsEnabled()) ||
        CVarGetInteger(CVAR_ENHANCEMENT("RandomizedEnemySizes"), 0) ||
        NewGameConfig_Validate(&config, gSaveContext.ship.quest.id) ||
        play->numRooms != 1 || play->roomCtx.curRoom.num != 0) return;

    const bool mq = ResourceMgr_IsSceneMasterQuest(play->sceneNum);
    if ((!NewGameConfig_HasMixedLayout(&gSaveContext.ship.newGameConfig) &&
        mq != (gSaveContext.ship.localWorldShuffle.masterQuest != 0))) return;
    auto* room = static_cast<SOH::Scene*>(play->roomCtx.roomToLoad);
    if (!room || !room->GetInitData()) return;
    const auto match = std::ranges::find_if(rules65Rooms, [&](const FlexibleRoom& rule) {
        return rule.scene == play->sceneNum && rule.masterQuest == mq && rule.setupLayer == layer &&
               rule.root == room->GetInitData()->Path;
    });
    if (match == std::end(rules65Rooms) || !HasStockEligibilityCollision(play, mq) ||
        !IsBaseGameResource(room->GetInitData()->Path)) return;

    const auto pool = SnapshotResolvedRoom(*room, play->sceneNum, 0, mq, layer);
    if (!pool || pool->key.actorCommand != match->command || pool->slots.size() != match->count ||
        (pool->key.headerResource != match->alternateHeader && pool->key.headerResource != match->equivalentHeader) ||
        !IsBaseGameResource(pool->key.headerResource) ||
        OrderedActorFingerprint(*pool) != match->fingerprint) return;

    const auto rooms = config.enemyRulesVersion >= NEW_GAME_HYBRID_ENEMY_RULES_V70
        ? std::span<const FlexibleRoom>{rules70RegionalRooms}
        : config.enemyRulesVersion >= NEW_GAME_HYBRID_ENEMY_RULES_V69
        ? std::span<const FlexibleRoom>{rules69RegionalRooms}
        : config.enemyRulesVersion >= NEW_GAME_HYBRID_ENEMY_RULES_V66
        ? std::span<const FlexibleRoom>{rules66Rooms} : std::span<const FlexibleRoom>{rules65Rooms};
    const auto active = std::ranges::find_if(rooms, [&](const FlexibleRoom& rule) {
        return rule.scene == match->scene && rule.masterQuest == mq && rule.setupLayer == layer;
    });
    if (active == rooms.end()) return;

    std::array<bool, OBJECT_ID_MAX> reserved{};
    for (const auto& slot : active->candidates) {
        const auto target = slot.contract.targetBank;
        if (target <= 0 || target >= static_cast<s16>(reserved.size()) || reserved[target]) continue;
        reserved[target] = true;
        if (play->sceneNum == SCENE_LON_LON_RANCH && target == OBJECT_WF &&
            TypedTextureOverridesConflict({"alt/objects/object_wf/*"})) continue;
        const auto assets = NativeRegionalAssets(play->sceneNum, slot);
        if (assets.empty()) continue;
        const SupplementalObjectBank bank{target, assets};
        if (ReserveSupplementalObjectBanks(play, layer, std::span{&bank, 1u}, true,
                                           config.enemyRulesVersion >= NEW_GAME_HYBRID_ENEMY_RULES_V67)) {
            SOH_ENCOUNTER_TRACE("Rules {} scene {} regional bank {} index {}", config.enemyRulesVersion,
                        play->sceneNum, target, Object_GetIndex(&play->objectCtx, target));
        }
    }
}

static constexpr SupplementalObjectBank territoryBanks[] {
    {OBJECT_REEBA, fieldTerritoryREEBAAssets},
    {OBJECT_DODOJR, fieldTerritoryDODOJRAssets},
    {OBJECT_POH, fieldTerritoryPOHAssets},
    {OBJECT_WF, fieldTerritoryWFAssets},
};

struct RareTerritoryBank {
    FieldEnemyTerritories::RareEnemy variant;
    SupplementalObjectBank bank;
    const char* textureScope;
};

static constexpr RareTerritoryBank rareTerritoryBanks[]{
    {FieldEnemyTerritories::RareEnemy::Dodongo, {OBJECT_DODONGO, fieldRareDODONGOAssets},
     "alt/objects/object_dodongo/*"},
    {FieldEnemyTerritories::RareEnemy::Stalfos, {OBJECT_SK2, fieldRareSK2Assets}, "alt/objects/object_sk2/*"},
    {FieldEnemyTerritories::RareEnemy::SkullKid, {OBJECT_SKJ, fieldRareSKJAssets}, "alt/objects/object_skj/*"},
    {FieldEnemyTerritories::RareEnemy::IceKeese, {OBJECT_FIREFLY, fieldRareFIREFLYAssets}, "alt/objects/object_firefly/*"},
};

// Runtime-qualified rare encounter variants. Disabled entries keep their rare bucket and fall back to Stalchild.
static constexpr std::array<bool, 6> qualifiedFieldRare70{true, false, true, false, true, true};
static constexpr std::array<bool, 6> qualifiedFieldRare71{true, true, true, false, true, true};
static constexpr std::array<bool, 6> qualifiedFieldRare77{true, true, true, true, true, true};

static constexpr const char* fieldBubbleAssets[]{object_Bb_Skel_001A30, object_Bb_Anim_000444,
                                                 object_Bb_Anim_000184};
static constexpr const char* fieldLizardAssets[]{
    gZfLizalfosSkel, gZfDinolfosSkel, gZfWalkingAnim, gZfLandingAnim, gZfJumpingAnim, gZfSlashAnim,
    gZfCryingAnim, gZfHopCrouchingAnim, gZfHopLeapingAnim, gZfHopLandingAnim, gZfSheathingSwordAnim,
    gZfDrawingSwordAnim, gZfDyingAnim, gZfKnockedBackAnim, gZfSidesteppingAnim,
};
static constexpr const char* fieldAssassinAssets[]{
    gGerudoRedSkel, gGerudoRedNeutralAnim, gGerudoRedJumpAnim, gGerudoRedWalkAnim, gGerudoRedSlashAnim,
    gGerudoRedBlockAnim, gGerudoRedFlipAnim, gGerudoRedDamageAnim, gGerudoRedDefeatAnim, gGerudoRedSidestepAnim,
    gGerudoRedSpinAttackAnim, gGerudoRedEyeOpenTex, gGerudoRedEyeHalfTex, gGerudoRedEyeShutTex,
};
static constexpr const char* fieldKnuckleAssets[]{
    gIronKnuckleSkel, gIronKnuckleNabooruSummonAxeAnim, gIronKnuckleStandUpAnim, gIronKnuckleWalkAnim,
    gIronKnuckleRunAnim, gIronKnuckleVerticalAttackAnim, gIronKnuckleHorizontalAttackAnim, gIronKnuckleAxeStuckAnim,
    gIronKnuckleRecoverFromVerticalAttackAnim, gIronKnuckleRecoverFromHorizontalAttackAnim, gIronKnuckleBlockAnim,
    gIronKnuckleFrontHitAnim, gIronKnuckleBackHitAnim, gIronKnuckleDeathAnim,
};
static constexpr const char* fieldDarkLinkAssets[]{gDarkLinkSkel};

static bool FieldRareVariantQualified(unsigned index) {
    const auto rules = gSaveContext.ship.newGameConfig.enemyRulesVersion;
    if (rules >= NEW_GAME_HYBRID_ENEMY_RULES_V77) return qualifiedFieldRare77[index];
    return (rules == NEW_GAME_HYBRID_ENEMY_RULES_V70 ? qualifiedFieldRare70 : qualifiedFieldRare71)[index];
}

static bool UsesFieldTerritories() {
    const auto rules = gSaveContext.ship.newGameConfig.enemyRulesVersion;
    return rules >= NEW_GAME_HYBRID_ENEMY_RULES_V67 && rules <= NEW_GAME_HYBRID_ENEMY_RULES_CURRENT;
}

static bool Rules66FieldSpawnerScene(PlayState* play) {
    const auto& config = gSaveContext.ship.newGameConfig;
    return (config.enemyRulesVersion == NEW_GAME_HYBRID_ENEMY_RULES_V66 || UsesFieldTerritories()) &&
           play->sceneNum == SCENE_HYRULE_FIELD && play->roomCtx.curRoom.num == 0 &&
           !LINK_IS_ADULT && gSaveContext.gameMode == 0 && gSaveContext.sceneLayer <= 1 &&
           IS_LOCAL_WORLD_SHUFFLE && !NewGameConfig_LakeDiagnostic() &&
           !CVarGetInteger(CVAR_ENHANCEMENT("RandomizedEnemies"), 0);
}

static bool Rules78AdultFieldScene(PlayState* play) {
    const auto& config = gSaveContext.ship.newGameConfig;
    return NEW_GAME_USES_FIELD_POPULATION(config.enemyRulesVersion) &&
           play->sceneNum == SCENE_HYRULE_FIELD && play->roomCtx.curRoom.num == 0 &&
           LINK_IS_ADULT && gSaveContext.gameMode == 0 &&
           (gSaveContext.sceneLayer == SCENE_LAYER_ADULT_DAY || gSaveContext.sceneLayer == SCENE_LAYER_ADULT_NIGHT) &&
           IS_LOCAL_WORLD_SHUFFLE && !NewGameConfig_LakeDiagnostic() &&
           !CVarGetInteger(CVAR_ENHANCEMENT("RandomizedEnemies"), 0);
}

static bool FieldSceneBankReserved(PlayState* play, s16 bank) {
    const auto index = Object_GetIndex(&play->objectCtx, bank);
    return index >= 0 && index < play->objectCtx.unk_09;
}

static bool Rules66FieldSpawnerRoomIsStock(PlayState* play) {
    using namespace LocalEnemyShuffle;
    const auto& config = gSaveContext.ship.newGameConfig;
    const bool adult = Rules78AdultFieldScene(play);
    if ((!adult && !Rules66FieldSpawnerScene(play)) || play->numRooms != 1 ||
        (UsesFieldTerritories() ? Rules67TextureOverridesConflict(play->sceneNum) : Rules66AltAssetsConflict(play->sceneNum)) ||
        NewGameConfig_Validate(&config, gSaveContext.ship.quest.id)) return false;
    auto* room = static_cast<SOH::Scene*>(play->roomCtx.roomToLoad);
    if (!room || !room->GetInitData()) return false;
    const bool night = gSaveContext.sceneLayer == 1;
    const bool mq = ResourceMgr_IsSceneMasterQuest(play->sceneNum);
    if ((!NewGameConfig_HasMixedLayout(&gSaveContext.ship.newGameConfig) &&
        mq != (gSaveContext.ship.localWorldShuffle.masterQuest != 0)) || !HasStockEligibilityCollision(play, mq)) return false;
    const auto pool = SnapshotResolvedRoom(*room, play->sceneNum, 0, mq, gSaveContext.sceneLayer);
    if (adult) {
        return pool && pool->key.roomResource == "scenes/shared/spot00_scene/spot00_room_0" &&
               pool->key.headerResource == "scenes/shared/spot00_scene/spot00_room_0Set_000770" &&
               pool->key.actorCommand == 7 && pool->slots.size() == 72 &&
               IsBaseGameResource(pool->key.roomResource) && IsBaseGameResource(pool->key.headerResource) &&
               OrderedActorFingerprint(*pool) == UINT64_C(0x8243093e6d260cd1);
    }
    if (!pool || pool->key.roomResource != "scenes/shared/spot00_scene/spot00_room_0" ||
        pool->key.headerResource != (night ? "scenes/shared/spot00_scene/spot00_room_0Set_000C50" :
                                             "scenes/shared/spot00_scene/spot00_room_0") ||
        pool->key.actorCommand != (night ? 7u : 8u) || pool->slots.size() != (night ? 71u : 73u) ||
        !IsBaseGameResource(pool->key.roomResource) || !IsBaseGameResource(pool->key.headerResource) ||
        OrderedActorFingerprint(*pool) != (night ? UINT64_C(0x72d699344aa3480c) : UINT64_C(0xeb5b7fbcbb73c75b))) return false;
    return true;
}

static bool WideFieldFootprint(PlayState* play, const LocalEnemyShuffle::OriginalSpawn& spawn, s16 radius);

#ifdef MO_FIELD_MINIBOSS_DIAGNOSTIC
static int FieldMinibossFixture() {
    return CVarGetInteger("gDeveloperTools.FieldMinibossFixture", 0);
}

#endif

static s16 SelectFieldMiniboss(PlayState* play, bool gohma,
                              const LocalEnemyShuffle::OriginalSpawn& spawn, s16* params) {
    if (!FieldSceneBankReserved(play, gohma ? OBJECT_GOMA : OBJECT_GND) ||
        (!gohma && !FieldSceneBankReserved(play, OBJECT_FHG)) ||
        !WideFieldFootprint(play, spawn, 180)) return -1;
    for (auto* actor = play->actorCtx.actorLists[ACTORCAT_BOSS].head; actor; actor = actor->next) {
        if (MoFieldMiniboss_IsActive(actor)) return -1;
    }
    *params = MO_FIELD_MINIBOSS_PARAMS;
    return gohma ? ACTOR_BOSS_GOMA : ACTOR_BOSS_GANONDROF;
}

static void ReserveFieldMinibossBanks(PlayState* play, bool gohma, bool phantom) {
    if (gohma && !TypedTextureOverridesConflict({"alt/objects/object_goma/*"})) {
        const SupplementalObjectBank banks[]{{OBJECT_GOMA, fieldMinibossGOMAAssets}};
        ReserveSupplementalObjectBanks(play, gSaveContext.sceneLayer, banks, true, true);
    }
    if (phantom && !TypedTextureOverridesConflict({"alt/objects/object_gnd/*", "alt/objects/object_fhg/*"})) {
        const SupplementalObjectBank banks[]{
            {OBJECT_GND, fieldMinibossGNDAssets}, {OBJECT_FHG, fieldMinibossFHGAssets},
        };
        ReserveSupplementalObjectBanks(play, gSaveContext.sceneLayer, banks, true, true);
    }
}

static void PrepareRules66SpawnerBanks(PlayState* play) {
    if (!Rules66FieldSpawnerRoomIsStock(play)) return;
    if (Rules78AdultFieldScene(play)) {
#ifdef MO_FIELD_MINIBOSS_DIAGNOSTIC
        ReserveFieldMinibossBanks(play, FieldMinibossFixture() == 1, FieldMinibossFixture() == 2);
#endif
        const SupplementalObjectBank banks[]{
            {OBJECT_SK2, fieldRareSK2Assets}, {OBJECT_BB, fieldBubbleAssets}, {OBJECT_ZF, fieldLizardAssets},
            {OBJECT_GELDB, fieldAssassinAssets}, {OBJECT_IK, fieldKnuckleAssets}, {OBJECT_TORCH2, fieldDarkLinkAssets},
        };
        const char* const scopes[]{"alt/objects/object_sk2/*", "alt/objects/object_Bb/*", "alt/objects/object_zf/*",
                                  "alt/objects/object_geldb/*", "alt/objects/object_ik/*", "alt/objects/object_torch2/*"};
        for (size_t i = 0; i < std::size(banks); i++) {
            if (!TypedTextureOverridesConflict({scopes[i]})) {
                ReserveSupplementalObjectBanks(play, gSaveContext.sceneLayer, std::span{&banks[i], 1u}, true, true);
            }
        }
        if (gSaveContext.ship.newGameConfig.enemyRulesVersion >= NEW_GAME_HYBRID_ENEMY_RULES_V89) {
            ReserveFieldMinibossBanks(play, true, true);
        }
        return;
    }
    if (UsesFieldTerritories()) {
        for (const auto& bank : territoryBanks) {
            if (ReserveSupplementalObjectBanks(play, gSaveContext.sceneLayer, std::span{&bank, 1u}, true, true)) {
                SOH_ENCOUNTER_TRACE("Rules {} territory bank {} index {}", gSaveContext.ship.newGameConfig.enemyRulesVersion, bank.objectId,
                            Object_GetIndex(&play->objectCtx, bank.objectId));
            }
        }
        if (gSaveContext.ship.newGameConfig.enemyRulesVersion >= NEW_GAME_HYBRID_ENEMY_RULES_V70) {
            for (const auto& rareBank : rareTerritoryBanks) {
                if (rareBank.variant == FieldEnemyTerritories::RareEnemy::Dodongo &&
                    NEW_GAME_USES_FIELD_POPULATION(gSaveContext.ship.newGameConfig.enemyRulesVersion)) {
                    if (!TypedTextureOverridesConflict({"alt/objects/object_zf/*"})) {
                        const SupplementalObjectBank bank{OBJECT_ZF, fieldLizardAssets};
                        ReserveSupplementalObjectBanks(play, gSaveContext.sceneLayer, std::span{&bank, 1u}, true, true);
                    }
                    continue;
                }
                if (!FieldRareVariantQualified(static_cast<unsigned>(rareBank.variant)) ||
                    TypedTextureOverridesConflict({rareBank.textureScope})) continue;
                const auto& bank = rareBank.bank;
                if (ReserveSupplementalObjectBanks(play, gSaveContext.sceneLayer, std::span{&bank, 1u}, true, true)) {
                    SOH_ENCOUNTER_TRACE("Rules 70 rare Field bank {} index {}", bank.objectId,
                                Object_GetIndex(&play->objectCtx, bank.objectId));
                }
            }
        }
        return;
    }
    const SupplementalObjectBank banks[]{{OBJECT_TITE, TektiteAssets()}, {OBJECT_FIREFLY, PerchingKeeseAssets()}};
    if (ReserveSupplementalObjectBanks(play, gSaveContext.sceneLayer, banks, true)) {
        SOH_ENCOUNTER_TRACE("Rules 66 Field spawner banks Keese={} Tektite={}",
                    Object_GetIndex(&play->objectCtx, OBJECT_FIREFLY), Object_GetIndex(&play->objectCtx, OBJECT_TITE));
    }
}

extern "C" s32 H21Stalchild_Enabled(PlayState* play, const Actor* spawner) {
    return Rules66FieldSpawnerScene(play) && spawner->room == 0 && spawner->params == 4260 &&
           GetActorListIndex(spawner) == (gSaveContext.sceneLayer == 1 ? 11 : 15) &&
           spawner->home.pos.x == 116 && spawner->home.pos.y == 192 && spawner->home.pos.z == 6206 &&
           (UsesFieldTerritories()
                ? std::ranges::any_of(territoryBanks, [&](const auto& bank) {
                    return FieldSceneBankReserved(play, bank.objectId);
                  })
                : (FieldSceneBankReserved(play, OBJECT_TITE) || FieldSceneBankReserved(play, OBJECT_FIREFLY)));
}

static bool NativeLeeverFootprint(PlayState* play, const LocalEnemyShuffle::SpawnPosition& point) {
    for (const float dx : {-40.0f, 0.0f, 40.0f}) {
        for (const float dz : {-40.0f, 0.0f, 40.0f}) {
            Vec3f sample{point[0] + dx, point[1] + 24.0f, point[2] + dz};
            CollisionPoly* polygon = nullptr;
            s32 bg = -1;
            const auto floor = BgCheck_EntityRaycastFloor4(&play->colCtx, &polygon, &bg, nullptr, &sample);
            if (!polygon || bg != BGCHECK_SCENE || std::abs(floor - point[1]) > 8.0f ||
                SurfaceType_GetSceneExitIndex(&play->colCtx, polygon, bg) ||
                SurfaceType_IsWallDamage(&play->colCtx, polygon, bg)) return false;
            const auto type = SurfaceType_GetFloorType(&play->colCtx, polygon, bg);
            if (type != FLOOR_TYPE_4 && type != FLOOR_TYPE_7) return false;
        }
    }
    return true;
}

// The stock Field signature is required before this contract can be selected.
extern "C" s32 FieldLeever_CanBurrow(PlayState* play, const Vec3f* position, CollisionPoly* polygon, s32 bg,
                                     f32 floor) {
    if (!polygon || bg != BGCHECK_SCENE || !std::isfinite(floor) ||
        COLPOLY_GET_NORMAL(polygon->normal.y) < 0.96f ||
        SurfaceType_GetFloorType(&play->colCtx, polygon, bg) != FLOOR_TYPE_0 ||
        SurfaceType_GetSceneExitIndex(&play->colCtx, polygon, bg) ||
        SurfaceType_IsWallDamage(&play->colCtx, polygon, bg)) return false;
    const auto sound = SurfaceType_GetSfx(&play->colCtx, polygon, bg);
    if (sound != NA_SE_PL_WALK_GRASS - SFX_FLAG && sound != NA_SE_PL_WALK_DIRT - SFX_FLAG &&
        sound != NA_SE_PL_WALK_GROUND - SFX_FLAG && sound != NA_SE_PL_WALK_SAND - SFX_FLAG) return false;
    f32 waterY = 0;
    WaterBox* water = nullptr;
    return !play->colCtx.colHeader->waterBoxes ||
           !WaterBox_GetSurfaceImpl(play, &play->colCtx, position->x, position->z, &waterY, &water) ||
           waterY < floor;
}

static bool FieldLeeverFootprint(PlayState* play, const LocalEnemyShuffle::OriginalSpawn& spawn) {
    const auto& p = spawn.position;
    for (const float dx : {-40.0f, 0.0f, 40.0f}) {
        for (const float dz : {-40.0f, 0.0f, 40.0f}) {
            Vec3f sample{p[0] + dx, p[1] + 24.0f, p[2] + dz};
            CollisionPoly* polygon = nullptr;
            s32 bg = -1;
            const auto floor = BgCheck_EntityRaycastFloor4(&play->colCtx, &polygon, &bg, nullptr, &sample);
            if (std::abs(floor - p[1]) > 8.0f || !FieldLeever_CanBurrow(play, &sample, polygon, bg, floor)) return false;
        }
    }
    return HasRootedCombatFootprint(play, spawn);
}

static bool WideFieldFootprint(PlayState* play, const LocalEnemyShuffle::OriginalSpawn& spawn, s16 radius) {
    if (!MatchesSpawnProfile(play, spawn, SpawnProfile::LandHopper)) return false;
    for (const auto offset : std::array<std::array<s16, 2>, 4>{{{radius, 0}, {-radius, 0}, {0, radius}, {0, -radius}}}) {
        auto edge = spawn;
        edge.position[0] += offset[0];
        edge.position[2] += offset[1];
        if (!MatchesSpawnProfile(play, edge, SpawnProfile::LandHopper)) return false;
    }
    return true;
}

extern "C" s32 FieldPopulation78_Enabled(PlayState* play, const Actor* spawner) {
    if (!NEW_GAME_USES_FIELD_POPULATION(gSaveContext.ship.newGameConfig.enemyRulesVersion)) return false;
    if (spawner->params == NEW_GAME_FIELD_ADULT_SPAWNER_PARAMS) return Rules78AdultFieldScene(play);
    return H21Stalchild_Enabled(play, spawner);
}

static s16 SelectAdultFieldRare(PlayState* play, FieldEnemyTerritories::RareEnemy location,
                               const LocalEnemyShuffle::OriginalSpawn& spawn, s16* params, bool twilight) {
    using namespace FieldEnemyTerritories;
    const bool revisedRoster = gSaveContext.ship.newGameConfig.enemyRulesVersion >= NEW_GAME_HYBRID_ENEMY_RULES_V89;
    const auto encounter = PickAdultRare(location, revisedRoster);
    s16 actor = -1;
    s16 bank = OBJECT_INVALID;
    switch (encounter) {
        case AdultRareEnemy::Assassin: actor = ACTOR_EN_GELDB; bank = OBJECT_GELDB; *params = 0; break;
        case AdultRareEnemy::Dinolfos: actor = ACTOR_EN_ZF; bank = OBJECT_ZF; *params = -2; break;
        case AdultRareEnemy::IronKnuckle: actor = ACTOR_EN_IK; bank = OBJECT_IK; *params = -255; break;
        case AdultRareEnemy::DarkLink: actor = ACTOR_EN_TORCH2; bank = OBJECT_TORCH2; *params = 0; break;
        case AdultRareEnemy::QueenGohma:
        case AdultRareEnemy::PhantomGanon:
            return revisedRoster && twilight
                ? SelectFieldMiniboss(play, encounter == AdultRareEnemy::QueenGohma, spawn, params)
                : -1;
    }
    return FieldSceneBankReserved(play, bank) && WideFieldFootprint(play, spawn, 135) ? actor : -1;
}

static bool Field78ApproachIsOpen(PlayState* play, Vec3f start, Vec3f target) {
    start.y += 45.0f;
    target.y += 45.0f;
    Vec3f contact{};
    CollisionPoly* polygon = nullptr;
    s32 bg = -1;
    return !BgCheck_EntityLineTest1(&play->colCtx, &start, &target, &contact, &polygon, true, true, true, true, &bg);
}

extern "C" s16 FieldPopulation78_Select(PlayState* play, Vec3f* position, s16* params, s16* bubbleFallback,
                                        u16* visited, u32 ordinal) {
    using namespace FieldEnemyTerritories;
    using namespace LocalEnemyShuffle;
    if (!play->colCtx.colHeader || !play->colCtx.lookupTbl) return -1;
    auto& player = GET_PLAYER(play)->actor;
    const auto nearEntrance = [](const Vec3f& point) {
        return std::ranges::any_of(entrances, [&](const auto& entrance) {
            return std::hypot(point.x - entrance.x, point.z - entrance.z) < 320.0f;
        });
    };
    const bool adult = LINK_IS_ADULT;
    const bool adultDay = adult && IS_DAY;
    if (nearEntrance(player.world.pos) || (!adultDay && !Rules66FieldSpawnerRoomIsStock(play))) return -1;
    if (adult && std::ranges::any_of(nativePoeMarkers, [&](const auto& marker) {
            return std::abs(player.world.pos.x - marker.x) < 180.0f &&
                   std::abs(player.world.pos.z - marker.z) < 180.0f;
        })) return -1;
    if (adultDay) {
        if (!FieldSceneBankReserved(play, OBJECT_SK2)) return -1;
        const auto* link = GET_PLAYER(play);
        auto approach = (link->stateFlags1 & PLAYER_STATE1_ON_HORSE) && link->rideActor
                            ? link->rideActor->world.pos
                            : player.world.pos;
        for (unsigned i = 0; i < adultDayAmbushes.size(); i++) {
            const auto [x, y, z] = adultDayAmbushes[i];
            Vec3f anchor{static_cast<float>(x), static_cast<float>(y), static_cast<float>(z)};
            const auto distance = Math_Vec3f_DistXZ(&anchor, &approach);
            if (distance > 680.0f) *visited &= ~(1u << i);
            if ((*visited & (1u << i)) || distance < adultDayAmbushEmergenceClearance ||
                distance > adultDayAmbushRadius || std::abs(approach.y - y) > 42.0f) continue;
            const OriginalSpawn spawn{ACTOR_EN_TEST, 2, {x, y, z}, {}};
            if (!Rules66FieldSpawnerRoomIsStock(play) || !WideFieldFootprint(play, spawn, 80) ||
                !Field78ApproachIsOpen(play, approach, anchor)) continue;
            *position = anchor;
            *params = 2;
            return ACTOR_EN_TEST;
        }
        return -1;
    }

    if (!adult && IS_NIGHT) return -1;
    const auto territory = Classify(static_cast<s16>(player.world.pos.x), static_cast<s16>(player.world.pos.z));
    if (!adult && territory != Territory::Desert && territory != Territory::Mountain) return -1;
    const bool desert = territory == Territory::Desert;
    const s16 id = adult ? ACTOR_EN_BB : desert ? ACTOR_EN_REEBA : ACTOR_EN_DODOJR;
    if (!FieldSceneBankReserved(play, adult ? OBJECT_BB : desert ? OBJECT_REEBA : OBJECT_DODOJR)) return -1;
    constexpr std::array<s16, 4> bubbles{0x01FD, -2, 0x04FC, -1};
    const auto& config = gSaveContext.ship.newGameConfig;
    const u32 seed = config.itemShuffle == NEW_GAME_CONFIG_OFF ? config.enemySeed : gSaveContext.ship.localWorldShuffle.seed;
    const bool mq = gSaveContext.ship.localWorldShuffle.masterQuest;
    const bool rare = adult && (config.enemyRulesVersion >= NEW_GAME_HYBRID_ENEMY_RULES_V83
        ? Roll(seed ^ 0xC82DF48Bu, mq, ordinal) >= 100 - RareChance(gSaveContext.dayTime)
        : IsAdultRareDraw(seed, mq, ordinal));
    for (const s16 offset : std::array<s16, 5>{0, 0x1800, -0x1800, 0x3000, -0x3000}) {
        const s16 yaw = player.shape.rot.y + offset;
        const float distance = adult ? 200.0f : 230.0f;
        Vec3f anchor{player.world.pos.x + distance * Math_SinS(yaw), player.floorHeight + 125.0f,
                     player.world.pos.z + distance * Math_CosS(yaw)};
        CollisionPoly* floor = nullptr;
        s32 bg = -1;
        anchor.y = BgCheck_EntityRaycastFloor4(&play->colCtx, &floor, &bg, nullptr, &anchor);
        const SpawnPosition ground{static_cast<s16>(std::lround(anchor.x)), static_cast<s16>(std::lround(anchor.y)),
                                   static_cast<s16>(std::lround(anchor.z))};
        if (!floor || bg != BGCHECK_SCENE || std::abs(anchor.y - player.floorHeight) > 42.0f ||
            Classify(ground[0], ground[2]) != territory) continue;
        if (nearEntrance(anchor) || !Field78ApproachIsOpen(play, player.world.pos, anchor)) continue;
        const OriginalSpawn spawn{id, 0, ground, {}};
        if (!adult && desert ? !FieldLeeverFootprint(play, spawn) : !WideFieldFootprint(play, spawn, adult ? 100 : 65))
            continue;
        *position = anchor;
        if (adult) {
            const auto region = ClosestEntrance(ground[0], ground[2]);
            *bubbleFallback = bubbles[static_cast<unsigned>(territory)];
            if (rare) {
                const s16 rareActor = SelectAdultFieldRare(play, region.rare, spawn, params, false);
                SOH_ENCOUNTER_TRACE("Rules 78 Adult Field rare anchor={} ordinal={} actor={}",
                            static_cast<unsigned>(region.rare), ordinal, rareActor);
                if (rareActor >= 0) return rareActor;
            }
            *params = *bubbleFallback;
            return id;
        }
        *params = desert ? NEW_GAME_FIELD_LEEVER_PARAMS : 0x6700;
        return id;
    }
    return -1;
}

extern "C" void FieldPopulation78_RecordAmbush(const Vec3f* position, u16* visited) {
    using namespace FieldEnemyTerritories;
    for (unsigned i = 0; i < adultDayAmbushes.size(); i++) {
        if (adultDayAmbushes[i].x == position->x && adultDayAmbushes[i].z == position->z) {
            *visited |= 1u << i;
            return;
        }
    }
}

static s16 SelectRareTerritoryEnemy(PlayState* play, u32 ordinal, FieldEnemyTerritories::RareEnemy rare,
                                   LocalEnemyShuffle::OriginalSpawn point, Vec3f* position, s16* params) {
    using namespace FieldEnemyTerritories;
    struct Contract { s16 id; s16 bank; s16 params; s16 radius; };
    constexpr std::array<Contract, 6> contracts{{
        {ACTOR_EN_REEBA, OBJECT_REEBA, NEW_GAME_FIELD_PURPLE_LEEVER_PARAMS, 0},
        {ACTOR_EN_DODONGO, OBJECT_DODONGO, NEW_GAME_FIELD_DODONGO_PARAMS, 95},
        {ACTOR_EN_TEST, OBJECT_SK2, 2, 80},
        {ACTOR_EN_SKJ, OBJECT_SKJ, NEW_GAME_FIELD_SKULL_KID_PARAMS, 120},
        {ACTOR_EN_WF, OBJECT_WF, static_cast<s16>(0xFF01), 70},
        {ACTOR_EN_FIREFLY, OBJECT_FIREFLY, 4, 0},
    }};
    const auto index = static_cast<unsigned>(rare);
    const bool mountainLizalfos = rare == RareEnemy::Dodongo &&
        NEW_GAME_USES_FIELD_POPULATION(gSaveContext.ship.newGameConfig.enemyRulesVersion);
    const auto contract = mountainLizalfos ? Contract{ACTOR_EN_ZF, OBJECT_ZF, -1, 95} : contracts[index];
    bool eligible = FieldRareVariantQualified(index) && FieldSceneBankReserved(play, contract.bank);
    if (eligible) {
        if (rare == RareEnemy::PurpleLeever) {
            eligible = FieldLeeverFootprint(play, point);
        } else if (rare == RareEnemy::IceKeese) {
            point.position[1] += 65;
            eligible = MatchesSpawnProfile(play, point, SpawnProfile::OpenKeeseFlight);
        } else {
            eligible = WideFieldFootprint(play, point, contract.radius);
        }
    }
    SPDLOG_INFO("Rules 70 rare Field anchor={} ordinal={} actor={} eligible={}", index, ordinal, contract.id, eligible);
    if (!eligible) return ACTOR_EN_SKB;
    if (rare == RareEnemy::IceKeese) position->y += 65.0f;
    *params = contract.params;
    return contract.id;
}

extern "C" bool Field83_CanPairAt(PlayState* play, s16 actor, s16 params, const Vec3f* position,
                                   const Vec3f* leaderPosition) {
    using FieldEnemyTerritories::Classify;
    using namespace LocalEnemyShuffle;
    const OriginalSpawn point{actor, params, {static_cast<s16>(std::lround(position->x)),
        static_cast<s16>(std::lround(position->y)), static_cast<s16>(std::lround(position->z))}, {}};
    if (Classify(point.position[0], point.position[2]) !=
        Classify(static_cast<s16>(std::lround(leaderPosition->x)), static_cast<s16>(std::lround(leaderPosition->z)))) {
        return false;
    }
    if (actor == ACTOR_EN_REEBA && params == NEW_GAME_FIELD_LEEVER_PARAMS) {
        return FieldSceneBankReserved(play, OBJECT_REEBA) && FieldLeeverFootprint(play, point);
    }
    return (actor == ACTOR_EN_SKB || (actor == ACTOR_EN_DODOJR &&
            FieldSceneBankReserved(play, OBJECT_DODOJR))) &&
           MatchesSpawnProfile(play, point, SpawnProfile::LandHopper);
}

extern "C" bool Field83_IsTwilight(void) {
    using FieldEnemyTerritories::RareChance;
    static_assert(RareChance(CLOCK_TIME(4, 0) - 1) == 1 && RareChance(CLOCK_TIME(4, 0)) == 5);
    static_assert(RareChance(CLOCK_TIME(8, 0) - 1) == 5 && RareChance(CLOCK_TIME(8, 0)) == 0);
    static_assert(RareChance(CLOCK_TIME(16, 0) - 1) == 0 && RareChance(CLOCK_TIME(16, 0)) == 5);
    static_assert(RareChance(CLOCK_TIME(20, 0) - 1) == 5 && RareChance(CLOCK_TIME(20, 0)) == 1);
    return RareChance(gSaveContext.dayTime) == 5;
}

extern "C" s16 Field83_SelectTwilight(PlayState* play, Vec3f* position, s16* params, u32 ordinal) {
    using namespace FieldEnemyTerritories;
    using namespace LocalEnemyShuffle;
    if (!Field83_IsTwilight() || !play->colCtx.colHeader || !play->colCtx.lookupTbl ||
        !Rules66FieldSpawnerRoomIsStock(play)) return -1;
    const auto& player = GET_PLAYER(play)->actor;
    const bool adult = LINK_IS_ADULT;
    const auto nearEntrance = [](const Vec3f& point) {
        return std::ranges::any_of(entrances, [&](const auto& entrance) {
            return std::hypot(point.x - entrance.x, point.z - entrance.z) < 320.0f;
        });
    };
    const auto nearPoe = [](const Vec3f& point) {
        return std::ranges::any_of(nativePoeMarkers, [&](const auto& marker) {
            return std::abs(point.x - marker.x) < 180.0f && std::abs(point.z - marker.z) < 180.0f;
        });
    };
    if (nearEntrance(player.world.pos) || (adult && nearPoe(player.world.pos))) return -1;
    const auto region = ClosestEntrance(static_cast<s16>(player.world.pos.x), static_cast<s16>(player.world.pos.z));
    const auto& config = gSaveContext.ship.newGameConfig;
    const u32 seed = config.itemShuffle == NEW_GAME_CONFIG_OFF ? config.enemySeed : gSaveContext.ship.localWorldShuffle.seed;
    const bool rare = Roll(seed ^ (adult ? 0xC82DF48Bu : 0u), gSaveContext.ship.localWorldShuffle.masterQuest,
                           ordinal ^ 0x80000000u) >= 95
#ifdef MO_FIELD_MINIBOSS_DIAGNOSTIC
        || (adult && FieldMinibossFixture() != 0)
#endif
        ;
    bool eligibleOpportunity = false;
    for (const s16 offset : std::array<s16, 5>{0, 0x1800, -0x1800, 0x3000, -0x3000}) {
        const s16 yaw = player.shape.rot.y + offset;
        Vec3f anchor{player.world.pos.x + 230.0f * Math_SinS(yaw), player.floorHeight + 125.0f,
                     player.world.pos.z + 230.0f * Math_CosS(yaw)};
        CollisionPoly* floor = nullptr;
        s32 bg = -1;
        anchor.y = BgCheck_EntityRaycastFloor4(&play->colCtx, &floor, &bg, nullptr, &anchor);
        if (!floor || bg != BGCHECK_SCENE || std::abs(anchor.y - player.floorHeight) > 42.0f ||
            nearEntrance(anchor) || (adult && nearPoe(anchor)) ||
            !Field78ApproachIsOpen(play, player.world.pos, anchor)) continue;
        const SpawnPosition ground{static_cast<s16>(std::lround(anchor.x)),
                                   static_cast<s16>(std::lround(anchor.y)), static_cast<s16>(std::lround(anchor.z))};
        if (ClosestEntrance(ground[0], ground[2]).rare != region.rare) continue;
        const OriginalSpawn spawn{ACTOR_EN_SKB, 0, ground, {}};
        if (!WideFieldFootprint(play, spawn, 65)) continue;
        eligibleOpportunity = true;
        if (!rare) break;
        *position = anchor;
#ifdef MO_FIELD_MINIBOSS_DIAGNOSTIC
        const bool fixtureGohma = FieldMinibossFixture() == 1 && region.rare == RareEnemy::SkullKid;
        const bool fixturePhantom = FieldMinibossFixture() == 2 && region.rare == RareEnemy::Stalfos;
        if (adult && (fixtureGohma || fixturePhantom)) {
            const s16 fixture = SelectFieldMiniboss(play, fixtureGohma, spawn, params);
            if (fixture >= 0) return fixture;
        }
#endif
        const s16 actor = adult ? SelectAdultFieldRare(play, region.rare, spawn, params, true)
                                : SelectRareTerritoryEnemy(play, ordinal, region.rare, spawn, position, params);
        if (actor >= 0 && actor != ACTOR_EN_SKB) return actor;
    }
    // A miss consumes one opportunity. A blocked approach consumes none.
    return eligibleOpportunity ? -2 : -1;
}

static s16 SelectTerritoryEnemy(PlayState* play, u32 ordinal, const LocalEnemyShuffle::OriginalSpawn& point,
                               Vec3f* position, s16* params, bool* pairable) {
    using namespace FieldEnemyTerritories;
    const auto& config = gSaveContext.ship.newGameConfig;
    const u32 seed = config.itemShuffle == NEW_GAME_CONFIG_OFF ? config.enemySeed : gSaveContext.ship.localWorldShuffle.seed;
    const auto entrance = ClosestEntrance(point.position[0], point.position[2]);
    const auto territory = entrance.territory;
    const auto roll = Roll(seed, gSaveContext.ship.localWorldShuffle.masterQuest, ordinal);
    const auto selected = config.enemyRulesVersion >= NEW_GAME_HYBRID_ENEMY_RULES_V83
        ? PickTimed(territory, roll, RareChance(gSaveContext.dayTime))
        : config.enemyRulesVersion >= NEW_GAME_HYBRID_ENEMY_RULES_V70
            ? PickRareRules(territory, roll) : Pick(territory, roll);
    if (selected == Enemy::Rare) return SelectRareTerritoryEnemy(play, ordinal, entrance.rare, point, position, params);

    struct Contract { s16 id; s16 bank; s16 params; };
    constexpr std::array<Contract, 5> contracts{{
        {ACTOR_EN_SKB, OBJECT_INVALID, 0}, {ACTOR_EN_REEBA, OBJECT_REEBA, 0},
        {ACTOR_EN_DODOJR, OBJECT_DODOJR, 0x6700}, {ACTOR_EN_POH, OBJECT_POH, 0},
        {ACTOR_EN_WF, OBJECT_WF, static_cast<s16>(0xFF00)},
    }};
    const auto& contract = contracts[static_cast<unsigned>(selected)];
    const bool fieldLeever = config.enemyRulesVersion >= NEW_GAME_HYBRID_ENEMY_RULES_V68;
    const bool eligible = selected != Enemy::Stalchild && FieldSceneBankReserved(play, contract.bank) &&
        (selected == Enemy::Leever ? (fieldLeever ? FieldLeeverFootprint(play, point) :
                                                   NativeLeeverFootprint(play, point.position)) :
                                     MatchesSpawnProfile(play, point, SpawnProfile::LandHopper));
    SOH_ENCOUNTER_TRACE("Rules {} territory={} ordinal={} at {},{},{} selected={} eligible={}",
                config.enemyRulesVersion,
                static_cast<unsigned>(territory), ordinal, point.position[0], point.position[1], point.position[2],
                contract.id, eligible);
    if (!eligible) {
        *pairable = true;
        return ACTOR_EN_SKB;
    }
    *pairable = selected == Enemy::Leever || selected == Enemy::BabyDodongo;
    *params = selected == Enemy::Leever && fieldLeever ? NEW_GAME_FIELD_LEEVER_PARAMS : contract.params;
    return contract.id;
}

extern "C" s16 H21Stalchild_Select(PlayState* play, const Actor* spawner, u32 ordinal, Vec3f* position, s16* params,
                                    bool* pairable) {
    using namespace LocalEnemyShuffle;
    *pairable = *params != 0;
    if (*params != 0 || !play->colCtx.colHeader || !play->colCtx.lookupTbl ||
        !Rules66FieldSpawnerRoomIsStock(play)) return ACTOR_EN_SKB;
    const auto ground = SpawnPosition{static_cast<s16>(std::lround(position->x)),
                                      static_cast<s16>(std::lround(position->y)),
                                      static_cast<s16>(std::lround(position->z))};
    OriginalSpawn point{ACTOR_EN_SKB, *params, ground, {}};
    if (UsesFieldTerritories()) return SelectTerritoryEnemy(play, ordinal, point, position, params, pairable);
    if (!MatchesSpawnProfile(play, point, SpawnProfile::LandHopper)) return ACTOR_EN_SKB;

    const bool mq = gSaveContext.ship.localWorldShuffle.masterQuest;
    const RequestedSetup setup{1, false, true};
    // The event key is the stock spawner plus its successful-spawn ordinal.
    // Terrain comes from the native random spawn position and gates each edge.
    const OriginalSpawn event{ACTOR_EN_SKB, *params,
        {static_cast<s16>(ordinal), static_cast<s16>(ordinal >> 16), static_cast<s16>(spawner->params)}, {}};
    const RoomPool pool{{RulesVersion, mq, SCENE_HYRULE_FIELD, 0,
        "scenes/shared/spot00_scene/spot00_room_0", "Field/StalchildSpawner", ordinal}, {{0, event}}};
    std::vector<CertifiedEdge> edges;
    auto add = [&](AuthoredReplacement target) {
        edges.push_back({pool.key, setup, 1, 0, event, SCENE_HYRULE_FIELD, target,
                         SameSpeciesChange::Parameter, 0, mq});
    };
    if (FieldSceneBankReserved(play, OBJECT_TITE)) add({ACTOR_EN_TITE, -2});
    point.position[1] += 65;
    if (FieldSceneBankReserved(play, OBJECT_FIREFLY) && MatchesSpawnProfile(play, point, SpawnProfile::OpenKeeseFlight)) {
        add({ACTOR_EN_FIREFLY, 2});
    }
    const auto& config = gSaveContext.ship.newGameConfig;
    const u32 seed = config.itemShuffle == NEW_GAME_CONFIG_OFF ? config.enemySeed : gSaveContext.ship.localWorldShuffle.seed;
    const auto plan = PlanAuthoredReplacements(pool, setup, seed, GeographicScope::Local, edges, 16, true);
    if (!plan[0]) return ACTOR_EN_SKB;
    *params = plan[0]->params;
    if (plan[0]->actorId == ACTOR_EN_FIREFLY) position->y += 65.0f;
    return plan[0]->actorId;
}

bool Scene_CommandObjectList(PlayState* play, SOH::ISceneCommand* cmd) {
    // SOH::SetObjectList* cmdObj = static_pointer_cast<SOH::SetObjectList>(cmd);
    SOH::SetObjectList* cmdObj = (SOH::SetObjectList*)cmd;

    s32 i;
    s32 j;
    s32 k;
    // s16* objectEntry = SEGMENTED_TO_VIRTUAL(cmd->objectList.segment);
    s16* objectEntry = (s16*)cmdObj->GetRawPointer();

    k = 0;
    i = play->objectCtx.unk_09;

    // Loop until a mismatch in the object lists
    // Then clear all object ids past that in the context object list and kill actors for those objects
    for (i = play->objectCtx.unk_09, k = 0; i < play->objectCtx.num; i++, k++) {
        if (static_cast<size_t>(k) >= cmdObj->objects.size() || play->objectCtx.status[i].id != cmdObj->objects[k]) {
            for (j = i; j < play->objectCtx.num; j++) {
                play->objectCtx.status[j].id = OBJECT_INVALID;
            }
            Actor_KillAllWithMissingObject(play, &play->actorCtx);
            break;
        }
    }

    // Continuing from the last index, add the remaining object ids from the command object list
    for (; static_cast<size_t>(k) < cmdObj->objects.size(); k++, i++) {
        if (i < OBJECT_EXCHANGE_BANK_MAX - 1) {
            OTRfunc_800982FC(&play->objectCtx, i, cmdObj->objects[k]);
        }
    }

    play->objectCtx.num = i;

    return false;
}

bool Scene_CommandLightList(PlayState* play, SOH::ISceneCommand* cmd) {
    // SOH::SetLightList* cmdLight = static_pointer_cast<SOH::SetLightList>(cmd);
    SOH::SetLightList* cmdLight = (SOH::SetLightList*)cmd;

    for (size_t i = 0; i < cmdLight->lightList.size(); i++) {
        LightContext_InsertLight(play, &play->lightCtx, (LightInfo*)&cmdLight->lightList[i]);
    }

    return false;
}

bool Scene_CommandPathList(PlayState* play, SOH::ISceneCommand* cmd) {
    // SOH::SetPathways* cmdPath = static_pointer_cast<SOH::SetPathways>(cmd);
    SOH::SetPathways* cmdPath = (SOH::SetPathways*)cmd;
    play->setupPathList = (Path*)(cmdPath->GetPointer()[0]);

    return false;
}

bool Scene_CommandTransitionActorList(PlayState* play, SOH::ISceneCommand* cmd) {
    // SOH::SetTransitionActorList* cmdActor = static_pointer_cast<SOH::SetTransitionActorList>(cmd);
    SOH::SetTransitionActorList* cmdActor = (SOH::SetTransitionActorList*)cmd;

    play->transiActorCtx.numActors = cmdActor->numTransitionActors;
    play->transiActorCtx.list = (TransitionActorEntry*)cmdActor->GetRawPointer();

    // Loops transition actors and sets them to default values (not spawned yet)
    // used as fix for doors / crawlspaces not loading after they've already been loaded once.
    for (s32 i = 0; i < play->transiActorCtx.numActors; i++) {
        play->transiActorCtx.list[i].id = ABS(play->transiActorCtx.list[i].id);
    }

    return false;
}

// void TransitionActor_InitContext(GameState* state, TransitionActorContext* transiActorCtx) {
//    transiActorCtx->numActors = 0;
//}

bool Scene_CommandLightSettingsList(PlayState* play, SOH::ISceneCommand* cmd) {
    play->envCtx.lightSettingsList = (EnvLightSettings*)cmd->GetRawPointer();

    return false;
}

// Scene Command 0x11: Skybox Settings
bool Scene_CommandSkyboxSettings(PlayState* play, SOH::ISceneCommand* cmd) {
    // SOH::SetSkyboxSettings* cmdSky = static_pointer_cast<SOH::SetSkyboxSettings>(cmd);
    SOH::SetSkyboxSettings* cmdSky = (SOH::SetSkyboxSettings*)cmd;

    play->skyboxId = cmdSky->settings.skyboxId;
    play->envCtx.unk_17 = play->envCtx.unk_18 = cmdSky->settings.weather;
    play->envCtx.indoors = cmdSky->settings.indoors;

    return false;
}

bool Scene_CommandSkyboxDisables(PlayState* play, SOH::ISceneCommand* cmd) {
    // SOH::SetSkyboxModifier* cmdSky = static_pointer_cast<SOH::SetSkyboxModifier>(cmd);
    SOH::SetSkyboxModifier* cmdSky = (SOH::SetSkyboxModifier*)cmd;

    play->envCtx.sunMoonDisabled = cmdSky->modifier.sunMoonDisabled;
    play->envCtx.skyboxDisabled = cmdSky->modifier.skyboxDisabled;

    return false;
}

#ifdef MO_LH5
#include "Enhancements/ExtraModes/LoachPond.h"
#endif
bool Scene_CommandTimeSettings(PlayState* play, SOH::ISceneCommand* cmd) {
    // SOH::SetTimeSettings* cmdTime = static_pointer_cast<SOH::SetTimeSettings>(cmd);
    SOH::SetTimeSettings* cmdTime = (SOH::SetTimeSettings*)cmd;

    if ((cmdTime->settings.hour != 0xFF) && (cmdTime->settings.minute != 0xFF)) {
        gSaveContext.skyboxTime = gSaveContext.dayTime = static_cast<u16>(
            ((cmdTime->settings.hour + (cmdTime->settings.minute / 60.0f)) * 60.0f) / ((f32)(24 * 60) / 0x10000));
    }

#ifdef MO_LH5
    const bool pondLocked = Loach_PondLocked(play);
    if (pondLocked) {
        play->envCtx.timeIncrement = 0;
        gSaveContext.skyboxTime = gSaveContext.dayTime;
    } else
#endif
    if (cmdTime->settings.timeIncrement != 0xFF) {
        play->envCtx.timeIncrement = cmdTime->settings.timeIncrement;
    } else {
        play->envCtx.timeIncrement = 0;
    }

    if (gSaveContext.sunsSongState == SUNSSONG_INACTIVE) {
        gTimeSpeed = play->envCtx.timeIncrement;
    }

    play->envCtx.sunPos.x = -(Math_SinS(gSaveContext.dayTime - 0x8000) * 120.0f) * 25.0f;
    play->envCtx.sunPos.y = (Math_CosS(gSaveContext.dayTime - 0x8000) * 120.0f) * 25.0f;
    play->envCtx.sunPos.z = (Math_CosS(gSaveContext.dayTime - 0x8000) * 20.0f) * 25.0f;

#ifdef MO_LH5
    // Preserve the incoming sky instead of selecting a fixed-hour preset.
    if (pondLocked) return false;
#endif
    if (((play->envCtx.timeIncrement == 0) && (gSaveContext.cutsceneIndex < 0xFFF0)) ||
        (gSaveContext.entranceIndex == ENTR_LAKE_HYLIA_WARP_PAD)) {
        gSaveContext.skyboxTime = gSaveContext.dayTime;
        if ((gSaveContext.skyboxTime >= 0x2AAC) && (gSaveContext.skyboxTime < 0x4555)) {
            gSaveContext.skyboxTime = 0x3556;
        } else if ((gSaveContext.skyboxTime >= 0x4555) && (gSaveContext.skyboxTime < 0x5556)) {
            gSaveContext.skyboxTime = 0x5556;
        } else if ((gSaveContext.skyboxTime >= 0xAAAB) && (gSaveContext.skyboxTime < 0xB556)) {
            gSaveContext.skyboxTime = 0xB556;
        } else if ((gSaveContext.skyboxTime >= 0xC001) && (gSaveContext.skyboxTime < 0xCAAC)) {
            gSaveContext.skyboxTime = 0xCAAC;
        }
    }

    return false;
}

bool Scene_CommandWindSettings(PlayState* play, SOH::ISceneCommand* cmd) {
    // SOH::SetWind* cmdWind = std::static_pointer_cast<SOH::SetWind>(cmd);
    SOH::SetWindSettings* cmdWind = (SOH::SetWindSettings*)cmd;

    play->envCtx.windDirection.x = cmdWind->settings.windWest;
    play->envCtx.windDirection.y = cmdWind->settings.windVertical;
    play->envCtx.windDirection.z = cmdWind->settings.windSouth;

    play->envCtx.windSpeed = cmdWind->settings.windSpeed;

    return false;
}

bool Scene_CommandExitList(PlayState* play, SOH::ISceneCommand* cmd) {
    play->setupExitList = (s16*)cmd->GetRawPointer();

    return false;
}

bool Scene_CommandUndefined9(PlayState* play, SOH::ISceneCommand* cmd) {
    return false;
}

bool Scene_CommandSoundSettings(PlayState* play, SOH::ISceneCommand* cmd) {
    // SOH::SetSoundSettings* cmdSnd = static_pointer_cast<SOH::SetSoundSettings>(cmd);
    SOH::SetSoundSettings* cmdSnd = (SOH::SetSoundSettings*)cmd;

    play->sequenceCtx.seqId = cmdSnd->settings.seqId;
    play->sequenceCtx.natureAmbienceId = cmdSnd->settings.natureAmbienceId;

    if (gSaveContext.seqId == 0xFF) {
        Audio_QueueSeqCmd(cmdSnd->settings.reverb | 0xF0000000);
    }

    return false;
}

bool Scene_CommandEchoSettings(PlayState* play, SOH::ISceneCommand* cmd) {
    // SOH::SetEchoSettings* cmdEcho = static_pointer_cast<SOH::SetEchoSettings>(cmd);
    SOH::SetEchoSettings* cmdEcho = (SOH::SetEchoSettings*)cmd;

    play->roomCtx.curRoom.echo = cmdEcho->settings.echo;

    return false;
}

bool Scene_CommandAlternateHeaderList(PlayState* play, SOH::ISceneCommand* cmd) {
    // SOH::SetAlternateHeaders* cmdHeaders = static_pointer_cast<SOH::SetAlternateHeaders>(cmd);
    SOH::SetAlternateHeaders* cmdHeaders = (SOH::SetAlternateHeaders*)cmd;

    // s32 pad;
    // SceneCmd* altHeader;

    // osSyncPrintf("\n[ZU]sceneset age    =[%X]", gSaveContext.linkAge);
    // osSyncPrintf("\n[ZU]sceneset time   =[%X]", gSaveContext.cutsceneIndex);
    // osSyncPrintf("\n[ZU]sceneset counter=[%X]", gSaveContext.sceneLayer);

    if (gSaveContext.sceneLayer != 0) {
        SOH::Scene* desiredHeader =
            std::static_pointer_cast<SOH::Scene>(cmdHeaders->headers[gSaveContext.sceneLayer - 1]).get();

        if (desiredHeader != nullptr) {
            OTRScene_ExecuteCommands(play, desiredHeader);
            return true;
        } else {
            // "Coughh! There is no specified dataaaaa!"
            osSyncPrintf("\nげぼはっ！ 指定されたデータがないでええっす！");

            if (gSaveContext.sceneLayer == 3) {
                SOH::Scene* desiredHeader =
                    std::static_pointer_cast<SOH::Scene>(cmdHeaders->headers[gSaveContext.sceneLayer - 2]).get();

                // "Using adult day data there!"
                osSyncPrintf("\nそこで、大人の昼データを使用するでええっす！！");

                if (desiredHeader != nullptr) {
                    OTRScene_ExecuteCommands(play, desiredHeader);
                    return true;
                }
            }
        }
    }
    return false;
}

bool Scene_CommandCutsceneData(PlayState* play, SOH::ISceneCommand* cmd) {
    // SOH::SetCutscenes* cmdCS = std::static_pointer_cast<SOH::SetCutscenes>(cmd);
    SOH::SetCutscenes* cmdCS = (SOH::SetCutscenes*)cmd;

    play->csCtx.segment = cmdCS->cutscene->commands.data();

    // osSyncPrintf("\ngame_play->demo_play.data=[%x]", play->csCtx.segment);
    return false;
}

// Camera & World Map Area
bool Scene_CommandMiscSettings(PlayState* play, SOH::ISceneCommand* cmd) {
    // SOH::SetCameraSettings* cmdCam = std::static_pointer_cast<SOH::SetCameraSettings>(cmd);
    SOH::SetCameraSettings* cmdCam = (SOH::SetCameraSettings*)cmd;

    YREG(15) = cmdCam->settings.cameraMovement;
    gSaveContext.worldMapArea = cmdCam->settings.worldMapArea;

    if ((play->sceneNum == SCENE_BAZAAR) || (play->sceneNum == SCENE_SHOOTING_GALLERY)) {
        if (LINK_AGE_IN_YEARS == YEARS_ADULT) {
            gSaveContext.worldMapArea = 1;
        }
    }

    if (((play->sceneNum >= SCENE_HYRULE_FIELD) && (play->sceneNum <= SCENE_OUTSIDE_GANONS_CASTLE)) ||
        ((play->sceneNum >= SCENE_MARKET_ENTRANCE_DAY) && (play->sceneNum <= SCENE_TEMPLE_OF_TIME_EXTERIOR_RUINS))) {
        if (gSaveContext.cutsceneIndex < 0xFFF0) {
            gSaveContext.worldMapAreaData |= gBitFlags[gSaveContext.worldMapArea];
            osSyncPrintf("０００  ａｒｅａ＿ａｒｒｉｖａｌ＝%x (%d)\n", gSaveContext.worldMapAreaData,
                         gSaveContext.worldMapArea);
        }
    }
    return false;
}

bool (*sceneCommands[])(PlayState*, SOH::ISceneCommand*) = {
    Scene_CommandSpawnList,           // SCENE_CMD_ID_SPAWN_LIST
    Scene_CommandActorList,           // SCENE_CMD_ID_ACTOR_LIST
    Scene_CommandUnused2,             // SCENE_CMD_ID_UNUSED_2
    Scene_CommandCollisionHeader,     // SCENE_CMD_ID_COLLISION_HEADER
    Scene_CommandRoomList,            // SCENE_CMD_ID_ROOM_LIST
    Scene_CommandWindSettings,        // SCENE_CMD_ID_WIND_SETTINGS
    Scene_CommandEntranceList,        // SCENE_CMD_ID_ENTRANCE_LIST
    Scene_CommandSpecialFiles,        // SCENE_CMD_ID_SPECIAL_FILES
    Scene_CommandRoomBehavior,        // SCENE_CMD_ID_ROOM_BEHAVIOR
    Scene_CommandUndefined9,          // SCENE_CMD_ID_UNDEFINED_9
    Scene_CommandMeshHeader,          // SCENE_CMD_ID_MESH_HEADER
    Scene_CommandObjectList,          // SCENE_CMD_ID_OBJECT_LIST
    Scene_CommandLightList,           // SCENE_CMD_ID_LIGHT_LIST
    Scene_CommandPathList,            // SCENE_CMD_ID_PATH_LIST
    Scene_CommandTransitionActorList, // SCENE_CMD_ID_TRANSITION_ACTOR_LIST
    Scene_CommandLightSettingsList,   // SCENE_CMD_ID_LIGHT_SETTINGS_LIST
    Scene_CommandTimeSettings,        // SCENE_CMD_ID_TIME_SETTINGS
    Scene_CommandSkyboxSettings,      // SCENE_CMD_ID_SKYBOX_SETTINGS
    Scene_CommandSkyboxDisables,      // SCENE_CMD_ID_SKYBOX_DISABLES
    Scene_CommandExitList,            // SCENE_CMD_ID_EXIT_LIST
    NULL,                             // SCENE_CMD_ID_END
    Scene_CommandSoundSettings,       // SCENE_CMD_ID_SOUND_SETTINGS
    Scene_CommandEchoSettings,        // SCENE_CMD_ID_ECHO_SETTINGS
    Scene_CommandCutsceneData,        // SCENE_CMD_ID_CUTSCENE_DATA
    Scene_CommandAlternateHeaderList, // SCENE_CMD_ID_ALTERNATE_HEADER_LIST
    Scene_CommandMiscSettings,        // SCENE_CMD_ID_MISC_SETTINGS
};

s32 OTRScene_ExecuteCommands(PlayState* play, SOH::Scene* scene) {
    SOH::SceneCommandID cmdCode;

    for (size_t i = 0; i < scene->commands.size(); i++) {
        auto sceneCmd = scene->commands[i];

        if (sceneCmd == nullptr) // UH OH
            continue;

        cmdCode = sceneCmd->cmdId;
        // osSyncPrintf("*** Scene_Word = { code=%d, data1=%02x, data2=%04x } ***\n", cmdCode, sceneCmd->base.data1,
        // sceneCmd->base.data2);

        if ((int)cmdCode == 0x14) {
            break;
        }

        if ((int)cmdCode <= 0x19) {
            if (sceneCommands[(int)cmdCode](play, sceneCmd.get()))
                break;
        } else {
            osSyncPrintf(VT_FGCOL(RED));
            osSyncPrintf("code の値が異常です\n"); // "code variable is abnormal"
            osSyncPrintf(VT_RST);
        }

        // sceneCmd++;
    }
    return 0;
}

static void PrepareGroupedCombatBanks(PlayState* play) {
    using namespace LocalEnemyShuffle;
    const auto& config = gSaveContext.ship.newGameConfig;
    const u32 layer = gSaveContext.sceneLayer;
    if (config.enemyRulesVersion < NEW_GAME_HYBRID_ENEMY_RULES_V77 ||
        config.enemyRulesVersion > NEW_GAME_HYBRID_ENEMY_RULES_CURRENT ||
        !IS_LOCAL_WORLD_SHUFFLE || gSaveContext.gameMode != 0 || layer > 3 ||
        (LINK_IS_ADULT != 0) != (layer >= 2) || NewGameConfig_LakeDiagnostic() ||
        CVarGetInteger(CVAR_ENHANCEMENT("RandomizedEnemySizes"), 0) ||
        play->roomCtx.prevRoom.num >= 0 || !play->roomList ||
        NewGameConfig_Validate(&config, gSaveContext.ship.quest.id)) return;

    const bool mq = ResourceMgr_IsSceneMasterQuest(play->sceneNum);
    if ((!NewGameConfig_HasMixedLayout(&gSaveContext.ship.newGameConfig) &&
        mq != (gSaveContext.ship.localWorldShuffle.masterQuest != 0))) return;
    std::vector<SupplementalObjectBank> requests;
    std::vector<SupplementalObjectBank> secondaryRequests;
    for (const auto& rule : rules77CombatRooms) {
        if (config.enemyRulesVersion < rule.minimumRules || rule.scene != play->sceneNum || !rule.supplementalRoom ||
            (rule.masterQuest && *rule.masterQuest != mq) ||
            !MatchesFlexibleRoomLayer(rule, layer, config.enemyRulesVersion, true) ||
            *rule.supplementalRoom < 0 || *rule.supplementalRoom >= play->numRooms ||
            !HasStockEligibilityCollision(play, mq) ||
            ResidentRoomTextureOverridesConflict(play, rule.candidates, true)) continue;

        // Reserve across the scene. A room that begins flooded may become
        // dry on a later visit. The live room planner still checks the switch.
        const auto roomNumber = *rule.supplementalRoom;
        if (!MatchesFlexibleRoomExits(play, roomNumber, rule.transitionCount, rule.exits)) continue;
        const auto* path = play->roomList[roomNumber].fileName;
        if (!path) continue;
        const auto room = std::dynamic_pointer_cast<SOH::Scene>(ResourceMgr_GetResourceByNameHandlingMQ(path));
        if (!room || !room->GetInitData() || room->GetInitData()->Path != rule.root ||
            !IsBaseGameResource(room->GetInitData()->Path)) continue;
        const auto pool = SnapshotResolvedRoom(*room, play->sceneNum, roomNumber, mq, layer);
        const auto header = rule.alternateHeader.empty() ? rule.root : rule.alternateHeader;
        if (!pool || pool->key.headerResource != header || !IsBaseGameResource(pool->key.headerResource) ||
            pool->slots.size() != rule.count || pool->key.actorCommand != rule.command ||
            OrderedActorFingerprint(*pool) != rule.fingerprint) continue;

        if (layer >= 2 && config.enemyRulesVersion >= NEW_GAME_HYBRID_ENEMY_RULES_V88 &&
            !ResourceMgr_IsAltAssetsEnabled()) {
            if (const auto alternate = GetIndependentGroundVariant(rule)) {
                const auto assets = NativeVariantAssets(alternate->target.actorId, alternate->target.params);
                if (!assets.empty()) secondaryRequests.push_back({alternate->bank, assets});
            }
        }
        for (const auto& slot : rule.candidates) {
            const auto& donor = slot.regionalDonor;
            if (!donor || donor->scene != play->sceneNum ||
                donor->room < 0 || donor->room >= play->numRooms) continue;
            const auto* donorPath = play->roomList[donor->room].fileName;
            if (!donorPath) continue;
            const auto donorResource = std::dynamic_pointer_cast<SOH::Scene>(
                ResourceMgr_GetResourceByNameHandlingMQ(donorPath));
            if (!donorResource || !donorResource->GetInitData() ||
                donorResource->GetInitData()->Path != donor->resource ||
                !IsBaseGameResource(donor->resource) ||
                !HasResolvedAuthoredVariant(*donorResource, layer, slot.contract.target)) continue;
            const auto assets = NativeVariantAssets(slot.contract.target.actorId, slot.contract.target.params);
            if (!assets.empty()) requests.push_back({slot.contract.targetBank, assets});
        }
    }
    if (!requests.empty()) {
        if (!ReserveSupplementalObjectBanks(play, layer, requests, true, true)) return;
        SOH_ENCOUNTER_TRACE("Rules {} scene {} grouped combat banks reserved, prefix={}",
                    config.enemyRulesVersion, play->sceneNum, play->objectCtx.unk_09);
    }
    if (!secondaryRequests.empty()) {
        // A failed secondary reservation must leave the primary contract intact.
        ReserveSupplementalObjectBanks(play, layer, secondaryRequests, true, true);
    }
}

static bool SkulltulaSupplementEnabled(const PlayState* play) {
    const u32 layer = gSaveContext.sceneLayer;
    return SkulltulaShuffle_IsRules2(&gSaveContext.ship.newGameConfig, gSaveContext.ship.quest.id) &&
           SkulltulaShuffle_HasNightOnlyActors(play->sceneNum) &&
           gSaveContext.gameMode == GAMEMODE_NORMAL && layer == (LINK_IS_ADULT ? 2u : 0u);
}

static void PrepareSkulltulaObjectBank(PlayState* play) {
    if (!SkulltulaSupplementEnabled(play) ||
        (play->sceneNum != SCENE_KAKARIKO_VILLAGE && play->sceneNum != SCENE_GERUDOS_FORTRESS)) return;

    // These two scenes lack OBJECT_ST in their stock day room lists.
    static constexpr const char* assets[] = { object_st_Skel_005298 };
    const SupplementalObjectBank bank{ OBJECT_ST, assets };
    ReserveSupplementalObjectBanks(play, gSaveContext.sceneLayer, std::span{ &bank, 1u });
}

static u16 SkulltulaAuthoredToken(u16 params) {
    // Authored Gold Skulltula groups are stored one higher than token groups.
    return (params & 0x1FFF) - 0x100;
}

extern "C" void SkulltulaShuffle_SupplementRoom(PlayState* play) {
    if (!SkulltulaSupplementEnabled(play) || !play->roomCtx.roomToLoad ||
        Object_GetIndex(&play->objectCtx, OBJECT_ST) < 0) return;

    auto& root = *static_cast<SOH::Scene*>(play->roomCtx.roomToLoad);
    if (!root.GetInitData() || !IsBaseGameResource(root.GetInitData()->Path)) return;
    const auto night = LocalEnemyShuffle::SnapshotResolvedRoom(
        root, play->sceneNum, play->roomCtx.curRoom.num, ResourceMgr_IsSceneMasterQuest(play->sceneNum),
        gSaveContext.sceneLayer + 1);
    if (!night || !IsBaseGameResource(night->key.headerResource)) return;

    for (const auto& slot : night->slots) {
        const auto& donor = slot.original;
        const u16 raw = static_cast<u16>(donor.params);
        if (donor.actorId != ACTOR_EN_SW || !(raw & 0x8000) || !(raw & 0x1F00)) continue;
        const u16 token = SkulltulaAuthoredToken(raw);
        const u8 subtype = ((raw - 0x8000) >> 13) + 1;
        if (!SkulltulaShuffle_IncludesRules2(play->sceneNum, token, LINK_IS_ADULT, subtype) ||
            (GET_GS_FLAGS(token >> 8) & (token & 0xFF))) continue;

        const auto* begin = play->setupActorList;
        if (std::any_of(begin, begin + play->numSetupActors, [token](const ActorEntry& entry) {
                const u16 params = static_cast<u16>(entry.params);
                return entry.id == ACTOR_EN_SW && (params & 0x8000) && SkulltulaAuthoredToken(params) == token;
            })) continue;

        bool liveIdentity = false;
        for (const auto category : { ACTORCAT_NPC, ACTORCAT_ITEMACTION }) {
            for (const Actor* actor = play->actorCtx.actorLists[category].head; actor; actor = actor->next) {
                const u16 params = static_cast<u16>(actor->params);
                if ((actor->id == ACTOR_EN_SW || actor->id == ACTOR_EN_SI) &&
                    ((actor->id == ACTOR_EN_SW && actor->init && (params & 0x8000))
                        ? SkulltulaAuthoredToken(params)
                        : params & 0x1FFF) == token) {
                    liveIdentity = true;
                    break;
                }
            }
            if (liveIdentity) break;
        }
        if (liveIdentity) continue;

        ActorEntry entry{ donor.actorId,
                          { donor.position[0], donor.position[1], donor.position[2] },
                          { donor.rotation[0], donor.rotation[1], donor.rotation[2] },
                          donor.params };
        if (Actor_SpawnEntry(&play->actorCtx, &entry, play)) {
            SOH_ENCOUNTER_TRACE("Skulltula Rules 2 room {} scene {} supplemented native token {:04x}",
                        play->roomCtx.curRoom.num, play->sceneNum, token);
        }
    }
}

extern "C" s32 OTRfunc_800973FC(PlayState* play, RoomContext* roomCtx) {
    if (roomCtx->status == 1) {
        // if (!osRecvMesg(&roomCtx->loadQueue, NULL, OS_MESG_NOBLOCK)) {
        if (1) {
            roomCtx->status = 0;
            roomCtx->curRoom.segment = roomCtx->unk_34;
            gSegments[3] = VIRTUAL_TO_PHYSICAL(roomCtx->unk_34);

            PrepareCraterTektiteBank(play);
            PrepareRiverTektiteBank(play);
            PrepareRules53EnemyBanks(play);
            PrepareKokiriScrubBank(play);
            PrepareMeadowBabaBank(play);
            PrepareFieldGuayBank(play);
            PrepareTrailBubbleBank(play);
            PrepareGraveyardPoeBank(play);
            PrepareIndependentFlightBank(play);
            PrepareRules64AquaticBanks(play);
            PrepareRules65RegionalBank(play);
            PrepareRules66SpawnerBanks(play);
            PrepareGroupedCombatBanks(play);
            PrepareSkulltulaObjectBank(play);
            OTRScene_ExecuteCommands(play, (SOH::Scene*)roomCtx->roomToLoad);

            if (Rules78AdultFieldScene(play) &&
                (FieldSceneBankReserved(play, OBJECT_SK2) || FieldSceneBankReserved(play, OBJECT_BB)) &&
                Rules66FieldSpawnerRoomIsStock(play)) {
                Actor_Spawn(&play->actorCtx, play, ACTOR_EN_ENCOUNT1, 116, 192, 6206, 0, 0, 0,
                            NEW_GAME_FIELD_ADULT_SPAWNER_PARAMS);
            }

            Player_SetBootData(play, GET_PLAYER(play));
            Actor_SpawnTransitionActors(play, &play->actorCtx);

            GameInteractor_ExecuteAfterSceneCommands(play->sceneNum);

            return 1;
        }

        return 0;
    }

    return 1;
}

extern "C" s32 OTRRoom_RequestNewRoom(PlayState* play, RoomContext* roomCtx, s32 roomNum) {
    u32 size;

    if (roomCtx->status == 0) {
        roomCtx->prevRoom = roomCtx->curRoom;
        roomCtx->curRoom.num = roomNum;
        roomCtx->curRoom.segment = NULL;
        roomCtx->status = 1;

        assert(roomNum < play->numRooms);

        if (roomNum >= play->numRooms)
            return 0; // UH OH

        size = static_cast<u32>(play->roomList[roomNum].vromEnd - play->roomList[roomNum].vromStart);
        roomCtx->unk_34 = (void*)ALIGN16((uintptr_t)roomCtx->bufPtrs[roomCtx->activeBufPage] -
                                         ((size + 8) * roomCtx->activeBufPage + 7));

        osCreateMesgQueue(&roomCtx->loadQueue, &roomCtx->loadMsg, 1);
        // DmaMgr_SendRequest2(&roomCtx->dmaRequest, roomCtx->unk_34, play->roomList[roomNum].vromStart, size, 0,
        //&roomCtx->loadQueue, NULL, __FILE__, __LINE__);

        auto roomData = std::static_pointer_cast<SOH::Scene>(
            ResourceMgr_GetResourceByNameHandlingMQ(play->roomList[roomNum].fileName));
        roomCtx->status = 1;
        roomCtx->roomToLoad = roomData.get();

        roomCtx->activeBufPage ^= 1;

        SPDLOG_INFO("Room Init - curRoom.num: {0:#x}", roomCtx->curRoom.num);

        return 1;
    }

    return 0;
}
