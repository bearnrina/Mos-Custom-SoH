#ifndef LOCAL_WORLD_SHUFFLE_H
#define LOCAL_WORLD_SHUFFLE_H
#include "z64.h"
#include "randomizerEnums.h"
#ifdef __cplusplus
extern "C" {
#endif
s32 LocalWorldShuffle_Create(void);
GetItemEntry LocalWorldShuffle_ResolveUpgrade(GetItemEntry entry);
s32 LocalWorldShuffle_IsGenerating(void);
// Menu-thread barrier; worker calls bypass it. Consumes the future before access resumes.
void LocalWorldShuffle_WaitForSharedState(void);
u64 LocalWorldShuffle_AllocateSessionToken(void);
// 0: still generating, 1: review ready, -1: failed. Poll on the menu thread.
s32 LocalWorldShuffle_PollGeneration(void);
void LocalWorldShuffle_PrepareSeedReview(void);
void LocalWorldShuffle_BeginSeedReview(u16 titleDayTime);
s32 LocalWorldShuffle_SeedReviewPending(void);
// 0: waiting/inactive, 1: accepted, 2: declined. Creation follows name entry.
s32 LocalWorldShuffle_PollSeedReview(void);
void LocalWorldShuffle_ChooseSeedReview(s32 accept);
s32 LocalWorldShuffle_HasReviewedSeed(void);
s32 LocalWorldShuffle_CommitReviewedSeed(u8 expectedSlot, const u8* playerName);
// Backend-only opt-in, not called by current production UI. Caller supplies an initialized
// quest-4 snapshot, exact Locked tuple and a strictly increasing, nonzero session token.
// Busy/stale/invalid staging fails without replacing the current approved candidate.
s32 LocalWorldShuffle_StageLockedCandidate(const SaveContext* initialized,
    const NewGameConfigSaveData* config, u8 expectedSlot, u64 sessionToken);
s32 LocalWorldShuffle_CommitLockedReviewedSeed(u8 expectedSlot, u64 sessionToken,
    const NewGameConfigSaveData* config, const u8* playerName);
void LocalWorldShuffle_ReopenSeedReview(void);
u32 LocalWorldShuffle_ReviewedSeedNumber(void);
u8 LocalWorldShuffle_ReviewedSeedRating(void);
const char* LocalWorldShuffle_ReviewDescription(u8 rating);
void LocalWorldShuffle_CancelSeedReview(void);
const char* LocalWorldShuffle_RatingName(u8 rating);
s32 LocalWorldShuffle_NpcEnabled(void);
s32 LocalWorldShuffle_NpcCollected(u16 check, s32 vanillaCollected);
s32 LocalWorldShuffle_GetRepeatPrize(PlayState* play, s32 nativeId);
s32 LocalWorldShuffle_CanOfferUniqueNpcPrize(u16 check);
s32 LocalWorldShuffle_OfferNpcPrize(Actor* actor, PlayState* play, u16 check, s32 originalGetItemId, f32 xzRange, f32 yRange);
void LocalWorldShuffle_AcceptNpcPrize(Actor* actor, PlayState* play, u16 check);
// Inert outside the isolated generation context.
s32 LocalWorldShuffle_LogicAgeAllowed(u16 check, s32 adult);
s32 LocalWorldShuffle_ApplyLogicItem(u16 item);
s32 LocalWorldShuffle_CanCollect(Actor* actor, PlayState* play, s16 originalParams);
s32 LocalWorldShuffle_CheckCollected(u16 check);
s32 LocalWorldShuffle_ValidateData(const LocalWorldShuffleSaveData* data, u16 rules,
                                  const NewGameConfigSaveData* configuration
#ifdef __cplusplus
                                  = nullptr
#endif
);
s32 LocalWorldShuffle_IsTheaterChest(const Actor* actor, const PlayState* play, s16 params);
s32 LocalWorldShuffle_HasCheck(Actor* actor, PlayState* play, s16 originalParams);
s32 LocalWorldShuffle_IsCollected(Actor* actor, PlayState* play, s16 originalParams);
void LocalWorldShuffle_Collect(Actor* actor, PlayState* play, s16 originalParams);
s32 LocalWorldShuffle_CommitEquipment(PlayState* play, GetItemEntry entry);
s32 LocalWorldShuffle_EquipmentGrantInProgress(void);
GetItemEntry LocalWorldShuffle_GetEntry(Actor* actor, PlayState* play, s16 originalParams);
s32 LocalWorldShuffle_OfferPickup(Actor* actor, PlayState* play, s16 originalParams);
s32 LocalWorldShuffle_DrawPickup(Actor* actor, PlayState* play, s16 originalParams);
#ifdef __cplusplus
}
#endif
#endif
