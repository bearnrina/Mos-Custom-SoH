#include <libultraship/bridge/consolevariablebridge.h>

#include "soh/Enhancements/game-interactor/GameInteractor.h"
#include "soh/ShipInit.hpp"
#include "soh/Enhancements/MoDebugMode.h"

extern "C" {
#include "z64.h"
#include "macros.h"
#include "functions.h"
extern PlayState* gPlayState;
}

void OnPlayerUpdateMoonJump() {
    Player* player = GET_PLAYER(gPlayState);

    const Input& input = gPlayState->state.input[0];
    if (player != nullptr && gPlayState->transitionTrigger == TRANS_TRIGGER_OFF &&
        !Player_InCsMode(gPlayState) &&
        !(player->stateFlags1 & (PLAYER_STATE1_INPUT_DISABLED | PLAYER_STATE1_IN_CUTSCENE)) &&
        MoDebugCombinationActive(MO_DEBUG_MOON_JUMP, input.cur.button, input.press.button, BTN_L)) {
        player->actor.velocity.y = 6.34375f;
    }
}

void RegisterMoonJump() {
    COND_HOOK(OnPlayerUpdate, true, OnPlayerUpdateMoonJump);
}

static RegisterShipInitFunc initFunc(RegisterMoonJump, {});
