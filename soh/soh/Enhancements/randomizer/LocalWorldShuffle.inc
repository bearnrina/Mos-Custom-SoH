#include "ConsolidatedWorldShuffle.h"

// Included after LocalDungeonShuffle.inc by SeedContext.cpp; shares graph restoration helpers.
#include "soh/Enhancements/randomizer/BombchuBag.h"
#include "LocalWorldShuffle.h"
#include "ProgressionInsurance.h"
#include "../NewGameConfig.h"
#include "ForestSwordQuest.h"
#include "randomizer_entrance.h"
#include "soh/SohGui/SohGui.hpp"
#include "soh/SaveManager.h"
#include "randomizer.h"
#include "soh/Enhancements/item-tables/ItemTableManager.h"
#include "soh/Enhancements/custom-message/CustomMessageManager.h"
#include "soh/Enhancements/custom-message/CustomMessageTypes.h"
#include "soh/Enhancements/game-interactor/GameInteractor.h"
#include "soh/ShipInit.hpp"
#include <tuple>
#include <array>
#include <future>
#include <chrono>
#include <optional>

static void RegisterLocalWorldLockedChestMessage() {
    COND_ID_HOOK(OnOpenText, TEXT_LOCAL_WORLD_LOCKED_CHEST, true,
                 [](uint16_t* textId, bool* loadFromMessageTable) {
                     if (!IS_LOCAL_WORLD_SHUFFLE) return;
                     CustomMessage msg(LINK_IS_ADULT ? "The lid of the chest is&rusted shut..."
                                                     : "The chest is sealed with an&old, rusty lock...");
                     msg.Format();
                     // Use the requested wording in every language until translations are supplied.
                     CustomMessage localized(msg.GetEnglish(MF_RAW), msg.GetEnglish(MF_RAW), msg.GetEnglish(MF_RAW));
                     localized.LoadIntoFont();
                     *loadFromMessageTable = false;
                 });
}

static RegisterShipInitFunc localWorldLockedChestInit(RegisterLocalWorldLockedChestMessage);

namespace {
// Active only on the isolated generation thread and context, never other modes.
thread_local Rando::Context* localWorldLogicContext = nullptr;
thread_local const std::set<RandomizerCheck>* localWorldLogicChecks = nullptr;
thread_local bool localWorldEnforceLogicAge = false;
thread_local u16 localWorldGenerationRules = NEW_GAME_LOCAL_WORLD_RULES_V1;
thread_local const NewGameConfigSaveData* localWorldGenerationConfig = nullptr;

bool LocalWorldSceneUsesMq(const NewGameConfigSaveData* config, s16 scene, bool uniformMq) {
    return config && NewGameConfig_HasMixedLayout(config)
        ? NewGameConfig_SceneUsesMq(config->dungeonMqMask, scene) != 0 : uniformMq;
}

// These are the techniques already supported by this mode's reachability search.
// The general glitch framework remains disabled.
constexpr RandomizerTrick localWorldReviewTricks[] = {
    RT_LENS_HW, RT_LENS_JABU_MQ, RT_LENS_BOTW, RT_LENS_SHADOW, RT_LENS_SHADOW_PLATFORM,
    RT_LENS_BONGO, RT_LENS_SHADOW_MQ, RT_LENS_SHADOW_MQ_INVISIBLE_BLADES,
    RT_LENS_SHADOW_MQ_PLATFORM, RT_LENS_SHADOW_MQ_DEADHAND, RT_LENS_SPIRIT,
    RT_LENS_SPIRIT_MQ, RT_LENS_GTG, RT_LENS_GTG_MQ, RT_LENS_GANON, RT_LENS_GANON_MQ,
    RT_DAMAGE_BOOST_SIMPLE, RT_HOVER_BOOST_SIMPLE,
};

void LocalWorldSetReviewProfile(Rando::Context& context, u8 rating) {
    for (int trick = 0; trick < RT_MAX; ++trick) {
        context.GetTrickOption(static_cast<RandomizerTrick>(trick)).Set(RO_GENERIC_OFF);
    }
    for (auto trick : localWorldReviewTricks) {
        const bool enabled = rating >= LOCAL_WORLD_RATING_TRICKY &&
            (trick != RT_HOVER_BOOST_SIMPLE || rating == LOCAL_WORLD_RATING_GLITCHES);
        context.GetTrickOption(trick).Set(enabled ? RO_GENERIC_ON : RO_GENERIC_OFF);
    }
}

bool LocalWorldLocationMatchesLayout(const Rando::Location& location, bool mq) {
    return location.GetQuest() == RCQUEST_BOTH ||
           location.GetQuest() == (mq ? RCQUEST_MQ : RCQUEST_VANILLA);
}

enum class LocalWorldItemCategory { Perishable, Reward, Quest };

LocalWorldItemCategory LocalWorldCategory(RandomizerGet item) {
    switch (item) {
        case RG_RECOVERY_HEART:
        case RG_GREEN_RUPEE:
        case RG_BLUE_RUPEE:
        case RG_RED_RUPEE:
        case RG_PURPLE_RUPEE:
        case RG_HUGE_RUPEE:
        case RG_ICE_TRAP:
        case RG_MILK:
        case RG_FISH:
        case RG_BOMBS_5:
        case RG_BOMBS_10:
        case RG_BOMBS_20:
        case RG_BOMBCHU_5:
        case RG_BOMBCHU_10:
        case RG_BOMBCHU_20:
        case RG_ARROWS_5:
        case RG_ARROWS_10:
        case RG_ARROWS_30:
        case RG_DEKU_NUTS_5:
        case RG_DEKU_NUTS_10:
        case RG_DEKU_SEEDS_30:
        case RG_DEKU_STICK_1:
        case RG_RED_POTION_REFILL:
        case RG_GREEN_POTION_REFILL:
        case RG_BLUE_POTION_REFILL:
        case RG_TREASURE_GAME_GREEN_RUPEE:
        case RG_BUY_DEKU_NUTS_5:
        case RG_BUY_ARROWS_30:
        case RG_BUY_ARROWS_50:
        case RG_BUY_BOMBS_525:
        case RG_BUY_DEKU_NUTS_10:
        case RG_BUY_DEKU_STICK_1:
        case RG_BUY_BOMBS_10:
        case RG_BUY_FISH:
        case RG_BUY_RED_POTION_30:
        case RG_BUY_GREEN_POTION:
        case RG_BUY_BLUE_POTION:
        case RG_BUY_HEART:
        case RG_BUY_BOMBCHUS_10:
        case RG_BUY_BOMBCHUS_20:
        case RG_BUY_DEKU_SEEDS_30:
        case RG_BUY_BLUE_FIRE:
        case RG_BUY_BOTTLE_BUG:
        case RG_BUY_POE:
        case RG_BUY_FAIRYS_SPIRIT:
        case RG_BUY_ARROWS_10:
        case RG_BUY_BOMBS_20:
        case RG_BUY_BOMBS_30:
        case RG_BUY_BOMBS_535:
        case RG_BUY_RED_POTION_40:
        case RG_BUY_RED_POTION_50:
            return LocalWorldItemCategory::Perishable;
        // Lensless routes are enabled in this mode; seeing hidden objects is optional.
        case RG_DEKU_SHIELD:
        case RG_EMPTY_BOTTLE:
        case RG_BOTTLE_WITH_MILK:
        case RG_BOTTLE_WITH_RED_POTION:
        case RG_BOTTLE_WITH_GREEN_POTION:
        case RG_BOTTLE_WITH_BLUE_POTION:
        case RG_BOTTLE_WITH_FAIRY:
        case RG_BOTTLE_WITH_FISH:
        case RG_BOTTLE_WITH_BLUE_FIRE:
        case RG_BOTTLE_WITH_BUGS:
        case RG_BOTTLE_WITH_POE:
        case RG_BOTTLE_WITH_BIG_POE:
        case RG_ADULT_WALLET:
        case RG_PROGRESSIVE_WALLET:
        case RG_BOTTOM_OF_THE_WELL_SMALL_KEY:
        case RG_BOTTOM_OF_THE_WELL_KEY_RING:
        case RG_GERUDO_TRAINING_GROUND_SMALL_KEY:
        case RG_GERUDO_TRAINING_GROUND_KEY_RING:
        case RG_LENS_OF_TRUTH:
        case RG_MAGIC_BEAN:
        case RG_MAGIC_BEAN_PACK:
        case RG_GOLDEN_SCALE:
        case RG_GIANT_WALLET:
        case RG_EPONAS_SONG:
        case RG_SUNS_SONG:
        case RG_SONG_OF_STORMS:
        case RG_MINUET_OF_FOREST:
        case RG_BOLERO_OF_FIRE:
        case RG_SERENADE_OF_WATER:
        case RG_REQUIEM_OF_SPIRIT:
        case RG_PRELUDE_OF_LIGHT:
        case RG_GIANTS_KNIFE:
        case RG_BIGGORON_SWORD:
        case RG_HYLIAN_SHIELD:
        case RG_STONE_OF_AGONY:
        case RG_FARORES_WIND:
        case RG_NAYRUS_LOVE:
        case RG_ICE_ARROWS:
        case RG_DOUBLE_DEFENSE:
        case RG_PROGRESSIVE_NUT_UPGRADE:
        case RG_PROGRESSIVE_STICK_UPGRADE:
        case RG_MAGIC_DOUBLE:
        case RG_PROGRESSIVE_GORONSWORD:
        case RG_DEKU_TREE_MAP:
        case RG_DODONGOS_CAVERN_MAP:
        case RG_JABU_JABUS_BELLY_MAP:
        case RG_FOREST_TEMPLE_MAP:
        case RG_FIRE_TEMPLE_MAP:
        case RG_WATER_TEMPLE_MAP:
        case RG_SPIRIT_TEMPLE_MAP:
        case RG_SHADOW_TEMPLE_MAP:
        case RG_BOTTOM_OF_THE_WELL_MAP:
        case RG_ICE_CAVERN_MAP:
        case RG_DEKU_TREE_COMPASS:
        case RG_DODONGOS_CAVERN_COMPASS:
        case RG_JABU_JABUS_BELLY_COMPASS:
        case RG_FOREST_TEMPLE_COMPASS:
        case RG_FIRE_TEMPLE_COMPASS:
        case RG_WATER_TEMPLE_COMPASS:
        case RG_SPIRIT_TEMPLE_COMPASS:
        case RG_SHADOW_TEMPLE_COMPASS:
        case RG_BOTTOM_OF_THE_WELL_COMPASS:
        case RG_ICE_CAVERN_COMPASS:
        case RG_PIECE_OF_HEART:
        case RG_HEART_CONTAINER:
        case RG_TREASURE_GAME_HEART:
        case RG_BUY_HYLIAN_SHIELD:
        case RG_FISHING_POLE:
        case RG_HINT:
        case RG_TYCOON_WALLET:
        case RG_QUIVER_INF:
        case RG_BOMB_BAG_INF:
        case RG_BULLET_BAG_INF:
        case RG_STICK_UPGRADE_INF:
        case RG_NUT_UPGRADE_INF:
        case RG_MAGIC_INF:
        case RG_BOMBCHU_INF:
        case RG_WALLET_INF:
        case RG_BIG_BOMB_BAG:
        case RG_BIGGEST_BOMB_BAG:
        case RG_BIG_QUIVER:
        case RG_BIGGEST_QUIVER:
        case RG_BIG_BULLET_BAG:
        case RG_BIGGEST_BULLET_BAG:
        case RG_DEKU_NUT_CAPACITY_30:
        case RG_DEKU_NUT_CAPACITY_40:
        case RG_DEKU_STICK_CAPACITY_20:
        case RG_DEKU_STICK_CAPACITY_30:
        case RG_GORON_MASK:
        case RG_ZORA_MASK:
        case RG_GERUDO_MASK:
            return LocalWorldItemCategory::Reward;
        default:
            return LocalWorldItemCategory::Quest;
    }
}

// Prioritize equipment and abilities, rather than counting dungeon keys as major moves.
bool LocalWorldVarietyQuest(RandomizerGet item) {
    if (LocalWorldCategory(item) != LocalWorldItemCategory::Quest) return false;
    const auto type = Rando::StaticData::RetrieveItem(item).GetItemType();
    return type == ITEMTYPE_ITEM || type == ITEMTYPE_EQUIP || type == ITEMTYPE_SONG;
}

bool LocalWorldProtectedChildQuest(RandomizerGet item) {
    if (LocalWorldCategory(item) != LocalWorldItemCategory::Quest) return false;
    switch (item) {
        case RG_KOKIRI_SWORD:
        case RG_DEKU_SHIELD:
        case RG_FAIRY_SLINGSHOT:
        case RG_PROGRESSIVE_SLINGSHOT:
        case RG_BOMB_BAG:
        case RG_PROGRESSIVE_BOMB_BAG:
        case RG_BOOMERANG:
        case RG_LENS_OF_TRUTH:
        case RG_DINS_FIRE:
        case RG_GORONS_BRACELET:
        case RG_PROGRESSIVE_STRENGTH:
        case RG_SILVER_SCALE:
        case RG_GOLDEN_SCALE:
        case RG_PROGRESSIVE_SCALE:
        case RG_MAGIC_SINGLE:
        case RG_PROGRESSIVE_MAGIC_METER:
        case RG_FAIRY_OCARINA:
        case RG_OCARINA_OF_TIME:
        case RG_PROGRESSIVE_OCARINA:
        case RG_MAGIC_BEAN:
        case RG_MAGIC_BEAN_PACK:
        case RG_EMPTY_BOTTLE:
        case RG_BOTTLE_WITH_MILK:
        case RG_BOTTLE_WITH_RED_POTION:
        case RG_BOTTLE_WITH_GREEN_POTION:
        case RG_BOTTLE_WITH_BLUE_POTION:
        case RG_BOTTLE_WITH_FAIRY:
        case RG_BOTTLE_WITH_FISH:
        case RG_BOTTLE_WITH_BLUE_FIRE:
        case RG_BOTTLE_WITH_BUGS:
        case RG_BOTTLE_WITH_POE:
        case RG_BOTTLE_WITH_BIG_POE:
        case RG_RUTOS_LETTER:
        case RG_WEIRD_EGG:
        case RG_ZELDAS_LETTER:
        case RG_CHILD_WALLET:
        case RG_ADULT_WALLET:
        case RG_GIANT_WALLET:
        case RG_PROGRESSIVE_WALLET:
        case RG_DEKU_STICK_BAG:
        case RG_DEKU_NUT_BAG:
        case RG_PROGRESSIVE_BOMBCHU_BAG:
        case RG_BRONZE_SCALE:
        case RG_POWER_BRACELET:
        case RG_CLIMB:
        case RG_CRAWL:
        case RG_OPEN_CHEST:
        case RG_SPEAK_DEKU:
        case RG_SPEAK_GORON:
        case RG_SPEAK_HYLIAN:
        case RG_SPEAK_KOKIRI:
        case RG_SPEAK_ZORA:
        case RG_ROCS_FEATHER:
        case RG_ZELDAS_LULLABY:
        case RG_EPONAS_SONG:
        case RG_SARIAS_SONG:
        case RG_SUNS_SONG:
        case RG_SONG_OF_TIME:
        case RG_SONG_OF_STORMS:
        case RG_MINUET_OF_FOREST:
        case RG_BOLERO_OF_FIRE:
        case RG_SERENADE_OF_WATER:
        case RG_REQUIEM_OF_SPIRIT:
        case RG_NOCTURNE_OF_SHADOW:
        case RG_PRELUDE_OF_LIGHT:
        case RG_BOTTOM_OF_THE_WELL_SMALL_KEY:
        case RG_BOTTOM_OF_THE_WELL_KEY_RING:
            return true;
        default:
            return false;
    }
}

// Spirit Temple uses one persistent key counter across both ages. Keys do
// not have an age-specific equipment identity; never age-gate a shared key.
bool LocalWorldSharedQuest(RandomizerGet item) {
    return item == RG_SPIRIT_TEMPLE_SMALL_KEY || item == RG_SPIRIT_TEMPLE_KEY_RING;
}

bool LocalWorldItemAgeAllowed(RandomizerGet item, bool adult) {
    return LocalWorldCategory(item) != LocalWorldItemCategory::Quest || LocalWorldSharedQuest(item) ||
           (LocalWorldProtectedChildQuest(item) ? !adult : adult);
}

bool LocalWorldChildDistrict(const Rando::Location& location) {
    if (location.GetRandomizerCheck() == RC_LOCAL_WORLD_DEKU_THEATER_CHEST) return true;
    // Child dungeons belong to their parent districts; availability is checked
    // separately by the child-only logic search. No Hyrule Field or Lake Hylia.
    switch (location.GetArea()) {
        case RCAREA_MARKET:
        case RCAREA_HYRULE_CASTLE:
        case RCAREA_DEATH_MOUNTAIN_TRAIL:
        case RCAREA_GORON_CITY:
        case RCAREA_DEATH_MOUNTAIN_CRATER:
        case RCAREA_KAKARIKO_VILLAGE:
        case RCAREA_GRAVEYARD:
        case RCAREA_ZORAS_RIVER:
        case RCAREA_ZORAS_DOMAIN:
        case RCAREA_ZORAS_FOUNTAIN:
        case RCAREA_KOKIRI_FOREST:
        case RCAREA_LOST_WOODS:
        case RCAREA_SACRED_FOREST_MEADOW:
        case RCAREA_LON_LON_RANCH:
        case RCAREA_DEKU_TREE:
        case RCAREA_DODONGOS_CAVERN:
        case RCAREA_JABU_JABUS_BELLY:
        case RCAREA_BOTTOM_OF_THE_WELL:
            return location.GetScene() != SCENE_GROTTOS;
        default:
            return false;
    }
}

bool LocalWorldNpcMinigame(RandomizerCheck check) {
    switch (check) {
        case RC_MARKET_SHOOTING_GALLERY_REWARD:
        case RC_KAK_SHOOTING_GALLERY_REWARD:
        case RC_MARKET_BOMBCHU_BOWLING_FIRST_PRIZE:
        case RC_MARKET_BOMBCHU_BOWLING_SECOND_PRIZE:
        case RC_LW_OCARINA_MEMORY_GAME:
        case RC_LW_TARGET_IN_WOODS:
        case RC_ZD_DIVING_MINIGAME:
        case RC_LH_CHILD_FISHING:
        case RC_LH_ADULT_FISHING:
        case RC_GF_HBA_1000_POINTS:
        case RC_GF_HBA_1500_POINTS:
        case RC_LLR_TALONS_CHICKENS:
        case RC_ZR_FROGS_ZELDAS_LULLABY:
        case RC_ZR_FROGS_EPONAS_SONG:
        case RC_ZR_FROGS_SARIAS_SONG:
        case RC_ZR_FROGS_SUNS_SONG:
        case RC_ZR_FROGS_SONG_OF_TIME:
        case RC_ZR_FROGS_IN_THE_RAIN:
        case RC_ZR_FROGS_OCARINA_GAME:
            return true;
        default:
            return false;
    }
}

bool LocalWorldMinigame(RandomizerCheck check) {
    return LocalWorldNpcMinigame(check) || check == RC_GRAVEYARD_DAMPE_RACE_FREESTANDING_POH ||
           check == RC_GRAVEYARD_DAMPE_GRAVEDIGGING_TOUR;
}

// Repeat prizes have no collected bit: the saved permutation remains reusable.
// Milk stays in its bottle-dependent slot; other games must not require a bottle.
constexpr std::array<u16, LOCAL_WORLD_NPC_REPEAT_PRIZE_COUNT> localWorldNativeRepeatPrizes = {
    GI_RUPEE_GREEN, GI_RUPEE_BLUE, GI_RUPEE_RED, GI_RUPEE_PURPLE, GI_BOMBCHUS_10, GI_BOMBS_1, GI_MILK
};

// Separate base equipment from capacity rewards and exact upgrade identities.
// Legacy physical placements retain their version 3 item IDs when NPC prizes are off.
RandomizerGet LocalWorldNativeItem(const Rando::Location& location, bool npcPrizesEnabled = false,
                                  u16 rules = NEW_GAME_LOCAL_WORLD_RULES_V1) {
    // This MQ chest's actor encodes GI_KEY_SMALL, although the shared
    // Randomizer table lists a green rupee. Keep historical Local seeds intact.
    if (rules >= NEW_GAME_LOCAL_WORLD_RULES_V6 &&
        location.GetRandomizerCheck() == RC_GERUDO_TRAINING_GROUND_MQ_UNDERWATER_SILVER_RUPEE_CHEST) {
        return RG_GERUDO_TRAINING_GROUND_SMALL_KEY;
    }
    if (npcPrizesEnabled) {
        switch (location.GetRandomizerCheck()) {
            case RC_DEKU_TREE_SLINGSHOT_CHEST:
            case RC_DEKU_TREE_MQ_SLINGSHOT_CHEST: return RG_FAIRY_SLINGSHOT;
            case RC_DODONGOS_CAVERN_BOMB_BAG_CHEST:
            case RC_DODONGOS_CAVERN_MQ_BOMB_BAG_CHEST: return RG_BOMB_BAG;
            case RC_FOREST_TEMPLE_BOW_CHEST:
            case RC_FOREST_TEMPLE_MQ_BOW_CHEST: return RG_FAIRY_BOW;
            default: break;
        }
    }
    switch (location.GetRandomizerCheck()) {
        case RC_MARKET_SHOOTING_GALLERY_REWARD: return RG_BIG_BULLET_BAG;
        case RC_LW_TARGET_IN_WOODS: return RG_BIGGEST_BULLET_BAG;
        case RC_KAK_SHOOTING_GALLERY_REWARD: return RG_BIG_QUIVER;
        case RC_GF_HBA_1500_POINTS: return RG_BIGGEST_QUIVER;
        case RC_MARKET_BOMBCHU_BOWLING_FIRST_PRIZE: return RG_BIG_BOMB_BAG;
        case RC_LH_ADULT_FISHING: return RG_GOLDEN_SCALE;
        case RC_ZD_DIVING_MINIGAME: return RG_SILVER_SCALE; // Fixed through rules 6.
        // This source grants the adult-use upgrade, not another child bracelet.
        case RC_SPIRIT_TEMPLE_SILVER_GAUNTLETS_CHEST: return RG_SILVER_GAUNTLETS;
        case RC_GANONS_CASTLE_SHADOW_TRIAL_GOLDEN_GAUNTLETS_CHEST:
        case RC_GANONS_CASTLE_MQ_SPIRIT_TRIAL_GOLDEN_GAUNTLETS_CHEST: return RG_GOLDEN_GAUNTLETS;
        case RC_GC_DARUNIAS_JOY: return RG_GORONS_BRACELET;
        case RC_GRAVEYARD_HOOKSHOT_CHEST: return RG_HOOKSHOT;
        case RC_WATER_TEMPLE_LONGSHOT_CHEST:
        case RC_WATER_TEMPLE_MQ_LONGSHOT_CHEST: return RG_LONGSHOT;
        default: return location.GetVanillaItem();
    }
}

bool LocalWorldMajorItemRegion(const Rando::Location& location, RandomizerGet item) {
    const auto area = location.GetArea();
    switch (item) {
        case RG_FAIRY_SLINGSHOT:
        case RG_PROGRESSIVE_SLINGSHOT:
            return area == RCAREA_DEKU_TREE || area == RCAREA_KOKIRI_FOREST || area == RCAREA_LOST_WOODS;
        case RG_BOMB_BAG:
        case RG_PROGRESSIVE_BOMB_BAG:
            return area == RCAREA_DODONGOS_CAVERN || area == RCAREA_DEATH_MOUNTAIN_TRAIL || area == RCAREA_GORON_CITY;
        case RG_BOOMERANG:
            return area == RCAREA_JABU_JABUS_BELLY || area == RCAREA_ZORAS_DOMAIN || area == RCAREA_ZORAS_FOUNTAIN;
        case RG_FAIRY_BOW:
        case RG_PROGRESSIVE_BOW:
            return area == RCAREA_FOREST_TEMPLE || area == RCAREA_SACRED_FOREST_MEADOW || area == RCAREA_LOST_WOODS;
        case RG_LONGSHOT:
            return area == RCAREA_WATER_TEMPLE || area == RCAREA_LAKE_HYLIA;
        case RG_MEGATON_HAMMER:
            return area == RCAREA_FIRE_TEMPLE || area == RCAREA_DEATH_MOUNTAIN_CRATER;
        case RG_MIRROR_SHIELD:
            return area == RCAREA_SPIRIT_TEMPLE || area == RCAREA_DESERT_COLOSSUS;
        default:
            return true;
    }
}

bool LocalWorldKeyRing(RandomizerGet item) {
    return item >= RG_FOREST_TEMPLE_KEY_RING && item <= RG_TREASURE_GAME_KEY_RING;
}

RandomizerCheckArea LocalWorldSmallKeyDungeon(RandomizerGet item) {
    switch (item) {
        case RG_FOREST_TEMPLE_SMALL_KEY: return RCAREA_FOREST_TEMPLE;
        case RG_FIRE_TEMPLE_SMALL_KEY: return RCAREA_FIRE_TEMPLE;
        case RG_WATER_TEMPLE_SMALL_KEY: return RCAREA_WATER_TEMPLE;
        case RG_SHADOW_TEMPLE_SMALL_KEY: return RCAREA_SHADOW_TEMPLE;
        case RG_SPIRIT_TEMPLE_SMALL_KEY: return RCAREA_SPIRIT_TEMPLE;
        case RG_BOTTOM_OF_THE_WELL_SMALL_KEY: return RCAREA_BOTTOM_OF_THE_WELL;
        case RG_GERUDO_TRAINING_GROUND_SMALL_KEY: return RCAREA_GERUDO_TRAINING_GROUND;
        case RG_GANONS_CASTLE_SMALL_KEY: return RCAREA_GANONS_CASTLE;
        default: return RCAREA_INVALID;
    }
}

bool LocalWorldBossKey(RandomizerGet item) {
    return item >= RG_FOREST_TEMPLE_BOSS_KEY && item <= RG_GANONS_CASTLE_BOSS_KEY;
}

bool LocalWorldBossKeyRegion(RandomizerCheckArea area, RandomizerGet item) {
    switch (item) {
        case RG_FOREST_TEMPLE_BOSS_KEY:
            return area == RCAREA_FOREST_TEMPLE || area == RCAREA_KOKIRI_FOREST ||
                   area == RCAREA_LOST_WOODS || area == RCAREA_SACRED_FOREST_MEADOW;
        case RG_FIRE_TEMPLE_BOSS_KEY:
            return area == RCAREA_FIRE_TEMPLE || area == RCAREA_DEATH_MOUNTAIN_TRAIL ||
                   area == RCAREA_GORON_CITY || area == RCAREA_DEATH_MOUNTAIN_CRATER;
        case RG_WATER_TEMPLE_BOSS_KEY:
            return area == RCAREA_WATER_TEMPLE || area == RCAREA_ZORAS_RIVER ||
                   area == RCAREA_ZORAS_DOMAIN || area == RCAREA_ZORAS_FOUNTAIN || area == RCAREA_LAKE_HYLIA;
        case RG_SHADOW_TEMPLE_BOSS_KEY:
            return area == RCAREA_SHADOW_TEMPLE || area == RCAREA_KAKARIKO_VILLAGE || area == RCAREA_GRAVEYARD;
        case RG_SPIRIT_TEMPLE_BOSS_KEY:
            return area == RCAREA_SPIRIT_TEMPLE || area == RCAREA_GERUDO_VALLEY ||
                   area == RCAREA_GERUDO_FORTRESS || area == RCAREA_WASTELAND || area == RCAREA_DESERT_COLOSSUS;
        case RG_GANONS_CASTLE_BOSS_KEY:
            return area == RCAREA_GANONS_CASTLE;
        default:
            return true;
    }
}

bool LocalWorldDungeonKey(RandomizerGet item) {
    return LocalWorldSmallKeyDungeon(item) != RCAREA_INVALID || LocalWorldBossKey(item);
}

bool LocalWorldWalletCheck(RandomizerCheck check, u16 rules) {
    if (rules >= NEW_GAME_LOCAL_WORLD_RULES_V5 &&
        (check == RC_KF_KOKIRI_SWORD_CHEST || check == RC_LOCAL_WORLD_DEKU_THEATER_CHEST)) return true;
    // These eligible chests are accessible from the child start without money or equipment.
    return check == RC_KF_MIDOS_TOP_LEFT_CHEST || check == RC_KF_MIDOS_TOP_RIGHT_CHEST ||
           check == RC_KF_MIDOS_BOTTOM_RIGHT_CHEST;
}

bool LocalWorldPlacementAllowed(RandomizerCheck check, RandomizerGet item, bool childAccessible, bool adultAccessible, u16 rules) {
    // Only exchange a scale with the permanent heart piece in its own area.
    // Neither alternate requires diving. Keep the native prize as a safe fallback.
    if (rules >= NEW_GAME_LOCAL_WORLD_RULES_V7) {
        if (item == RG_SILVER_SCALE)
            return childAccessible && (check == RC_ZD_DIVING_MINIGAME || check == RC_ZD_CHEST);
        if (item == RG_GOLDEN_SCALE)
            return adultAccessible && (check == RC_LH_ADULT_FISHING || check == RC_LH_FREESTANDING_POH);
        if (check == RC_ZD_DIVING_MINIGAME || check == RC_LH_ADULT_FISHING)
            return item == RG_PIECE_OF_HEART;
    }
    if (item == RG_CHILD_WALLET) return childAccessible && LocalWorldWalletCheck(check, rules);
    const auto& location = *Rando::StaticData::GetLocation(check);
    if (rules >= NEW_GAME_LOCAL_WORLD_RULES_V6) {
        const auto dungeon = LocalWorldSmallKeyDungeon(item);
        if (LocalWorldKeyRing(item) || item == RG_GERUDO_FORTRESS_SMALL_KEY ||
            (dungeon != RCAREA_INVALID && location.GetArea() != dungeon) ||
            !LocalWorldBossKeyRegion(location.GetArea(), item) ||
            (LocalWorldDungeonKey(item) && LocalWorldMinigame(check))) return false;
    }
    const auto placementCategory = [rules](RandomizerGet reward) {
        // The Training Ground key must be able to exchange with the ammunition
        // and rupee chests on its route. Other Rewards keep their original pool.
        if (rules >= NEW_GAME_LOCAL_WORLD_RULES_V6 && reward == RG_GERUDO_TRAINING_GROUND_SMALL_KEY) {
            return LocalWorldItemCategory::Quest;
        }
        return LocalWorldCategory(reward);
    };
    const auto category = placementCategory(item);
    const auto nativeCategory = placementCategory(LocalWorldNativeItem(location, false, rules));
    // Quest items may use any eligible chest/permanent pickup. Allow displaced
    // Rewards/Perishables in native Quest slots while retaining their other pools.
    // NPC minigames remain category-restricted below.
    if (category != nativeCategory && category != LocalWorldItemCategory::Quest &&
        nativeCategory != LocalWorldItemCategory::Quest) return false;
    if (!LocalWorldMajorItemRegion(location, item)) return false;
    if (LocalWorldCategory(item) == LocalWorldItemCategory::Quest &&
        !LocalWorldProtectedChildQuest(item) && !LocalWorldSharedQuest(item) && !adultAccessible) return false;
    if (LocalWorldSharedQuest(item) && !childAccessible && !adultAccessible) return false;
    if (LocalWorldMinigame(check) &&
        (LocalWorldCategory(item) == LocalWorldItemCategory::Quest ||
         LocalWorldCategory(item) != LocalWorldCategory(LocalWorldNativeItem(location)))) return false;
    if (LocalWorldProtectedChildQuest(item) && (!childAccessible || !LocalWorldChildDistrict(location))) return false;
    if (item == RG_ICE_TRAP && location.GetActorID() != ACTOR_EN_BOX) return false;
    return true;
}

bool LocalWorldFixedStoryItem(RandomizerGet item) {
    switch (item) {
        case RG_RUTOS_LETTER:
        case RG_MASTER_SWORD:
        case RG_FAIRY_OCARINA:
        case RG_OCARINA_OF_TIME:
        case RG_PROGRESSIVE_OCARINA:
        case RG_KOKIRI_EMERALD:
        case RG_GORON_RUBY:
        case RG_ZORA_SAPPHIRE:
        case RG_FOREST_MEDALLION:
        case RG_FIRE_MEDALLION:
        case RG_WATER_MEDALLION:
        case RG_SPIRIT_MEDALLION:
        case RG_SHADOW_MEDALLION:
        case RG_LIGHT_MEDALLION:
            return true;
        default:
            return false;
    }
}

bool IsLocalWorldBiggoronItem(RandomizerGet item) {
    switch (item) {
        case RG_POCKET_EGG:
        case RG_COJIRO:
        case RG_ODD_MUSHROOM:
        case RG_ODD_POTION:
        case RG_POACHERS_SAW:
        case RG_BROKEN_SWORD:
        case RG_PRESCRIPTION:
        case RG_EYEBALL_FROG:
        case RG_EYEDROPS:
        case RG_CLAIM_CHECK:
        case RG_BIGGORON_SWORD:
        case RG_PROGRESSIVE_GORONSWORD:
            return true;
        default:
            return false;
    }
}

bool IsLocalWorldLocation(const Rando::Location& location, bool forestSwordQuest, bool npcPrizesEnabled, u16 rules) {
    if (rules >= NEW_GAME_LOCAL_WORLD_RULES_V3) {
        if (location.GetRandomizerCheck() == RC_LOCAL_WORLD_DEKU_THEATER_CHEST) return true;
        if (rules < NEW_GAME_LOCAL_WORLD_RULES_V6 &&
            (LocalWorldBossKey(location.GetVanillaItem()) || location.GetRCType() == RCTYPE_BOSS_KEY ||
             location.GetRCType() == RCTYPE_GANON_BOSS_KEY)) return false;
    }
    if (rules >= NEW_GAME_LOCAL_WORLD_RULES_V6 && LocalWorldKeyRing(location.GetVanillaItem())) return false;
    if (LocalWorldFixedStoryItem(location.GetVanillaItem()) ||
        location.GetRCType() == RCTYPE_ADULT_TRADE || IsLocalWorldBiggoronItem(location.GetVanillaItem()) ||
        location.GetVanillaItem() == RG_GREG_RUPEE ||
        location.GetRandomizerCheck() == RC_GF_CHEST || // Child variant is an Odd Mushroom trade source.
        location.GetRCType() == RCTYPE_GF_KEY ||
        location.GetVanillaItem() == RG_GERUDO_FORTRESS_SMALL_KEY ||
        location.GetRandomizerCheck() == RC_UNKNOWN_CHECK || location.GetVanillaItem() == RG_NONE ||
        location.GetScene() == SCENE_TREASURE_BOX_SHOP || location.GetScene() == SCENE_GROTTOS ||
        (forestSwordQuest && rules < NEW_GAME_LOCAL_WORLD_RULES_V4 &&
         location.GetRandomizerCheck() == RC_KF_KOKIRI_SWORD_CHEST)) {
        return false; // Keep grottos, chest-game prizes and the fixed Forest Sword wallet out of the pool.
    }
    if (location.GetRandomizerCheck() == RC_ZD_DIVING_MINIGAME)
        return rules >= NEW_GAME_LOCAL_WORLD_RULES_V7 && npcPrizesEnabled;
    if (LocalWorldNpcMinigame(location.GetRandomizerCheck())) {
        return npcPrizesEnabled && LocalWorldCategory(LocalWorldNativeItem(location)) != LocalWorldItemCategory::Quest;
    }
    const auto collection = location.GetCollectionCheck();
    if (location.GetActorID() == ACTOR_EN_BOX) {
        return collection.type == SPOILER_CHK_CHEST;
    }
    if (location.GetActorID() == ACTOR_EN_ITEM00 || location.GetActorID() == ACTOR_ITEM_B_HEART) {
        return collection.type == SPOILER_CHK_COLLECTABLE && collection.flag > 0 && collection.flag < 32;
    }
    // These permanent pickups are listed as event checks rather than actor checks.
    return location.GetRandomizerCheck() == RC_LH_UNDERWATER_ITEM ||
           location.GetRandomizerCheck() == RC_LH_SUN;
}
} // namespace

// Each reward in an upgrade family grants the next tier, regardless of its source.
extern "C" GetItemEntry LocalWorldShuffle_ResolveUpgrade(GetItemEntry entry) {
    if (!IS_LOCAL_WORLD_SHUFFLE) return entry;
    if (entry.modIndex == MOD_RANDOMIZER && (entry.itemId == RG_MAGIC_SINGLE || entry.itemId == RG_MAGIC_DOUBLE)) {
        auto resolved = Rando::StaticData::RetrieveItem(gSaveContext.isMagicAcquired ? RG_MAGIC_DOUBLE : RG_MAGIC_SINGLE).GetGIEntry_Copy();
        resolved.getItemFrom = entry.getItemFrom;
        return resolved;
    }
    if (entry.modIndex != MOD_NONE) return entry;
    struct Family { u32 upgrade; u8 firstLevel; std::vector<s16> items; };
    static const Family families[] = {
        {UPG_SCALE, 0, {GI_SCALE_SILVER, GI_SCALE_GOLDEN}},
        {UPG_STRENGTH, 0, {GI_BRACELET, GI_GAUNTLETS_SILVER, GI_GAUNTLETS_GOLD}},
        {UPG_WALLET, 0, {GI_WALLET_ADULT, GI_WALLET_GIANT}},
        {UPG_QUIVER, 0, {GI_BOW, GI_QUIVER_40, GI_QUIVER_50}},
        {UPG_BULLET_BAG, 0, {GI_SLINGSHOT, GI_BULLET_BAG_40, GI_BULLET_BAG_50}},
        {UPG_BOMB_BAG, 0, {GI_BOMB_BAG_20, GI_BOMB_BAG_30, GI_BOMB_BAG_40}},
        {UPG_STICKS, 1, {GI_STICK_UPGRADE_20, GI_STICK_UPGRADE_30}},
        {UPG_NUTS, 1, {GI_NUT_UPGRADE_30, GI_NUT_UPGRADE_40}},
    };
    // Tier zero must give the weapon, so an upgrade found first can establish insurance ownership.
    s16 actual = entry.getItemId == GI_BULLET_BAG_30 ? GI_SLINGSHOT : entry.getItemId;
    for (const auto& family : families) {
        if (std::find(family.items.begin(), family.items.end(), actual) == family.items.end()) continue;
        const int level = CUR_UPG_VALUE(family.upgrade);
        const size_t index = std::clamp<int>(level - family.firstLevel, 0, static_cast<int>(family.items.size()) - 1);
        actual = family.items[index];
        break;
    }
    if (actual == GI_HOOKSHOT || actual == GI_LONGSHOT) {
        actual = INV_CONTENT(ITEM_HOOKSHOT) == ITEM_NONE ? GI_HOOKSHOT : GI_LONGSHOT;
    }
    if (actual == entry.getItemId) return entry;
    auto resolved = ItemTableManager::Instance->RetrieveItemEntry(MOD_NONE, actual);
    resolved.getItemFrom = entry.getItemFrom;
    resolved.insuranceCheck = entry.insuranceCheck;
    if (entry.insuranceCheck) resolved.field |= 0x80;
    return resolved;
}

// Keep validation aligned with the progressive rewards actually granted in game.
extern "C" s32 LocalWorldShuffle_ApplyLogicItem(u16 item) {
    auto context = Rando::Context::GetInstance();
    if (localWorldLogicContext == nullptr || context.get() != localWorldLogicContext) return false;
    auto logic = context->GetLogic();
    switch (item) {
        case RG_FAIRY_BOW:
        case RG_FAIRY_SLINGSHOT:
        case RG_BIG_QUIVER:
        case RG_BIGGEST_QUIVER:
        case RG_BIG_BULLET_BAG:
        case RG_BIGGEST_BULLET_BAG:
        case RG_BIG_BOMB_BAG:
        case RG_BIGGEST_BOMB_BAG:
        case RG_BOMB_BAG: {
            const bool bow = item == RG_FAIRY_BOW || item == RG_BIG_QUIVER || item == RG_BIGGEST_QUIVER;
            const bool sling = item == RG_FAIRY_SLINGSHOT || item == RG_BIG_BULLET_BAG || item == RG_BIGGEST_BULLET_BAG;
            const u32 upgrade = bow ? UPG_QUIVER : sling ? UPG_BULLET_BAG : UPG_BOMB_BAG;
            const u32 inventoryItem = bow ? ITEM_BOW : sling ? ITEM_SLINGSHOT : ITEM_BOMB;
            logic->SetUpgrade(upgrade, std::min<int>(3, logic->CurrentUpgrade(upgrade) + 1));
            logic->SetInventory(inventoryItem, inventoryItem);
            return true;
        }
        case RG_ADULT_WALLET:
        case RG_GIANT_WALLET:
            logic->SetUpgrade(UPG_WALLET, std::min<int>(2, logic->CurrentUpgrade(UPG_WALLET) + 1));
            return true;
        case RG_DEKU_STICK_CAPACITY_20:
        case RG_DEKU_STICK_CAPACITY_30:
        case RG_DEKU_NUT_CAPACITY_30:
        case RG_DEKU_NUT_CAPACITY_40: {
            const u32 upgrade = item == RG_DEKU_STICK_CAPACITY_20 || item == RG_DEKU_STICK_CAPACITY_30 ? UPG_STICKS : UPG_NUTS;
            logic->SetUpgrade(upgrade, std::min<int>(3, std::max<int>(1, logic->CurrentUpgrade(upgrade)) + 1));
            return true;
        }
        case RG_SILVER_SCALE:
        case RG_GOLDEN_SCALE:
            logic->SetUpgrade(UPG_SCALE, std::min<int>(2, logic->CurrentUpgrade(UPG_SCALE) + 1));
            return true;
        case RG_MAGIC_SINGLE:
        case RG_MAGIC_DOUBLE: {
            auto* save = logic->GetSaveContext();
            save->magicLevel = std::min<int>(2, save->magicLevel + 1);
            save->isMagicAcquired = true;
            save->isDoubleMagicAcquired = save->magicLevel >= 2;
            return true;
        }
        case RG_HOOKSHOT:
        case RG_LONGSHOT:
            logic->SetInventory(ITEM_HOOKSHOT, logic->CurrentInventory(ITEM_HOOKSHOT) == ITEM_NONE ? ITEM_HOOKSHOT : ITEM_LONGSHOT);
            return true;
        case RG_GORONS_BRACELET:
        case RG_SILVER_GAUNTLETS:
        case RG_GOLDEN_GAUNTLETS: {
            const u8 level = std::min<int>(3, logic->CurrentUpgrade(UPG_STRENGTH) + 1);
            logic->SetUpgrade(UPG_STRENGTH, std::max<u8>(level, logic->CurrentUpgrade(UPG_STRENGTH)));
            logic->SetRandoInf(RAND_INF_CAN_GRAB, true);
            return true;
        }
        default:
            return false;
    }
}

extern "C" s32 LocalWorldShuffle_LogicAgeAllowed(u16 check, s32 adult) {
    auto context = Rando::Context::GetInstance();
    if (!localWorldEnforceLogicAge || context.get() != localWorldLogicContext ||
        localWorldLogicChecks == nullptr || !localWorldLogicChecks->count(static_cast<RandomizerCheck>(check))) return true;
    auto item = context->GetItemLocation(static_cast<RandomizerCheck>(check))->GetPlacedRandomizerGet();
    return LocalWorldItemAgeAllowed(item, adult != 0);
}

namespace Rando {
namespace {
struct WorldLogicPair {
    RandomizerRegion startA;
    RandomizerRegion destinationB;
    RandomizerRegion startB;
    RandomizerRegion destinationA;
};

constexpr WorldLogicPair globalWorldLogicPairs[] = {
#define WORLD_PAIR(outbound, inbound, startA, destinationB, startB, destinationA) { startA, destinationB, startB, destinationA },
#include "GlobalWorldPairs.inc"
#undef WORLD_PAIR
};
static_assert(std::size(globalWorldLogicPairs) == NEW_GAME_GLOBAL_WORLD_PAIR_COUNT);

Entrance* FindWorldLogicExit(RandomizerRegion source, RandomizerRegion destination) {
    for (auto& exit : RegionTable(source)->exits) {
        if (exit.GetConnectedRegionKey() == destination) return &exit;
    }
    return nullptr;
}

bool InstallLocalWorldLogic(u8 rank) {
    constexpr WorldLogicPair pairs[] = {
        {RR_HYRULE_FIELD, RR_LW_BRIDGE, RR_LW_BRIDGE, RR_HYRULE_FIELD},
        {RR_HF_TO_LAKE_HYLIA, RR_LAKE_HYLIA, RR_LAKE_HYLIA, RR_HF_TO_LAKE_HYLIA},
        {RR_HYRULE_FIELD, RR_GERUDO_VALLEY, RR_GERUDO_VALLEY, RR_HYRULE_FIELD},
        {RR_HYRULE_FIELD, RR_KAKARIKO_VILLAGE, RR_KAKARIKO_VILLAGE, RR_HYRULE_FIELD},
        {RR_HYRULE_FIELD, RR_ZR_FRONT, RR_ZR_FRONT, RR_HYRULE_FIELD},
    };
    u8 destinations[std::size(pairs)]{};
    Entrance_DecodeLocalWorldPermutation(rank, destinations);
    std::array<Entrance*, std::size(pairs)> forward{}, reverse{};
    for (size_t i = 0; i < std::size(pairs); ++i) {
        const auto& pair = pairs[i];
        forward[i] = FindWorldLogicExit(pair.startA, pair.destinationB);
        reverse[i] = FindWorldLogicExit(pair.startB, pair.destinationA);
        if (!forward[i] || !reverse[i]) return false;
    }
    for (size_t i = 0; i < std::size(pairs); ++i) {
        forward[i]->Disconnect();
        reverse[i]->Disconnect();
    }
    for (size_t i = 0; i < std::size(pairs); ++i) {
        const auto target = destinations[i];
        forward[i]->Connect(pairs[target].destinationB);
        reverse[target]->Connect(pairs[i].destinationA);
    }
    return true;
}

template <typename CheckProgression>
bool GenerateGlobalWorldAssignments(NewGameConfigSaveData& config, u32 seed, bool masterQuest, CheckProgression check) {
    constexpr size_t count = NEW_GAME_GLOBAL_WORLD_PAIR_COUNT;
    std::array<Entrance*, count> forward{}, reverse{};
    std::array<u8, count> assignment{};
    for (size_t i = 0; i < count; ++i) {
        const auto& pair = globalWorldLogicPairs[i];
        forward[i] = FindWorldLogicExit(pair.startA, pair.destinationB);
        reverse[i] = FindWorldLogicExit(pair.startB, pair.destinationA);
        if (!forward[i] || !reverse[i]) {
            SPDLOG_ERROR("Global World Shuffle: missing logic edge for pair {}", i);
            return false;
        }
        assignment[i] = static_cast<u8>(i);
    }
    const auto install = [&]() {
        for (size_t i = 0; i < count; ++i) {
            forward[i]->Disconnect();
            reverse[i]->Disconnect();
        }
        for (size_t i = 0; i < count; ++i) {
            const auto target = assignment[i];
            forward[i]->Connect(globalWorldLogicPairs[target].destinationB);
            reverse[target]->Connect(globalWorldLogicPairs[i].destinationA);
        }
    };

    if (NewGameConfig_HasConsolidatedWorld(&config)) {
        ConsolidatedWorld::Planner planner(seed);
        unsigned structuralRejections = 0;
        unsigned progressionRejections = 0;
        const auto started = std::chrono::steady_clock::now();
        ConsolidatedWorld::Map best{};
        int bestScore = INT_MAX;
        int shortlist = 0;
        for (unsigned attempt = 0; attempt < 4096 && progressionRejections < 160; ++attempt) {
            ConsolidatedWorld::Map candidate{};
            int score;
            if (!planner.Propose(candidate) || !ConsolidatedWorld::Validate(candidate.data(), &score)) {
                ++structuralRejections;
                continue;
            }
            if (score < bestScore) {
                best = candidate;
                bestScore = score;
            }
            if (++shortlist < 3) continue;
            assignment = best;
            install();
            if (check()) {
                std::copy(assignment.begin(), assignment.end(), config.worldAssignments);
                const auto ms = std::chrono::duration_cast<std::chrono::milliseconds>(
                    std::chrono::steady_clock::now() - started).count();
                SPDLOG_INFO("Local World Rules 3: seed {}, structural rejects {}, progression rejects {}, {} ms",
                            seed, structuralRejections, progressionRejections, ms);
                return true;
            }
            ++progressionRejections;
            shortlist = 0;
            bestScore = INT_MAX;
        }
        // A retry to evaluate a different item payload must begin with the native graph.
        for (size_t i = 0; i < count; ++i) assignment[i] = static_cast<u8>(i);
        install();
        SPDLOG_ERROR("Local World Rules 3 exhausted: seed {}, structural rejects {}, progression rejects {}",
                     seed, structuralRejections, progressionRejections);
        return false;
    }

    // Start with authored connectivity and keep only swaps that preserve
    // progression against the candidate's actual items.
    if (!check()) {
        SPDLOG_ERROR("Global World Shuffle: authored world failed progression for seed {}", seed);
        return false;
    }
    const auto started = std::chrono::steady_clock::now();
    const auto sameScene = [](const Entrance* source, RandomizerRegion destination) {
        const auto scene = source->GetParentRegion()->scene;
        return scene != SCENE_ID_MAX && scene == RegionTable(destination)->scene;
    };
    const auto compatible = [&](size_t source, size_t target) {
        return !sameScene(forward[source], globalWorldLogicPairs[target].destinationB) &&
               !sameScene(reverse[target], globalWorldLogicPairs[source].destinationA);
    };
    std::mt19937 random(seed ^ 0x3B7AC491u ^ (masterQuest ? 0x6EDC217Fu : 0u));
    const auto choose = [&]() { return static_cast<u8>((static_cast<u64>(random()) * count) >> 32); };
    size_t accepted = 0;
    size_t rejected = 0;
    for (size_t attempt = 0; attempt < count * 4; ++attempt) {
        const auto a = choose();
        const auto b = choose();
        if (a == b || assignment[a] == b || assignment[b] == a ||
            GlobalWorldPair_RequiresVanilla(a) || GlobalWorldPair_RequiresVanilla(b) ||
            !compatible(a, assignment[b]) || !compatible(b, assignment[a])) continue;
        std::swap(assignment[a], assignment[b]);
        install();
        if (check()) {
            ++accepted;
        } else {
            ++rejected;
            std::swap(assignment[a], assignment[b]);
            install();
        }
    }
    size_t vanilla = 0;
    for (size_t i = 0; i < count; ++i) vanilla += assignment[i] == i;
    const auto elapsed = std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now() - started);
    SPDLOG_INFO("Global World Shuffle: seed {}, MQ {}, accepted swaps {}, rejected swaps {}, vanilla {}, {} ms",
                seed, masterQuest, accepted, rejected, vanilla, elapsed.count());
    if (accepted == 0) return false;
    std::copy(assignment.begin(), assignment.end(), config.worldAssignments);
    return true;
}
}

bool Context::GenerateLocalWorldShuffle(LocalWorldShuffleSaveData& result, NewGameConfigSaveData* globalWorld) {
    const auto* configuration = localWorldGenerationConfig;
    const bool mixed = configuration && NewGameConfig_HasMixedLayout(configuration);
    const bool authoredItems = (globalWorld || mixed) && configuration->itemShuffle == NEW_GAME_CONFIG_OFF;
    const auto usesMq = [&](s16 scene) { return LocalWorldSceneUsesMq(configuration, scene, result.masterQuest); };
    auto originalContext = Context::GetInstance();
    auto originalLogic = ::logic;
    auto* originalRawContext = ::ctx;
    auto graph = std::make_unique<std::array<Region, RR_MAX>>();
    for (auto& region : *graph) {
        region.scene = SCENE_ID_MAX;
        region.timePass = false;
    }
    // Allocate/copy before touching shared state; an allocation failure must leave it intact.
    auto originalSpiritData = Region::spiritLogicData;
    std::vector<EventAccess> originalGrottoEvents;
    std::shared_ptr<Context> simulation;
    bool sharedStateSwapped = false;
    auto* savedLogicContext = localWorldLogicContext;
    auto* savedLogicChecks = localWorldLogicChecks;
    const bool savedEnforceAge = localWorldEnforceLogicAge;
    LocalShuffleRestore restore{[&]() {
        if (!sharedStateSwapped) return;
        localWorldLogicContext = savedLogicContext;
        localWorldLogicChecks = savedLogicChecks;
        localWorldEnforceLogicAge = savedEnforceAge;
        if (simulation) {
            auto simulationLogic = simulation->GetLogic();
            if (simulationLogic->mSaveContext != nullptr && simulationLogic->mSaveContext != &gSaveContext) {
                delete simulationLogic->mSaveContext;
                simulationLogic->mSaveContext = nullptr;
            }
            // Logic normally keeps a shared reference to Context; break the temporary cycle.
            simulationLogic->SetContext(nullptr);
        }
        mContext = originalContext;
        ::ctx = originalRawContext;
        ::logic = originalLogic;
        for (size_t i = 0; i < RR_MAX; ++i) {
            SwapLocalShuffleRegion(areaTable[i], (*graph)[i]);
        }
        originalGrottoEvents.swap(grottoEvents);
        originalSpiritData.swap(Region::spiritLogicData);
    }};

    // Install even the allocating std::function guard before any shared mutation.
    for (size_t i = 0; i < RR_MAX; ++i) {
        SwapLocalShuffleRegion(areaTable[i], (*graph)[i]);
    }
    originalGrottoEvents.swap(grottoEvents);
    sharedStateSwapped = true;
    try {
        simulation = std::make_shared<Context>();
        mContext = simulation;
        simulation->GetLogic()->SetContext(simulation);
        LocalWorldSetReviewProfile(*simulation, LOCAL_WORLD_RATING_GLITCHES);
        simulation->GetOption(RSK_FOREST).Set(RO_CLOSED_FOREST_ON);
        simulation->GetOption(RSK_DOOR_OF_TIME).Set(RO_DOOROFTIME_CLOSED);
        simulation->GetOption(RSK_GERUDO_FORTRESS).Set(RO_GF_CARPENTERS_NORMAL);
        simulation->GetOption(RSK_RAINBOW_BRIDGE).Set(RO_BRIDGE_VANILLA);
        simulation->GetOption(RSK_SHUFFLE_MAPANDCOMPASS).Set(RO_DUNGEON_ITEM_LOC_VANILLA);
        simulation->GetOption(RSK_KEYSANITY).Set(RO_DUNGEON_ITEM_LOC_VANILLA);
        simulation->GetOption(RSK_BOSS_KEYSANITY).Set(RO_DUNGEON_ITEM_LOC_VANILLA);
        simulation->GetOption(RSK_GANONS_BOSS_KEY).Set(RO_GANON_BOSS_KEY_VANILLA);
        simulation->GetOption(RSK_GERUDO_KEYS).Set(RO_GERUDO_KEYS_VANILLA);
        simulation->GetOption(RSK_SELECTED_STARTING_AGE).Set(RO_AGE_CHILD);
        if (globalWorld || mixed) simulation->GetTrials()->RequireAll();
        simulation->GetOption(RSK_STARTING_HEARTS).Set(
            std::clamp<int>(result.startingHearts ? result.startingHearts : 3, 1, 5) - 1);
        for (auto* dungeon : simulation->GetDungeons()->GetDungeonList()) {
            if (usesMq(dungeon->GetScene())) {
                dungeon->SetMQ();
            } else {
                dungeon->ClearMQ();
            }
        }
        RegionTable_Init();
        if (mixed && configuration->worldRulesVersion == NEW_GAME_WORLD_RULES_V1 &&
            !InstallLocalWorldLogic(Entrance_GenerateLocalWorldPermutation(result.seed, false))) return false;
        if (authoredItems) {
            // The shared key thresholds cover spending keys on other doors
            // first. Authored rewards guarantee these specific opening routes.
            if (usesMq(SCENE_FIRE_TEMPLE)) {
                RegionTable(RR_FIRE_TEMPLE_MQ_FOYER_LOWER)->GetExit(RR_FIRE_TEMPLE_MQ_LOOP_HEXAGON_ROOM)
                    ->SetCondition([] {
                        return ::logic->SmallKeys(SCENE_FIRE_TEMPLE, 1) &&
                               ::ctx->GetItemLocation(RC_FIRE_TEMPLE_MQ_NEAR_BOSS_CHEST)->IsAddedToPool();
                    });
            }
            if (usesMq(SCENE_SHADOW_TEMPLE)) {
                RegionTable(RR_SHADOW_TEMPLE_MQ_SPINNER_ROOM)->GetExit(RR_SHADOW_TEMPLE_MQ_WHISPERING_WALLS_START)
                    ->SetCondition([] {
                        return AnyAgeTime([] { return ::logic->HasExplosives(); }) &&
                               ::logic->CanUse(RG_LENS_OF_TRUTH) && ::logic->SmallKeys(SCENE_SHADOW_TEMPLE, 1) &&
                               ::ctx->GetItemLocation(RC_SHADOW_TEMPLE_MQ_EARLY_GIBDOS_CHEST)->IsAddedToPool();
                    });
            }
            if (usesMq(SCENE_SPIRIT_TEMPLE)) {
                // In the authored child route, rooms 1->4, 4->5 and
                // 9->10 are the three key doors before the gauntlets.
                RegionTable(RR_SPIRIT_TEMPLE_MQ_SKULLTULA_STAIRS)->GetExit(RR_SPIRIT_TEMPLE_MQ_CHILD_THRONE)
                    ->SetCondition([] { return ::logic->SmallKeys(SCENE_SPIRIT_TEMPLE, ::logic->IsChild ? 3 : 4); });

                // The child approaches the hall from the statue room, collects its
                // key before moving the silver block, then takes the gauntlets.
                auto& hall = Region::spiritLogicData.at(RR_SPIRIT_TEMPLE_MQ_BIG_BLOCKS_DOOR);
                hall.childKeys = 2;
                hall.childAccess = [] { return RegionTable(RR_SPIRIT_TEMPLE_MQ_BIG_BLOCKS_DOOR)->Child(); };
                auto& gauntlets = Region::spiritLogicData.at(RR_SPIRIT_TEMPLE_MQ_OUTER_RIGHT_HAND);
                gauntlets.childKeys = 3;
                gauntlets.childAccess = [] { return RegionTable(RR_SPIRIT_TEMPLE_MQ_OUTER_RIGHT_HAND)->Child(); };

                // The route to the child climb chest is already unlocked after
                // the gauntlets. Adult uses the Longshot to collect its key.
                RegionTable(RR_SPIRIT_TEMPLE_MQ_STATUE_ROOM_CHILD)->GetExit(RR_SPIRIT_TEMPLE_MQ_SUN_ON_FLOOR)
                    ->SetCondition([] {
                        return ::logic->SmallKeys(SCENE_SPIRIT_TEMPLE, 6) ||
                               (::logic->IsAdult && ::logic->CanUse(RG_LONGSHOT) &&
                                ::ctx->GetItemLocation(RC_SPIRIT_TEMPLE_SILVER_GAUNTLETS_CHEST)->IsAddedToPool());
                    });
                auto& climbChest = Region::spiritLogicData.at(RR_SPIRIT_TEMPLE_MQ_SUN_ON_FLOOR);
                climbChest.adultKeys = 3;
                climbChest.adultAccess = [] { return RegionTable(RR_SPIRIT_TEMPLE_MQ_SUN_ON_FLOOR)->Adult(); };

                // Three keys open the child route. The Longshot chest supplies
                // the fourth for the adult route from the statue room.
                const auto adultStairDoor = [] {
                    return ::logic->SmallKeys(SCENE_SPIRIT_TEMPLE, 5) ||
                           (::logic->IsAdult && ::logic->SmallKeys(SCENE_SPIRIT_TEMPLE, 4) &&
                            ::ctx->GetItemLocation(RC_SPIRIT_TEMPLE_MQ_CHILD_CLIMB_SOUTH_CHEST)->IsAddedToPool());
                };
                RegionTable(RR_SPIRIT_TEMPLE_MQ_STATUE_ROOM_ADULT)->GetExit(RR_SPIRIT_TEMPLE_MQ_FIRE_WALL_STAIRS_LOWER)
                    ->SetCondition(adultStairDoor);
                RegionTable(RR_SPIRIT_TEMPLE_MQ_FIRE_WALL_STAIRS_LOWER)->GetExit(RR_SPIRIT_TEMPLE_MQ_STATUE_ROOM_ADULT)
                    ->SetCondition(adultStairDoor);
                // The first child lock is already open when returning as Adult
                // to hit the Hammer switch from the inside.
                RegionTable(RR_SPIRIT_TEMPLE_MQ_UNDER_LIKE_LIKE)->GetExit(RR_SPIRIT_TEMPLE_MQ_1F_CHEST_SWITCH)
                    ->SetCondition([] {
                        return ::logic->SmallKeys(SCENE_SPIRIT_TEMPLE, 7) ||
                               (::logic->IsAdult &&
                                ::ctx->GetItemLocation(RC_SPIRIT_TEMPLE_SILVER_GAUNTLETS_CHEST)->IsAddedToPool());
                    });
            }
            if (!usesMq(SCENE_WATER_TEMPLE)) {
                const auto pillarDoor = [] {
                    return ::logic->WaterLevel(WL_LOW) && ::logic->SmallKeys(SCENE_WATER_TEMPLE, 1) &&
                           ::ctx->GetItemLocation(RC_WATER_TEMPLE_TORCHES_CHEST)->IsAddedToPool();
                };
                RegionTable(RR_WATER_TEMPLE_MAIN)->GetExit(RR_WATER_TEMPLE_PILLAR_1F)->SetCondition(pillarDoor);
                RegionTable(RR_WATER_TEMPLE_PILLAR_1F)->GetExit(RR_WATER_TEMPLE_MAIN)->SetCondition(pillarDoor);
                // Take the waterfall route before spending keys in the
                // canal. Two authored keys sit beyond Dark Link's room.
                const auto waterfallDoor = [] { return ::logic->SmallKeys(SCENE_WATER_TEMPLE, 4); };
                RegionTable(RR_WATER_TEMPLE_WATERFALL_TOP)->GetExit(RR_WATER_TEMPLE_TOGGLE_SWITCH)
                    ->SetCondition(waterfallDoor);
                RegionTable(RR_WATER_TEMPLE_TOGGLE_SWITCH)->GetExit(RR_WATER_TEMPLE_WATERFALL_TOP)
                    ->SetCondition(waterfallDoor);
            }
            if (!usesMq(SCENE_SPIRIT_TEMPLE)) {
                // The Original child route uses only rooms 1->4 and 9->10.
                const auto childThroneDoor = [] {
                    return ::logic->SmallKeys(SCENE_SPIRIT_TEMPLE, ::logic->IsChild ? 2 : 3);
                };
                RegionTable(RR_SPIRIT_TEMPLE_SKULLTULA_STAIRS)->GetExit(RR_SPIRIT_TEMPLE_CHILD_THRONE)
                    ->SetCondition(childThroneDoor);
                RegionTable(RR_SPIRIT_TEMPLE_CHILD_THRONE)->GetExit(RR_SPIRIT_TEMPLE_SKULLTULA_STAIRS)
                    ->SetCondition(childThroneDoor);
                auto& sunBlock = Region::spiritLogicData.at(RR_SPIRIT_TEMPLE_SUN_BLOCK_CHEST_LEDGE);
                sunBlock.childKeys = 1;
                sunBlock.childAccess = [] { return RegionTable(RR_SPIRIT_TEMPLE_SUN_BLOCK_CHEST_LEDGE)->Child(); };
                auto& gauntlets = Region::spiritLogicData.at(RR_SPIRIT_TEMPLE_OUTER_RIGHT_HAND);
                gauntlets.childKeys = 2;
                gauntlets.childAccess = [] { return RegionTable(RR_SPIRIT_TEMPLE_OUTER_RIGHT_HAND)->Child(); };
            }
        }
        std::vector<RandomizerCheck> checks;
        std::vector<RandomizerGet> rewards;
        std::vector<RandomizerCheck> required;
        std::set<std::tuple<int, int, int>> identities;
        for (const auto& location : StaticData::GetLocationTable()) {
            if (location.GetRandomizerCheck() == RC_UNKNOWN_CHECK ||
                !LocalWorldLocationMatchesLayout(location, usesMq(location.GetScene()))) {
                continue;
            }
            const auto check = location.GetRandomizerCheck();
            simulation->GetItemLocation(check)->SetPlacedItem(LocalWorldNativeItem(location, result.npcPrizesEnabled != 0, localWorldGenerationRules));
            if (!authoredItems && IsLocalWorldLocation(location, result.forestSwordQuest != 0, result.npcPrizesEnabled != 0,
                                     localWorldGenerationRules)) {
                if (!LocalWorldNpcMinigame(check) && location.GetActorID() != ACTOR_ID_MAX &&
                    !identities.emplace(location.GetActorID(), location.GetScene(), location.GetActorParams()).second) {
                    SPDLOG_ERROR("Local world shuffle: ambiguous source {}", location.GetName());
                    return false;
                }
                checks.push_back(check);
                rewards.push_back(localWorldGenerationRules >= NEW_GAME_LOCAL_WORLD_RULES_V4 &&
                                          check == RC_KF_KOKIRI_SWORD_CHEST
                                      ? RG_CHILD_WALLET : LocalWorldNativeItem(location, result.npcPrizesEnabled != 0, localWorldGenerationRules));
                // Optional pickups may be inaccessible; validate completion below.
            }
        }
        const bool shuffledTheater = localWorldGenerationRules >= NEW_GAME_LOCAL_WORLD_RULES_V3;
        const bool shuffledWallet = localWorldGenerationRules >= NEW_GAME_LOCAL_WORLD_RULES_V4;
        if (shuffledTheater) {
            checks.push_back(RC_LOCAL_WORLD_DEKU_THEATER_CHEST);
            rewards.push_back(RG_KOKIRI_SWORD);
            simulation->GetItemLocation(RC_LOCAL_WORLD_DEKU_THEATER_CHEST)->SetPlacedItem(RG_KOKIRI_SWORD);
        }
        if ((!authoredItems && checks.empty()) || checks.size() > LOCAL_WORLD_SHUFFLE_MAX_CHECKS) {
            return false;
        }
        if (result.forestSwordQuest) {
            // Older rules use fixed quest rewards. The pocket stands in for the
            // pre-rules-3 Theater chest only during progression simulation.
            simulation->GetOption(RSK_SHUFFLE_CHILD_WALLET).Set(RO_GENERIC_ON);
            if (!shuffledWallet) {
                simulation->GetItemLocation(RC_KF_KOKIRI_SWORD_CHEST)->SetPlacedItem(RG_CHILD_WALLET);
            }
            if (!shuffledTheater) {
                simulation->GetItemLocation(RC_LINKS_POCKET)->SetPlacedItem(RG_KOKIRI_SWORD);
            }
            // The real pocket is not an item source in this simulation.
            for (auto& region : areaTable) {
                auto& locations = region.locations;
                locations.erase(std::remove_if(locations.begin(), locations.end(), [](const LocationAccess& access) {
                    return access.GetLocation() == RC_LINKS_POCKET;
                }), locations.end());
            }
            const auto theater = shuffledTheater ? RC_LOCAL_WORLD_DEKU_THEATER_CHEST : RC_LINKS_POCKET;
            areaTable[RR_DEKU_THEATER].locations.emplace_back(theater, []() {
                return ::logic->CanOpenLargeChest();
            });
            if (!shuffledWallet) required.push_back(RC_KF_KOKIRI_SWORD_CHEST);
            if (!shuffledTheater) required.push_back(RC_LINKS_POCKET);
        }
        if (authoredItems && configuration->requireChildWallet) {
            // Item-Off/Enemy-On awards the required wallet from Mido's top-left chest.
            simulation->GetOption(RSK_SHUFFLE_CHILD_WALLET).Set(RO_GENERIC_ON);
            simulation->GetItemLocation(RC_KF_MIDOS_TOP_LEFT_CHEST)->SetPlacedItem(RG_CHILD_WALLET);
            required.push_back(RC_KF_MIDOS_TOP_LEFT_CHEST);
        }
        // Validate unchanged NPC rewards too: a reachable chest alone is not completion.
        for (auto boss : StaticData::dungeonRewardLocations) {
            required.push_back(boss);
        }
        required.push_back(RC_GANON);
        const std::set<RandomizerCheck> shuffledChecks(checks.begin(), checks.end());
        localWorldLogicContext = simulation.get();
        localWorldLogicChecks = &shuffledChecks;
        std::set<RandomizerCheck> possibleAsAdult;
        auto searchWorld = [&](bool childOnly, bool assumeInventory, bool ignorePlacementAge = false) {
            localWorldEnforceLogicAge = !assumeInventory && !ignorePlacementAge;
            simulation->GetLogic()->Reset();
            Regions::AccessReset();
            simulation->LocationReset();
            if (assumeInventory) {
                // Used only to discover potential destinations at each age.
                // Real placement validation below never assumes items.
                for (const auto& location : StaticData::GetLocationTable()) {
                    if (location.GetRandomizerCheck() != RC_UNKNOWN_CHECK && location.GetVanillaItem() != RG_NONE &&
                        LocalWorldLocationMatchesLayout(location, usesMq(location.GetScene()))) {
                        StaticData::RetrieveItem(LocalWorldNativeItem(location, result.npcPrizesEnabled != 0, localWorldGenerationRules)).ApplyEffect();
                    }
                }
                if (result.forestSwordQuest) StaticData::RetrieveItem(RG_CHILD_WALLET).ApplyEffect();
            }
            if (assumeInventory) {
                // Maximum access is a destination upper bound, not a playable route.
                // Freeze the assumed inventory: revisiting fixed progressive rewards
                // would otherwise apply upgrades again and overflow their levels.
                simulation->GetLogic()->CalculatingAvailableChecks = true;
                if (!childOnly) {
                    // Discover adult destinations independently of the child-to-adult
                    // route. Real validation below must still earn time travel.
                    RegionTable(RR_ROOT)->adultDay = true;
                    RegionTable(RR_ROOT)->adultNight = true;
                }
            }
            GetAccessibleLocationsStruct search(0);
            search.haveTimeAccess = true;
            // PropagateTimeTravel requires this flag. With sphere-zero complete,
            // exit processing does not turn it on: child-only searches stay child.
            search.foundTempleOfTime = !childOnly;
            search.validatedStartingRegion = true;
            search.sphereZeroComplete = true;
            search.timePassChildDay = search.timePassChildNight = true;
            search.timePassAdultDay = search.timePassAdultNight = !childOnly;
            do {
                search.InitLoop();
                for (size_t i = 0; i < search.regionPool.size(); ++i) {
                    ProcessRegion(RegionTable(search.regionPool[i]), search);
                }
            } while (search.logicUpdated);
            std::set<RandomizerCheck> reached;
            for (const auto& location : StaticData::GetLocationTable()) {
                auto check = location.GetRandomizerCheck();
                if (check != RC_UNKNOWN_CHECK && simulation->GetItemLocation(check)->IsAddedToPool()) reached.insert(check);
            }
            if (assumeInventory && !childOnly) {
                // Maximum-inventory adult destinations only. Real searches below
                // must earn every item at its assigned age through the scoped hook.
                const auto previousRegion = ::logic->CurrentRegionKey;
                const auto previousCheck = ::logic->CurrentCheckKey;
                for (size_t regionIndex = 0; regionIndex < RR_MAX; ++regionIndex) {
                    auto& region = areaTable[regionIndex];
                    ::logic->CurrentRegionKey = static_cast<RandomizerRegion>(regionIndex);
                    for (const auto& access : region.locations) {
                        ::logic->CurrentCheckKey = access.GetLocation();
                        if ((region.adultDay && access.CheckConditionAtAgeTime(::logic->IsAdult, ::logic->AtDay)) ||
                            (region.adultNight && access.CheckConditionAtAgeTime(::logic->IsAdult, ::logic->AtNight))) {
                            possibleAsAdult.insert(access.GetLocation());
                        }
                    }
                }
                ::logic->CurrentRegionKey = previousRegion;
                ::logic->CurrentCheckKey = previousCheck;
            }
            if (shuffledTheater && simulation->GetItemLocation(RC_LOCAL_WORLD_DEKU_THEATER_CHEST)->IsAddedToPool()) {
                reached.insert(RC_LOCAL_WORLD_DEKU_THEATER_CHEST);
            }
            return reached;
        };
        bool logGlobalBaseline = true;
        const auto globalRequirementsReached = [&](const auto& childReached, const auto& fullReached) {
            const bool zelda = childReached.count(RC_HC_ZELDAS_LETTER) && childReached.count(RC_SONG_FROM_IMPA);
            const bool field = RegionTable(RR_HYRULE_FIELD)->Child() && RegionTable(RR_HYRULE_FIELD)->Adult();
            const bool market = RegionTable(RR_THE_MARKET)->Child();
            const auto* pedestal = RegionTable(RR_TOT_BEYOND_DOOR_OF_TIME);
            const bool timeTravel = pedestal->Child() && pedestal->Adult() && fullReached.count(RC_TOT_MASTER_SWORD);
            const auto missing = std::count_if(required.begin(), required.end(),
                                               [&](auto location) { return !fullReached.count(location); });
            bool childClock = false;
            bool adultClock = false;
            for (const auto& region : areaTable) {
                if (!region.timePass) continue;
                childClock |= region.childDay && region.childNight;
                adultClock |= region.adultDay && region.adultNight;
            }
            const bool saria = !globalWorld || !NewGameConfig_HasConsolidatedWorld(globalWorld) ||
                               childReached.count(RC_LW_GIFT_FROM_SARIA);
            const bool valid = zelda && field && market && timeTravel && !missing && childClock && adultClock && saria;
            if (logGlobalBaseline && !valid) {
                SPDLOG_ERROR("Global World Shuffle baseline: Zelda {}, Field {}, Market {}, Master Sword and time travel {}, "
                             "missing mandatory rewards {}, child/adult clock {}/{}; reached child/full checks {}/{}",
                             zelda, field, market, timeTravel, missing, childClock, adultClock,
                             childReached.size(), fullReached.size());
                for (auto location : required) {
                    if (!fullReached.count(location)) {
                        SPDLOG_ERROR("Global World Shuffle baseline missed {}", StaticData::GetLocation(location)->GetName());
                    }
                }
                SPDLOG_ERROR("Global World Shuffle baseline items: hookshot {}, longshot {}, iron boots {}, Zora tunic {}, "
                             "lens {}, hover boots {}, mirror shield {}, light arrows {}",
                             ::logic->HasItem(RG_HOOKSHOT), ::logic->HasItem(RG_LONGSHOT), ::logic->HasItem(RG_IRON_BOOTS),
                             ::logic->HasItem(RG_ZORA_TUNIC), ::logic->HasItem(RG_LENS_OF_TRUTH), ::logic->HasItem(RG_HOVER_BOOTS),
                             ::logic->HasItem(RG_MIRROR_SHIELD), ::logic->HasItem(RG_LIGHT_ARROWS));
                SPDLOG_ERROR("Global World Shuffle baseline Water Temple: entrance {}, main {}, Dark Link {}, "
                             "boss entrance {}, boss room {}, boss key {}, keys {}",
                             RegionTable(RR_WATER_TEMPLE_ENTRYWAY)->Adult(), RegionTable(RR_WATER_TEMPLE_MAIN)->Adult(),
                             RegionTable(RR_WATER_TEMPLE_DARK_LINK_ROOM)->Adult(),
                             RegionTable(RR_WATER_TEMPLE_BOSS_ENTRYWAY)->Adult(), RegionTable(RR_WATER_TEMPLE_BOSS_ROOM)->Adult(),
                             ::logic->HasItem(RG_WATER_TEMPLE_BOSS_KEY), ::logic->GetSmallKeyCount(SCENE_WATER_TEMPLE));
                SPDLOG_ERROR("Global World Shuffle baseline Spirit Temple: Colossus child/adult {}/{}, gauntlets {}, "
                             "gauntlet check {}, adult hand {}, keys {}, boss key {}",
                             RegionTable(RR_DESERT_COLOSSUS)->Child(), RegionTable(RR_DESERT_COLOSSUS)->Adult(),
                             ::logic->HasItem(RG_SILVER_GAUNTLETS), fullReached.count(RC_SPIRIT_TEMPLE_SILVER_GAUNTLETS_CHEST),
                             RegionTable(usesMq(SCENE_SPIRIT_TEMPLE) ? RR_SPIRIT_TEMPLE_MQ_OUTER_LEFT_HAND : RR_SPIRIT_TEMPLE_OUTER_LEFT_HAND)->Adult(),
                             ::logic->GetSmallKeyCount(SCENE_SPIRIT_TEMPLE), ::logic->HasItem(RG_SPIRIT_TEMPLE_BOSS_KEY));
                for (const auto& location : StaticData::GetLocationTable()) {
                    if (location.GetVanillaItem() == RG_SPIRIT_TEMPLE_SMALL_KEY &&
                        LocalWorldLocationMatchesLayout(location, usesMq(location.GetScene()))) {
                        SPDLOG_ERROR("Global World Shuffle baseline Spirit key {}: {}",
                                     location.GetName(), fullReached.count(location.GetRandomizerCheck()) > 0);
                    }
                }
            }
            logGlobalBaseline = false;
            return valid;
        };
        if (authoredItems) {
            LocalWorldSetReviewProfile(*simulation, LOCAL_WORLD_RATING_STANDARD);
            const auto check = [&]() {
                const auto child = searchWorld(true, false);
                const auto full = searchWorld(false, false);
                return globalRequirementsReached(child, full);
            };
            if (globalWorld) return GenerateGlobalWorldAssignments(*globalWorld, result.seed, result.masterQuest, check);
            if (!check()) return false;
            SPDLOG_INFO("Mixed dungeon progression verified for seed {} with authored items", result.seed);
            return true;
        }
        const auto possibleAsChild = searchWorld(true, true);
        searchWorld(false, true);
        SPDLOG_INFO("Local world shuffle: seed {}, MQ {}, Forest Sword {}, {} sources; maximum child/adult access {}/{}",
                    result.seed, result.masterQuest != 0, result.forestSwordQuest != 0, checks.size(),
                    possibleAsChild.size(), possibleAsAdult.size());
        RandomizerCheck walletCheck = RC_UNKNOWN_CHECK;
        if (shuffledWallet) {
            auto walletAccess = possibleAsChild;
            if (localWorldGenerationRules >= NEW_GAME_LOCAL_WORLD_RULES_V5) {
                // Test the five routes from the child start before granting any location rewards.
                for (int check = 0; check < RC_MAX; ++check) {
                    simulation->GetItemLocation(static_cast<RandomizerCheck>(check))->DelayItem();
                }
                walletAccess = searchWorld(true, false, true);
                for (int check = 0; check < RC_MAX; ++check) {
                    simulation->GetItemLocation(static_cast<RandomizerCheck>(check))->SaveDelayedItem();
                }
            }
            std::vector<RandomizerCheck> walletChecks;
            for (auto check : checks) {
                if (LocalWorldWalletCheck(check, localWorldGenerationRules) && walletAccess.count(check)) {
                    walletChecks.push_back(check);
                }
            }
            if (localWorldGenerationRules >= NEW_GAME_LOCAL_WORLD_RULES_V5) {
                SPDLOG_INFO("Local world shuffle: {} wallet destinations reachable from child start", walletChecks.size());
            }
            if (walletChecks.empty()) return false;
            std::mt19937 walletRandom(result.seed ^ 0xC71D5A41u);
            walletCheck = walletChecks[std::uniform_int_distribution<size_t>(0, walletChecks.size() - 1)(walletRandom)];
            required.push_back(walletCheck);
        }
        auto canPlace = [&](size_t slot, RandomizerGet item) {
            if (shuffledWallet && (item == RG_CHILD_WALLET || checks[slot] == walletCheck)) {
                return item == RG_CHILD_WALLET && checks[slot] == walletCheck;
            }
            return LocalWorldPlacementAllowed(checks[slot], item, possibleAsChild.count(checks[slot]) != 0,
                                              possibleAsAdult.count(checks[slot]) != 0, localWorldGenerationRules);
        };
        std::mt19937 random(result.seed);
        std::copy(localWorldNativeRepeatPrizes.begin(), localWorldNativeRepeatPrizes.end(), result.npcRepeatPrizes);
        if (result.npcPrizesEnabled) {
            std::shuffle(std::begin(result.npcRepeatPrizes), std::end(result.npcRepeatPrizes) - 1, random);
        }
        // Preserve the original item multiset and legal age/region domains.
        // Quest placements may exchange with chest/permanent-pickup categories;
        // Perishables and Rewards otherwise keep their own pools and have no age limit.
        const auto originalRewards = rewards;
        std::vector<std::vector<size_t>> destinations(checks.size());
        for (size_t item = 0; item < checks.size(); ++item) {
            for (size_t slot = 0; slot < checks.size(); ++slot) {
                if (canPlace(slot, originalRewards[item])) destinations[item].push_back(slot);
            }
            std::shuffle(destinations[item].begin(), destinations[item].end(), random);
            auto native = std::find(destinations[item].begin(), destinations[item].end(), item);
            if (native != destinations[item].end()) std::iter_swap(native, destinations[item].begin());
        }
        std::vector<int> itemAtSlot(checks.size(), -1);
        std::function<bool(size_t, std::vector<bool>&)> match = [&](size_t item, std::vector<bool>& visited) {
            for (auto slot : destinations[item]) {
                if (visited[slot]) continue;
                visited[slot] = true;
                if (itemAtSlot[slot] < 0 || match(static_cast<size_t>(itemAtSlot[slot]), visited)) {
                    itemAtSlot[slot] = static_cast<int>(item);
                    return true;
                }
            }
            return false;
        };
        for (size_t item = 0; item < checks.size(); ++item) {
            std::vector<bool> visited(checks.size(), false);
            if (!match(item, visited)) {
                SPDLOG_ERROR("Local world shuffle: matching failed for {} (item {}, native source '{}'), {} eligible slots, {} alternating-path slots",
                    StaticData::RetrieveItem(originalRewards[item]).GetName().GetEnglish(),
                    static_cast<unsigned>(originalRewards[item]), StaticData::GetLocation(checks[item])->GetName(),
                    destinations[item].size(), std::count(visited.begin(), visited.end(), true));
                for (size_t slot = 0; slot < checks.size(); ++slot) {
                    if (!visited[slot]) continue;
                    const int owner = itemAtSlot[slot];
                    const auto assigned = owner < 0 ? RG_NONE : originalRewards[owner];
                    SPDLOG_ERROR("Local world shuffle: contested slot '{}' [{}], child {}, adult {}, assigned '{}'",
                        StaticData::GetLocation(checks[slot])->GetName(), static_cast<unsigned>(checks[slot]),
                        possibleAsChild.count(checks[slot]) != 0, possibleAsAdult.count(checks[slot]) != 0,
                        StaticData::RetrieveItem(assigned).GetName().GetEnglish());
                }
                for (size_t slot = 0; slot < checks.size(); ++slot) {
                    if (itemAtSlot[slot] >= 0) continue;
                    SPDLOG_ERROR("Local world shuffle: unmatched slot '{}' [{}], native item {}, child {}, adult {}",
                        StaticData::GetLocation(checks[slot])->GetName(), static_cast<unsigned>(checks[slot]),
                        static_cast<unsigned>(originalRewards[slot]), possibleAsChild.count(checks[slot]) != 0,
                        possibleAsAdult.count(checks[slot]) != 0, localWorldGenerationRules);
                }
                return false;
            }
        }
        size_t protectedItemCount = 0;
        for (size_t slot = 0; slot < checks.size(); ++slot) {
            rewards[slot] = originalRewards[itemAtSlot[slot]];
            simulation->GetItemLocation(checks[slot])->SetPlacedItem(rewards[slot]);
            protectedItemCount += LocalWorldProtectedChildQuest(rewards[slot]) ? 1 : 0;
        }
        const bool shuffleScales = localWorldGenerationRules >= NEW_GAME_LOCAL_WORLD_RULES_V7;
        const auto scalesReachable = [&](const auto& child, const auto& full) {
            if (!shuffleScales) return true;
            if (!child.count(RC_ZD_DIVING_MINIGAME) || !full.count(RC_LH_ADULT_FISHING)) return false;
            for (size_t i = 0; i < checks.size(); ++i) {
                if (rewards[i] == RG_SILVER_SCALE && !child.count(checks[i])) return false;
                if (rewards[i] == RG_GOLDEN_SCALE && !full.count(checks[i])) return false;
            }
            return true;
        };
        const auto qualifyGlobal = [&](u8& rating) {
            if (!globalWorld && !mixed) return true;
            LocalWorldSetReviewProfile(*simulation, rating);
            const auto check = [&]() {
                const auto child = searchWorld(true, false);
                const auto full = searchWorld(false, false);
                if (!globalRequirementsReached(child, full) || !scalesReachable(child, full)) return false;
                for (size_t i = 0; i < checks.size(); ++i) {
                    if (LocalWorldProtectedChildQuest(rewards[i]) && !child.count(checks[i])) return false;
                    if (LocalWorldDungeonKey(rewards[i]) && !full.count(checks[i])) return false;
                }
                return true;
            };
            if (globalWorld ? !GenerateGlobalWorldAssignments(*globalWorld, result.seed, result.masterQuest, check)
                            : !check()) return false;
            for (u8 profile = LOCAL_WORLD_RATING_STANDARD; profile < rating; ++profile) {
                LocalWorldSetReviewProfile(*simulation, profile);
                if (check()) {
                    rating = profile;
                    break;
                }
            }
            return true;
        };
        auto storeSeed = [&](u8 rating) {
            if (!qualifyGlobal(rating)) return false;
            result.state = LOCAL_WORLD_SHUFFLE_READY;
            result.seedRating = rating;
            result.placementCount = static_cast<u16>(checks.size());
            for (size_t i = 0; i < checks.size(); ++i) {
                result.placements[i] = {static_cast<u16>(checks[i]), static_cast<u16>(rewards[i]), 0,
                                        static_cast<u8>(possibleAsChild.count(checks[i]) != 0),
                                        static_cast<u8>(possibleAsAdult.count(checks[i]) != 0)};
            }
            // No warning may bypass invalid IDs, missing checks, item-pool or placement constraints.
            if (!LocalWorldShuffle_ValidateData(&result, localWorldGenerationRules, configuration)) {
                SPDLOG_ERROR("Local world shuffle: structural validation failed before seed review");
                return false;
            }
            SPDLOG_INFO("Local world shuffle: seed {} rated {}", result.seed,
                        LocalWorldShuffle_RatingName(rating));
            return true;
        };
        const bool restrictedKeys = localWorldGenerationRules >= NEW_GAME_LOCAL_WORLD_RULES_V6;
        const size_t requiredKeyCount = restrictedKeys ?
            std::count_if(originalRewards.begin(), originalRewards.end(), LocalWorldDungeonKey) : 0;
        const size_t requiredScore = required.size() + protectedItemCount + requiredKeyCount + shuffleScales;
        std::set<RandomizerCheck> lastChildReach, lastWorldReach;
        auto validate = [&]() {
            lastChildReach = searchWorld(true, false);
            lastWorldReach = searchWorld(false, false);
            size_t reached = shuffleScales && scalesReachable(lastChildReach, lastWorldReach);
            for (auto check : required) reached += lastWorldReach.count(check);
            for (size_t i = 0; i < checks.size(); ++i) {
                if (LocalWorldProtectedChildQuest(rewards[i])) reached += lastChildReach.count(checks[i]);
                if (restrictedKeys && LocalWorldDungeonKey(rewards[i])) reached += lastWorldReach.count(checks[i]);
            }
            return reached;
        };
        auto canSwap = [&](size_t a, size_t b) {
            return canPlace(a, rewards[b]) && canPlace(b, rewards[a]);
        };
        auto swapRewards = [&](size_t a, size_t b) {
            std::swap(rewards[a], rewards[b]);
            simulation->GetItemLocation(checks[a])->SetPlacedItem(rewards[a]);
            simulation->GetItemLocation(checks[b])->SetPlacedItem(rewards[b]);
        };
        if (localWorldGenerationRules == NEW_GAME_LOCAL_WORLD_RULES_V2 || shuffledTheater) {
            const int requested = 1 + ((result.seed % 3 + result.masterQuest + result.forestSwordQuest) % 3);
            using Layout = std::vector<RandomizerGet>;
            using Variety = std::pair<size_t, size_t>;
            struct Candidate {
                Layout layout;
                LocalWorldShuffleSaveData data{};
                Variety variety{};
                size_t serial = 0;
            };
            auto loadLayout = [&](const Layout& layout) {
                rewards = layout;
                for (size_t i = 0; i < checks.size(); ++i) {
                    simulation->GetItemLocation(checks[i])->SetPlacedItem(rewards[i]);
                }
            };
            auto prioritizeMove = [&](RandomizerGet item) {
                return (shuffleScales && (item == RG_SILVER_SCALE || item == RG_GOLDEN_SCALE)) ||
                       LocalWorldVarietyQuest(item) || (restrictedKeys && LocalWorldDungeonKey(item));
            };
            auto scoreVariety = [&]() {
                Variety score{};
                for (size_t i = 0; i < checks.size(); ++i) {
                    if (rewards[i] != originalRewards[i]) {
                        ++score.second;
                        if (prioritizeMove(rewards[i])) ++score.first;
                    }
                }
                return score;
            };
            auto snapshot = [&](u8 rating) {
                auto data = result;
                data.state = LOCAL_WORLD_SHUFFLE_READY;
                data.seedRating = rating;
                data.placementCount = static_cast<u16>(checks.size());
                for (size_t i = 0; i < checks.size(); ++i) {
                    data.placements[i] = {static_cast<u16>(checks[i]), static_cast<u16>(rewards[i]), 0,
                        static_cast<u8>(possibleAsChild.count(checks[i]) != 0),
                        static_cast<u8>(possibleAsAdult.count(checks[i]) != 0)};
                }
                return data;
            };
            auto rank = [&](size_t score) {
                return std::pair{score, lastChildReach.size() + lastWorldReach.size()};
            };
            const Layout nativeMatch = rewards;
            std::mt19937 repairRandom(result.seed ^ 0x71B8AC3Du);
            std::mt19937 varietyRandom(result.seed ^ 0xD9E30B5Fu);
            std::uniform_int_distribution<size_t> slot(0, checks.size() - 1);
            constexpr size_t repairBudget = 1950;
            constexpr size_t varietyBudget = 900;
            constexpr size_t initialRepairBudget = 1200;
            const size_t runs = result.masterQuest ? 8 : 4;
            size_t repairCalls = 0;
            size_t varietyCalls = 0;
            size_t bestProgress = 0;
            Layout stalled = rewards;
            std::vector<Layout> verifiedRepairs;
            bool repaired = false;
            for (size_t run = 0; run < runs && repairCalls < repairBudget; ++run) {
                if (repaired && (verifiedRepairs.size() >= 2 || run >= 5 || !result.masterQuest)) break;

                loadLayout(nativeMatch);
                const bool continueStall = !repaired && run == 4;
                if (continueStall) loadLayout(stalled);
                if (run != 0 && !continueStall) {
                    // A deterministic sub-seed supplies a fresh legal assignment.
                    std::mt19937 restartRandom(result.seed ^ (0x9E3779B9u * static_cast<u32>(run)));
                    std::bernoulli_distribution retainNative(0.75);
                    auto edges = destinations;
                    for (size_t i = 0; i < edges.size(); ++i) {
                        std::shuffle(edges[i].begin(), edges[i].end(), restartRandom);
                        if (!retainNative(restartRandom)) continue;
                        const auto native = std::find(edges[i].begin(), edges[i].end(), i);
                        if (native != edges[i].end()) std::iter_swap(native, edges[i].begin());
                    }
                    std::vector<int> assignment(checks.size(), -1);
                    std::function<bool(size_t, std::vector<bool>&)> assign = [&](size_t i, std::vector<bool>& seen) {
                        for (auto dest : edges[i]) {
                            if (seen[dest]) continue;
                            seen[dest] = true;
                            if (assignment[dest] < 0 || assign(static_cast<size_t>(assignment[dest]), seen)) {
                                assignment[dest] = static_cast<int>(i);
                                return true;
                            }
                        }
                        return false;
                    };
                    bool matched = true;
                    for (size_t i = 0; i < edges.size() && matched; ++i) {
                        std::vector<bool> seen(checks.size());
                        matched = assign(i, seen);
                    }
                    if (!matched) continue;
                    Layout newLayout(checks.size());
                    for (size_t i = 0; i < checks.size(); ++i) newLayout[i] = originalRewards[assignment[i]];
                    loadLayout(newLayout);
                }
                LocalWorldSetReviewProfile(*simulation, LOCAL_WORLD_RATING_GLITCHES);
                const size_t limit = run < 4 ? initialRepairBudget * (run + 1) / 4 :
                    std::min(repairBudget, repairCalls + 225);
                ++repairCalls;
                size_t progress = validate();
                std::set<Layout> seenLayouts{rewards};
                size_t neutralMoves = 0;
                auto saveProgress = [&]() {
                    if (progress > bestProgress) {
                        bestProgress = progress;
                        stalled = rewards;
                    }
                };
                saveProgress();
                while (progress < requiredScore && repairCalls < limit) {
                    const auto currentRank = rank(progress);
                    std::vector<std::pair<size_t, size_t>> legal;
                    for (size_t a = 0; a < checks.size(); ++a) {
                        const auto& access = LocalWorldProtectedChildQuest(rewards[a]) ? lastChildReach : lastWorldReach;
                        if (access.count(checks[a]) || (LocalWorldCategory(rewards[a]) != LocalWorldItemCategory::Quest &&
                            !StaticData::RetrieveItem(rewards[a]).IsAdvancement())) continue;
                        for (size_t b = 0; b < checks.size(); ++b) {
                            if (lastWorldReach.count(checks[b]) && rewards[a] != rewards[b] && canSwap(a, b)) {
                                legal.emplace_back(a, b);
                            }
                        }
                    }
                    std::shuffle(legal.begin(), legal.end(), repairRandom);
                    bool advanced = false;
                    const size_t neighborhood = std::min<size_t>(legal.size(), run >= 4 ? 112 : 72);
                    for (size_t i = 0; i < neighborhood && repairCalls < limit; ++i) {
                        const auto [a, b] = legal[i];
                        swapRewards(a, b);
                        if (seenLayouts.count(rewards)) {
                            swapRewards(a, b);
                            continue;
                        }
                        ++repairCalls;
                        const auto next = validate();
                        const bool neutral = next == progress && neutralMoves < (run >= 4 ? 72u : 32u) &&
                            (rank(next) > currentRank || (i >= 15 && i % 8 == 7));
                        if (next > progress || neutral) {
                            neutralMoves = neutral ? neutralMoves + 1 : 0;
                            progress = next;
                            advanced = true;
                            seenLayouts.insert(rewards);
                            saveProgress();
                            break;
                        }
                        swapRewards(a, b);
                    }
                    if (!advanced) break;
                }
                if (progress == requiredScore) verifiedRepairs.push_back(rewards);
                repaired = !verifiedRepairs.empty();
            }
            std::array<std::optional<Candidate>, 4> buckets;
            size_t serial = 0;
            auto classify = [&]() {
                u8 actual = LOCAL_WORLD_RATING_UNVERIFIED;
                unsigned passes = 0;
                for (u8 profile = LOCAL_WORLD_RATING_STANDARD; profile <= LOCAL_WORLD_RATING_GLITCHES; ++profile) {
                    LocalWorldSetReviewProfile(*simulation, profile);
                    ++varietyCalls;
                    if (validate() == requiredScore) {
                        passes |= 1u << profile;
                        if (actual == LOCAL_WORLD_RATING_UNVERIFIED) actual = profile;
                    }
                }
                if (actual <= LOCAL_WORLD_RATING_GLITCHES) {
                    const auto variety = scoreVariety();
                    auto& best = buckets[actual];
                    if (!best || variety > best->variety) {
                        auto data = snapshot(actual);
                        if (!LocalWorldShuffle_ValidateData(&data, localWorldGenerationRules, configuration)) {
                            throw std::runtime_error("Local World candidate failed structural validation");
                        }
                        best = Candidate{rewards, data, variety, serial++};
                    }
                }
                return passes;
            };
            if (repaired) {
                for (const auto& layout : verifiedRepairs) {
                    loadLayout(layout);
                    classify();
                }
                const u8 preferred = requested >= 1 && requested <= 3 && buckets[requested] ?
                    static_cast<u8>(requested) : buckets[1] ? 1 : buckets[2] ? 2 : 3;
                loadLayout(buckets[preferred]->layout);
                {
                    std::vector<size_t> sources(checks.size());
                    for (size_t i = 0; i < sources.size(); ++i) sources[i] = i;
                    std::shuffle(sources.begin(), sources.end(), varietyRandom);
                    const size_t guidedLimit = varietyBudget * 58 / 100;
                    for (const auto a : sources) {
                        if (rewards[a] != originalRewards[a] || !prioritizeMove(rewards[a])) continue;
                        std::vector<size_t> alternatives;
                        for (size_t b = 0; b < checks.size(); ++b) {
                            if (a != b && rewards[a] != originalRewards[b] && rewards[a] != rewards[b] && canSwap(a,b))
                                alternatives.push_back(b);
                        }
                        std::shuffle(alternatives.begin(), alternatives.end(), varietyRandom);
                        size_t attemptsForItem = 0;
                        for (auto b : alternatives) {
                            if (varietyCalls + 3 > guidedLimit || attemptsForItem >= 13) break;
                            const auto prior = scoreVariety();
                            swapRewards(a,b);
                            if (scoreVariety().first <= prior.first) { swapRewards(a,b); continue; }
                            ++attemptsForItem;
                            const auto passes = classify();
                            if ((passes & (1u << preferred)) && !(passes & ((1u << preferred) - 1u))) break;
                            swapRewards(a,b);
                        }
                    }
                    loadLayout(buckets[preferred]->layout);
                }
            }
            if (repaired) {
                classify();
                const u8 focus = requested >= 1 && requested <= 3 ? static_cast<u8>(requested) : LOCAL_WORLD_RATING_GLITCHES;
                // A target walk starts from a known verified table. If the requested
                // profile cannot pass, continue under its verified fallback profile.
                u8 walkProfile = focus;
                LocalWorldSetReviewProfile(*simulation, walkProfile);
                ++varietyCalls;
                if (validate() != requiredScore) {
                    for (u8 p = 1; p <= 3; ++p) {
                        if (buckets[p]) { walkProfile = p; break; }
                    }
                }
                for (size_t trial = 0; trial < checks.size() * 16 && varietyCalls + 4 <= varietyBudget; ++trial) {
                    const size_t a = slot(varietyRandom);
                    const size_t b = slot(varietyRandom);
                    if (a == b || rewards[a] == rewards[b] || !canSwap(a, b)) continue;
                    const auto previous = scoreVariety();
                    swapRewards(a, b);
                    const auto proposed = scoreVariety();
                    if (proposed.first < previous.first) {
                        swapRewards(a, b);
                        continue;
                    }
                    LocalWorldSetReviewProfile(*simulation, walkProfile);
                    ++varietyCalls;
                    if (validate() != requiredScore) {
                        swapRewards(a, b);
                        continue;
                    }
                    // Checkpoint improving layouts and periodic waypoints in all
                    // profiles. The other accepted walk states never replace a bucket.
                    if (proposed > previous || trial % 29 == 0) classify();
                }
            } else {
                loadLayout(stalled);
                classify();
            }
            if (repaired) {
                const bool trickyMiss = !result.masterQuest && requested == 2 && !buckets[2] && buckets[1];
                const bool majorRoom = buckets[requested] && buckets[requested]->variety.first <
                    static_cast<size_t>(std::count_if(originalRewards.begin(), originalRewards.end(), prioritizeMove));
                if (trickyMiss || majorRoom) {
                    const u8 tier = trickyMiss ? 1 : static_cast<u8>(requested);
                    loadLayout(buckets[tier]->layout);
                    std::mt19937 extra(result.seed ^ 0x91DC12ABu);
                    const auto limit = varietyCalls + (trickyMiss ? 135 : 54);
                    std::vector<std::pair<size_t, size_t>> proposals;
                    for (size_t a = 0; a < checks.size(); ++a) {
                        if (rewards[a] != originalRewards[a] || !prioritizeMove(rewards[a])) continue;
                        for (size_t b = 0; b < checks.size(); ++b) {
                            if (a != b && rewards[a] != rewards[b] && canSwap(a,b)) proposals.emplace_back(a,b);
                        }
                    }
                    std::shuffle(proposals.begin(), proposals.end(), extra);
                    size_t next = 0;
                    for (size_t trial = 0; trial < checks.size() * 8 && varietyCalls + 3 <= limit; ++trial) {
                        const auto [a,b] = next < proposals.size() && (!trickyMiss || trial % 2 == 0) ?
                            proposals[next++] : std::pair{slot(extra),slot(extra)};
                        if (a == b || rewards[a] == rewards[b] || !canSwap(a,b)) continue;
                        const auto old = scoreVariety();
                        swapRewards(a,b);
                        const auto current = scoreVariety();
                        if (current.first < old.first || (!trickyMiss && current.first == old.first)) {
                            swapRewards(a,b);
                            continue;
                        }
                        const auto mask = classify();
                        if ((mask & (1u << requested)) && !(mask & ((1u << requested) - 1u))) {
                            if (trickyMiss) break;
                            continue;
                        }
                        swapRewards(a,b);
                    }
                }
            }
            const Candidate* choice = requested >= 1 && requested <= 3 && buckets[requested] ? &*buckets[requested] : nullptr;
            if (!choice) {
                for (u8 p = 1; p <= 3; ++p) {
                    if (buckets[p] && (!choice || buckets[p]->variety > choice->variety ||
                        (buckets[p]->variety == choice->variety && buckets[p]->serial < choice->serial))) {
                        choice = &*buckets[p];
                    }
                }
            }
            if (choice) {
                result = choice->data;
                loadLayout(choice->layout);
                const auto checksPassed = classify();
                if (!(checksPassed & (1u << result.seedRating)) ||
                    (checksPassed & ((1u << result.seedRating) - 1u))) {
                    throw std::runtime_error("Local World exact rating verification failed");
                }
            } else {
                if (shuffledWallet) {
                    SPDLOG_WARN("Local world shuffle: seed {} has no verified progression route", result.seed);
                    return false;
                }
                loadLayout(stalled);
                result = snapshot(LOCAL_WORLD_RATING_UNVERIFIED);
            }
            const bool valid = result.state == LOCAL_WORLD_SHUFFLE_READY &&
                               LocalWorldShuffle_ValidateData(&result, localWorldGenerationRules, configuration);
            if (valid && restrictedKeys) {
                SPDLOG_INFO("Local Item Shuffle: seed {} passed key access and rated {}", result.seed,
                            LocalWorldShuffle_RatingName(result.seedRating));
            }
            return valid && qualifyGlobal(result.seedRating);
        }
        size_t reached = validate();
        // Repair conservative vanilla key-order failures without adding items or assuming access.
        while (reached < requiredScore) {
            std::vector<std::pair<size_t, size_t>> candidates;
            for (size_t a = 0; a < checks.size(); ++a) {
                const bool accessible = LocalWorldProtectedChildQuest(rewards[a]) ?
                    lastChildReach.count(checks[a]) != 0 : lastWorldReach.count(checks[a]) != 0;
                if (accessible || (LocalWorldCategory(rewards[a]) != LocalWorldItemCategory::Quest &&
                    !StaticData::RetrieveItem(rewards[a]).IsAdvancement())) {
                    continue;
                }
                for (size_t b = 0; b < checks.size(); ++b) {
                    if (rewards[a] != rewards[b] && canSwap(a, b) && lastWorldReach.count(checks[b])) {
                        candidates.emplace_back(a, b);
                    }
                }
            }
            std::shuffle(candidates.begin(), candidates.end(), random);
            bool improved = false;
            for (auto [a, b] : candidates) {
                swapRewards(a, b);
                const auto candidateReach = validate();
                if (candidateReach > reached) {
                    reached = candidateReach;
                    improved = true;
                    break;
                }
                swapRewards(a, b);
            }
            if (!improved) {
                SPDLOG_WARN("Local world shuffle: complete but unverified placement ({}/{})", reached, requiredScore);
                return storeSeed(LOCAL_WORLD_RATING_UNVERIFIED);
            }
        }
        // Build several valid candidates from the repaired layout. Major Quest items
        // get first choice of non-native destinations before the general mixing pass.
        const auto baseRewards = rewards;
        auto bestRewards = rewards;
        auto varietyScore = [&]() {
            std::pair<size_t, size_t> score{0, 0};
            for (size_t slot = 0; slot < checks.size(); ++slot) {
                if (rewards[slot] != originalRewards[slot]) {
                    ++score.second;
                    if (LocalWorldVarietyQuest(rewards[slot])) ++score.first;
                }
            }
            return score; // Prefer major moves, then total changed locations.
        };
        auto bestScore = varietyScore();
        auto applyRewards = [&](const std::vector<RandomizerGet>& layout) {
            rewards = layout;
            for (size_t slot = 0; slot < checks.size(); ++slot) {
                simulation->GetItemLocation(checks[slot])->SetPlacedItem(rewards[slot]);
            }
        };
        auto rememberBest = [&]() {
            const auto score = varietyScore();
            if (score > bestScore) {
                bestScore = score;
                bestRewards = rewards;
            }
        };
        std::vector<RandomizerGet> majorItems;
        for (auto item : originalRewards) {
            if (LocalWorldVarietyQuest(item) &&
                std::find(majorItems.begin(), majorItems.end(), item) == majorItems.end()) {
                majorItems.push_back(item);
            }
        }
        std::uniform_int_distribution<size_t> choose(0, checks.size() - 1);
        constexpr size_t candidateCount = 3;
        constexpr size_t majorAttempts = 8;
        size_t accepted = 0;
        for (size_t candidate = 0; candidate < candidateCount; ++candidate) {
            applyRewards(baseRewards);
            std::shuffle(majorItems.begin(), majorItems.end(), random);
            for (auto item : majorItems) {
                const auto current = std::find(rewards.begin(), rewards.end(), item);
                const size_t a = static_cast<size_t>(current - rewards.begin());
                std::vector<size_t> alternatives;
                for (size_t b = 0; b < checks.size(); ++b) {
                    if (a != b && rewards[b] != item && originalRewards[b] != item && canSwap(a, b)) {
                        alternatives.push_back(b);
                    }
                }
                std::shuffle(alternatives.begin(), alternatives.end(), random);
                const size_t previousMajorMoves = varietyScore().first;
                for (size_t attempt = 0; attempt < std::min(majorAttempts, alternatives.size()); ++attempt) {
                    const size_t b = alternatives[attempt];
                    swapRewards(a, b);
                    if (varietyScore().first >= previousMajorMoves && validate() == requiredScore) {
                        ++accepted;
                        rememberBest();
                        break;
                    }
                    swapRewards(a, b);
                }
            }
            // Keep the former total random-swap budget across the three candidates.
            for (size_t attempt = 0; attempt < checks.size() * 2; ++attempt) {
                size_t a = choose(random), b = choose(random);
                if (a == b || rewards[a] == rewards[b] || !canSwap(a, b)) continue;
                const size_t previousMajorMoves = varietyScore().first;
                swapRewards(a, b);
                // Never trade away major-item variety just to mix common items.
                // Every retained swap still receives full reachability validation.
                if (varietyScore().first < previousMajorMoves || validate() != requiredScore) {
                    swapRewards(a, b);
                } else {
                    ++accepted;
                    rememberBest();
                }
            }
        }
        applyRewards(bestRewards);
        SPDLOG_INFO("Local world shuffle: compared {} valid candidates; selected {} moved major Quest items, {} changed checks",
                    candidateCount, bestScore.first, bestScore.second);
        bool changed = false;
        for (size_t i = 0; i < checks.size(); ++i) {
            changed |= rewards[i] != LocalWorldNativeItem(*StaticData::GetLocation(checks[i]), result.npcPrizesEnabled != 0);
        }
        const auto finalScore = validate();
        if (finalScore != requiredScore) {
            return storeSeed(LOCAL_WORLD_RATING_UNVERIFIED);
        }
        if (!changed || accepted == 0) {
            SPDLOG_ERROR("Local world shuffle: final validation failed; changed {}, accepted {}, score {}/{}",
                         changed, accepted, finalScore, requiredScore);
            return false;
        }
        u8 rating = LOCAL_WORLD_RATING_UNVERIFIED;
        for (u8 profile : {LOCAL_WORLD_RATING_STANDARD, LOCAL_WORLD_RATING_TRICKY, LOCAL_WORLD_RATING_GLITCHES}) {
            LocalWorldSetReviewProfile(*simulation, profile);
            if (validate() == requiredScore) {
                rating = profile;
                break;
            }
        }
        SPDLOG_INFO("Local world shuffle: {} checks, {} accepted swaps, seed {}", checks.size(), accepted, result.seed);
        return storeSeed(rating);
    } catch (const std::exception& error) {
        SPDLOG_ERROR("Local world shuffle: generation failed: {}", error.what());
        return false;
    }
}
} // namespace Rando

extern "C" s32 LocalWorldShuffle_IsTheaterChest(const Actor* actor, const PlayState* play, s16 params) {
    return actor != nullptr && play != nullptr && IS_LOCAL_WORLD_SHUFFLE && play->sceneNum == SCENE_GROTTOS &&
           actor->id == ACTOR_EN_BOX && actor->room == 0x0B && params == FOREST_SWORD_CHEST_PARAMS &&
           NewGameConfig_LocalWorldRules(&gSaveContext.ship.newGameConfig) >= NEW_GAME_LOCAL_WORLD_RULES_V3;
}

namespace {
RandomizerCheck LocalWorldCheck(Actor* actor, PlayState* play, s16 params) {
    if (actor == nullptr || play == nullptr || !IS_LOCAL_WORLD_SHUFFLE) return RC_UNKNOWN_CHECK;
    if (play->sceneNum == SCENE_GROTTOS) {
        return LocalWorldShuffle_IsTheaterChest(actor, play, params)
                   ? RC_LOCAL_WORLD_DEKU_THEATER_CHEST
                   : RC_UNKNOWN_CHECK;
    }
    if (actor->id == ACTOR_ITEM_ETCETERA && play->sceneNum == SCENE_LAKE_HYLIA) {
        if ((params & 0xFF) == 1) return RC_LH_UNDERWATER_ITEM;
        if ((params & 0xFF) == 7) return RC_LH_SUN;
        return RC_UNKNOWN_CHECK;
    }
    if (actor->id == ACTOR_EN_BOX && play->sceneNum == SCENE_GERUDOS_FORTRESS) {
        return RC_GF_CHEST; // Native child and adult chest parameters differ.
    }
    if (actor->id == ACTOR_EN_ITEM00) {
        params = static_cast<s16>(params & 0x7FFF); // Immediate-drop delivery flag is not location identity.
    }
    const auto range = Rando::StaticData::CheckFromActorMultimap.equal_range(
        std::make_tuple(static_cast<s16>(actor->id), static_cast<s16>(play->sceneNum), static_cast<s32>(params)));
    for (auto it = range.first; it != range.second; ++it) {
        const auto& location = *Rando::StaticData::GetLocation(it->second);
        if (LocalWorldNpcMinigame(location.GetRandomizerCheck())) continue;
        if (IsLocalWorldLocation(location, gSaveContext.ship.localWorldShuffle.forestSwordQuest != 0,
                                 gSaveContext.ship.localWorldShuffle.npcPrizesEnabled != 0,
                                 NewGameConfig_LocalWorldRules(&gSaveContext.ship.newGameConfig)) &&
            LocalWorldLocationMatchesLayout(location, LocalWorldSceneUsesMq(&gSaveContext.ship.newGameConfig,
                location.GetScene(), gSaveContext.ship.localWorldShuffle.masterQuest != 0))) {
            return location.GetRandomizerCheck();
        }
    }
    return RC_UNKNOWN_CHECK;
}

LocalWorldShufflePlacement* LocalWorldPlacement(Actor* actor, PlayState* play, s16 params) {
    if (!IS_LOCAL_WORLD_SHUFFLE) return nullptr;
    const auto check = LocalWorldCheck(actor, play, params);
    auto& data = gSaveContext.ship.localWorldShuffle;
    if (check == RC_UNKNOWN_CHECK || data.state != LOCAL_WORLD_SHUFFLE_READY ||
        data.placementCount > LOCAL_WORLD_SHUFFLE_MAX_CHECKS) return nullptr;
    for (u16 i = 0; i < data.placementCount; ++i) {
        if (data.placements[i].check == check) return &data.placements[i];
    }
    return nullptr;
}
LocalWorldShufflePlacement* LocalWorldNpcPlacement(u16 check) {
    if (!IS_LOCAL_WORLD_SHUFFLE || !LocalWorldNpcMinigame(static_cast<RandomizerCheck>(check))) return nullptr;
    auto& data = gSaveContext.ship.localWorldShuffle;
    if (!data.npcPrizesEnabled || data.state != LOCAL_WORLD_SHUFFLE_READY ||
        data.placementCount > LOCAL_WORLD_SHUFFLE_MAX_CHECKS) return nullptr;
    for (u16 i = 0; i < data.placementCount; ++i) {
        if (data.placements[i].check == check) return &data.placements[i];
    }
    return nullptr;
}
} // namespace

extern "C" s32 LocalWorldShuffle_ValidateData(const LocalWorldShuffleSaveData* data, u16 rules,
                                              const NewGameConfigSaveData* configuration) {
    if (rules != NEW_GAME_LOCAL_WORLD_RULES_V1 && rules != NEW_GAME_LOCAL_WORLD_RULES_V2 &&
        rules != NEW_GAME_LOCAL_WORLD_RULES_V3 && rules != NEW_GAME_LOCAL_WORLD_RULES_V4 &&
        rules != NEW_GAME_LOCAL_WORLD_RULES_V5 && rules != NEW_GAME_LOCAL_WORLD_RULES_V6 &&
        rules != NEW_GAME_LOCAL_WORLD_RULES_V7) return false;
    if (rules >= NEW_GAME_LOCAL_WORLD_RULES_V3 && (data == nullptr || !data->forestSwordQuest || !data->npcPrizesEnabled))
        return false;
    if (data == nullptr || data->seedRating > LOCAL_WORLD_RATING_UNVERIFIED || data->npcPrizesEnabled > 1 || data->state != LOCAL_WORLD_SHUFFLE_READY || data->masterQuest > 1 || data->forestSwordQuest > 1 ||
        data->startingHearts < 1 || data->startingHearts > 5 || data->placementCount == 0 ||
        data->placementCount > LOCAL_WORLD_SHUFFLE_MAX_CHECKS) return false;
    if (rules >= NEW_GAME_LOCAL_WORLD_RULES_V4 && data->seedRating == LOCAL_WORLD_RATING_UNVERIFIED) return false;
    if (data->npcPrizesEnabled) {
        std::array<u16, LOCAL_WORLD_NPC_REPEAT_PRIZE_COUNT> actual;
        std::copy(std::begin(data->npcRepeatPrizes), std::end(data->npcRepeatPrizes), actual.begin());
        auto expectedRepeats = localWorldNativeRepeatPrizes;
        if (actual.back() != GI_MILK) return false;
        std::sort(actual.begin(), actual.end());
        std::sort(expectedRepeats.begin(), expectedRepeats.end());
        if (actual != expectedRepeats) return false;
    }
    std::set<u16> expected, seen;
    std::map<u16, int> items;
    for (const auto& location : Rando::StaticData::GetLocationTable()) {
        if (IsLocalWorldLocation(location, data->forestSwordQuest != 0, data->npcPrizesEnabled != 0, rules) && LocalWorldLocationMatchesLayout(location, LocalWorldSceneUsesMq(configuration, location.GetScene(), data->masterQuest != 0))) {
            expected.insert(static_cast<u16>(location.GetRandomizerCheck()));
            const auto item = rules >= NEW_GAME_LOCAL_WORLD_RULES_V4 &&
                                      location.GetRandomizerCheck() == RC_KF_KOKIRI_SWORD_CHEST
                                  ? RG_CHILD_WALLET : LocalWorldNativeItem(location, data->npcPrizesEnabled != 0, rules);
            ++items[item];
        }
    }
    if (rules >= NEW_GAME_LOCAL_WORLD_RULES_V3) {
        expected.insert(RC_LOCAL_WORLD_DEKU_THEATER_CHEST);
        ++items[RG_KOKIRI_SWORD];
    }
    if (rules >= NEW_GAME_LOCAL_WORLD_RULES_V6) {
        static Rando::Dungeons dungeons;
        for (const auto* dungeon : dungeons.GetDungeonList()) {
            const auto smallKey = dungeon->GetSmallKey();
            const auto bossKey = dungeon->GetBossKey();
            if ((smallKey != RG_NONE && items[smallKey] != dungeon->GetSmallKeyCountForQuest(LocalWorldSceneUsesMq(configuration, dungeon->GetScene(), data->masterQuest != 0))) ||
                (bossKey != RG_NONE && items[bossKey] != 1)) return false;
        }
    }
    if (rules >= NEW_GAME_LOCAL_WORLD_RULES_V7 &&
        (items[RG_SILVER_SCALE] != 1 || items[RG_GOLDEN_SCALE] != 1 || items[RG_PROGRESSIVE_SCALE] != 0 ||
         !expected.count(RC_ZD_DIVING_MINIGAME) || !expected.count(RC_LH_ADULT_FISHING))) return false;
    if (expected.size() != data->placementCount) return false;
    for (u16 i = 0; i < data->placementCount; ++i) {
        const auto& placement = data->placements[i];
        if (!expected.count(placement.check) || !seen.insert(placement.check).second ||
            placement.item <= RG_NONE || placement.item >= RG_MAX || placement.collected > 1 ||
            placement.childAccessible > 1 || placement.adultAccessible > 1 || --items[placement.item] < 0 ||
            !LocalWorldPlacementAllowed(static_cast<RandomizerCheck>(placement.check),
                static_cast<RandomizerGet>(placement.item), placement.childAccessible != 0,
                placement.adultAccessible != 0, rules)) return false;
    }
    return true;
}

namespace {
struct LocalWorldGenerationResult {
    LocalWorldShuffleSaveData items;
    NewGameConfigSaveData configuration;
};
std::future<LocalWorldGenerationResult> localWorldGeneration;
u64 localWorldReviewEpoch = 1;
u64 localWorldGenerationEpoch = 0;
thread_local bool localWorldGenerationThread = false;
u64 localWorldAllocatedToken = 0;
}

extern "C" void LocalWorldShuffle_WaitForSharedState(void) {
    // All non-worker consumers and future operations run on the menu thread.
    // The worker must never inspect/wait on the future that owns its computation.
    if (localWorldGenerationThread) return;
    if (localWorldGeneration.valid()) {
        localWorldGeneration.wait();
        LocalWorldShuffle_PollGeneration();
    }
}

extern "C" s32 LocalWorldShuffle_IsGenerating(void) {
    return localWorldGeneration.valid();
}

extern "C" s32 LocalWorldShuffle_Create(void) {
    // The temporary logic context must not overlap seed generation or a save worker.
    WaitForRandoGeneration();
    SaveManager::Instance->ThreadPoolWait();
    if (localWorldGeneration.valid()) return false;
    LocalWorldShuffleSaveData data{};
    data.npcPrizesEnabled = 1;
    const auto& config = gSaveContext.ship.newGameConfig;
    const bool selectedLayout = config.policy == NEW_GAME_CONFIG_LOCKED && !NewGameConfig_LakeDiagnostic();
    data.masterQuest = selectedLayout ? gSaveContext.ship.localWorldShuffle.masterQuest
                                      : !OTRGlobals::Instance->HasOriginal();
    data.forestSwordQuest = CVarGetInteger(CVAR_ENHANCEMENT("ForestSwordQuest"), 0) != 0;
    data.startingHearts = static_cast<u8>(std::clamp<int>(gSaveContext.healthCapacity / 0x10, 1, 5));
    const bool global = NewGameConfig_HasWorldAssignments(&config);
    const bool mixed = NewGameConfig_HasMixedLayout(&config);
    const bool authoredItems = (global || mixed) && config.itemShuffle == NEW_GAME_CONFIG_OFF;
    if (authoredItems) {
        data.npcPrizesEnabled = 0;
        data.forestSwordQuest = 0;
        data.seed = NewGameConfig_IsWorldOnly(&config) ? config.worldSeed :
                    NewGameConfig_IsSkulltulaOnly(&config) ? config.skulltulaSeed : config.enemySeed;
    } else {
        data.seed = mixed ? gSaveContext.ship.localWorldShuffle.seed : std::random_device{}();
    }
    auto context = Rando::Context::GetInstance();
    if (!context) return false;
    const u16 rules = authoredItems ? NEW_GAME_LOCAL_WORLD_RULES_V1 : NewGameConfig_LocalWorldRules(&config);
    if (rules != NEW_GAME_LOCAL_WORLD_RULES_V1 && rules != NEW_GAME_LOCAL_WORLD_RULES_V2 &&
        rules != NEW_GAME_LOCAL_WORLD_RULES_V3 && rules != NEW_GAME_LOCAL_WORLD_RULES_V4 &&
        rules != NEW_GAME_LOCAL_WORLD_RULES_V5 && rules != NEW_GAME_LOCAL_WORLD_RULES_V6 &&
        rules != NEW_GAME_LOCAL_WORLD_RULES_V7) return false;
    if (rules >= NEW_GAME_LOCAL_WORLD_RULES_V3) data.forestSwordQuest = 1;
    localWorldGenerationEpoch = localWorldReviewEpoch;
    try {
        localWorldGeneration = std::async(std::launch::async, [context, data, rules, configuration = config, global]() mutable {
            localWorldGenerationThread = true;
            const u16 previousRules = localWorldGenerationRules;
            localWorldGenerationConfig = &configuration;
            LocalShuffleRestore workerFlag{[previousRules]() {
                localWorldGenerationThread = false;
                localWorldGenerationConfig = nullptr;
                localWorldGenerationRules = previousRules;
            }};
            localWorldGenerationRules = rules;
            data.state = context->GenerateLocalWorldShuffle(data, global ? &configuration : nullptr)
                ? LOCAL_WORLD_SHUFFLE_READY : LOCAL_WORLD_SHUFFLE_FAILED;
            return LocalWorldGenerationResult{data, configuration};
        });
    } catch (const std::exception& error) {
        SPDLOG_ERROR("Could not start local world shuffle generation: {}", error.what());
        SohGui::RegisterPopup("Local Item Shuffle", "Could not start seed generation. No save file was created. Try again.");
        return false;
    }
    gSaveContext.ship.localDungeonShuffle = {};
    return true;
}

namespace {
enum SeedReviewChoice { REVIEW_INACTIVE, REVIEW_WAITING, REVIEW_YES, REVIEW_NO };
int localWorldReviewChoice = REVIEW_INACTIVE;
bool localWorldSeedApproved = false;
std::unique_ptr<SaveContext> localWorldBeforeReview;
std::unique_ptr<SaveContext> localWorldReviewedSave;
u16 localWorldTitleDayTime;
bool localWorldLockedSession = false;
u8 localWorldExpectedSlot = 0xFF;
u64 localWorldSessionToken = 0;
u64 localWorldLastLockedToken = 0;
u64 localWorldApprovedEpoch = 0;
NewGameConfigSaveData localWorldFrozenConfig{};
}

extern "C" u64 LocalWorldShuffle_AllocateSessionToken(void) {
    localWorldAllocatedToken = std::max(localWorldAllocatedToken, localWorldLastLockedToken);
    // UINT64_MAX is reserved/refused by staging. Never wrap or reuse a token.
    if (localWorldAllocatedToken >= UINT64_MAX - 1) return 0;
    return ++localWorldAllocatedToken;
}

extern "C" const char* LocalWorldShuffle_RatingName(u8 rating) {
    switch (rating) {
        case LOCAL_WORLD_RATING_STANDARD: return "Standard";
        case LOCAL_WORLD_RATING_TRICKY: return "Tricky";
        case LOCAL_WORLD_RATING_GLITCHES: return "Glitches Required";
        case LOCAL_WORLD_RATING_UNVERIFIED: return "Unverified";
        default: return "Not rated";
    }
}

extern "C" void LocalWorldShuffle_CancelSeedReview(void) {
    // Idempotent teardown: invalidate an owned candidate/current worker exactly once.
    if (localWorldBeforeReview || localWorldReviewedSave ||
        (localWorldGeneration.valid() && localWorldGenerationEpoch == localWorldReviewEpoch)) ++localWorldReviewEpoch;
    localWorldReviewChoice = REVIEW_INACTIVE;
    localWorldSeedApproved = false;
    localWorldApprovedEpoch = 0;
    localWorldLockedSession = false;
    localWorldExpectedSlot = 0xFF;
    localWorldSessionToken = 0;
    localWorldFrozenConfig = {};
    if (localWorldBeforeReview) gSaveContext = *localWorldBeforeReview;
    localWorldBeforeReview.reset();
    localWorldReviewedSave.reset();
}

extern "C" void LocalWorldShuffle_PrepareSeedReview(void) {
    LocalWorldShuffle_CancelSeedReview();
    localWorldBeforeReview = std::make_unique<SaveContext>(gSaveContext);
}

extern "C" void LocalWorldShuffle_BeginSeedReview(u16 titleDayTime) {
    localWorldReviewedSave = std::make_unique<SaveContext>(gSaveContext);
    localWorldTitleDayTime = titleDayTime;
    if (localWorldBeforeReview) gSaveContext = *localWorldBeforeReview;
    localWorldReviewChoice = REVIEW_INACTIVE;
    localWorldSeedApproved = false;
}

namespace {
bool LocalWorldConfigsEqual(const NewGameConfigSaveData& a, const NewGameConfigSaveData& b) {
    return a.sectionVersion == b.sectionVersion && a.policy == b.policy && a.itemShuffle == b.itemShuffle &&
           a.enemyShuffle == b.enemyShuffle &&
           a.bankHylia == b.bankHylia && a.mapMania == b.mapMania && a.itemBackend == b.itemBackend &&
           a.customShopItems == b.customShopItems && a.requireChildWallet == b.requireChildWallet &&
           a.itemRulesVersion == b.itemRulesVersion && a.enemyBackend == b.enemyBackend &&
           a.enemyRulesVersion == b.enemyRulesVersion && a.enemySeed == b.enemySeed &&
           a.skulltulaRulesVersion == b.skulltulaRulesVersion && a.skulltulaSeed == b.skulltulaSeed &&
           a.skulltulaMasterQuest == b.skulltulaMasterQuest &&
           a.worldShuffle == b.worldShuffle && a.worldRulesVersion == b.worldRulesVersion &&
           a.worldPermutation == b.worldPermutation && a.worldSeed == b.worldSeed &&
           memcmp(a.worldAssignments, b.worldAssignments, sizeof(a.worldAssignments)) == 0 &&
           a.worldMasterQuest == b.worldMasterQuest && a.dungeonMqMask == b.dungeonMqMask &&
           a.gregforceEnabled == b.gregforceEnabled && a.dungeonLayout == b.dungeonLayout &&
           a.gregforceSeed == b.gregforceSeed && a.loachEnabled == b.loachEnabled;
}

void InitializeGregforceCandidate(SaveContext& candidate) {
    auto& ship = candidate.ship;
    const auto& config = ship.newGameConfig;
    if (!NewGameConfig_GregforceEnabled(&config)) return;
    const u32 seed = config.itemShuffle ? ship.localWorldShuffle.seed :
                     config.enemyShuffle ? config.enemySeed :
                     NewGameConfig_IsWorldOnly(&config) ? config.worldSeed :
                     NewGameConfig_IsSkulltulaOnly(&config) ? config.skulltulaSeed : config.gregforceSeed;
    const u32 bits = Gregforce_SeedLocationBits(seed);
    ship.gregForestLocation = bits & 3u;
    ship.gregFireLocation = (bits >> 2) & 3u;
    ship.gregWaterLocation = (bits >> 4) & 3u;
    ship.gregLocationsInitialized = 1;
}

bool LocalWorldCandidateMatchesSession() {
    if (!localWorldReviewedSave || localWorldReviewedSave->fileNum >= 3 ||
        localWorldReviewedSave->ship.quest.id != QUEST_LOCAL_WORLD_SHUFFLE) return false;
    if (!localWorldLockedSession)
        return localWorldReviewedSave->ship.newGameConfig.policy == NEW_GAME_CONFIG_LEGACY;
    return localWorldSessionToken != 0 && localWorldExpectedSlot == localWorldReviewedSave->fileNum &&
           LocalWorldConfigsEqual(localWorldFrozenConfig, localWorldReviewedSave->ship.newGameConfig);
}
}

// Configured file-select creation supplies a fully initialized, owned snapshot.
extern "C" s32 LocalWorldShuffle_StageLockedCandidate(const SaveContext* initialized,
        const NewGameConfigSaveData* config, u8 slot, u64 token) {
    if (!initialized || !config || slot >= 3 || token == 0 || token == UINT64_MAX ||
        token <= localWorldLastLockedToken || LocalWorldShuffle_IsGenerating() ||
        initialized->fileNum != slot || initialized->ship.quest.id != QUEST_LOCAL_WORLD_SHUFFLE ||
        NewGameConfig_ValidateForCreation(config, QUEST_LOCAL_WORLD_SHUFFLE,
            NewGameConfig_HasMixedLayout(config) ? NEW_GAME_DUNGEON_MIXED :
            initialized->ship.localWorldShuffle.masterQuest) ||
        initialized->ship.localDungeonShuffle.state != LOCAL_DUNGEON_SHUFFLE_OFF ||
        initialized->ship.localDungeonShuffle.chestCount != 0 ||
        initialized->ship.localWorldShuffle.state != LOCAL_WORLD_SHUFFLE_OFF ||
        initialized->ship.localWorldShuffle.placementCount != 0) return false;
    // Copy first: the caller may have passed gSaveContext, which Prepare restores.
    auto candidate = std::make_unique<SaveContext>(*initialized);
    auto frozen = *config;
    if (frozen.loachEnabled && NewGameConfig_IsLayoutOrBankOnly(&frozen))
        candidate->ship.localWorldShuffle.seed = std::random_device{}();
    if (NewGameConfig_HasMixedLayout(&frozen)) {
        const u32 seed = frozen.loachEnabled && NewGameConfig_IsLayoutOrBankOnly(&frozen) ?
                         candidate->ship.localWorldShuffle.seed :
                         frozen.itemShuffle || NewGameConfig_IsLayoutOrBankOnly(&frozen) ? std::random_device{}() :
                         NewGameConfig_GregforceOwnsSeed(&frozen) ? frozen.gregforceSeed :
                         NewGameConfig_IsWorldOnly(&frozen) ? frozen.worldSeed :
                         NewGameConfig_IsSkulltulaOnly(&frozen) ? frozen.skulltulaSeed : frozen.enemySeed;
        frozen.dungeonMqMask = NewGameConfig_GenerateDungeonMqMask(seed);
        if (frozen.itemShuffle) candidate->ship.localWorldShuffle.seed = seed;
    }
    if (frozen.worldRulesVersion == NEW_GAME_WORLD_RULES_V1 && !frozen.itemShuffle) {
        const u32 seed = NewGameConfig_IsWorldOnly(&frozen) ? frozen.worldSeed :
                         NewGameConfig_IsSkulltulaOnly(&frozen) ? frozen.skulltulaSeed : frozen.enemySeed;
        frozen.worldPermutation =
            Entrance_GenerateLocalWorldPermutation(seed, initialized->ship.localWorldShuffle.masterQuest);
    }
    WaitForRandoGeneration();
    SaveManager::Instance->ThreadPoolWait();
    const u16 titleDayTime = gSaveContext.dayTime;
    LocalWorldShuffle_PrepareSeedReview();
    localWorldLockedSession = true;
    localWorldExpectedSlot = slot;
    localWorldSessionToken = token;
    localWorldLastLockedToken = token; // Never reuse a cancelled/failed session token.
    localWorldFrozenConfig = frozen;
    gSaveContext = *candidate;
    gSaveContext.ship.newGameConfig = frozen;
    if (frozen.itemShuffle == NEW_GAME_CONFIG_OFF && !NewGameConfig_HasWorldAssignments(&frozen) &&
        (!NewGameConfig_HasMixedLayout(&frozen) || NewGameConfig_GregforceOwnsSeed(&frozen) ||
         NewGameConfig_IsLayoutOrBankOnly(&frozen))) {
        LocalWorldShuffle_BeginSeedReview(titleDayTime);
        InitializeGregforceCandidate(*localWorldReviewedSave);
        if (NewGameConfig_ValidateForSave(localWorldReviewedSave.get())) {
            LocalWorldShuffle_CancelSeedReview();
            return false;
        }
        localWorldReviewChoice = REVIEW_WAITING;
        return true;
    }
    if (!LocalWorldShuffle_Create()) {
        LocalWorldShuffle_CancelSeedReview();
        return false;
    }
    LocalWorldShuffle_BeginSeedReview(titleDayTime);
    return true;
}

extern "C" s32 LocalWorldShuffle_PollGeneration(void) {
    if (!localWorldGeneration.valid() ||
        localWorldGeneration.wait_for(std::chrono::seconds(0)) != std::future_status::ready) return 0;
    const bool global = NewGameConfig_HasWorldAssignments(&localWorldFrozenConfig);
    try {
        const auto generated = localWorldGeneration.get();
        const auto& data = generated.items;
        if (localWorldGenerationEpoch != localWorldReviewEpoch) return -1;
        if (generated.configuration.dungeonMqMask != localWorldFrozenConfig.dungeonMqMask) {
            LocalWorldShuffle_CancelSeedReview();
            return -1;
        }
        if (localWorldReviewedSave && data.state == LOCAL_WORLD_SHUFFLE_READY) {
            if (localWorldFrozenConfig.itemShuffle != NEW_GAME_CONFIG_OFF || !localWorldLockedSession)
                localWorldReviewedSave->ship.localWorldShuffle = data;
            if (NewGameConfig_HasWorldAssignments(&localWorldFrozenConfig)) {
                if (memcmp(localWorldFrozenConfig.worldAssignments, generated.configuration.worldAssignments,
                           sizeof(localWorldFrozenConfig.worldAssignments)) == 0) {
                    LocalWorldShuffle_CancelSeedReview();
                    return -1;
                }
                localWorldFrozenConfig = generated.configuration;
                localWorldReviewedSave->ship.newGameConfig = localWorldFrozenConfig;
            }
            if (localWorldFrozenConfig.worldRulesVersion == NEW_GAME_WORLD_RULES_V1) {
                localWorldFrozenConfig.worldPermutation = Entrance_GenerateLocalWorldPermutation(data.seed, data.masterQuest);
                localWorldReviewedSave->ship.newGameConfig.worldPermutation = localWorldFrozenConfig.worldPermutation;
            }
            InitializeGregforceCandidate(*localWorldReviewedSave);
            if (!LocalWorldCandidateMatchesSession() ||
                NewGameConfig_ValidateForSave(localWorldReviewedSave.get())) {
                LocalWorldShuffle_CancelSeedReview();
                return -1;
            }
            localWorldReviewChoice = REVIEW_WAITING;
            return 1;
        }
    } catch (const std::exception& error) {
        SPDLOG_ERROR("Local world shuffle generation failed: {}", error.what());
    }
    LocalWorldShuffle_CancelSeedReview();
    if (global) {
        SohGui::RegisterPopup("Global World Shuffle",
                              "Could not create a valid world assignment. No save file was created. See the log for details.");
    } else {
        SohGui::RegisterPopup("Local Item Shuffle", "Could not create a valid item placement. No save file was created. Try again. See the log for details.");
    }
    return -1;
}

extern "C" const char* LocalWorldShuffle_ReviewDescription(u8 rating) {
    switch (rating) {
        case LOCAL_WORLD_RATING_STANDARD: return "No tricks are required.";
        case LOCAL_WORLD_RATING_TRICKY: return "Advanced tricks may be required.";
        case LOCAL_WORLD_RATING_GLITCHES: return "Minor glitches may be required.";
        default: return "Warning: This seed may be unbeatable or require advanced glitches to finish.";
    }
}

extern "C" u32 LocalWorldShuffle_ReviewedSeedNumber(void) {
    if (!localWorldReviewedSave) return 0;
    const auto& ship = localWorldReviewedSave->ship;
    if (ship.newGameConfig.loachEnabled && NewGameConfig_IsLayoutOrBankOnly(&ship.newGameConfig))
        return ship.localWorldShuffle.seed;
    if (NewGameConfig_GregforceOwnsSeed(&ship.newGameConfig)) return ship.newGameConfig.gregforceSeed;
    if (NewGameConfig_IsWorldOnly(&ship.newGameConfig)) return ship.newGameConfig.worldSeed;
    if (NewGameConfig_IsSkulltulaOnly(&ship.newGameConfig)) return ship.newGameConfig.skulltulaSeed;
    return ship.newGameConfig.sectionVersion >= NEW_GAME_CONFIG_VERSION_V4 &&
           ship.newGameConfig.itemShuffle == NEW_GAME_CONFIG_OFF
        ? ship.newGameConfig.enemySeed : ship.localWorldShuffle.seed;
}

extern "C" u8 LocalWorldShuffle_ReviewedSeedRating(void) {
    if (!localWorldReviewedSave) return LOCAL_WORLD_RATING_UNKNOWN;
    const auto& ship = localWorldReviewedSave->ship;
    if (NewGameConfig_GregforceOwnsSeed(&ship.newGameConfig) || NewGameConfig_IsWorldOnly(&ship.newGameConfig) ||
        NewGameConfig_IsSkulltulaOnly(&ship.newGameConfig) || NewGameConfig_IsLayoutOrBankOnly(&ship.newGameConfig))
        return LOCAL_WORLD_RATING_STANDARD;
    if (ship.newGameConfig.enemyRulesVersion >= NEW_GAME_HYBRID_ENEMY_RULES_V35 &&
        NewGameConfig_UsesEnemyOnlyBaseLayout(&ship.newGameConfig)) return LOCAL_WORLD_RATING_STANDARD;
    return ship.localWorldShuffle.seedRating;
}

extern "C" s32 LocalWorldShuffle_HasReviewedSeed(void) {
    return LocalWorldCandidateMatchesSession() && localWorldSeedApproved &&
           localWorldApprovedEpoch == localWorldReviewEpoch && localWorldReviewChoice == REVIEW_INACTIVE;
}

extern "C" void LocalWorldShuffle_ReopenSeedReview(void) {
    if (localWorldReviewedSave) localWorldReviewChoice = REVIEW_WAITING;
}

extern "C" void LocalWorldShuffle_ChooseSeedReview(s32 accept) {
    if (localWorldReviewChoice == REVIEW_WAITING) localWorldReviewChoice = accept ? REVIEW_YES : REVIEW_NO;
}

extern "C" s32 LocalWorldShuffle_SeedReviewPending(void) {
    return localWorldReviewChoice != REVIEW_INACTIVE;
}

extern "C" s32 LocalWorldShuffle_PollSeedReview(void) {
    const int choice = localWorldReviewChoice;
    if (choice != REVIEW_YES && choice != REVIEW_NO) return 0;
    if (choice == REVIEW_NO) {
        LocalWorldShuffle_CancelSeedReview();
        return 2;
    }
    if (!LocalWorldCandidateMatchesSession() ||
        NewGameConfig_ValidateForSave(localWorldReviewedSave.get()) ||
        SaveManager::Instance->SaveFile_Exist(localWorldReviewedSave->fileNum) ||
        (!localWorldLockedSession && !LocalWorldShuffle_ValidateData(&localWorldReviewedSave->ship.localWorldShuffle,
                                        NewGameConfig_LocalWorldRules(&localWorldReviewedSave->ship.newGameConfig)))) {
        LocalWorldShuffle_CancelSeedReview();
        SohGui::RegisterPopup("Local Item Shuffle", "This seed contains invalid item placements. No save file was created.");
        return 2;
    }
    localWorldSeedApproved = true;
    localWorldApprovedEpoch = localWorldReviewEpoch;
    localWorldReviewChoice = REVIEW_INACTIVE;
    return 1;
}

namespace {
s32 CommitLocalWorldCandidate(u8 slot, const u8* playerName) {
    if (!LocalWorldShuffle_HasReviewedSeed() || !playerName || slot >= 3 ||
        localWorldReviewedSave->fileNum != slot ||
        NewGameConfig_ValidateForSave(localWorldReviewedSave.get()) ||
        (!localWorldLockedSession && !LocalWorldShuffle_ValidateData(&localWorldReviewedSave->ship.localWorldShuffle,
                                        NewGameConfig_LocalWorldRules(&localWorldReviewedSave->ship.newGameConfig)))) return false;
    auto candidate = std::make_unique<SaveContext>(*localWorldReviewedSave);
    std::copy(playerName, playerName + 8, std::begin(candidate->playerName));
    std::string error;
    if (!SaveManager::Instance->CreateFileFromSnapshot(slot, *candidate, error)) {
        SohGui::RegisterPopup("Local Item Shuffle", "Save creation failed: " + error +
            "\nThe reviewed seed is retained. Retry or cancel; no existing slot was replaced.");
        return false;
    }
    // The acknowledged full snapshot has been published. Clear without restoring the old title context.
    localWorldBeforeReview.reset();
    localWorldReviewedSave.reset();
    localWorldReviewChoice = REVIEW_INACTIVE;
    localWorldSeedApproved = false;
    localWorldApprovedEpoch = 0;
    localWorldLockedSession = false;
    localWorldExpectedSlot = 0xFF;
    localWorldSessionToken = 0;
    localWorldFrozenConfig = {};
    ++localWorldReviewEpoch;
    gSaveContext.dayTime = localWorldTitleDayTime;
    return true;
}
}

extern "C" s32 LocalWorldShuffle_CommitReviewedSeed(u8 slot, const u8* playerName) {
    // Existing production entry point remains Legacy; opt-in cannot leak through Sram_InitSave.
    if (localWorldLockedSession || !localWorldReviewedSave ||
        localWorldReviewedSave->ship.newGameConfig.policy != NEW_GAME_CONFIG_LEGACY) return false;
    return CommitLocalWorldCandidate(slot, playerName);
}

extern "C" s32 LocalWorldShuffle_CommitLockedReviewedSeed(u8 slot, u64 token,
        const NewGameConfigSaveData* config, const u8* playerName) {
    if (!localWorldLockedSession || !config || token == 0 || token != localWorldSessionToken ||
        slot != localWorldExpectedSlot || config->worldPermutation != 0 || config->dungeonMqMask != 0) return false;
    auto reviewedConfig = *config;
    reviewedConfig.dungeonMqMask = localWorldFrozenConfig.dungeonMqMask;
    reviewedConfig.worldPermutation = localWorldFrozenConfig.worldPermutation;
    if (NewGameConfig_HasWorldAssignments(&reviewedConfig)) {
        for (u8 i = 0; i < NEW_GAME_GLOBAL_WORLD_PAIR_COUNT; ++i) {
            if (reviewedConfig.worldAssignments[i] != i) return false;
            reviewedConfig.worldAssignments[i] = localWorldFrozenConfig.worldAssignments[i];
        }
    }
    if (!LocalWorldConfigsEqual(reviewedConfig, localWorldFrozenConfig)) return false;
    return CommitLocalWorldCandidate(slot, playerName);
}

extern "C" s32 LocalWorldShuffle_NpcEnabled(void) {
    return IS_LOCAL_WORLD_SHUFFLE && gSaveContext.ship.localWorldShuffle.npcPrizesEnabled &&
           gSaveContext.ship.localWorldShuffle.state == LOCAL_WORLD_SHUFFLE_READY;
}
extern "C" s32 LocalWorldShuffle_NpcCollected(u16 check, s32 vanillaCollected) {
    auto* placement = LocalWorldNpcPlacement(check);
    return placement == nullptr ? vanillaCollected : placement->collected != 0;
}
extern "C" void LocalWorldShuffle_AcceptNpcPrize(Actor* actor, PlayState* play, u16 check) {
    auto* placement = LocalWorldNpcPlacement(check);
    if (placement != nullptr && actor != nullptr && play != nullptr &&
        play->sceneNum != SCENE_GROTTOS && actor->parent != nullptr) {
        if (!ProgressionInsurance_DefersWorldReceipt(check, placement->item)) {
            placement->collected = 1; // Actor continues its native completion-flag path.
        }
    }
}
extern "C" s32 LocalWorldShuffle_GetRepeatPrize(PlayState* play, s32 nativeId) {
    if (!LocalWorldShuffle_NpcEnabled() || play->sceneNum == SCENE_GROTTOS) return nativeId;
    auto native = std::find(localWorldNativeRepeatPrizes.begin(), localWorldNativeRepeatPrizes.end(), nativeId);
    if (native == localWorldNativeRepeatPrizes.end()) return nativeId;
    return gSaveContext.ship.localWorldShuffle.npcRepeatPrizes[native - localWorldNativeRepeatPrizes.begin()];
}

extern "C" s32 LocalWorldShuffle_CanOfferUniqueNpcPrize(u16 check) {
    const auto* placement = LocalWorldNpcPlacement(check);
    return placement == nullptr || placement->collected ||
           BombchuBag_CanAcquireEntry(Rando::StaticData::RetrieveItem(
               static_cast<RandomizerGet>(placement->item)).GetGIEntry_Copy());
}

extern "C" s32 LocalWorldShuffle_OfferNpcPrize(Actor* actor, PlayState* play, u16 check,
                                               s32 originalGetItemId, f32 xzRange, f32 yRange) {
    if (actor == nullptr || play == nullptr) return false;
    if (!LocalWorldShuffle_NpcEnabled() || play->sceneNum == SCENE_GROTTOS) {
        return Actor_OfferGetItem(actor, play, originalGetItemId, xzRange, yRange);
    }
    auto* placement = LocalWorldNpcPlacement(check);
    GetItemEntry entry;
    if (placement != nullptr && !placement->collected) {
        const auto item = static_cast<RandomizerGet>(placement->item);
        if (LocalWorldCategory(item) == LocalWorldItemCategory::Quest &&
            !(check == RC_ZD_DIVING_MINIGAME && item == RG_SILVER_SCALE)) return false;
        const u16 replacement = ProgressionInsurance_ReplacementForCheck(&gSaveContext, check);
        const auto effective = replacement == RG_NONE ? item : static_cast<RandomizerGet>(replacement);
        entry = LocalWorldShuffle_ResolveUpgrade(Rando::StaticData::RetrieveItem(effective).GetGIEntry_Copy());
        entry = ProgressionInsurance_TagWorldEntry(entry, check, placement->item);
    } else {
        s32 repeatId = originalGetItemId;
        if (std::find(localWorldNativeRepeatPrizes.begin(), localWorldNativeRepeatPrizes.end(), repeatId) ==
            localWorldNativeRepeatPrizes.end()) {
            if (placement == nullptr) return Actor_OfferGetItem(actor, play, originalGetItemId, xzRange, yRange);
            // A stale native flag must never award an already-collected unique prize again.
            repeatId = GI_RUPEE_PURPLE;
        }
        entry = ItemTableManager::Instance->RetrieveItemEntry(MOD_NONE, LocalWorldShuffle_GetRepeatPrize(play, repeatId));
        if (!BombchuBag_CanAcquireEntry(entry)) {
            entry = ItemTableManager::Instance->RetrieveItemEntry(MOD_NONE, GI_RUPEE_PURPLE);
        }
    }
    if (!BombchuBag_CanAcquireEntry(entry)) return false;
    entry.getItemFrom = ITEM_FROM_NPC;
    // Preserve the native talk/cutscene/range checks, then substitute the entry.
    // The generic entry-offer bridge has different cutscene gating from this path.
    if (!Actor_OfferGetItem(actor, play, originalGetItemId, xzRange, yRange)) return false;
    auto* player = GET_PLAYER(play);
    player->getItemEntry = entry;
    player->getItemId = entry.getItemId;
    return true;
}

extern "C" s32 LocalWorldShuffle_CheckCollected(u16 check) {
    if (!IS_LOCAL_WORLD_SHUFFLE) return false;
    const auto& data = gSaveContext.ship.localWorldShuffle;
    for (u16 i = 0; i < data.placementCount && i < LOCAL_WORLD_SHUFFLE_MAX_CHECKS; ++i) {
        if (data.placements[i].check == check) return data.placements[i].collected != 0;
    }
    return false;
}
extern "C" s32 LocalWorldShuffle_HasCheck(Actor* actor, PlayState* play, s16 params) {
    return LocalWorldPlacement(actor, play, params) != nullptr;
}
extern "C" s32 LocalWorldShuffle_IsCollected(Actor* actor, PlayState* play, s16 params) {
    auto* placement = LocalWorldPlacement(actor, play, params);
    return placement != nullptr && placement->collected;
}
static bool LocalWorldShuffle_IsEquipmentReward(u16 item) {
    return item == RG_DEKU_SHIELD || item == RG_HYLIAN_SHIELD || item == RG_GORON_TUNIC || item == RG_ZORA_TUNIC;
}

static bool localWorldEquipmentGrantInProgress = false;

extern "C" s32 LocalWorldShuffle_EquipmentGrantInProgress(void) {
    return localWorldEquipmentGrantInProgress;
}

extern "C" s32 LocalWorldShuffle_CommitEquipment(PlayState* play, GetItemEntry entry) {
    if (entry.equipmentTreasureFlag) {
        const u8 flag = entry.equipmentTreasureFlag - 1;
        if (!Inventory_EquipmentStacksEnabled() || entry.equipmentScene != play->sceneNum || flag >= 32 ||
            entry.modIndex != MOD_NONE || entry.itemId > UINT8_MAX ||
            !Inventory_EquipmentStackMask(static_cast<u8>(entry.itemId)) ||
            !Inventory_CanAddEquipmentCopy(static_cast<u8>(entry.itemId)) ||
            localWorldEquipmentGrantInProgress || Flags_GetTreasure(play, flag)) {
            return true;
        }
        LocalShuffleRestore reset{[] { localWorldEquipmentGrantInProgress = false; }};
        localWorldEquipmentGrantInProgress = true;
        Item_Give(play, static_cast<u8>(entry.itemId));
        Flags_SetTreasure(play, flag);
        return true;
    }
    if (!entry.equipmentCheck) return false;
    // A tagged delivery owns its grant, including stale or repeated callbacks.
    if (!IS_LOCAL_WORLD_SHUFFLE || localWorldEquipmentGrantInProgress || entry.modIndex != MOD_NONE ||
        entry.itemId > UINT8_MAX || !Inventory_CanAddEquipmentCopy(static_cast<u8>(entry.itemId))) return true;
    const u16 check = entry.equipmentCheck - 1;
    auto& world = gSaveContext.ship.localWorldShuffle;
    if (world.state != LOCAL_WORLD_SHUFFLE_READY || world.placementCount > LOCAL_WORLD_SHUFFLE_MAX_CHECKS) return true;
    for (u16 i = 0; i < world.placementCount; ++i) {
        auto& placement = world.placements[i];
        if (placement.check != check) continue;
        if (placement.collected || !LocalWorldShuffle_IsEquipmentReward(placement.item) ||
            Rando::StaticData::RetrieveItem(static_cast<RandomizerGet>(placement.item)).GetGIEntry_Copy().itemId !=
                entry.itemId) return true;
        localWorldEquipmentGrantInProgress = true;
        LocalShuffleRestore reset{[] { localWorldEquipmentGrantInProgress = false; }};
        Item_Give(play, static_cast<u8>(entry.itemId));
        placement.collected = 1;
        const auto collection =
            Rando::StaticData::GetLocation(static_cast<RandomizerCheck>(check))->GetCollectionCheck();
        if (collection.scene == play->sceneNum) {
            if (collection.type == SPOILER_CHK_COLLECTABLE) Flags_SetCollectible(play, collection.flag);
            if (collection.type == SPOILER_CHK_CHEST && play->sceneNum != SCENE_GROTTOS) {
                Flags_SetTreasure(play, collection.flag);
            }
        }
        return true;
    }
    return true;
}

extern "C" void LocalWorldShuffle_Collect(Actor* actor, PlayState* play, s16 params) {
    auto* placement = LocalWorldPlacement(actor, play, params);
    if (placement != nullptr) {
        if (ProgressionInsurance_DefersWorldReceipt(placement->check, placement->item) ||
            LocalWorldShuffle_IsEquipmentReward(placement->item)) return;
        placement->collected = 1;
        const auto collection = Rando::StaticData::GetLocation(
            static_cast<RandomizerCheck>(placement->check))->GetCollectionCheck();
        if (collection.type == SPOILER_CHK_COLLECTABLE && collection.scene == play->sceneNum) {
            Flags_SetCollectible(play, collection.flag);
        }
        if (placement->check == RC_LH_UNDERWATER_ITEM) {
            Flags_SetEventChkInf(EVENTCHKINF_OBTAINED_RUTOS_LETTER);
            Flags_SetSwitch(play, 0xB);
        }
    }
    // Persist with the ordinary game save so inventory and collection flags roll back together.
}
extern "C" GetItemEntry LocalWorldShuffle_GetEntry(Actor* actor, PlayState* play, s16 params) {
    auto* placement = LocalWorldPlacement(actor, play, params);
    if (placement == nullptr) return GET_ITEM_NONE;
    const u16 replacement = ProgressionInsurance_ReplacementForCheck(&gSaveContext, placement->check);
    const u16 item = replacement == RG_NONE ? placement->item : replacement;
    auto entry = item == RG_CHILD_WALLET ? ForestSwordQuest_GetWalletEntry() :
        item == RG_ICE_TRAP ? ItemTableManager::Instance->RetrieveItemEntry(MOD_NONE, GI_ICE_TRAP) :
        Rando::StaticData::RetrieveItem(static_cast<RandomizerGet>(item)).GetGIEntry_Copy();
    if (item == RG_ICE_TRAP) {
        // Vanilla deliberately leaves the ice-trap table entry empty. Preserve its
        // ID so the chest offer is negative/nonzero and selects opening, not grabbing.
        // The player then handles GI_ICE_TRAP through the ordinary freezing path.
        entry.getItemId = GI_ICE_TRAP;
    }
    if (replacement != RG_NONE) entry.field |= 0x80;
    entry = LocalWorldShuffle_ResolveUpgrade(entry);
    entry.getItemFrom = actor->id == ACTOR_EN_BOX ? ITEM_FROM_CHEST : ITEM_FROM_FREESTANDING;
    if (replacement == RG_NONE && LocalWorldShuffle_IsEquipmentReward(placement->item)) {
        entry.equipmentCheck = placement->check + 1;
    }
    return ProgressionInsurance_TagWorldEntry(entry, placement->check, placement->item);
}
extern "C" s32 LocalWorldShuffle_CanCollect(Actor* actor, PlayState* play, s16 params) {
    auto* placement = LocalWorldPlacement(actor, play, params);
    if (placement == nullptr) return true;
    auto item = static_cast<RandomizerGet>(placement->item);
    const auto entry = LocalWorldShuffle_GetEntry(actor, play, params);
    return LocalWorldItemAgeAllowed(item, LINK_IS_ADULT) && BombchuBag_CanAcquireEntry(entry) &&
           (!entry.equipmentCheck || Inventory_CanAddEquipmentCopy(static_cast<u8>(entry.itemId)));
}
extern "C" s32 LocalWorldShuffle_OfferPickup(Actor* actor, PlayState* play, s16 params) {
    if (!LocalWorldShuffle_HasCheck(actor, play, params)) return false;
    if (LocalWorldShuffle_IsCollected(actor, play, params)) {
        Actor_Kill(actor);
    } else if (Actor_HasParent(actor, play)) {
        const auto entry = LocalWorldShuffle_GetEntry(actor, play, params);
        if (entry.equipmentCheck) {
            const auto* player = GET_PLAYER(play);
            if (!(player->stateFlags1 & PLAYER_STATE1_GETTING_ITEM) ||
                player->getItemEntry.equipmentCheck != entry.equipmentCheck) {
                actor->parent = nullptr;
            }
            return true;
        }
        LocalWorldShuffle_Collect(actor, play, params);
        Actor_Kill(actor);
    } else if (LocalWorldShuffle_CanCollect(actor, play, params)) {
        GiveItemEntryFromActor(actor, play, LocalWorldShuffle_GetEntry(actor, play, params), 30.0f, 50.0f);
    }
    return true;
}
extern "C" s32 LocalWorldShuffle_DrawPickup(Actor* actor, PlayState* play, s16 params) {
    if (!LocalWorldShuffle_HasCheck(actor, play, params)) return false;
    func_8002EBCC(actor, play, 0);
    func_8002ED80(actor, play, 0);
    GetItemEntry_Draw(play, LocalWorldShuffle_GetEntry(actor, play, params));
    return true;
}
