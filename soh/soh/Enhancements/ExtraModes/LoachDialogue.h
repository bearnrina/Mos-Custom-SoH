#pragma once
#ifdef __cplusplus
extern "C" {
#endif
int Loach_BottledSpecimen(PlayState* play, Actor* actor);
int Loach_Claim(PlayState* play, Actor* owner);
int Loach_OfferReward(PlayState* play, Actor* owner);
int Loach_StartTalk(PlayState* play, Actor* owner);
int Loach_Continues(unsigned id);
int Loach_UpdateTalk(PlayState* play, Actor* owner);
void Loach_EndTalk(Actor* owner);
int Loach_WritePage(char* buffer, size_t capacity);
#ifdef __cplusplus
}
#endif
// One native text ID for each page format, with one reserved for prose.
static inline int Loach_Message(unsigned id) {
    return id >= 0x7B91 && id <= 0x7B94 ? (int)(id - 0x7B90) : 0;
}
