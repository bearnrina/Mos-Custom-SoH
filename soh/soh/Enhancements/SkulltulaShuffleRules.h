#pragma once

#include "z64.h"

#define NEW_GAME_SKULLTULA_RULES_V2 2

static inline s32 SkulltulaShuffle_HasFrozenRules(const NewGameConfigSaveData* config) {
    return config->sectionVersion == NEW_GAME_CONFIG_VERSION_V5 ||
           config->sectionVersion == NEW_GAME_CONFIG_VERSION_V6 ||
           NewGameConfig_HasWorldAssignments(config) || NewGameConfig_HasMixedLayout(config) ||
           NewGameConfig_GregforceEnabled(config);
}

static inline s32 SkulltulaShuffle_IsRules2(const NewGameConfigSaveData* config, u8 quest) {
    return quest == QUEST_LOCAL_WORLD_SHUFFLE && config->policy == NEW_GAME_CONFIG_LOCKED &&
           SkulltulaShuffle_HasFrozenRules(config) && config->skulltulaRulesVersion == NEW_GAME_SKULLTULA_RULES_V2;
}

// Native token group and bit. The alternate room loader uses this same
// admission list so it cannot add an actor which keeps its old time policy.
static inline s32 SkulltulaShuffle_IncludesRules2(s16 scene, u16 token, s32 adult, u8 subtype) {
    if (subtype == 1) {
        return scene == SCENE_LON_LON_RANCH && !adult &&
               (token == 0xB01 || token == 0xB02 || token == 0xB04);
    }
    if (subtype != 2) return false;
    switch (scene) {
        case SCENE_KAKARIKO_VILLAGE:
            return adult ? token == 0x1040 :
                   token == 0x1002 || token == 0x1004 || token == 0x1008 || token == 0x1010;
        case SCENE_GRAVEYARD: return !adult && token == 0x1080;
        case SCENE_ZORAS_RIVER:
            return adult ? token == 0x1108 || token == 0x1110 : token == 0x1101;
        case SCENE_KOKIRI_FOREST: return token == (adult ? 0xC04 : 0xC02);
        case SCENE_SACRED_FOREST_MEADOW: return adult && token == 0xD08;
        case SCENE_LAKE_HYLIA:
            return adult ? token == 0x1210 : token == 0x1202 || token == 0x1204;
        case SCENE_ZORAS_DOMAIN: return adult && token == 0x1140;
        case SCENE_ZORAS_FOUNTAIN: return token == (adult ? 0x1120 : 0x1104);
        case SCENE_GERUDO_VALLEY:
            return adult ? token == 0x1304 || token == 0x1308 : token == 0x1302;
        case SCENE_LOST_WOODS: return adult && token == 0xD04;
        case SCENE_DESERT_COLOSSUS: return adult && (token == 0x1504 || token == 0x1508);
        case SCENE_GERUDOS_FORTRESS: return adult && (token == 0x1401 || token == 0x1402);
        case SCENE_DEATH_MOUNTAIN_TRAIL: return adult && (token == 0xF08 || token == 0xF10);
        default: return false;
    }
}

static inline s32 SkulltulaShuffle_HasNightOnlyActors(s16 scene) {
    return scene == SCENE_KAKARIKO_VILLAGE || scene == SCENE_GRAVEYARD ||
           scene == SCENE_ZORAS_FOUNTAIN || scene == SCENE_GERUDOS_FORTRESS || scene == SCENE_LON_LON_RANCH;
}
