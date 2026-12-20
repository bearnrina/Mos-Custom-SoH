#include <libultraship/bridge/consolevariablebridge.h>

#include "soh/Enhancements/Cheats/MoCheatCompatibility.h"
#include "soh/Enhancements/enhancementTypes.h"
#include "soh/Enhancements/MoDebugMode.h"
#include "soh/Enhancements/game-interactor/GameInteractor.h"
#include "soh/ShipInit.hpp"
#include "soh/cvar_prefixes.h"

extern "C" {
#include "z64.h"
#include "macros.h"
extern PlayState* gPlayState;
extern SaveContext gSaveContext;
}

#define CVAR_DEKU_STICK_NAME CVAR_CHEAT("DekuStick")
#define CVAR_DURABLE_STICKS CVAR_ENHANCEMENT("DurableDekuSticks")
#define CVAR_SUPER_TUNIC CVAR_CHEAT("SuperTunic")
#define CVAR_FIREPROOF_SHIELD CVAR_CHEAT("FireproofDekuShield")

bool MoDurableSticksEnabled(void) {
    return CVarGetInteger(CVAR_DURABLE_STICKS, 0) != 0;
}

bool MoShuffleEquipmentRestricted(void) {
    return !MoPrivateDevToolsAvailable() && gPlayState != nullptr && gSaveContext.gameMode == GAMEMODE_NORMAL && IS_LOCAL_WORLD_SHUFFLE;
}

bool MoSuperTunicEnabled(void) {
    return !MoShuffleEquipmentRestricted() && CVarGetInteger(CVAR_SUPER_TUNIC, 0) != 0;
}

bool MoFireproofDekuShieldEnabled(void) {
    return !MoShuffleEquipmentRestricted() && CVarGetInteger(CVAR_FIREPROOF_SHIELD, 0) != 0;
}

static int DekuStickCheatMode() {
    return MoDurableSticksEnabled() ? DEKU_STICK_NORMAL : CVarGetInteger(CVAR_DEKU_STICK_NAME, DEKU_STICK_NORMAL);
}

static bool ClearEnabledCheat(const char* name) {
    if (!CVarGetInteger(name, 0)) {
        return false;
    }
    CVarSetInteger(name, 0);
    return true;
}

static void NormalizeEquipmentCheats(bool shuffle) {
    bool changed = MoDurableSticksEnabled() && ClearEnabledCheat(CVAR_DEKU_STICK_NAME);
    if (shuffle) {
        changed |= ClearEnabledCheat(CVAR_SUPER_TUNIC);
        changed |= ClearEnabledCheat(CVAR_FIREPROOF_SHIELD);
    }
    if (changed) {
        CVarSave();
    }
}

void RegisterDekuStickCheats() {
    NormalizeEquipmentCheats(MoShuffleEquipmentRestricted());

    // The load event runs before the new PlayState exists.
    COND_HOOK(OnLoadGame, true, [](int32_t) { NormalizeEquipmentCheats(!MoPrivateDevToolsAvailable() && IS_LOCAL_WORLD_SHUFFLE); });
    COND_HOOK(OnGameFrameUpdate, true, [] { NormalizeEquipmentCheats(MoShuffleEquipmentRestricted()); });

    COND_VB_SHOULD(VB_DEKU_STICK_BREAK, true, {
        if (DekuStickCheatMode() != DEKU_STICK_NORMAL) *should = false;
    });
    COND_VB_SHOULD(VB_DEKU_STICK_BURN_OUT, true, {
        if (DekuStickCheatMode() != DEKU_STICK_NORMAL) *should = false;
    });
    COND_VB_SHOULD(VB_DEKU_STICK_BURN_DOWN, true, {
        if (DekuStickCheatMode() != DEKU_STICK_NORMAL) *should = false;
    });
    COND_VB_SHOULD(VB_DEKU_STICK_BE_ON_FIRE, true, {
        if (DekuStickCheatMode() == DEKU_STICK_UNBREAKABLE_AND_ALWAYS_ON_FIRE) {
            Player* player = GET_PLAYER(gPlayState);
            player->unk_860 = 200;
            player->unk_85C = 1.0f;
            *should = true;
        }
    });
}

static RegisterShipInitFunc initFunc(RegisterDekuStickCheats,
                                    { CVAR_DEKU_STICK_NAME, CVAR_DURABLE_STICKS, CVAR_SUPER_TUNIC, CVAR_FIREPROOF_SHIELD });

static bool ResetActiveCheats(bool rebind) {
    static constexpr const char* offCheats[] = {
        CVAR_CHEAT("InfiniteMoney"), CVAR_CHEAT("InfiniteHealth"), CVAR_CHEAT("InfiniteAmmo"),
        CVAR_CHEAT("InfiniteMagic"), CVAR_CHEAT("InfiniteNayru"), CVAR_CHEAT("InfiniteEponaBoost"),
        CVAR_CHEAT("ClimbEverything"), CVAR_CHEAT("NoRedeadFreeze"), CVAR_CHEAT("NoKeeseGuayTarget"),
        CVAR_CHEAT("DisableSandstorm"), CVAR_CHEAT("EasyISG"), CVAR_CHEAT("EasyQPA"),
        CVAR_CHEAT("FreezeTime"), CVAR_CHEAT("TimeSync"), CVAR_CHEAT("SaveStatePromise"),
        CVAR_CHEAT("SaveStatesEnabled"), CVAR_CHEAT("EnableBetaQuest"),
    };
    bool changed = false;
    for (const char* name : offCheats) {
        if (!ClearEnabledCheat(name)) continue;
        if (rebind) ShipInit::Init(name);
        changed = true;
    }
    constexpr const char* betaWorld = CVAR_CHEAT("BetaQuestWorld");
    if (CVarGetInteger(betaWorld, 0xFFEF) != 0xFFEF) {
        CVarClear(betaWorld);
        changed = true;
    }
    return changed;
}

bool MoResetRemainingCheats(bool rebind) {
    return !MoPrivateDevToolsAvailable() && ResetActiveCheats(rebind);
}

// Only process startup resets private sessions. Never erase control mappings or enhancement preferences.
bool MoResetSessionCheats() {
    bool changed = ResetActiveCheats(false);
    static constexpr const char* sessionFlags[] = {
        CVAR_DEVELOPER_TOOLS("DebugEnabled"), CVAR_DEVELOPER_TOOLS("RegEditEnabled"),
        CVAR_DEVELOPER_TOOLS("SkulltulaDebugEnabled"), CVAR_DEVELOPER_TOOLS("FrameAdvanceTick"),
        CVAR_CHEAT("NoClip"), CVAR_CHEAT("MoonJumpOnL"), CVAR_SUPER_TUNIC, CVAR_FIREPROOF_SHIELD,
    };
    for (const char* name : sessionFlags) {
        changed |= ClearEnabledCheat(name);
    }
    return changed;
}
