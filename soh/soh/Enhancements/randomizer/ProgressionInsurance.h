#pragma once

#include "z64save.h"
#include "soh/Enhancements/item-tables/ItemTableTypes.h"

#define INSURANCE_SHELF_PARAM_BASE 0x100
#define INSURANCE_SHELF_PARAM_END (INSURANCE_SHELF_PARAM_BASE + PROGRESSION_INSURANCE_STEP_COUNT)
#define INSURANCE_SHELF_IS_OFFER(params) ((params) >= INSURANCE_SHELF_PARAM_BASE && (params) < INSURANCE_SHELF_PARAM_END)
#define INSURANCE_SHELF_DESC_BASE 0x9460
#define INSURANCE_SHELF_PROMPT_BASE 0x9471

#ifdef __cplusplus
extern "C" {
#endif

s32 ProgressionInsurance_Validate(const LocalWorldShuffleSaveData* world,
                                  const ProgressionInsuranceSaveData* history, s32 divingRewardClaimed,
                                  s32 ownsLegacyTheaterSword);
s32 ProgressionInsurance_OwnsLegacyTheaterSword(const SaveContext* snapshot);
s32 ProgressionInsurance_ConfigEnabled(const NewGameConfigSaveData* config);
u16 ProgressionInsurance_ReplacementForCheck(const SaveContext* snapshot, u16 checkId);
s32 ProgressionInsurance_GetOffer(u8 shop, u16* price);
u64 ProgressionInsurance_GetSlotLifetime(void);
s32 ProgressionInsurance_CommitSale(u8 shop, u8 step, u16 price, u8 slot, u64 lifetime);
GetItemEntry ProgressionInsurance_GetShopEntry(u8 step);
u16 ProgressionInsurance_GetPrice(u8 step);
GetItemEntry ProgressionInsurance_TagWorldEntry(GetItemEntry entry, u16 check, u16 rawItem);
GetItemEntry ProgressionInsurance_FixedEntry(u16 check, u16 nativeGetItem);
s32 ProgressionInsurance_DefersWorldReceipt(u16 check, u16 rawItem);
u32 ProgressionInsurance_BeginWorldGrant(GetItemEntry entry);
s32 ProgressionInsurance_SkipOwnedSwordGrant(GetItemEntry entry, u32 priorCapabilities);
s32 ProgressionInsurance_GrantReplacementRupee(GetItemEntry entry);
void ProgressionInsurance_FinishWorldGrant(PlayState* play, GetItemEntry entry, u32 priorCapabilities);
s32 ProgressionInsurance_WorldGrantInProgress(void);

#ifdef __cplusplus
}
#endif
