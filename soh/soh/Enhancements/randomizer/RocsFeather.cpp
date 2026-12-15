#include "soh/Enhancements/NewGameConfig.h"
#include <libultraship/bridge/consolevariablebridge.h>
#include "soh/Enhancements/game-interactor/GameInteractor.h"
#include "soh/ShipInit.hpp"
#include "soh/Enhancements/randomizer/RocsFeatherCycle.h"
#include "soh/Enhancements/randomizer/BombchuBag.h"
#include "soh/Enhancements/randomizer/TycoonWallet.h"
#include "soh/Enhancements/randomizer/SkeletonKeyShop.h"
#include "soh/Enhancements/randomizer/FishingPoleShop.h"
#include "soh/Enhancements/randomizer/GoronKeyRingsShop.h"
#include "soh/Enhancements/randomizer/dungeon.h"
#include "soh/Enhancements/randomizer/LocalWorldWalletRules.h"
#include "soh/Enhancements/randomizer/ForestSwordQuest.h"
#include "soh/Enhancements/custom-message/CustomMessageManager.h"
#include "ShopDialogue.inc"

extern "C" {
#include <soh_assets.h>
#include <z64.h>
#include "functions.h"
#include "variables.h"
#include "macros.h"
extern PlayState* gPlayState;
// OTRGlobals.h exposes this declaration only to C translation units.
GetItemEntry ItemTable_RetrieveEntry(s16 modIndex, s16 getItemID);
}

#define MAX_ROCS_USES 1

static uint8_t rocsUseCount = 0;
static uint8_t groundTimer = 0;
static f32 effectsScale = 1.0f;

// Goron shop key rings use save progression to determine stock.
struct GoronShopRing {
    s16 randomizerGet;
    RandomizerInf ownershipFlag;
    s16 scene;
    u8 vanillaKeys;
    u8 mqKeys;
    s16 medallion;
    const char* name;
};
static const GoronShopRing goronShopRings[GORON_KEY_RING_SHOP_COUNT] = {
    { RG_FOREST_TEMPLE_KEY_RING, RAND_INF_OBTAINED_SHOP_FOREST_TEMPLE_KEY_RING, SCENE_FOREST_TEMPLE, 5, 6, QUEST_MEDALLION_FOREST, "Forest Temple" },
    { RG_FIRE_TEMPLE_KEY_RING, RAND_INF_OBTAINED_SHOP_FIRE_TEMPLE_KEY_RING, SCENE_FIRE_TEMPLE, 8, 5, QUEST_MEDALLION_FIRE, "Fire Temple" },
    { RG_WATER_TEMPLE_KEY_RING, RAND_INF_OBTAINED_SHOP_WATER_TEMPLE_KEY_RING, SCENE_WATER_TEMPLE, 6, 2, QUEST_MEDALLION_WATER, "Water Temple" },
    { RG_SPIRIT_TEMPLE_KEY_RING, RAND_INF_OBTAINED_SHOP_SPIRIT_TEMPLE_KEY_RING, SCENE_SPIRIT_TEMPLE, 5, 7, QUEST_MEDALLION_SPIRIT, "Spirit Temple" },
    { RG_SHADOW_TEMPLE_KEY_RING, RAND_INF_OBTAINED_SHOP_SHADOW_TEMPLE_KEY_RING, SCENE_SHADOW_TEMPLE, 5, 6, QUEST_MEDALLION_SHADOW, "Shadow Temple" },
    { RG_BOTTOM_OF_THE_WELL_KEY_RING, RAND_INF_OBTAINED_SHOP_BOTTOM_OF_THE_WELL_KEY_RING, SCENE_BOTTOM_OF_THE_WELL, 3, 2, -1, "Bottom of the Well" },
    { RG_GERUDO_TRAINING_GROUND_KEY_RING, RAND_INF_OBTAINED_SHOP_GERUDO_TRAINING_GROUND_KEY_RING, SCENE_GERUDO_TRAINING_GROUND, 9, 3, -1, "Gerudo Training Ground" },
    { RG_GERUDO_FORTRESS_KEY_RING, RAND_INF_OBTAINED_SHOP_GERUDO_FORTRESS_KEY_RING, SCENE_THIEVES_HIDEOUT, 4, 4, -1, "Gerudo Fortress" },
    { RG_GANONS_CASTLE_KEY_RING, RAND_INF_OBTAINED_SHOP_GANONS_CASTLE_KEY_RING, SCENE_INSIDE_GANONS_CASTLE, 2, 3, -1, "Ganon's Castle" },
};

extern "C" s32 GoronKeyRingsShop_GetIndex(s16 shopItemId) {
    s32 index = shopItemId - GORON_KEY_RING_SHOP_FIRST_ID;
    return index >= 0 && index < GORON_KEY_RING_SHOP_COUNT ? index : -1;
}

extern "C" s16 GoronKeyRingsShop_GetRandomizerGet(s16 shopItemId) {
    s32 index = GoronKeyRingsShop_GetIndex(shopItemId);
    return index >= 0 ? goronShopRings[index].randomizerGet : RG_NONE;
}

static bool GoronKeyRingsShop_HasMedallion(s16 medallion) {
    return medallion >= 0 && CHECK_QUEST_ITEM(medallion);
}

static s32 GoronKeyRingsShop_GetPrimary(void) {
    s32 primary = 0;
    if (CHECK_QUEST_ITEM(QUEST_MEDALLION_FOREST) && CHECK_QUEST_ITEM(QUEST_MEDALLION_FIRE) &&
        CHECK_QUEST_ITEM(QUEST_MEDALLION_WATER) && CHECK_QUEST_ITEM(QUEST_MEDALLION_SPIRIT) &&
        CHECK_QUEST_ITEM(QUEST_MEDALLION_SHADOW) && CHECK_QUEST_ITEM(QUEST_MEDALLION_LIGHT)) {
        primary = 8;
    } else if (CHECK_QUEST_ITEM(QUEST_MEDALLION_SHADOW)) {
        primary = 3;
    } else if (CHECK_QUEST_ITEM(QUEST_MEDALLION_WATER)) {
        primary = 4;
    } else if (CHECK_QUEST_ITEM(QUEST_MEDALLION_FIRE)) {
        primary = 2;
    } else if (CHECK_QUEST_ITEM(QUEST_MEDALLION_FOREST)) {
        primary = 1;
    }
    return primary;
}

static bool GoronKeyRingsShop_IsSecondary(s32 index) {
    return index >= 5 && index <= 7;
}

extern "C" s16 GoronKeyRingsShop_GetStock(void) {
    // The Light Medallion also keeps the shop unlocked after returning to childhood.
    if (IS_RANDO || (!LINK_IS_ADULT && !CHECK_QUEST_ITEM(QUEST_MEDALLION_LIGHT))) {
        return -1;
    }
    const s32 primary = GoronKeyRingsShop_GetPrimary();
    const GoronShopRing& ring = goronShopRings[primary];
    if (!Flags_GetRandomizerInf(ring.ownershipFlag) && !GoronKeyRingsShop_HasMedallion(ring.medallion)) {
        return GORON_KEY_RING_SHOP_FIRST_ID + primary;
    }
    if (!Flags_GetRandomizerInf(ring.ownershipFlag) || (gSaveContext.ship.goronSecondaryStages & (1U << primary))) {
        return -1;
    }
    // Fallback order: Well, Fortress, Training Ground. Purchased rings never return.
    const s32 fallback[] = { 5, 7, 6 };
    for (s32 index : fallback) {
        if (!Flags_GetRandomizerInf(goronShopRings[index].ownershipFlag)) {
            return GORON_KEY_RING_SHOP_FIRST_ID + index;
        }
    }
    return -1;
}

extern "C" GetItemEntry GoronKeyRingsShop_GetItemEntry(s16 shopItemId) {
    s32 index = GoronKeyRingsShop_GetIndex(shopItemId);
    GetItemEntry entry = ItemTable_RetrieveEntry(MOD_RANDOMIZER, index >= 0 ? goronShopRings[index].randomizerGet : RG_NONE);
    if (index >= 0) {
        entry.getItemId = goronShopRings[index].randomizerGet;
        entry.textId = TEXT_GORON_KEY_RING_PICKUP_BASE + index;
    }
    return entry;
}

extern "C" s32 GoronKeyRingsShop_IsPickup(GetItemEntry entry) {
    s32 index = entry.textId - TEXT_GORON_KEY_RING_PICKUP_BASE;
    return index >= 0 && index < GORON_KEY_RING_SHOP_COUNT &&
           entry.getItemId == goronShopRings[index].randomizerGet;
}

extern "C" void GoronKeyRingsShop_Give(s16 randomizerGet) {
    if (IS_RANDO) {
        return;
    }
    for (s32 index = 0; index < GORON_KEY_RING_SHOP_COUNT; ++index) {
        const GoronShopRing& ring = goronShopRings[index];
        if (ring.randomizerGet == randomizerGet) {
            if (Flags_GetRandomizerInf(ring.ownershipFlag)) {
                return;
            }
            const bool localMasterQuest = IS_LOCAL_WORLD_SHUFFLE &&
                NewGameConfig_LocalWorldRules(&gSaveContext.ship.newGameConfig) >= NEW_GAME_LOCAL_WORLD_RULES_V6 &&
                gSaveContext.ship.localWorldShuffle.masterQuest;
            const bool mixed = IS_LOCAL_WORLD_SHUFFLE && NewGameConfig_HasMixedLayout(&gSaveContext.ship.newGameConfig);
            const s32 count = mixed ? Rando::GetSceneSmallKeyMax(static_cast<SceneID>(ring.scene))
                                    : (IS_MASTER_QUEST || localMasterQuest ? ring.mqKeys : ring.vanillaKeys);
            // Never reduce existing keys or recorded totals; a ring supplies one full set.
            if (gSaveContext.inventory.dungeonKeys[ring.scene] < count) {
                gSaveContext.inventory.dungeonKeys[ring.scene] = count;
            }
            if (gSaveContext.ship.stats.dungeonKeys[ring.scene] < count) {
                gSaveContext.ship.stats.dungeonKeys[ring.scene] = count;
            }
            if (GoronKeyRingsShop_IsSecondary(index)) {
                gSaveContext.ship.goronSecondaryStages |= 1U << GoronKeyRingsShop_GetPrimary();
            }
            Flags_SetRandomizerInf(ring.ownershipFlag);
            return;
        }
    }
}

extern "C" void GoronKeyRingsShop_ImportLegacy(void) {
    if (IS_RANDO || IS_BOSS_RUSH) {
        return;
    }
    const s32 primary = GoronKeyRingsShop_GetPrimary();
    if (Flags_GetRandomizerInf(goronShopRings[primary].ownershipFlag)) {
        // Old saves have no purchase timestamp. Conservatively close this stage if any secondary was bought.
        for (s32 index = 5; index <= 7; ++index) {
            if (Flags_GetRandomizerInf(goronShopRings[index].ownershipFlag)) {
                gSaveContext.ship.goronSecondaryStages |= 1U << primary;
                break;
            }
        }
    }
    // Debug and maxed initializers populate even the child dungeons that have no native Small Keys.
    const bool syntheticInventory = gSaveContext.inventory.dungeonKeys[SCENE_DEKU_TREE] > 0 ||
                                    gSaveContext.inventory.dungeonKeys[SCENE_DODONGOS_CAVERN] > 0 ||
                                    gSaveContext.inventory.dungeonKeys[SCENE_JABU_JABU] > 0;
    if (!syntheticInventory) {
        for (const GoronShopRing& ring : goronShopRings) {
            const s8 carried = gSaveContext.inventory.dungeonKeys[ring.scene];
            if (carried > 0 && !Flags_GetRandomizerInf(ring.ownershipFlag)) {
                gSaveContext.ship.collectedSmallKeys[ring.scene] = carried;
            }
        }
    }
}

extern "C" s32 GoronKeyRingsShop_UnlocksSmallKeyDoor(PlayState* play) {
    if (!play || IS_RANDO || IS_BOSS_RUSH || play->sceneNum != gSaveContext.mapIndex) {
        return false;
    }
    for (const GoronShopRing& ring : goronShopRings) {
        if (play->sceneNum == ring.scene) {
            return Flags_GetRandomizerInf(ring.ownershipFlag);
        }
    }
    return false;
}

extern "C" void GoronKeyRingsShop_RecordCollectedKey(s32 dungeon) {
    if (IS_RANDO || IS_BOSS_RUSH) {
        return;
    }
    for (const GoronShopRing& ring : goronShopRings) {
        if (ring.scene == dungeon) {
            auto& collected = gSaveContext.ship.collectedSmallKeys[dungeon];
            if (collected < gSaveContext.inventory.dungeonKeys[dungeon]) {
                ++collected;
            }
            return;
        }
    }
}

extern "C" void GoronKeyRingsShop_RecordSpentKey(s32 dungeon) {
    if (!IS_RANDO && !IS_BOSS_RUSH && dungeon >= 0 &&
        dungeon < ARRAY_COUNT(gSaveContext.ship.collectedSmallKeys) && gSaveContext.ship.collectedSmallKeys[dungeon]) {
        --gSaveContext.ship.collectedSmallKeys[dungeon];
    }
}

extern "C" s32 GoronSpareKeys_IsEnabled(PlayState* play) {
    return play && play->sceneNum == SCENE_GORON_SHOP && !IS_RANDO && !IS_BOSS_RUSH &&
           (((LINK_IS_ADULT || CHECK_QUEST_ITEM(QUEST_MEDALLION_LIGHT)) &&
             NewGameConfig_CustomShopItemsEnabled(CVAR_ENHANCEMENT("KeyRingsInGoronShop"))) ||
            NewGameConfig_CustomShopItemsEnabled(CVAR_ENHANCEMENT("SkeletonKeyInKakarikoBazaar")));
}

static s32 GoronSpareKeys_CountForRing(const GoronShopRing& ring) {
    // Gerudo Fortress's dedicated door actor never checks the Skeleton Key.
    const bool skeletonKeyCovers = ring.scene != SCENE_THIEVES_HIDEOUT && SkeletonKeyShop_UnlocksDoors(gPlayState);
    const s8 carried = gSaveContext.inventory.dungeonKeys[ring.scene];
    if (carried <= 0 || (!skeletonKeyCovers && !Flags_GetRandomizerInf(ring.ownershipFlag))) {
        return 0;
    }
    return std::min<s32>(carried, gSaveContext.ship.collectedSmallKeys[ring.scene]);
}

extern "C" s32 GoronSpareKeys_Count(void) {
    if (!GoronSpareKeys_IsEnabled(gPlayState)) {
        return 0;
    }
    s32 total = 0;
    for (const GoronShopRing& ring : goronShopRings) {
        total += GoronSpareKeys_CountForRing(ring);
    }
    return total;
}

static constexpr s32 SPARE_SMALL_KEY_PRICE = 10;

extern "C" s32 GoronSpareKeys_TrySell(PlayState* play, s32 expectedCount) {
    if (play != gPlayState || !GoronSpareKeys_IsEnabled(play)) {
        return 0;
    }
    const s32 count = GoronSpareKeys_Count();
    if (count <= 0 || count != expectedCount) {
        return 0;
    }
    const s32 payment = count * SPARE_SMALL_KEY_PRICE;
    if (gSaveContext.rupeeAccumulator != 0 || gSaveContext.ship.pendingSale != ITEM_NONE ||
        (ForestSwordQuest_RequiresWallet() && !ForestSwordQuest_HasWallet()) ||
        payment > CUR_CAPACITY(UPG_WALLET) - gSaveContext.rupees) {
        return -1;
    }
    // SaveManager snapshots the complete context on the game thread. Settle both sides here.
    for (const GoronShopRing& ring : goronShopRings) {
        const s32 sold = GoronSpareKeys_CountForRing(ring);
        gSaveContext.inventory.dungeonKeys[ring.scene] -= sold;
        gSaveContext.ship.collectedSmallKeys[ring.scene] -= sold;
    }
    gSaveContext.rupees += payment;
    return count;
}

extern "C" GetItemEntry FishingPoleShop_GetItemEntry(void) {
    GetItemEntry entry = ItemTable_RetrieveEntry(MOD_RANDOMIZER, RG_FISHING_POLE);
    entry.getItemId = RG_FISHING_POLE;
    entry.textId = TEXT_FISHING_POLE_SHOP_PICKUP;
    return entry;
}

extern "C" s32 FishingPoleShop_IsRequired(void) {
    return !IS_RANDO && NewGameConfig_CustomShopItemsEnabled(CVAR_ENHANCEMENT("FishingPoleInZoraShop"));
}

extern "C" s32 FishingPoleShop_IsBlocked(void) {
    return FishingPoleShop_IsRequired() && !Flags_GetRandomizerInf(RAND_INF_FISHING_POLE_FOUND);
}

extern "C" GetItemEntry SkeletonKeyShop_GetItemEntry(void) {
    GetItemEntry entry = ItemTable_RetrieveEntry(MOD_RANDOMIZER, RG_SKELETON_KEY);
    // The native item definition uses a Stone of Agony get-item ID for its model.
    // Give it a distinct ID/text pair so normal saves take our ownership path.
    entry.getItemId = RG_SKELETON_KEY;
    entry.textId = TEXT_SKELETON_KEY_SHOP_PICKUP;
    return entry;
}

extern "C" s32 SkeletonKeyShop_UnlocksDoors(PlayState* play) {
    // The shop toggle controls availability; a purchased key stays useful.
    // Treasure Chest Game keys retain their normal minigame rules.
    return play != nullptr && !IS_RANDO && play->sceneNum != SCENE_TREASURE_BOX_SHOP &&
           Flags_GetRandomizerInf(RAND_INF_OBTAINED_SHOP_SKELETON_KEY);
}

// Normal saves use permanent bag flags; seed saves keep their existing logic.
extern "C" s32 BombchuBag_IsEnabled(void) {
    return !IS_RANDO && NewGameConfig_CustomShopItemsEnabled(CVAR_ENHANCEMENT("RequireBombchuBag"));
}

extern "C" s32 BombchuBag_HasBag(void) {
    return Flags_GetRandomizerInf(RAND_INF_OBTAINED_SHOP_BOMBCHU_BAG) ||
           Flags_GetRandomizerInf(RAND_INF_OBTAINED_SKULLTULA_BOMBCHU_BAG_30) ||
           Flags_GetRandomizerInf(RAND_INF_OBTAINED_SKULLTULA_BOMBCHU_BAG_40);
}

extern "C" s32 BombchuBag_CanAcquireAmmo(s16 item) {
    return (item != ITEM_BOMBCHU && item != ITEM_BOMBCHUS_5 && item != ITEM_BOMBCHUS_20) ||
           !BombchuBag_IsEnabled() || BombchuBag_HasBag();
}

extern "C" s32 BombchuBag_CanAcquireEntry(GetItemEntry entry) {
    return entry.modIndex != MOD_NONE || BombchuBag_CanAcquireAmmo(entry.itemId);
}

extern "C" s32 BombchuBag_GetCapacity(void) {
    if (!BombchuBag_IsEnabled()) {
        return 50;
    }
    if (Flags_GetRandomizerInf(RAND_INF_OBTAINED_SKULLTULA_BOMBCHU_BAG_40)) {
        return 40;
    }
    if (Flags_GetRandomizerInf(RAND_INF_OBTAINED_SKULLTULA_BOMBCHU_BAG_30)) {
        return 30;
    }
    return 20;
}

extern "C" s32 BombchuBag_IsPickup(GetItemEntry entry) {
    return entry.modIndex == MOD_RANDOMIZER && entry.getItemId == RG_PROGRESSIVE_BOMBCHU_BAG &&
           (entry.textId == TEXT_BOMBCHU_BAG_SHOP_PICKUP ||
            entry.textId == TEXT_BOMBCHU_BAG_30_PICKUP || entry.textId == TEXT_BOMBCHU_BAG_40_PICKUP);
}

extern "C" void BombchuBag_Give(u16 textId) {
    if (IS_RANDO) {
        return;
    }
    if (textId == TEXT_BOMBCHU_BAG_SHOP_PICKUP) {
        Flags_SetRandomizerInf(RAND_INF_OBTAINED_SHOP_BOMBCHU_BAG);
    } else if (textId == TEXT_BOMBCHU_BAG_30_PICKUP) {
        Flags_SetRandomizerInf(RAND_INF_OBTAINED_SKULLTULA_BOMBCHU_BAG_30);
    } else if (textId == TEXT_BOMBCHU_BAG_40_PICKUP) {
        Flags_SetRandomizerInf(RAND_INF_OBTAINED_SKULLTULA_BOMBCHU_BAG_40);
    } else {
        return;
    }
    // The shop bag preserves existing ammo (up to its capacity). Upgrades refill it.
    // A reward also supplies a usable bag if the player never purchased the base bag.
    if (textId != TEXT_BOMBCHU_BAG_SHOP_PICKUP) {
        INV_CONTENT(ITEM_BOMBCHU) = ITEM_BOMBCHU;
        AMMO(ITEM_BOMBCHU) = BombchuBag_GetCapacity();
    } else if (BombchuBag_IsEnabled() && AMMO(ITEM_BOMBCHU) > BombchuBag_GetCapacity()) {
        AMMO(ITEM_BOMBCHU) = BombchuBag_GetCapacity();
    }
}

extern "C" s32 BombchuBag_IsSkulltulaRewardClaimed(s16 actorParams) {
    if (actorParams == 4) {
        return Flags_GetRandomizerInf(RAND_INF_OBTAINED_SKULLTULA_BOMBCHU_BAG_30);
    }
    if (actorParams == 0) {
        return Flags_GetRandomizerInf(RAND_INF_OBTAINED_SKULLTULA_BOMBCHU_BAG_40);
    }
    return false;
}

extern "C" GetItemEntry BombchuBag_GetSkulltulaReward(s16 actorParams) {
    GetItemEntry entry = ItemTable_RetrieveEntry(MOD_RANDOMIZER, RG_PROGRESSIVE_BOMBCHU_BAG);
    entry.getItemId = RG_PROGRESSIVE_BOMBCHU_BAG;
    entry.textId = actorParams == 0 ? TEXT_BOMBCHU_BAG_40_PICKUP : TEXT_BOMBCHU_BAG_30_PICKUP;
    return entry;
}

void RegisterRocsFeather() {
    // Always register hooks - they only activate when ITEM_ROCS_FEATHER is actually used
    // Rando-specific logic (item pool, accessibility, etc.) is handled elsewhere
    bool shouldRegister = true;

    COND_VB_SHOULD(VB_CHECK_BOMBCHU_CAPACITY, shouldRegister, {
        if (BombchuBag_IsEnabled()) {
            *should = false;
            if (AMMO(ITEM_BOMBCHU) > BombchuBag_GetCapacity()) {
                AMMO(ITEM_BOMBCHU) = BombchuBag_GetCapacity();
            } else if (AMMO(ITEM_BOMBCHU) < 0) {
                AMMO(ITEM_BOMBCHU) = 0;
            }
        }
    });
    COND_VB_SHOULD(VB_COLOR_AMMO_GREEN, shouldRegister, {
        int16_t item = va_arg(args, int);
        if (BombchuBag_IsEnabled() && item == ITEM_BOMBCHU &&
            AMMO(ITEM_BOMBCHU) == BombchuBag_GetCapacity()) {
            *should = true;
        }
    });

    // These IDs are used only by the enhancement's shop item, including its pickup message.
    COND_HOOK(OnOpenText, shouldRegister, [](u16* textId, bool* loadFromMessageTable) {
        std::string text;
        s32 ringIndex = *textId - TEXT_GORON_KEY_RING_DESC_BASE;
        if (ringIndex >= 0 && ringIndex < GORON_KEY_RING_SHOP_COUNT) {
            text = ShopDialogue::Description(std::string(goronShopRings[ringIndex].name) + " Key Ring&200 Rupees",
                                            "&All small keys for this area.&One per customer.");
        } else if ((ringIndex = *textId - TEXT_GORON_KEY_RING_PROMPT_BASE) >= 0 && ringIndex < GORON_KEY_RING_SHOP_COUNT) {
            text = ShopDialogue::Purchase(std::string(goronShopRings[ringIndex].name) + " Key Ring", "%r200 Rupees%w");
        } else if ((ringIndex = *textId - TEXT_GORON_KEY_RING_PICKUP_BASE) >= 0 && ringIndex < GORON_KEY_RING_SHOP_COUNT) {
            text = std::string("You got the ") + goronShopRings[ringIndex].name + "&Key Ring!&You received a full set&of its small keys.";
        } else switch (*textId) {
            case TEXT_GORON_SPARE_MENU:
            case TEXT_GORON_SPARE_MENU_DISABLED:
                text = "How can I help?&\x1C%gTalk to owner&Quit&";
                if (*textId == TEXT_GORON_SPARE_MENU_DISABLED) {
                    text += CustomMessage::COLOR("\x48");
                }
                text += "Sell Spare Keys%w";
                break;
            case TEXT_GORON_SPARE_CONFIRM: {
                const s32 count = GoronSpareKeys_Count();
                text = "Sell all " + std::to_string(count) + " spare keys?&I'll pay " +
                       std::to_string(count * SPARE_SMALL_KEY_PRICE) + " Rupees.&\x1B%gYes&No%w";
                break;
            }
            case TEXT_GORON_SPARE_WALLET_FULL:
                text = "Make room in your wallet&for the full payment,&then come back.\x0B";
                break;
            case TEXT_GORON_SPARE_SOLD:
                text = "Thanks for the spare keys!\x0B";
                break;
            case TEXT_ROCS_FEATHER_SHOP_DESC:
                text = ShopDialogue::Description("Roc's Feather  99 Rupees",
                                                "&Equip this feather to jump.&Usable by Child and Adult Link.&One per customer.");
                break;
            case TEXT_ROCS_FEATHER_SHOP_PROMPT:
                text = ShopDialogue::Purchase("Roc's Feather  99 Rupees", "Buy this feather?");
                break;
            case TEXT_ROCS_FEATHER_SHOP_PICKUP:
                text = "You got Roc's Feather!&Equip it to an item button&and press it to jump.&It works for both ages.";
                break;
            case TEXT_BOMBCHU_BAG_SHOP_DESC:
                text = ShopDialogue::Description("Bombchu Bag  200 Rupees",
                                                "&Holds up to 20 Bombchus.&Bombchus are sold separately.&One per customer.");
                break;
            case TEXT_BOMBCHU_BAG_SHOP_PROMPT:
                text = ShopDialogue::Purchase("Bombchu Bag  200 Rupees", "Buy this bag?");
                break;
            case TEXT_BOMBCHU_BAG_SHOP_PICKUP:
                text = "You got a Bombchu Bag!&You can now carry and use&up to 20 Bombchus!";
                break;
            case TEXT_BOMBCHU_BAG_30_PICKUP:
                text = "You got a Big Bombchu Bag!&You can carry up to 30!&Your bag has been filled.";
                break;
            case TEXT_BOMBCHU_BAG_40_PICKUP:
                text = "You got the Biggest&Bombchu Bag! You can&carry up to 40!&Your bag has been filled.";
                break;
            case TEXT_BOMBCHU_BAG_40_TOKEN_OFFER:
                text = "You destroyed 40 Gold&Skulltulas! Please accept&this Big Bombchu Bag&as our thanks!";
                text += "\x0B";
                break;
            case TEXT_BOMBCHU_BAG_100_TOKEN_OFFER:
                text = "You destroyed all 100 Gold&Skulltulas! Please accept&the Biggest Bombchu Bag&as our thanks!";
                text += "\x0B";
                break;
            case TEXT_BOMBCHU_BAG_REWARD_THANKS:
                text = "Thank you for breaking&our curse! We hope the&Bombchu Bag serves you well.";
                break;
            case TEXT_TYCOON_WALLET_SHOP_DESC:
                text = ShopDialogue::Description("Tycoon Wallet  500 Rupees",
                                                "&Holds up to 999 Rupees.&Requires the Giant's Wallet.&One per customer.");
                break;
            case TEXT_TYCOON_WALLET_SHOP_PROMPT:
                text = ShopDialogue::Purchase("Tycoon Wallet  500 Rupees", "Buy this wallet?");
                break;
            case TEXT_TYCOON_WALLET_SHOP_PICKUP:
                text = "You got a Tycoon Wallet!&You can now carry&up to 999 Rupees!";
                break;
            case TEXT_FISHING_POLE_SHOP_DESC:
                text = ShopDialogue::Description("Fishing Pole  200 Rupees",
                                                "&Bring your own pole to fish&at the Fishing Pond.&One per customer.");
                break;
            case TEXT_FISHING_POLE_SHOP_PROMPT:
                text = ShopDialogue::Purchase("Fishing Pole  200 Rupees", "Buy this pole?");
                break;
            case TEXT_FISHING_POLE_SHOP_PICKUP:
                text = "You got a Fishing Pole!&You can now fish at the&Fishing Pond with your own pole.&It works for both ages.";
                break;
            case TEXT_FISHING_POLE_OWNER_NO_POLE:
                text = "I'm out of fishing poles&to rent! Bring your own&if you want to fish here.";
                break;
            case TEXT_FISHING_POLE_OWNER_START:
                text = "Brought your own pole?&It's 20 Rupees to fish here.&Want to give it a try?&" +
                       CustomMessage::TWO_WAY_CHOICE() + "Yes&No";
                break;
            case TEXT_SKELETON_KEY_SHOP_DESC:
                text = ShopDialogue::Description("Skeleton Key  999 Rupees",
                                                "&Unlocks small-key doors.&Boss keys are still required.&One per customer.");
                break;
            case TEXT_SKELETON_KEY_SHOP_PROMPT:
                text = ShopDialogue::Purchase("Skeleton Key  999 Rupees", "Buy this key?");
                break;
            case TEXT_SKELETON_KEY_SHOP_PICKUP:
                text = "You got the Skeleton Key!&Small-key doors can now be&unlocked without using keys.&Boss keys are still required.";
                break;
            case TEXT_FOREST_CHILD_WALLET_PICKUP:
                text = "You found a Child's Wallet!&You can now carry&up to 99 Rupees!";
                break;
            default:
                return;
        }
        // Use the same English description as a fallback in the other supported languages.
        CustomMessage message(text, text, text);
        message.Format();
        message.LoadIntoFont();
        *loadFromMessageTable = false;
    });

    COND_HOOK(OnPlayerUpdate, shouldRegister, []() {
        Player* player = GET_PLAYER(gPlayState);
        // Covers first-time pickups and direct refill/cheat paths which bypass the capacity hook.
        // Bowling consumes its separate bombchuBowlingStatus counter, not carried ammo.
        if (BombchuBag_IsEnabled() && AMMO(ITEM_BOMBCHU) > BombchuBag_GetCapacity()) {
            AMMO(ITEM_BOMBCHU) = BombchuBag_GetCapacity();
        }

        // Reset Rocs count when touching the ground for 3+ frames
        if (player->actor.bgCheckFlags & 1) {
            if (groundTimer <= 3) {
                groundTimer++;
            }
        } else {
            groundTimer = 0;
        }

        if (groundTimer >= 3) {
            rocsUseCount = 0;
        }
    });

    COND_VB_SHOULD(VB_CHANGE_HELD_ITEM_AND_USE_ITEM, shouldRegister, {
        int32_t usedItem = va_arg(args, int32_t);

        // Roc's Feather behaviour
        if (usedItem == ITEM_ROCS_FEATHER) {
            *should = false;

            if (rocsUseCount < MAX_ROCS_USES) {
                rocsUseCount++;

                Player* player = GET_PLAYER(gPlayState);

                func_80838940(player, (LinkAnimationHeader*)&gPlayerAnim_link_rocs_feather_jump, 5.8f, gPlayState, 0);

                // Actionvar needed to prevent weird animation morph
                player->av2.actionVar2 = 1;

                // Move player forward on Roc's use
                player->linearVelocity = 5.0f;
                player->actor.world.rot.y = player->yaw = player->actor.shape.rot.y;

                if (gSaveContext.linkAge == LINK_AGE_CHILD) {
                    player->actor.velocity.y = 7.0f;
                    effectsScale = 1.0f;
                } else {
                    player->actor.velocity.y = 7.5f;
                    effectsScale = 1.5f;
                }

                Vec3f effectsPos = player->actor.home.pos;
                effectsPos.y += 3;

                EffectSsGRipple_Spawn(gPlayState, &effectsPos, static_cast<s16>(200 * effectsScale),
                                      static_cast<s16>(300 * effectsScale), 1);
                EffectSsGSplash_Spawn(gPlayState, &effectsPos, NULL, NULL, 0, static_cast<s16>(150 * effectsScale));

                // Remove hopping state when using Roc's after sidehop/backflip to allow grabbing ledges again
                player->stateFlags2 &= ~(PLAYER_STATE2_HOPPING);

                Player_PlaySfx(&player->actor, NA_SE_PL_SKIP);
            }
        }
    });

    COND_VB_SHOULD(VB_DRAW_CUSTOM_ITEM_NAME, shouldRegister, {
        u32 namedItem = va_arg(args, u32);
        if (namedItem == ITEM_ROCS_FEATHER) {
            *should = true;
            const char* textureName = gRocsFeatherItemNameENGTex;

            if (gSaveContext.language == LANGUAGE_GER) {
                textureName = gRocsFeatherItemNameGERTex;
            } else if (gSaveContext.language == LANGUAGE_FRA) {
                textureName = gRocsFeatherItemNameFRATex;
            }

            memcpy(gPlayState->pauseCtx.nameSegment, textureName, strlen(textureName) + 1);
        }
    });
}

static RegisterShipInitFunc registerRocsFeather(RegisterRocsFeather);
