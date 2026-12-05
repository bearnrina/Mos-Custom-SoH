#pragma once

#ifndef __cplusplus
#include <stdbool.h>
#endif
#include <libultraship/bridge/consolevariablebridge.h>
#include "soh/cvar_prefixes.h"

static inline bool MoFraudProtectionEnabled(void) {
    return CVarGetInteger(CVAR_ENHANCEMENT("FraudProtection"), 0) != 0;
}

static inline int MoDebugModeEnabled(void) {
    return !MoFraudProtectionEnabled() &&
           CVarGetInteger(CVAR_DEVELOPER_TOOLS("DebugEnabled"), 0);
}

typedef enum {
    MO_DEBUG_MAP_SELECT,
    MO_DEBUG_PAUSE_MENU,
    MO_DEBUG_NO_CLIP,
    MO_DEBUG_MOON_JUMP,
    MO_DEBUG_ACTION_COUNT,
} MoDebugAction;

#ifdef __cplusplus
extern "C" {
#endif
int MoDebugCombinationActive(MoDebugAction action, unsigned int held, unsigned int pressed, unsigned int defaultMask);
#ifdef __cplusplus
}
#endif
