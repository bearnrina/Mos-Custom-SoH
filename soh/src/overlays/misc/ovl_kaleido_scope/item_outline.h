#ifndef KALEIDO_ITEM_OUTLINE_H
#define KALEIDO_ITEM_OUTLINE_H

#include "global.h"
#include "soh/cvar_prefixes.h"
#include <libultraship/bridge/consolevariablebridge.h>

static inline s32 KaleidoScope_IsItemOutlineSlotActive(s32 equipSlot) {
    if (gSaveContext.equips.cButtonSlots[equipSlot] > SLOT_TRADE_CHILD) {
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
