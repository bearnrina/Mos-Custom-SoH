#pragma once
#ifdef MO_LH2
#include "global.h"
#ifdef __cplusplus
extern "C" {
#endif
#ifdef MO_LH4
int Loach_Release(PlayState* play, Player* player, Vec3f* position);
#endif
void Loach_Reset(void);
void Loach_Tick(PlayState* play);
int Loach_IsActor(Actor* actor);
int Loach_CanCatch(PlayState* play, Player* player, Actor* actor);
int Loach_Catch(PlayState* play, Player* player, Actor* actor);
#ifdef __cplusplus
}
#endif
#endif
