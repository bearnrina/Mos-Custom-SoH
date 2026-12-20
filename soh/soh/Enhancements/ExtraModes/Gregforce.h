#pragma once
#include "global.h"

enum {
    GREG_DISCOVERY_SONG = 0x7FD0,
    GREG_DISCOVERY_RESIDENCE = 0x7FD1,
    GREG_DISCOVERY_SIGN = 0x7FD2,
};

#ifdef __cplusplus
extern "C" {
#endif
// Gameplay activation for the current save. Persistence readers validate quest identity separately.
static inline s32 Gregforce_IsActiveForSave(const SaveContext* save) {
    return save->ship.quest.id == QUEST_GREGFORCE ||
           (save->ship.quest.id == QUEST_LOCAL_WORLD_SHUFFLE &&
            NewGameConfig_GregforceEnabled(&save->ship.newGameConfig));
}
static inline s32 Gregforce_IsActive(void) {
    return Gregforce_IsActiveForSave(&gSaveContext);
}

// The odd multipliers and xor shifts permute all 32-bit inputs. Three disjoint
// pairs of bits give independent uniform regional choices over that domain.
static inline u32 Gregforce_SeedLocationBits(u32 seed) {
    u32 value = seed ^ 0x47524547u;
    value ^= value >> 16;
    value *= 0x7FEB352Du;
    value ^= value >> 15;
    value *= 0x846CA68Bu;
    return (value ^ (value >> 16)) & 63u;
}
// Scene-local NPC/dialogue state; confirmed summons also unlock saved fragment eligibility.
void Gregforce_Reset(void);
// Ending protection spans native cutscene scenes and ends when a file is initialized or loaded.
void Gregforce_ResetEnding(void);
s32 Gregforce_EndingOwnsSave(int fileNum);
void Gregforce_Update(PlayState* play);
void Gregforce_DrawSummoning(PlayState* play);
s32 Gregforce_IsSharedFountain(PlayState* play);
s32 Gregforce_BlocksFairy(PlayState* play);
s32 Gregforce_IsText(u16 id);
s32 Gregforce_IsPromptMenu(u16 id);
s32 Gregforce_HasReactionTextbox(PlayState* play);
s32 Gregforce_CanClaimSong(PlayState* play);
s32 Gregforce_ClaimSongReaction(PlayState* play, u8 song);
s32 Gregforce_HasReturn(PlayState* play, u16 id);
s32 Gregforce_AdvanceMenu(PlayState* play);
void Gregforce_ResetNotes(void);
s32 Gregforce_ConsumeNote(PlayState* play, u8 button);
// Narrow message bridges; no actor pointers are retained by this module.
void Gregforce_BeginTalk(PlayState* play, u16 textId, Actor* actor);
size_t Gregforce_WriteText(PlayState* play, u16 textId, char* buffer, size_t capacity);
void Gregforce_ForcedClose(void);
void Gregforce_NormalClose(PlayState* play);
void Gregforce_FinishClose(PlayState* play);
// Record provenance only for a physical Door_Ana entry that completes its transition.
void Gregforce_PrepareGrottoEntry(PlayState* play, u16 doorParams);
void Gregforce_CommitGrottoEntry(PlayState* play);
void Gregforce_EnterScene(PlayState* play);
s32 Gregforce_ReplaceGrassRupee(PlayState* play, const ActorEntry* entry);
s32 Gregforce_IsFragmentChest(PlayState* play, Actor* chest);
s32 Gregforce_IsShelfChest(PlayState* play, Actor* chest);
s32 Gregforce_IsShelfChestOpen(PlayState* play, Actor* chest);
s32 Gregforce_OfferChestFragment(PlayState* play, Actor* chest, s32 alreadyOpen);
s32 Gregforce_IsFragmentEntry(GetItemEntry entry);
s32 Gregforce_DeliverFragment(PlayState* play, GetItemEntry entry);
void Gregforce_UpdateFragments(PlayState* play);
s32 Gregforce_CanCheckFragment(PlayState* play, Actor* actor);
s32 Gregforce_BeginFragmentCheck(PlayState* play, Actor* actor);
void Gregforce_AcceptFragment(PlayState* play, Actor* actor, GetItemEntry entry);
u8 Gregforce_IdentifyFragmentScrub(PlayState* play, Actor* actor);
s32 Gregforce_MerchantUpdate(PlayState* play, Actor* actor, u8 siteCode, f32 talkRange);
size_t Gregforce_WriteFragmentText(u16 textId, char* buffer, size_t capacity);
s32 Gregforce_NeedsAccessRock(PlayState* play);
s32 Gregforce_GetAccessRockParams(PlayState* play, const ActorEntry* entry);
void Gregforce_FragmentActorRemoved(Actor* actor);
#ifdef __cplusplus
}
#endif
