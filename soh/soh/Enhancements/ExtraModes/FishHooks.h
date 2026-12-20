#pragma once
#ifdef __cplusplus
extern "C" {
#endif
struct Actor;
struct PlayState;
struct Player;
int Fish_NewWildWeight(void);
int Fish_InitWildModel(struct Actor* actor, struct PlayState* play);
void Fish_DrawWildModel(struct Actor* actor, struct PlayState* play);
int Fish_SourceReady(int id);
int Fish_SchoolMember(struct PlayState* play, struct Actor* group, int index);
int Fish_FixedSite(struct PlayState* play, struct Actor* actor);
int Fish_CatchNative(struct PlayState* play, struct Player* player, struct Actor* actor);
int Fish_WeightMessage(struct PlayState* play, struct Actor* actor);
void Fish_NaturalStep(unsigned short elapsed);
void Fish_GrantWeight(int slot);
int Fish_BuyerAllowed(struct Actor* actor);
int Fish_BuyerStart(struct PlayState* play, struct Actor* actor);
int Fish_BuyerUpdate(struct PlayState* play, struct Actor* actor);
const char* Fish_PauseName(int slot, int item);
int Fish_Protected(int slot);
int Fish_HeldRare(struct Player* player);
int Fish_HeldQuest(struct Player* player);
#ifdef __cplusplus
}
#endif
