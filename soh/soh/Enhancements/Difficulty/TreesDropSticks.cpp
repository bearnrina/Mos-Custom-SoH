#include <libultraship/bridge/consolevariablebridge.h>

#include "soh/Enhancements/game-interactor/GameInteractor.h"
#include "soh/ShipInit.hpp"

extern "C" {
#include "functions.h"
#include "macros.h"
#include "variables.h"
}

static constexpr int32_t CVAR_TREES_DROP_STICKS_DEFAULT = 0;
#define CVAR_TREES_DROP_STICKS_NAME CVAR_ENHANCEMENT("TreesDropSticks")
#define CVAR_TREES_DROP_STICKS_VALUE CVarGetInteger(CVAR_TREES_DROP_STICKS_NAME, CVAR_TREES_DROP_STICKS_DEFAULT)

static bool spawningTreeStick;

extern "C" void TreeRollConsumableDrops_Spawn(PlayState* play, Vec3f* position) {
    if (!CVAR_TREES_DROP_STICKS_VALUE || INV_CONTENT(ITEM_STICK) == ITEM_NONE) {
        return;
    }

    const float roll = Rand_ZeroOne();
    if (roll < 0.1f) {
        spawningTreeStick = true;
        Item_DropCollectibleFromOrdinarySource(play, position, ITEM00_STICK, ITEM_DROP_SOURCE_CONTAINER);
        spawningTreeStick = false;
    } else if (roll < 0.2f) {
        Item_DropCollectibleFromOrdinarySource(play, position, ITEM00_NUTS, ITEM_DROP_SOURCE_CONTAINER);
    }
}

static void RegisterTreesDropSticks() {
    COND_VB_SHOULD(VB_PREVENT_ADULT_STICK, CVAR_TREES_DROP_STICKS_VALUE, {
        if (spawningTreeStick) {
            *should = false;
        }
    });
}

static RegisterShipInitFunc initFunc(RegisterTreesDropSticks, { CVAR_TREES_DROP_STICKS_NAME });
