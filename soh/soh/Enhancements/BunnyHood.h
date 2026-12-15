#pragma once

#include "soh/Enhancements/enhancementTypes.h"
#include "soh/cvar_prefixes.h"

typedef struct Player Player;

#define CVAR_BUNNY_HOOD_NAME CVAR_ENHANCEMENT("MMBunnyHood")
#define CVAR_BUNNY_HOOD_SPEED_NAME CVAR_ENHANCEMENT("BunnyHoodSpeedMultiplier")
#define BUNNY_HOOD_SPEED_DEFAULT 1.5f

// Bunny hood effect in play: the enhancement, or whatever rando forces on top of it.
BunnyHoodMode Ship_GetBunnyHoodMode();
// Speed multipliers the effect applies to the player, 1.0f when it doesn't.
float Ship_GetBunnyHoodSpeedMultiplier();
float Ship_GetBunnyHoodRunFactor(Player* player);
float Ship_GetBunnyHoodJumpFactor(Player* player);
