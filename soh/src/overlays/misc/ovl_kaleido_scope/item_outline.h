#ifndef KALEIDO_ITEM_OUTLINE_H
#define KALEIDO_ITEM_OUTLINE_H

#include "global.h"
#include "soh/Enhancements/ExtraModes/LoachQuest.h"

static inline u8 Inventory_CellItem(int slot) {
    if (slot == SLOT_TRADE_ADULT && Loach_ShowBonus()) return Loach_BonusItem();
    return slot >= 0 && slot < ARRAY_COUNT(gSaveContext.inventory.items) ? gSaveContext.inventory.items[slot] : ITEM_NONE;
}

static inline int Inventory_OutlineCell(int slot) {
    return slot == LOACH_BONUS_SLOT ? SLOT_TRADE_ADULT : slot;
}

#include "soh/cvar_prefixes.h"
#include <libultraship/bridge/consolevariablebridge.h>

static inline s32 KaleidoScope_IsItemOutlineSlotActive(s32 equipSlot) {
    const int slot = gSaveContext.equips.cButtonSlots[equipSlot];
    if (slot == LOACH_BONUS_SLOT && !Loach_ShowBonus()) return 0;
    if (slot == SLOT_TRADE_ADULT && Loach_ShowBonus()) return 0;
    if (slot > LOACH_BONUS_SLOT) {
        return 0;
    }
    if (equipSlot < 3) {
        return 1;
    }
    if (CVarGetInteger(CVAR_ENHANCEMENT("CUpEquip"), 0)) {
        return equipSlot == 3;
    }
    return CVarGetInteger(CVAR_ENHANCEMENT("DpadEquips"), 0);
}

#endif
