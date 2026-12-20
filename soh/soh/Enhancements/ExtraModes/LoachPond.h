#pragma once
// Room loading can precede the first actor update. Use the locked file, never the current conversation.
static inline int Loach_PondLocked(const PlayState* play) {
    return play && play->sceneNum == SCENE_FISHING_POND && gSaveContext.gameMode == GAMEMODE_NORMAL &&
           gSaveContext.fileNum < 3 && IS_LOCAL_WORLD_SHUFFLE &&
           gSaveContext.ship.newGameConfig.policy == NEW_GAME_CONFIG_LOCKED &&
           gSaveContext.ship.newGameConfig.loachEnabled == 1;
}
#ifdef MO_LH5
// Match the native rounded length-to-weight conversion for sold visitors.
static inline float Fish_PondVisitorLength(int child) {
    return child ? 75.0f : 118.0f;
}
static inline int Fish_PondVisitorPounds(int child) {
    float length = Fish_PondVisitorLength(child);
    return (int)(length * length * 0.0036f + 0.5f);
}
#ifdef __cplusplus
extern "C" {
#endif
int Loach_PondPopulation(PlayState* play);
int Loach_PondSlot(int id);
float Fish_PondScale(int site);
void Fish_PondTint(PlayState* play, int site, int enable);
int Loach_InspectCatch(PlayState* play, Actor* fish, int id, int start);
void Loach_PondLimb(int id, int limb, Gfx** display);
#ifdef __cplusplus
}
#endif
#endif
