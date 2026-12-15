#include "soh/Enhancements/Cheats/MoCheatCompatibility.h"

#include "soh/Enhancements/game-interactor/GameInteractor.h"
#include "soh/ShipInit.hpp"
#include "soh/cvar_prefixes.h"

static void RegisterFireproofDekuShield() {
    COND_VB_SHOULD(VB_BURN_SHIELD, true, {
        if (MoFireproofDekuShieldEnabled()) {
            *should = false;
        }
    });
}

static RegisterShipInitFunc initFunc(RegisterFireproofDekuShield);
