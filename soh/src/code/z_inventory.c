#include "global.h"
#include "soh/Enhancements/game-interactor/GameInteractor_Hooks.h"
#include "textures/icon_item_static/icon_item_static.h"
#include "textures/icon_item_24_static/icon_item_24_static.h"
#include "textures/parameter_static/parameter_static.h"
#include <soh_assets.h>

// Bit Flag array in which gBitFlags[n] is literally (1 << n)
u32 gBitFlags[] = {
    (1 << 0),  (1 << 1),  (1 << 2),  (1 << 3),  (1 << 4),  (1 << 5),  (1 << 6),  (1 << 7),
    (1 << 8),  (1 << 9),  (1 << 10), (1 << 11), (1 << 12), (1 << 13), (1 << 14), (1 << 15),
    (1 << 16), (1 << 17), (1 << 18), (1 << 19), (1 << 20), (1 << 21), (1 << 22), (1 << 23),
    (1 << 24), (1 << 25), (1 << 26), (1 << 27), (1 << 28), (1 << 29), (1 << 30), (1 << 31),
};

u16 gEquipMasks[] = { 0x000F, 0x00F0, 0x0F00, 0xF000 };
u16 gEquipNegMasks[] = { 0xFFF0, 0xFF0F, 0xF0FF, 0x0FFF };
u32 gUpgradeMasks[] = {
    0x00000007, 0x00000038, 0x000001C0, 0x00000E00, 0x00003000, 0x0001C000, 0x000E0000, 0x00700000,
};
u32 gUpgradeNegMasks[] = {
    0xFFFFFFF8, 0xFFFFFFC7, 0xFFFFFE3F, 0xFFFFF1FF, 0xFFFFCFFF, 0xFFFE3FFF, 0xFFF1FFFF, 0xFF8FFFFF,
};
u8 gEquipShifts[] = { 0, 4, 8, 12 };
u8 gUpgradeShifts[] = { 0, 3, 6, 9, 12, 14, 17, 20 };

u16 gUpgradeCapacities[][4] = {
    { 0, 30, 40, 50 },     // Quivers
    { 0, 20, 30, 40 },     // Bomb Bags
    { 0, 0, 0, 0 },        // Unused (Scale)
    { 0, 0, 0, 0 },        // Unused (Strength)
    { 99, 200, 500, 999 }, // Wallets
    { 0, 30, 40, 50 },     // Deku Seed Bullet Bags
    { 0, 10, 20, 30 },     // Deku Stick Upgrades
    { 0, 20, 30, 40 },     // Deku Nut Upgrades
};

u32 gGsFlagsMasks[] = { 0x000000FF, 0x0000FF00, 0x00FF0000, 0xFF000000 };
u32 gGsFlagsShifts[] = { 0, 8, 16, 24 };

void* gItemIcons[] = {
    gItemIconDekuStickTex,
    gItemIconDekuNutTex,
    gItemIconBombTex,
    gItemIconBowTex,
    gItemIconArrowFireTex,
    gItemIconDinsFireTex,
    gItemIconSlingshotTex,
    gItemIconOcarinaFairyTex,
    gItemIconOcarinaOfTimeTex,
    gItemIconBombchuTex,
    gItemIconHookshotTex,
    gItemIconLongshotTex,
    gItemIconArrowIceTex,
    gItemIconFaroresWindTex,
    gItemIconBoomerangTex,
    gItemIconLensOfTruthTex,
    gItemIconMagicBeanTex,
    gItemIconHammerTex,
    gItemIconArrowLightTex,
    gItemIconNayrusLoveTex,
    gItemIconBottleEmptyTex,
    gItemIconBottlePotionRedTex,
    gItemIconBottlePotionGreenTex,
    gItemIconBottlePotionBlueTex,
    gItemIconBottleFairyTex,
    gItemIconBottleFishTex,
    gItemIconBottleMilkFullTex,
    gItemIconBottleRutosLetterTex,
    gItemIconBottleBlueFireTex,
    gItemIconBottleBugTex,
    gItemIconBottleBigPoeTex,
    gItemIconBottleMilkHalfTex,
    gItemIconBottlePoeTex,
    gItemIconWeirdEggTex,
    gItemIconChickenTex,
    gItemIconZeldasLetterTex,
    gItemIconMaskKeatonTex,
    gItemIconMaskSkullTex,
    gItemIconMaskSpookyTex,
    gItemIconMaskBunnyHoodTex,
    gItemIconMaskGoronTex,
    gItemIconMaskZoraTex,
    gItemIconMaskGerudoTex,
    gItemIconMaskTruthTex,
    gItemIconSoldOutTex,
    gItemIconPocketEggTex,
    gItemIconPocketCuccoTex,
    gItemIconCojiroTex,
    gItemIconOddMushroomTex,
    gItemIconOddPotionTex,
    gItemIconPoachersSawTex,
    gItemIconBrokenGoronsSwordTex,
    gItemIconPrescriptionTex,
    gItemIconEyeballFrogTex,
    gItemIconEyeDropsTex,
    gItemIconClaimCheckTex,
    gItemIconBowFireTex,
    gItemIconBowIceTex,
    gItemIconBowLightTex,
    gItemIconSwordKokiriTex,
    gItemIconSwordMasterTex,
    gItemIconSwordBiggoronTex,
    gItemIconShieldDekuTex,
    gItemIconShieldHylianTex,
    gItemIconShieldMirrorTex,
    gItemIconTunicKokiriTex,
    gItemIconTunicGoronTex,
    gItemIconTunicZoraTex,
    gItemIconBootsKokiriTex,
    gItemIconBootsIronTex,
    gItemIconBootsHoverTex,
    gItemIconBulletBag30Tex,
    gItemIconBulletBag40Tex,
    gItemIconBulletBag50Tex,
    gItemIconQuiver30Tex,
    gItemIconQuiver40Tex,
    gItemIconQuiver50Tex,
    gItemIconBombBag20Tex,
    gItemIconBombBag30Tex,
    gItemIconBombBag40Tex,
    gItemIconGoronsBraceletTex,
    gItemIconSilverGauntletsTex,
    gItemIconGoldenGauntletsTex,
    gItemIconScaleSilverTex,
    gItemIconScaleGoldenTex,
    gItemIconBrokenGiantsKnifeTex,
    gItemIconAdultsWalletTex,
    gItemIconGiantsWalletTex,
    gItemIconDekuSeedsTex,
    gItemIconFishingPoleTex,
    gSongNoteTex,
    gSongNoteTex,
    gSongNoteTex,
    gSongNoteTex,
    gSongNoteTex,
    gSongNoteTex,
    gSongNoteTex,
    gSongNoteTex,
    gSongNoteTex,
    gSongNoteTex,
    gSongNoteTex,
    gSongNoteTex,
    gQuestIconMedallionForestTex,
    gQuestIconMedallionFireTex,
    gQuestIconMedallionWaterTex,
    gQuestIconMedallionSpiritTex,
    gQuestIconMedallionShadowTex,
    gQuestIconMedallionLightTex,
    gQuestIconKokiriEmeraldTex,
    gQuestIconGoronRubyTex,
    gQuestIconZoraSapphireTex,
    gQuestIconStoneOfAgonyTex,
    gQuestIconGerudosCardTex,
    gQuestIconGoldSkulltulaTex,
    gQuestIconHeartContainerTex,
    gQuestIconHeartPieceTex,
    gQuestIconDungeonBossKeyTex,
    gQuestIconDungeonCompassTex,
    gQuestIconDungeonMapTex,
    gQuestIconSmallKeyTex,
    gQuestIconMagicJarSmallTex,
    gQuestIconMagicJarBigTex,
    gHeartPieceIcon1Tex,
    gHeartPieceIcon2Tex,
    gHeartPieceIcon3Tex,
    gOcarinaBtnIconCUpTex,
    gOcarinaBtnIconCDownTex,
    gOcarinaBtnIconCLeftTex,
    gOcarinaBtnIconCRightTex,
    gOcarinaBtnIconATex,
    // Push down array to reach newly added item IDs
    "",
    "",
    "",
    "",
    "",
    "",
    "",
    "",
    "",
    "",
    "",
    "",
    "",
    "",
    "",
    "",
    "",
    "",
    "",
    "",
    "",
    "",
    "",
    "",
    "",
    "",
    "", // ITEM_CUSTOM
    // Start custom items
    gRocsFeatherTex,
};

// Used to map item IDs to inventory slots
u8 gItemSlots[] = {
    SLOT_STICK,       SLOT_NUT,          SLOT_BOMB,        SLOT_BOW,         SLOT_ARROW_FIRE,  SLOT_DINS_FIRE,
    SLOT_SLINGSHOT,   SLOT_OCARINA,      SLOT_OCARINA,     SLOT_BOMBCHU,     SLOT_HOOKSHOT,    SLOT_HOOKSHOT,
    SLOT_ARROW_ICE,   SLOT_FARORES_WIND, SLOT_BOOMERANG,   SLOT_LENS,        SLOT_BEAN,        SLOT_HAMMER,
    SLOT_ARROW_LIGHT, SLOT_NAYRUS_LOVE,  SLOT_BOTTLE_1,    SLOT_BOTTLE_1,    SLOT_BOTTLE_1,    SLOT_BOTTLE_1,
    SLOT_BOTTLE_1,    SLOT_BOTTLE_1,     SLOT_BOTTLE_1,    SLOT_BOTTLE_1,    SLOT_BOTTLE_1,    SLOT_BOTTLE_1,
    SLOT_BOTTLE_1,    SLOT_BOTTLE_1,     SLOT_BOTTLE_1,    SLOT_TRADE_CHILD, SLOT_TRADE_CHILD, SLOT_TRADE_CHILD,
    SLOT_TRADE_CHILD, SLOT_TRADE_CHILD,  SLOT_TRADE_CHILD, SLOT_TRADE_CHILD, SLOT_TRADE_CHILD, SLOT_TRADE_CHILD,
    SLOT_TRADE_CHILD, SLOT_TRADE_CHILD,  SLOT_TRADE_CHILD, SLOT_TRADE_ADULT, SLOT_TRADE_ADULT, SLOT_TRADE_ADULT,
    SLOT_TRADE_ADULT, SLOT_TRADE_ADULT,  SLOT_TRADE_ADULT, SLOT_TRADE_ADULT, SLOT_TRADE_ADULT, SLOT_TRADE_ADULT,
    SLOT_TRADE_ADULT, SLOT_TRADE_ADULT,
};

s32 Inventory_EquipmentStacksEnabled(void) {
    return !IS_RANDO && !IS_BOSS_RUSH;
}

u16 Inventory_EquipmentStackMask(u8 item) {
    switch (item) {
        case ITEM_SHIELD_DEKU:
            return OWNED_EQUIP_FLAG(EQUIP_TYPE_SHIELD, EQUIP_INV_SHIELD_DEKU);
        case ITEM_SHIELD_HYLIAN:
            return OWNED_EQUIP_FLAG(EQUIP_TYPE_SHIELD, EQUIP_INV_SHIELD_HYLIAN);
        case ITEM_TUNIC_GORON:
            return OWNED_EQUIP_FLAG(EQUIP_TYPE_TUNIC, EQUIP_INV_TUNIC_GORON);
        case ITEM_TUNIC_ZORA:
            return OWNED_EQUIP_FLAG(EQUIP_TYPE_TUNIC, EQUIP_INV_TUNIC_ZORA);
        default:
            return 0;
    }
}

u16 Inventory_GetEquipmentCount(const SaveContext* save, u8 item) {
    const EquipmentCountsSaveData* counts = &save->ship.equipmentCounts;
    switch (item) {
        case ITEM_SHIELD_DEKU:
            return counts->dekuShield;
        case ITEM_SHIELD_HYLIAN:
            return counts->hylianShield;
        case ITEM_TUNIC_GORON:
            return counts->goronTunic;
        case ITEM_TUNIC_ZORA:
            return counts->zoraTunic;
        default:
            return 0;
    }
}

void Inventory_SetEquipmentCount(SaveContext* save, u8 item, u16 count) {
    EquipmentCountsSaveData* counts = &save->ship.equipmentCounts;
    switch (item) {
        case ITEM_SHIELD_DEKU:
            counts->dekuShield = count;
            break;
        case ITEM_SHIELD_HYLIAN:
            counts->hylianShield = count;
            break;
        case ITEM_TUNIC_GORON:
            counts->goronTunic = count;
            break;
        case ITEM_TUNIC_ZORA:
            counts->zoraTunic = count;
            break;
        default:
            return;
    }

    const u16 mask = Inventory_EquipmentStackMask(item);
    if (count != 0) {
        save->inventory.equipment |= mask;
    } else {
        save->inventory.equipment &= ~mask;
    }
}

void Inventory_InitEquipmentCounts(SaveContext* save) {
    const u16 equipment = save->inventory.equipment;
    Inventory_SetEquipmentCount(save, ITEM_SHIELD_DEKU, (equipment & Inventory_EquipmentStackMask(ITEM_SHIELD_DEKU)) != 0);
    Inventory_SetEquipmentCount(save, ITEM_SHIELD_HYLIAN, (equipment & Inventory_EquipmentStackMask(ITEM_SHIELD_HYLIAN)) != 0);
    Inventory_SetEquipmentCount(save, ITEM_TUNIC_GORON, (equipment & Inventory_EquipmentStackMask(ITEM_TUNIC_GORON)) != 0);
    Inventory_SetEquipmentCount(save, ITEM_TUNIC_ZORA, (equipment & Inventory_EquipmentStackMask(ITEM_TUNIC_ZORA)) != 0);
}

void Inventory_EditEquipmentCount(PlayState* play, u8 item, u16 count) {
    if (!Inventory_EquipmentStackMask(item)) return;
    Inventory_SetEquipmentCount(&gSaveContext, item, count);
    if (count != 0) return;

    const s16 type = item <= ITEM_SHIELD_HYLIAN ? EQUIP_TYPE_SHIELD : EQUIP_TYPE_TUNIC;
    const u16 value = item - (type == EQUIP_TYPE_SHIELD ? ITEM_SHIELD_DEKU : ITEM_TUNIC_KOKIRI) + 1;
    ItemEquips* selections[] = { &gSaveContext.equips, &gSaveContext.childEquips, &gSaveContext.adultEquips };
    for (s32 i = 0; i < ARRAY_COUNT(selections); ++i) {
        ItemEquips* equips = selections[i];
        if ((equips->equipment & gEquipMasks[type]) == value << gEquipShifts[type]) {
            equips->equipment &= gEquipNegMasks[type];
            if (type == EQUIP_TYPE_TUNIC) {
                equips->equipment |= EQUIP_VALUE_TUNIC_KOKIRI << gEquipShifts[type];
            }
        }
        for (s32 button = 1; button < ARRAY_COUNT(equips->buttonItems); ++button) {
            if (equips->buttonItems[button] == item) {
                equips->buttonItems[button] = ITEM_NONE;
                equips->cButtonSlots[button - 1] = SLOT_NONE;
            }
        }
    }
    if (play && GET_PLAYER(play)) {
        GameInteractor_ExecuteOnEquipmentDelete(type, value);
        Player_SetEquipmentData(play, GET_PLAYER(play));
    }
}

void Inventory_ToggleEquipmentOwned(PlayState* play, s16 equipment, u8 index) {
    if ((equipment == EQUIP_TYPE_SHIELD && index <= EQUIP_INV_SHIELD_HYLIAN) ||
        (equipment == EQUIP_TYPE_TUNIC && index >= EQUIP_INV_TUNIC_GORON && index <= EQUIP_INV_TUNIC_ZORA)) {
        const u8 item = (equipment == EQUIP_TYPE_SHIELD ? ITEM_SHIELD_DEKU : ITEM_TUNIC_KOKIRI) + index;
        Inventory_EditEquipmentCount(play, item, (gSaveContext.inventory.equipment & Inventory_EquipmentStackMask(item)) ? 0 : 1);
        return;
    }
    gSaveContext.inventory.equipment ^= OWNED_EQUIP_FLAG_ALT(equipment, index);
}

s32 Inventory_TryAddEquipmentCopy(SaveContext* save, u8 item) {
    const u16 count = Inventory_GetEquipmentCount(save, item);
    if (Inventory_EquipmentStackMask(item) == 0 || count == 0xFFFF) {
        return false;
    }
    Inventory_SetEquipmentCount(save, item, count + 1);
    return true;
}

s32 Inventory_CanAddEquipmentCopy(u8 item) {
    return !Inventory_EquipmentStacksEnabled() || Inventory_EquipmentStackMask(item) == 0 ||
           Inventory_GetEquipmentCount(&gSaveContext, item) < 0xFFFF;
}

s32 Inventory_CanBuyEquipmentCopy(u8 item) {
    if (Inventory_EquipmentStacksEnabled()) {
        return Inventory_GetEquipmentCount(&gSaveContext, item) < 9;
    }
    return !(gSaveContext.inventory.equipment & Inventory_EquipmentStackMask(item));
}

void Inventory_ChangeEquipment(s16 equipment, u16 value) {
    gSaveContext.equips.equipment &= gEquipNegMasks[equipment];
    gSaveContext.equips.equipment |= value << gEquipShifts[equipment];

    GameInteractor_ExecuteOnLinkEquipmentChange();
}

u8 Inventory_DeleteEquipment(PlayState* play, s16 equipment) {
    Player* player = GET_PLAYER(play);
    s32 pad;
    u16 equipValue = gSaveContext.equips.equipment & gEquipMasks[equipment];

    // "Erasing equipment item = %d  zzz=%d"
    osSyncPrintf("装備アイテム抹消 = %d  zzz=%d\n", equipment, equipValue);

    if (equipValue) {
        equipValue >>= gEquipShifts[equipment];

        gSaveContext.equips.equipment &= gEquipNegMasks[equipment];
        const u16 mask = OWNED_EQUIP_FLAG(equipment, equipValue - 1);
        const u8 item = (equipment == EQUIP_TYPE_SHIELD ? ITEM_SHIELD_DEKU : ITEM_TUNIC_KOKIRI) + equipValue - 1;
        if ((equipment == EQUIP_TYPE_SHIELD || equipment == EQUIP_TYPE_TUNIC) &&
            Inventory_EquipmentStackMask(item) == mask) {
            const u16 count = Inventory_GetEquipmentCount(&gSaveContext, item);
            Inventory_SetEquipmentCount(&gSaveContext, item,
                                        Inventory_EquipmentStacksEnabled() && count > 0 ? count - 1 : 0);
        } else {
            gSaveContext.inventory.equipment ^= mask;
        }

        if (equipment == EQUIP_TYPE_TUNIC) {
            gSaveContext.equips.equipment |= EQUIP_VALUE_TUNIC_KOKIRI << (EQUIP_TYPE_TUNIC * 4);
        }

        GameInteractor_ExecuteOnEquipmentDelete(equipment, equipValue);

        if (equipment == EQUIP_TYPE_SWORD) {
            gSaveContext.equips.buttonItems[0] = ITEM_NONE;
            gSaveContext.infTable[29] = 1;
        }

        Player_SetEquipmentData(play, player);
        play->pauseCtx.cursorSpecialPos = PAUSE_CURSOR_PAGE_LEFT;
    }

    return equipValue;
}

void Inventory_ChangeUpgrade(s16 upgrade, s16 value) {
    gSaveContext.inventory.upgrades &= gUpgradeNegMasks[upgrade];
    gSaveContext.inventory.upgrades |= value << gUpgradeShifts[upgrade];
}
