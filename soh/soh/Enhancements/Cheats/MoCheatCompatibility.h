#pragma once

#define MO_SPEED_MODIFIER_DEFAULT 1.25f

#ifndef __cplusplus
#include <stdbool.h>
#endif

#ifdef __cplusplus
extern "C" {
#endif
bool MoNighttimeSkulltulasRestricted(void);
bool MoNighttimeSkulltulasEnabled(void);
void MoNormalizeNighttimeSkulltulas(bool loadingSave);
bool MoDurableSticksEnabled(void);
bool MoShuffleEquipmentRestricted(void);
bool MoSuperTunicEnabled(void);
bool MoFireproofDekuShieldEnabled(void);
#ifdef __cplusplus
}
#endif

#ifdef __cplusplus
bool MoResetSessionCheats();
bool MoResetRemainingCheats(bool rebind);
#endif
