#pragma once
#include "z64save.h"
#define NEW_GAME_HYBRID_ENEMY_RULES_V4 4
#define NEW_GAME_HYBRID_ENEMY_RULES_V5 5
#define NEW_GAME_HYBRID_ENEMY_RULES_V6 6
#define NEW_GAME_HYBRID_ENEMY_RULES_V7 7
#define NEW_GAME_HYBRID_ENEMY_RULES_V8 8
#define NEW_GAME_HYBRID_ENEMY_RULES_V9 9
#define NEW_GAME_HYBRID_ENEMY_RULES_V10 10
#define NEW_GAME_HYBRID_ENEMY_RULES_V11 11
#define NEW_GAME_HYBRID_ENEMY_RULES_V12 12
#define NEW_GAME_HYBRID_ENEMY_RULES_V13 13
#define NEW_GAME_HYBRID_ENEMY_RULES_V14 14
#define NEW_GAME_HYBRID_ENEMY_RULES_V15 15
#define NEW_GAME_HYBRID_ENEMY_RULES_V16 16
#define NEW_GAME_HYBRID_ENEMY_RULES_V17 17
#define NEW_GAME_HYBRID_ENEMY_RULES_V18 18
#define NEW_GAME_HYBRID_ENEMY_RULES_V19 19
#define NEW_GAME_HYBRID_ENEMY_RULES_V20 20
#define NEW_GAME_HYBRID_ENEMY_RULES_V21 21
#define NEW_GAME_HYBRID_ENEMY_RULES_V22 22
#define NEW_GAME_HYBRID_ENEMY_RULES_V23 23
#define NEW_GAME_HYBRID_ENEMY_RULES_V24 24
#define NEW_GAME_HYBRID_ENEMY_RULES_V25 25
#define NEW_GAME_HYBRID_ENEMY_RULES_V26 26
#define NEW_GAME_HYBRID_ENEMY_RULES_V27 27
#define NEW_GAME_HYBRID_ENEMY_RULES_V28 28
#define NEW_GAME_HYBRID_ENEMY_RULES_V29 29
#define NEW_GAME_HYBRID_ENEMY_RULES_V30 30
#define NEW_GAME_HYBRID_ENEMY_RULES_V31 31
#define NEW_GAME_HYBRID_ENEMY_RULES_V32 32
#define NEW_GAME_HYBRID_ENEMY_RULES_V33 33
#define NEW_GAME_HYBRID_ENEMY_RULES_V35 35
#define NEW_GAME_HYBRID_ENEMY_RULES_V36 36
#define NEW_GAME_HYBRID_ENEMY_RULES_V37 37
#define NEW_GAME_HYBRID_ENEMY_RULES_V38 38
#define NEW_GAME_HYBRID_ENEMY_RULES_V39 39
#define NEW_GAME_HYBRID_ENEMY_RULES_V40 40
#define NEW_GAME_HYBRID_ENEMY_RULES_V41 41
#define NEW_GAME_HYBRID_ENEMY_RULES_V42 42
#define NEW_GAME_HYBRID_ENEMY_RULES_V43 43
#define NEW_GAME_HYBRID_ENEMY_RULES_V44 44
#define NEW_GAME_HYBRID_ENEMY_RULES_V45 45
#define NEW_GAME_HYBRID_ENEMY_RULES_V46 46
#define NEW_GAME_HYBRID_ENEMY_RULES_V47 47
#define NEW_GAME_HYBRID_ENEMY_RULES_V48 48
#define NEW_GAME_HYBRID_ENEMY_RULES_V49 49
#define NEW_GAME_HYBRID_ENEMY_RULES_V50 50
#define NEW_GAME_HYBRID_ENEMY_RULES_V51 51
#define NEW_GAME_HYBRID_ENEMY_RULES_V52 52
#define NEW_GAME_HYBRID_ENEMY_RULES_V53 53
#define NEW_GAME_HYBRID_ENEMY_RULES_V54 54
#define NEW_GAME_HYBRID_ENEMY_RULES_V55 55
#define NEW_GAME_HYBRID_ENEMY_RULES_V56 56
#define NEW_GAME_HYBRID_ENEMY_RULES_V57 57
#define NEW_GAME_HYBRID_ENEMY_RULES_V58 58
#define NEW_GAME_HYBRID_ENEMY_RULES_V59 59
#define NEW_GAME_HYBRID_ENEMY_RULES_V60 60
#define NEW_GAME_HYBRID_ENEMY_RULES_V61 61
#define NEW_GAME_HYBRID_ENEMY_RULES_V62 62
#define NEW_GAME_HYBRID_ENEMY_RULES_V63 63
#define NEW_GAME_HYBRID_ENEMY_RULES_V64 64
#define NEW_GAME_HYBRID_ENEMY_RULES_V65 65
#define NEW_GAME_HYBRID_ENEMY_RULES_V66 66
#define NEW_GAME_HYBRID_ENEMY_RULES_V67 67
#define NEW_GAME_HYBRID_ENEMY_RULES_V68 68
#define NEW_GAME_HYBRID_ENEMY_RULES_V69 69
#define NEW_GAME_HYBRID_ENEMY_RULES_V70 70
#define NEW_GAME_HYBRID_ENEMY_RULES_V71 71
#define NEW_GAME_HYBRID_ENEMY_RULES_V72 72
#define NEW_GAME_HYBRID_ENEMY_RULES_V73 73
#define NEW_GAME_HYBRID_ENEMY_RULES_V74 74
#define NEW_GAME_HYBRID_ENEMY_RULES_V75 75
#define NEW_GAME_HYBRID_ENEMY_RULES_V76 76
#define NEW_GAME_HYBRID_ENEMY_RULES_V77 77
#define NEW_GAME_HYBRID_ENEMY_RULES_V78 78
#define NEW_GAME_HYBRID_ENEMY_RULES_V79 79
#define NEW_GAME_HYBRID_ENEMY_RULES_V80 80
#define NEW_GAME_HYBRID_ENEMY_RULES_V81 81
#define NEW_GAME_HYBRID_ENEMY_RULES_V82 82
#define NEW_GAME_HYBRID_ENEMY_RULES_V83 83
#define NEW_GAME_HYBRID_ENEMY_RULES_V84 84
#define NEW_GAME_HYBRID_ENEMY_RULES_V85 85
#define NEW_GAME_HYBRID_ENEMY_RULES_V86 86
#define NEW_GAME_HYBRID_ENEMY_RULES_V87 87
#define NEW_GAME_HYBRID_ENEMY_RULES_V88 88
#define NEW_GAME_HYBRID_ENEMY_RULES_V89 89
#define NEW_GAME_HYBRID_ENEMY_RULES_V90 90
#define NEW_GAME_HYBRID_ENEMY_RULES_DEFAULT NEW_GAME_HYBRID_ENEMY_RULES_V90
#define NEW_GAME_HYBRID_ENEMY_RULES_MAX_SUPPORTED NEW_GAME_HYBRID_ENEMY_RULES_V90
#define NEW_GAME_HYBRID_ENEMY_RULES_CURRENT NEW_GAME_HYBRID_ENEMY_RULES_MAX_SUPPORTED
#define NEW_GAME_USES_FIELD_POPULATION(rules) \
    ((rules) >= NEW_GAME_HYBRID_ENEMY_RULES_V78 && (rules) <= NEW_GAME_HYBRID_ENEMY_RULES_CURRENT)
#define NEW_GAME_FIELD_ADULT_SPAWNER_PARAMS 4261
#define NEW_GAME_FIELD_POPULATION_ROT_Z 0x36A1
#define NEW_GAME_IS_FIELD_POPULATION_ACTOR(actor, play)                                    \
    ((actor)->home.rot.z == NEW_GAME_FIELD_POPULATION_ROT_Z && (play)->sceneNum == SCENE_HYRULE_FIELD && \
     NEW_GAME_USES_FIELD_POPULATION(gSaveContext.ship.newGameConfig.enemyRulesVersion))
#define NEW_GAME_FIELD_SKULL_KID_PARAMS 0x1C70
#define NEW_GAME_FIELD_DODONGO_PARAMS 0x7001
#define NEW_GAME_FIELD_PURPLE_LEEVER_PARAMS 0x7002
#define NEW_GAME_FIELD_LEEVER_PARAMS 0x6800
#ifdef __cplusplus
extern "C" {
#endif
// A value copy: callers cannot mutate live save configuration through this API.
NewGameConfigSaveData NewGameConfig_Get(void);
u16 NewGameConfig_LocalWorldRules(const NewGameConfigSaveData* config);
// NULL means valid. Non-NULL is a static, user-readable refusal reason.
const char* NewGameConfig_Validate(const NewGameConfigSaveData* config, u8 quest);
const char* NewGameConfig_ValidateForCreation(const NewGameConfigSaveData* config, u8 quest, u8 layout);
s32 NewGameConfig_IsLayoutOrBankOnly(const NewGameConfigSaveData* config);
// Coupled in-memory validation; persisted Local payload schema v4 is checked by SaveManager.
const char* NewGameConfig_ValidateForSave(const SaveContext* snapshot);
// From Rules 14, enemy-only saves freeze their layout in the existing base bit.
u16 NewGameConfig_GenerateDungeonMqMask(u32 seed);
s32 NewGameConfig_SceneUsesMq(u16 mask, s16 scene);
s32 NewGameConfig_UsesEnemyOnlyBaseLayout(const NewGameConfigSaveData* config);
// Legacy preserves the supplied CVar predicate; Locked Enemy-Off never enables it.
s32 NewGameConfig_EnemyRandomizerEnabled(const NewGameConfigSaveData* config, s32 legacyEnabled);
// Activation requires a valid, locked Shuffle save with Bank Hylia On.
s32 NewGameConfig_BankHyliaEnabled(void);
// Resolve governed shop features, with legacy per-feature settings as fallback.
s32 NewGameConfig_CustomShopItemsEnabled(const char* legacyCVar);
// Supported choices for the new-game configuration screen.
// Category: 0=item, 1=enemy, 2=bank, 3=map, 4=shops, 5=wallet.
s32 NewGameConfig_IsAvailable(u8 category, u8 choice, u8 quest);
// Disposable diagnostic mode. Modes 6 and 7 select enemy rules 4.
#ifdef SOH_ENABLE_LAKE_DIAGNOSTICS
s32 NewGameConfig_LakeDiagnostic(void);
s32 NewGameConfig_LakeDiagnosticSlot(void);
#else
static inline s32 NewGameConfig_LakeDiagnostic(void) {
    return 0;
}
#endif
#ifdef __cplusplus
}
#endif
