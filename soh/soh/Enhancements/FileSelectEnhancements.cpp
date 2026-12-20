#include <cstdlib>
#include <cstring>
#include "soh/Enhancements/SkulltulaShuffleRules.h"
#include "soh/Enhancements/randomizer/LocalWorldWalletRules.h"
#include "FileSelectEnhancements.h"
#include "NewGameConfig.h"
#include "randomizer/ConsolidatedWorldShuffle.h"
#include "randomizer/randomizer_entrance.h"
#include "randomizer/LocalWorldShuffle.h"

#include <ship/Context.h>

#include "soh/OTRGlobals.h"
#include "soh/ResourceManagerHelpers.h"
#include "soh/SohGui/SohModals.h"
#include "soh/SohGui/SohGui.hpp"
#include "soh/SohGui/UIWidgets.hpp"

#include <array>
#include <cstdlib>
#include <filesystem>
#include <string>
#include <string_view>

extern "C" SaveContext gSaveContext;

std::array<std::string, LANGUAGE_MAX> RandomizerSettingsMenuText[RSM_MAX] = {
    {
        // English
        "Start Randomizer",
        // German
        "Randomizer starten",
        // French
        "Commencer le Randomizer",
    },
    {
        // English
        "Generate New Randomizer Seed",
        // German
        "Neuen Randomizer Seed generieren",
        // French
        "Générer une nouvelle seed pour le Randomizer",
    },
    {
        // English
        "Open Randomizer Settings",
        // German
        "Randomizer Optionen öffnen",
        // French
        "Ouvrir les paramètres du Randomizer",
    },
    {
        // English
        "Generating...",
        // German
        "Generiere...",
        // French
        "Génération en cours...",
    },
    { // English
      "No randomizer seed loaded.\nPlease generate one first"
#if defined(__WIIU__) || defined(__SWITCH__)
      ".",
#else
      ",\nor drop a spoiler log on the game window.",
#endif
      // German
      "Kein Randomizer Seed gefunden.\nBitte generiere zuerst einen"
#if defined(__WIIU__) || defined(__SWITCH__)
      ".",
#else
      ",\noder ziehe ein Spoiler Log\nauf das Spielfenster.",
#endif
      // French
      "Aucune Seed de Randomizer actuellement disponible.\nGénérez-en une dans les \"Randomizer Settings\""
#if (defined(__WIIU__) || defined(__SWITCH__))
      "."
#else
      "\nou glissez un spoilerlog sur la fenêtre du jeu."
#endif
    },
};

// Quests are hidden when their O2R is missing or their File Select "Hide" option is on
bool SohFileSelect_IsQuestHidden(u8 quest) {
    switch (quest) {
        case QUEST_NORMAL:
            return !ResourceMgr_GameHasOriginal() || CVarGetInteger(CVAR_ENHANCEMENT("FileSelect.HideNormalQuest"), 0);
        case QUEST_MASTER:
            return !ResourceMgr_GameHasMasterQuest() ||
                   CVarGetInteger(CVAR_ENHANCEMENT("FileSelect.HideMasterQuest"), 0);
        case QUEST_RANDOMIZER:
            return CVarGetInteger(CVAR_ENHANCEMENT("FileSelect.HideRandomizerQuest"), 0);
        case QUEST_GREGFORCE: {
            const char* enabled = std::getenv("SOH_GREGFORCE_DEVELOPMENT");
            return !ResourceMgr_GameHasOriginal() || !enabled || std::strcmp(enabled, "1") != 0;
        }
        case QUEST_BOSSRUSH:
            return CVarGetInteger(CVAR_ENHANCEMENT("FileSelect.HideBossRushQuest"), 0);
        default:
            return false;
    }
}

u8 SohFileSelect_CountVisibleQuests() {
    u8 count = 0;
    for (u8 quest = QUEST_NORMAL; quest <= QUEST_GREGFORCE; ++quest) {
        if (!SohFileSelect_IsQuestHidden(quest)) {
            count++;
        }
    }

    return count;
}

const char* SohFileSelect_GetSettingText(uint8_t optionIndex, uint8_t language) {
    return RandomizerSettingsMenuText[optionIndex][language].c_str();
}

void SohFileSelect_ShowPresetMenu() {
    SohGui::ShowEscMenu();
    CVarSetString(CVAR_SETTING("Menu.ActiveHeader"), "Settings");
    CVarSetString(CVAR_SETTING("Menu.SettingsSidebarSection"), "Presets");
    CVarSetInteger(CVAR_GENERAL("HasSeenPresetModal"), 1);
}

void SohFileSelect_DismissPresetModal() {
    CVarSetInteger(CVAR_GENERAL("HasSeenPresetModal"), 1);
}

void SohFileSelect_ShowPresetModal() {
    if (CVarGetInteger(CVAR_GENERAL("HasSeenPresetModal"), 0)) {
        return;
    }
    std::shared_ptr<SohModalWindow> modal = static_pointer_cast<SohModalWindow>(
        Ship::Context::GetRawInstance()->GetWindow()->GetGui()->GetGuiWindow("Modal Window"));
    if (modal->IsPopupOpen("Choose a Preset")) {
        modal->DismissPopup();
    } else {
        modal->RegisterPopup("Choose a Preset",
                             "Start with one of Mo's presets, then customize settings in the menu.",
                             "View Presets", "Not Now", SohFileSelect_ShowPresetMenu,
                             SohFileSelect_DismissPresetModal);
    }
}

#ifdef SOH_ENABLE_LAKE_DIAGNOSTICS
extern "C" s32 NewGameConfig_LakeDiagnostic(void) {
    const char* value = std::getenv("SOH_H1_LAKE_DIAGNOSTIC");
    if (!value) return 0;
    std::error_code error;
    if (!std::filesystem::is_regular_file("h1-lake-disposable-runtime", error) || error) return 0;
    const std::string_view setting(value);
    if (setting == "1") return 1;
    if (setting == "2") return 2;
    if (setting == "3") return 3;
    if (setting == "4") return 4;
    if (setting == "5") return 5;
    if (setting == "6") return 6;
    if (setting == "7") return 7;
    if (setting == "8") return 8;
    if (setting == "9") return 9;
    if (setting == "10") return 10;
    if (setting == "11") return 11;
    if (setting == "12") return 12;
    if (setting == "13") return 13;
    if (setting == "14") return 14;
    if (setting == "15") return 15;
    if (setting == "16") return 16;
    if (setting == "17") return 17;
    if (setting == "18") return 18;
    if (setting == "19") return 19;
    if (setting == "20") return 20;
    if (setting == "21") return 21;
    if (setting == "22") return 22;
    if (setting == "23") return 23;
    if (setting == "24") return 24;
    if (setting == "25") return 25;
    if (setting == "26") return 26;
    if (setting == "27") return 27;
    if (setting == "28") return 28;
    if (setting == "29") return 29;
    if (setting == "30") return 30;
    if (setting == "31") return 31;
    if (setting == "32") return 32;
    if (setting == "33") return 33;
    if (setting == "34") return 34;
    if (setting == "35") return 35;
    if (setting == "36") return 36;
    if (setting == "37") return 37;
    if (setting == "38") return 38;
    if (setting == "39") return 39;
    if (setting == "40") return 40;
    return 0;
}

extern "C" s32 NewGameConfig_LakeDiagnosticSlot(void) {
    if (!NewGameConfig_LakeDiagnostic()) return 0;
    const char* value = std::getenv("SOH_H1_LAKE_AUTORUN");
    if (!value || value[0] < '1' || value[0] > '3' || value[1] != '\0') return 0;
    return value[0] - '0';
}

#endif

extern "C" NewGameConfigSaveData NewGameConfig_Get(void) {
    return gSaveContext.ship.newGameConfig;
}

extern "C" s32 NewGameConfig_IsAvailable(u8 category, u8 choice, u8 quest) {
    if (quest == QUEST_LOCAL_WORLD_SHUFFLE) {
        if (category == 2 || category == 4 || category == 5) return choice <= NEW_GAME_CONFIG_ON;
        if (category == 0 || category == 1)
            return choice == NEW_GAME_CONFIG_OFF || choice == NEW_GAME_CONFIG_LOCAL;
        return false;
    }
    return category < 4 && choice == NEW_GAME_CONFIG_OFF &&
           (quest == QUEST_NORMAL || quest == QUEST_MASTER);
}

namespace {
// Save v8 bit order is fixed independently of the native registry iteration order.
constexpr s16 mixedDungeonScenes[] = {
    SCENE_DEKU_TREE, SCENE_DODONGOS_CAVERN, SCENE_JABU_JABU, SCENE_FOREST_TEMPLE,
    SCENE_FIRE_TEMPLE, SCENE_WATER_TEMPLE, SCENE_SPIRIT_TEMPLE, SCENE_SHADOW_TEMPLE,
    SCENE_BOTTOM_OF_THE_WELL, SCENE_ICE_CAVERN, SCENE_GERUDO_TRAINING_GROUND, SCENE_INSIDE_GANONS_CASTLE,
};
static_assert((1u << std::size(mixedDungeonScenes)) - 1 == NEW_GAME_DUNGEON_MQ_MASK);
}

extern "C" u16 NewGameConfig_GenerateDungeonMqMask(u32 seed) {
    // The odd multipliers and xor shifts permute the full 32-bit seed domain.
    // Each 12-bit result therefore has exactly 2^20 preimages.
    u32 value = seed ^ 0xC4BD7AFDu;
    value = (value ^ (value >> 16)) * 0x7FEB352Du;
    value = (value ^ (value >> 15)) * 0x846CA68Bu;
    return static_cast<u16>((value ^ (value >> 16)) & NEW_GAME_DUNGEON_MQ_MASK);
}

extern "C" s32 NewGameConfig_SceneUsesMq(u16 mask, s16 scene) {
    for (size_t bit = 0; bit < std::size(mixedDungeonScenes); ++bit) {
        if (mixedDungeonScenes[bit] == scene) return (mask >> bit) & 1;
    }
    return false;
}

extern "C" s32 NewGameConfig_IsLayoutOrBankOnly(const NewGameConfigSaveData* c) {
    return c->policy == NEW_GAME_CONFIG_LOCKED &&
           (c->sectionVersion == NEW_GAME_CONFIG_VERSION_V3 || c->sectionVersion == NEW_GAME_CONFIG_VERSION_V8) &&
           !c->itemShuffle && !c->enemyShuffle && !c->worldShuffle && !c->skulltulaRulesVersion;
}

static const char* ValidateShuffleConfig(const NewGameConfigSaveData* c, u8 quest, bool creation) {
    if (!c) return "Missing new-game configuration.";
#ifndef MO_LH4
    if (c->loachEnabled) return "Hylian Loach Hunt requires the private LH4 build.";
#endif
    if (c->loachEnabled && (c->loachEnabled != 1 || quest != QUEST_LOCAL_WORLD_SHUFFLE ||
        c->policy != NEW_GAME_CONFIG_LOCKED || c->sectionVersion < NEW_GAME_CONFIG_VERSION_V3))
        return "Invalid Hunt configuration.";
    if (quest > QUEST_GREGFORCE) return "Unsupported quest identity.";
    if (quest == QUEST_GREGFORCE && c->policy != NEW_GAME_CONFIG_LEGACY)
        return "Gregforce uses its standalone quest configuration.";
    if (c->sectionVersion == NEW_GAME_CONFIG_VERSION_V9) {
        if (quest != QUEST_LOCAL_WORLD_SHUFFLE || !NewGameConfig_GregforceEnabled(c) ||
            c->dungeonLayout > NEW_GAME_DUNGEON_MIXED || c->worldShuffle > NEW_GAME_CONFIG_LOCAL ||
            (c->worldShuffle && c->worldRulesVersion != NEW_GAME_WORLD_RULES_V3) ||
            (!NewGameConfig_GregforceOwnsSeed(c) && c->gregforceSeed))
            return "Invalid locked Gregforce configuration.";
        if (NewGameConfig_GregforceOwnsSeed(c)) {
            if (c->bankHylia > NEW_GAME_CONFIG_ON || c->mapMania || c->requireChildWallet ||
                c->itemBackend || c->itemRulesVersion || c->enemyBackend || c->enemyRulesVersion ||
                c->customShopItems || c->enemySeed || c->skulltulaSeed || c->skulltulaMasterQuest ||
                c->worldSeed || c->worldRulesVersion || c->worldPermutation || c->worldMasterQuest ||
                c->dungeonMqMask > NEW_GAME_DUNGEON_MQ_MASK ||
                (!NewGameConfig_HasMixedLayout(c) && c->dungeonMqMask))
                return "Invalid Gregforce-only configuration.";
            for (u8 target : c->worldAssignments)
                if (target) return "Gregforce-only configuration contains World assignments.";
            return nullptr;
        }
        auto existing = *c;
        existing.sectionVersion = NewGameConfig_HasMixedLayout(c) ? NEW_GAME_CONFIG_VERSION_V8 :
                                  c->worldShuffle ? NEW_GAME_CONFIG_VERSION_V7 :
                                  c->skulltulaRulesVersion ? NEW_GAME_CONFIG_VERSION_V5 :
                                  c->enemyShuffle ? NEW_GAME_CONFIG_VERSION_V4 : NEW_GAME_CONFIG_VERSION_V3;
        existing.gregforceEnabled = existing.dungeonLayout = 0;
        return ValidateShuffleConfig(&existing, quest, creation);
    }
    if (c->gregforceEnabled || c->dungeonLayout || c->gregforceSeed)
        return "Gregforce settings require configuration version 9.";
    if (NewGameConfig_HasMixedLayout(c)) {
        if (quest != QUEST_LOCAL_WORLD_SHUFFLE || c->policy != NEW_GAME_CONFIG_LOCKED ||
            c->dungeonMqMask > NEW_GAME_DUNGEON_MQ_MASK || c->worldMasterQuest || c->skulltulaMasterQuest)
            return "Invalid Mixed dungeon layout configuration.";
        auto existing = *c;
        existing.dungeonMqMask = 0;
        existing.sectionVersion = NewGameConfig_HasWorldAssignments(c) ? NEW_GAME_CONFIG_VERSION_V7 :
                                  c->worldShuffle ? NEW_GAME_CONFIG_VERSION_V6 :
                                  c->skulltulaRulesVersion ? NEW_GAME_CONFIG_VERSION_V5 :
                                  c->enemyShuffle ? NEW_GAME_CONFIG_VERSION_V4 : NEW_GAME_CONFIG_VERSION_V3;
        return ValidateShuffleConfig(&existing, quest, creation);
    }
    if (c->dungeonMqMask) return "Dungeon layout mask requires configuration version 8.";
    bool hasAssignmentData = false;
    for (u8 target : c->worldAssignments) {
        hasAssignmentData |= target != 0;
    }
    if (c->sectionVersion == NEW_GAME_CONFIG_VERSION_V6 || c->sectionVersion == NEW_GAME_CONFIG_VERSION_V7) {
        if (quest != QUEST_LOCAL_WORLD_SHUFFLE || c->policy != NEW_GAME_CONFIG_LOCKED)
            return "World Shuffle requires a locked Shuffle Mode configuration.";
        if (c->sectionVersion == NEW_GAME_CONFIG_VERSION_V7) {
            if (NewGameConfig_HasConsolidatedWorld(c)) {
                bool identity = true;
                for (u8 i = 0; i < NEW_GAME_GLOBAL_WORLD_PAIR_COUNT; ++i) identity &= c->worldAssignments[i] == i;
                if (c->worldPermutation || !(creation ? identity : ConsolidatedWorld::Validate(c->worldAssignments)))
                    return "Invalid consolidated Local World Shuffle map.";
            } else if (!NewGameConfig_HasGlobalWorld(c) || c->worldPermutation ||
                       !GlobalWorldAssignments_Valid(c->worldAssignments)) {
                return "Invalid Global World Shuffle rules or map.";
            }
        } else if (c->worldShuffle != NEW_GAME_CONFIG_LOCAL || c->worldRulesVersion != NEW_GAME_WORLD_RULES_V1 ||
                   !Entrance_IsLocalWorldPermutationSafe(c->worldPermutation) || hasAssignmentData) {
            return "Invalid Local World Shuffle rules or map.";
        }
        if (NewGameConfig_IsWorldOnly(c)) {
            if (c->worldMasterQuest > 1 || c->bankHylia > NEW_GAME_CONFIG_ON ||
                c->mapMania || c->customShopItems || c->requireChildWallet ||
                c->itemBackend || c->itemRulesVersion || c->enemyBackend || c->enemyRulesVersion || c->enemySeed ||
                c->skulltulaSeed || c->skulltulaMasterQuest)
                return "Invalid World-only configuration.";
            return nullptr;
        }
        if (c->worldSeed || c->worldMasterQuest)
            return "World Shuffle must use the existing seed and layout.";
        auto existing = *c;
        existing.sectionVersion = c->skulltulaRulesVersion ? NEW_GAME_CONFIG_VERSION_V5 :
                                 c->enemyShuffle ? NEW_GAME_CONFIG_VERSION_V4 : NEW_GAME_CONFIG_VERSION_V3;
        existing.worldShuffle = existing.worldRulesVersion = existing.worldPermutation = 0;
        for (auto& target : existing.worldAssignments) target = 0;
        return NewGameConfig_Validate(&existing, quest);
    }
    if (c->worldShuffle || c->worldRulesVersion || c->worldPermutation || c->worldSeed || c->worldMasterQuest ||
        hasAssignmentData)
        return "World Shuffle data requires configuration version 6.";
    if (c->sectionVersion == NEW_GAME_CONFIG_VERSION_V5) {
        if (quest != QUEST_LOCAL_WORLD_SHUFFLE || c->policy != NEW_GAME_CONFIG_LOCKED ||
            (c->skulltulaRulesVersion != NEW_GAME_SKULLTULA_RULES_V1 &&
             c->skulltulaRulesVersion != NEW_GAME_SKULLTULA_RULES_V2))
            return "Invalid Skulltula Shuffle rules or quest.";
        if (NewGameConfig_IsSkulltulaOnly(c)) {
            if (c->skulltulaMasterQuest > 1 || c->bankHylia > NEW_GAME_CONFIG_ON ||
                c->mapMania || c->customShopItems || c->requireChildWallet ||
                c->itemBackend || c->itemRulesVersion || c->enemyBackend || c->enemyRulesVersion || c->enemySeed)
                return "Invalid Skulltula-only configuration.";
            return nullptr;
        }
        if (c->skulltulaSeed || c->skulltulaMasterQuest)
            return "Skulltula Shuffle must use the existing seed and layout.";
        auto existing = *c;
        existing.sectionVersion = c->enemyShuffle ? NEW_GAME_CONFIG_VERSION_V4 : NEW_GAME_CONFIG_VERSION_V3;
        existing.skulltulaRulesVersion = 0;
        return NewGameConfig_Validate(&existing, quest);
    }
    if (c->skulltulaRulesVersion || c->skulltulaSeed || c->skulltulaMasterQuest)
        return "Skulltula data requires configuration version 5.";
    if (c->sectionVersion > NEW_GAME_CONFIG_VERSION_V4)
        return "Unsupported new-game configuration version.";
    const bool hybrid = c->sectionVersion == NEW_GAME_CONFIG_VERSION_V4;
    const bool baseLayoutOnly = quest == QUEST_LOCAL_WORLD_SHUFFLE && NewGameConfig_IsLayoutOrBankOnly(c);
    const bool hasShopChoice = !baseLayoutOnly && c->sectionVersion >= NEW_GAME_CONFIG_VERSION_V2 &&
                               (!hybrid || c->itemShuffle == NEW_GAME_CONFIG_LOCAL);
    if (c->customShopItems > NEW_GAME_CONFIG_ON || (!hasShopChoice && c->customShopItems != NEW_GAME_CONFIG_OFF))
        return "Invalid custom shop configuration.";
    const bool enemyOnlyWallet = hybrid && quest == QUEST_LOCAL_WORLD_SHUFFLE &&
                                 c->itemShuffle == NEW_GAME_CONFIG_OFF && c->enemyShuffle == NEW_GAME_CONFIG_LOCAL;
    const bool shuffledWallet = c->itemRulesVersion == NEW_GAME_LOCAL_WORLD_RULES_V4 ||
                                c->itemRulesVersion == NEW_GAME_LOCAL_WORLD_RULES_V5 ||
                                c->itemRulesVersion == NEW_GAME_LOCAL_WORLD_RULES_V6 ||
                                c->itemRulesVersion == NEW_GAME_LOCAL_WORLD_RULES_V7;
    if ((shuffledWallet && c->requireChildWallet != NEW_GAME_CONFIG_ON) || c->requireChildWallet > NEW_GAME_CONFIG_ON ||
        ((c->sectionVersion < NEW_GAME_CONFIG_VERSION_V3 || (!hasShopChoice && !enemyOnlyWallet)) &&
         c->requireChildWallet != NEW_GAME_CONFIG_OFF))
        return "Invalid Child's Wallet configuration.";
    const bool modernItemRules = c->itemRulesVersion == NEW_GAME_LOCAL_WORLD_RULES_V3 || shuffledWallet;
    if (modernItemRules != hasShopChoice ||
        (modernItemRules && (quest != QUEST_LOCAL_WORLD_SHUFFLE || c->policy != NEW_GAME_CONFIG_LOCKED ||
                    c->itemShuffle != NEW_GAME_CONFIG_LOCAL)))
        return "Custom shop configuration requires locked Local World item rules that support custom shops.";
    if (c->policy > NEW_GAME_CONFIG_LOCKED || c->itemShuffle > NEW_GAME_CONFIG_GLOBAL ||
        c->enemyShuffle > NEW_GAME_CONFIG_GLOBAL || c->bankHylia > NEW_GAME_CONFIG_ON ||
        c->mapMania > NEW_GAME_CONFIG_ON) return "Invalid new-game configuration value.";
    if ((c->itemShuffle == NEW_GAME_CONFIG_OFF && (c->itemBackend || c->itemRulesVersion)) ||
        (c->enemyShuffle == NEW_GAME_CONFIG_OFF && (c->enemyBackend || c->enemyRulesVersion)))
        return "An Off shuffle must not reference a backend.";
    if (c->itemShuffle != NEW_GAME_CONFIG_OFF &&
        (c->itemShuffle != NEW_GAME_CONFIG_LOCAL || c->itemBackend != NEW_GAME_BACKEND_LOCAL_WORLD ||
         (c->itemRulesVersion != NEW_GAME_LOCAL_WORLD_RULES_V1 &&
          c->itemRulesVersion != NEW_GAME_LOCAL_WORLD_RULES_V2 && !modernItemRules) || quest != QUEST_LOCAL_WORLD_SHUFFLE))
        return "Unsupported item shuffle backend, rules, or quest.";
    if (hybrid) {
        if (quest != QUEST_LOCAL_WORLD_SHUFFLE || c->policy != NEW_GAME_CONFIG_LOCKED ||
            c->enemyShuffle == NEW_GAME_CONFIG_OFF || c->enemyBackend != NEW_GAME_BACKEND_HYBRID_ENEMY ||
            (c->enemyRulesVersion != NEW_GAME_HYBRID_ENEMY_RULES_V1 &&
             ((c->enemyRulesVersion < NEW_GAME_HYBRID_ENEMY_RULES_V2 ||
               c->enemyRulesVersion > NEW_GAME_HYBRID_ENEMY_RULES_MAX_SUPPORTED ||
               c->enemyRulesVersion == 34) ||
              c->enemyShuffle != NEW_GAME_CONFIG_LOCAL)) ||
            (c->itemShuffle != NEW_GAME_CONFIG_OFF && c->enemySeed != 0))
            return "Invalid hybrid enemy shuffle configuration.";
    } else if (c->enemyShuffle || c->enemyBackend || c->enemyRulesVersion || c->enemySeed) {
        return "Enemy shuffle requires a version-4 configuration.";
    }
    if (c->mapMania)
        return "Map Mania per-save activation is not supported in this build.";
    if (c->bankHylia && (c->policy != NEW_GAME_CONFIG_LOCKED || quest != QUEST_LOCAL_WORLD_SHUFFLE))
        return "Bank Hylia per-save activation requires a Locked Shuffle save.";
    if (c->policy == NEW_GAME_CONFIG_LEGACY && c->itemShuffle)
        return "Legacy configuration selections must remain Off.";
    if (c->policy == NEW_GAME_CONFIG_LOCKED && quest == QUEST_LOCAL_WORLD_SHUFFLE)
        return c->itemShuffle == NEW_GAME_CONFIG_LOCAL || hybrid || baseLayoutOnly
                   ? nullptr : "Locked Local World saves require Item Local.";
    if (c->policy == NEW_GAME_CONFIG_LOCKED && quest != QUEST_NORMAL && quest != QUEST_MASTER)
        return "Locked configuration is not yet supported for this quest. Legacy saves remain supported.";
    return nullptr;
}

extern "C" const char* NewGameConfig_Validate(const NewGameConfigSaveData* c, u8 quest) {
    return ValidateShuffleConfig(c, quest, false);
}

extern "C" const char* NewGameConfig_ValidateForCreation(const NewGameConfigSaveData* c, u8 quest, u8 layout) {
    if (!c || c->policy != NEW_GAME_CONFIG_LOCKED) return "New configuration must be locked at creation.";
    if (quest == QUEST_LOCAL_WORLD_SHUFFLE) {
        if (layout > NEW_GAME_DUNGEON_MIXED ||
            (layout == NEW_GAME_DUNGEON_MIXED) != !!NewGameConfig_HasMixedLayout(c) ||
            (NewGameConfig_GregforceEnabled(c) && layout != c->dungeonLayout))
            return "Invalid dungeon layout selection.";
        if (!c->itemShuffle && !c->enemyShuffle && !c->worldShuffle && !c->skulltulaRulesVersion &&
            !c->customShopItems && !c->bankHylia && !c->gregforceEnabled && !c->loachEnabled && layout == NEW_GAME_DUNGEON_ORIGINAL)
            return "At least one option must be enabled.";
        if (!NewGameConfig_LakeDiagnostic() &&
            ((layout != NEW_GAME_DUNGEON_MASTER_QUEST && !ResourceMgr_GameHasOriginal()) ||
             (layout != NEW_GAME_DUNGEON_ORIGINAL && !ResourceMgr_GameHasMasterQuest())))
            return "The selected dungeon layout requires its game archive.";
    }
    return ValidateShuffleConfig(c, quest, true);
}

extern "C" s32 NewGameConfig_UsesEnemyOnlyBaseLayout(const NewGameConfigSaveData* c) {
    return NewGameConfig_IsSkulltulaOnly(c) || NewGameConfig_IsWorldOnly(c) ||
           NewGameConfig_GregforceOwnsSeed(c) || NewGameConfig_IsLayoutOrBankOnly(c) ||
           ((c->sectionVersion >= NEW_GAME_CONFIG_VERSION_V4 && c->sectionVersion <= NEW_GAME_CONFIG_VERSION_V9) &&
            c->policy == NEW_GAME_CONFIG_LOCKED &&
           c->itemShuffle == NEW_GAME_CONFIG_OFF && c->enemyShuffle == NEW_GAME_CONFIG_LOCAL &&
           c->enemyBackend == NEW_GAME_BACKEND_HYBRID_ENEMY &&
           (c->enemyRulesVersion == NEW_GAME_HYBRID_ENEMY_RULES_V14 ||
            c->enemyRulesVersion == NEW_GAME_HYBRID_ENEMY_RULES_V15 ||
            c->enemyRulesVersion == NEW_GAME_HYBRID_ENEMY_RULES_V16 ||
            c->enemyRulesVersion == NEW_GAME_HYBRID_ENEMY_RULES_V17 ||
            c->enemyRulesVersion == NEW_GAME_HYBRID_ENEMY_RULES_V18 ||
            c->enemyRulesVersion == NEW_GAME_HYBRID_ENEMY_RULES_V19 ||
            c->enemyRulesVersion == NEW_GAME_HYBRID_ENEMY_RULES_V20 ||
            c->enemyRulesVersion == NEW_GAME_HYBRID_ENEMY_RULES_V21 ||
            c->enemyRulesVersion == NEW_GAME_HYBRID_ENEMY_RULES_V22 ||
            c->enemyRulesVersion == NEW_GAME_HYBRID_ENEMY_RULES_V23 ||
            c->enemyRulesVersion == NEW_GAME_HYBRID_ENEMY_RULES_V24 ||
            c->enemyRulesVersion == NEW_GAME_HYBRID_ENEMY_RULES_V25 ||
            c->enemyRulesVersion == NEW_GAME_HYBRID_ENEMY_RULES_V26 ||
            c->enemyRulesVersion == NEW_GAME_HYBRID_ENEMY_RULES_V27 ||
            c->enemyRulesVersion == NEW_GAME_HYBRID_ENEMY_RULES_V28 ||
            c->enemyRulesVersion == NEW_GAME_HYBRID_ENEMY_RULES_V29 ||
            c->enemyRulesVersion == NEW_GAME_HYBRID_ENEMY_RULES_V30 ||
            c->enemyRulesVersion == NEW_GAME_HYBRID_ENEMY_RULES_V31 ||
            c->enemyRulesVersion == NEW_GAME_HYBRID_ENEMY_RULES_V32 ||
            c->enemyRulesVersion == NEW_GAME_HYBRID_ENEMY_RULES_V33 ||
            c->enemyRulesVersion == NEW_GAME_HYBRID_ENEMY_RULES_V35 ||
            c->enemyRulesVersion == NEW_GAME_HYBRID_ENEMY_RULES_V36 ||
            c->enemyRulesVersion == NEW_GAME_HYBRID_ENEMY_RULES_V37 ||
            c->enemyRulesVersion == NEW_GAME_HYBRID_ENEMY_RULES_V38 ||
            c->enemyRulesVersion == NEW_GAME_HYBRID_ENEMY_RULES_V39 ||
            c->enemyRulesVersion == NEW_GAME_HYBRID_ENEMY_RULES_V40 ||
            c->enemyRulesVersion == NEW_GAME_HYBRID_ENEMY_RULES_V41 ||
            c->enemyRulesVersion == NEW_GAME_HYBRID_ENEMY_RULES_V42 ||
            c->enemyRulesVersion == NEW_GAME_HYBRID_ENEMY_RULES_V43 ||
            c->enemyRulesVersion == NEW_GAME_HYBRID_ENEMY_RULES_V44 ||
            c->enemyRulesVersion == NEW_GAME_HYBRID_ENEMY_RULES_V45 ||
            c->enemyRulesVersion == NEW_GAME_HYBRID_ENEMY_RULES_V46 ||
            c->enemyRulesVersion == NEW_GAME_HYBRID_ENEMY_RULES_V47 ||
            c->enemyRulesVersion == NEW_GAME_HYBRID_ENEMY_RULES_V48 ||
            c->enemyRulesVersion == NEW_GAME_HYBRID_ENEMY_RULES_V49 ||
            c->enemyRulesVersion == NEW_GAME_HYBRID_ENEMY_RULES_V50 ||
            c->enemyRulesVersion == NEW_GAME_HYBRID_ENEMY_RULES_V51 ||
            c->enemyRulesVersion == NEW_GAME_HYBRID_ENEMY_RULES_V52 ||
            c->enemyRulesVersion == NEW_GAME_HYBRID_ENEMY_RULES_V53 ||
            c->enemyRulesVersion == NEW_GAME_HYBRID_ENEMY_RULES_V54 ||
            c->enemyRulesVersion == NEW_GAME_HYBRID_ENEMY_RULES_V55 ||
            c->enemyRulesVersion == NEW_GAME_HYBRID_ENEMY_RULES_V56 ||
            c->enemyRulesVersion == NEW_GAME_HYBRID_ENEMY_RULES_V57 ||
            c->enemyRulesVersion == NEW_GAME_HYBRID_ENEMY_RULES_V58 ||
            c->enemyRulesVersion == NEW_GAME_HYBRID_ENEMY_RULES_V59 ||
            c->enemyRulesVersion == NEW_GAME_HYBRID_ENEMY_RULES_V60 ||
            c->enemyRulesVersion == NEW_GAME_HYBRID_ENEMY_RULES_V61 ||
            c->enemyRulesVersion == NEW_GAME_HYBRID_ENEMY_RULES_V62 ||
            c->enemyRulesVersion == NEW_GAME_HYBRID_ENEMY_RULES_V63 ||
            c->enemyRulesVersion == NEW_GAME_HYBRID_ENEMY_RULES_V64 ||
            c->enemyRulesVersion == NEW_GAME_HYBRID_ENEMY_RULES_V65 ||
            c->enemyRulesVersion == NEW_GAME_HYBRID_ENEMY_RULES_V66 ||
            c->enemyRulesVersion == NEW_GAME_HYBRID_ENEMY_RULES_V67 ||
            c->enemyRulesVersion == NEW_GAME_HYBRID_ENEMY_RULES_V68 ||
            c->enemyRulesVersion == NEW_GAME_HYBRID_ENEMY_RULES_V69 ||
            c->enemyRulesVersion == NEW_GAME_HYBRID_ENEMY_RULES_V70 ||
            c->enemyRulesVersion == NEW_GAME_HYBRID_ENEMY_RULES_V71 ||
            c->enemyRulesVersion == NEW_GAME_HYBRID_ENEMY_RULES_V72 ||
            c->enemyRulesVersion == NEW_GAME_HYBRID_ENEMY_RULES_V73 ||
            c->enemyRulesVersion == NEW_GAME_HYBRID_ENEMY_RULES_V74 ||
            c->enemyRulesVersion == NEW_GAME_HYBRID_ENEMY_RULES_V75 ||
            c->enemyRulesVersion == NEW_GAME_HYBRID_ENEMY_RULES_V76 ||
            c->enemyRulesVersion == NEW_GAME_HYBRID_ENEMY_RULES_V77 ||
            c->enemyRulesVersion == NEW_GAME_HYBRID_ENEMY_RULES_V78 ||
            c->enemyRulesVersion == NEW_GAME_HYBRID_ENEMY_RULES_V79 ||
            c->enemyRulesVersion == NEW_GAME_HYBRID_ENEMY_RULES_V80 ||
            c->enemyRulesVersion == NEW_GAME_HYBRID_ENEMY_RULES_V81 ||
            c->enemyRulesVersion == NEW_GAME_HYBRID_ENEMY_RULES_V82 ||
            c->enemyRulesVersion == NEW_GAME_HYBRID_ENEMY_RULES_V83 ||
            c->enemyRulesVersion == NEW_GAME_HYBRID_ENEMY_RULES_V84 ||
            c->enemyRulesVersion == NEW_GAME_HYBRID_ENEMY_RULES_V85 ||
            c->enemyRulesVersion == NEW_GAME_HYBRID_ENEMY_RULES_V86 ||
            c->enemyRulesVersion == NEW_GAME_HYBRID_ENEMY_RULES_V87 ||
            c->enemyRulesVersion == NEW_GAME_HYBRID_ENEMY_RULES_V88 ||
            c->enemyRulesVersion == NEW_GAME_HYBRID_ENEMY_RULES_V89 ||
            c->enemyRulesVersion == NEW_GAME_HYBRID_ENEMY_RULES_V90));
}

extern "C" const char* NewGameConfig_ValidateForSave(const SaveContext* snapshot) {
    if (!snapshot) return "Missing save snapshot.";
    if (const char* reason = NewGameConfig_Validate(&snapshot->ship.newGameConfig, snapshot->ship.quest.id))
        return reason;
    if (snapshot->ship.newGameConfig.policy != NEW_GAME_CONFIG_LOCKED) return nullptr;
    const auto& ship = snapshot->ship;
    if (NewGameConfig_GregforceEnabled(&ship.newGameConfig) &&
        (ship.localWorldShuffle.masterQuest != (ship.newGameConfig.dungeonLayout == NEW_GAME_DUNGEON_MASTER_QUEST) ||
         ship.gregLocationsInitialized != 1 || ship.gregForestLocation > 3 || ship.gregFireLocation > 3 ||
         ship.gregWaterLocation > 3 || ship.gregIntroductionCompleted > 1 || ship.gregHintIntroSeen > 1 ||
         ship.gregFragmentsUnlocked > 1 || ship.gregFragmentFlags > 7 ||
         (ship.gregAcknowledgedFragments & ~ship.gregFragmentFlags)))
        return "Invalid Gregforce snapshot.";
    if (snapshot->ship.localDungeonShuffle.state != LOCAL_DUNGEON_SHUFFLE_OFF ||
        snapshot->ship.localDungeonShuffle.chestCount != 0)
        return "Locked configuration conflicts with dungeon shuffle data.";
    if (snapshot->ship.quest.id == QUEST_LOCAL_WORLD_SHUFFLE &&
        snapshot->ship.newGameConfig.itemShuffle == NEW_GAME_CONFIG_LOCAL) {
        // Both generation rules use the same v4 payload, including NPC prizes.
        if (snapshot->ship.localWorldShuffle.npcPrizesEnabled != 1 ||
            !LocalWorldShuffle_ValidateData(&snapshot->ship.localWorldShuffle,
                                            NewGameConfig_LocalWorldRules(&snapshot->ship.newGameConfig), &snapshot->ship.newGameConfig))
            return "Locked Local configuration requires a valid READY v4 Local World table.";
    } else if (snapshot->ship.localWorldShuffle.state != LOCAL_WORLD_SHUFFLE_OFF ||
               snapshot->ship.localWorldShuffle.placementCount != 0) {
        return "Item Off conflicts with Local World data.";
    }
    if (snapshot->ship.quest.id == QUEST_LOCAL_WORLD_SHUFFLE &&
        snapshot->ship.newGameConfig.itemShuffle == NEW_GAME_CONFIG_OFF &&
        (snapshot->ship.localWorldShuffle.masterQuest > 1 ||
         (snapshot->ship.localWorldShuffle.masterQuest && !NewGameConfig_UsesEnemyOnlyBaseLayout(&snapshot->ship.newGameConfig)))) {
        return "The locked enemy-only rules do not support the saved layout.";
    }
    if (NewGameConfig_IsSkulltulaOnly(&snapshot->ship.newGameConfig) &&
        snapshot->ship.localWorldShuffle.masterQuest != snapshot->ship.newGameConfig.skulltulaMasterQuest)
        return "Skulltula-only layout conflicts with frozen configuration.";
    if (NewGameConfig_IsWorldOnly(&snapshot->ship.newGameConfig) &&
        snapshot->ship.localWorldShuffle.masterQuest != snapshot->ship.newGameConfig.worldMasterQuest)
        return "World-only layout conflicts with frozen configuration.";
    return nullptr;
}

extern "C" s32 NewGameConfig_BankHyliaEnabled(void) {
    const auto& config = gSaveContext.ship.newGameConfig;
    const u8 quest = gSaveContext.ship.quest.id;
    // Validate the tuple only; load/save validation checks the placement payload.
    if (NewGameConfig_Validate(&config, quest)) return false;
    return quest == QUEST_LOCAL_WORLD_SHUFFLE && config.policy == NEW_GAME_CONFIG_LOCKED &&
           config.bankHylia == NEW_GAME_CONFIG_ON;
}

extern "C" u16 NewGameConfig_LocalWorldRules(const NewGameConfigSaveData* config) {
    return config->policy == NEW_GAME_CONFIG_LOCKED ? config->itemRulesVersion : NEW_GAME_LOCAL_WORLD_RULES_V1;
}

extern "C" s32 NewGameConfig_CustomShopItemsEnabled(const char* legacyCVar) {
    if (!IS_LOCAL_WORLD_SHUFFLE) return false;
    const auto& config = gSaveContext.ship.newGameConfig;
    const u16 rules = NewGameConfig_LocalWorldRules(&config);
    if (config.sectionVersion >= NEW_GAME_CONFIG_VERSION_V2 || rules >= NEW_GAME_LOCAL_WORLD_RULES_V3) {
        return !NewGameConfig_Validate(&config, QUEST_LOCAL_WORLD_SHUFFLE) &&
               rules >= NEW_GAME_LOCAL_WORLD_RULES_V3 && config.customShopItems == NEW_GAME_CONFIG_ON;
    }
    return (rules == NEW_GAME_LOCAL_WORLD_RULES_V1 || rules == NEW_GAME_LOCAL_WORLD_RULES_V2) &&
           CVarGetInteger(legacyCVar, 0);
}

extern "C" s32 NewGameConfig_EnemyRandomizerEnabled(const NewGameConfigSaveData* c, s32 legacyEnabled) {
    return c && c->policy == NEW_GAME_CONFIG_LEGACY && legacyEnabled;
}
