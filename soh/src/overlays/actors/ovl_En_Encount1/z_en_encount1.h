#ifndef Z_EN_ENCOUNT1_H
#define Z_EN_ENCOUNT1_H

#include <libultraship/libultra.h>
#include "global.h"
#include "overlays/actors/ovl_En_Reeba/z_en_reeba.h"

#define SPAWNER_PARAMS(type, number, total) ((type << 0xB) | (number << 0x6) | total)

struct EnEncount1;

typedef void (*EnEncount1UpdateFunc)(struct EnEncount1*, PlayState*);

typedef struct EnEncount1 {
    /* 0x0000 */ Actor actor;
    /* 0x014C */ EnEncount1UpdateFunc updateFunc;
    /* 0x0150 */ s16 maxCurSpawns;
    /* 0x0152 */ s16 curNumSpawn;
    /* 0x0154 */ s16 spawnType;
    /* 0x0156 */ s16 maxTotalSpawns;
    /* 0x0158 */ s16 totalNumSpawn;
    /* 0x015A */ s16 outOfRangeTimer;
    /* 0x015C */ s16 fieldSpawnTimer;
    /* 0x015E */ s16 killCount;
    /* 0x0160 */ s16 numLeeverSpawns;
    /* 0x0162 */ s16 leeverIndex;
    /* 0x0164 */ s16 timer;
    /* 0x0166 */ u8 reduceLeevers;
    /* 0x0168 */ f32 spawnRange;
    /* 0x016C */ EnReeba* bigLeever;
    Actor* localChildren[2];
    u32 localSpawnOrdinal;
    u32 adultNightOrdinal;
    u16 fieldAmbushesVisited;
    u8 fieldPopulationPhase;
    Vec3f fieldPopulationAnchor;
    u32 twilightOrdinal;
    u16 twilightCooldown;
} EnEncount1;

#ifdef __cplusplus
extern "C" {
#endif
s32 FieldLeever_CanBurrow(PlayState* play, const Vec3f* pos, CollisionPoly* polygon, s32 bg, f32 floor);
s32 H21Stalchild_Enabled(PlayState* play, const Actor* spawner);
s16 H21Stalchild_Select(PlayState* play, const Actor* spawner, u32 ordinal, Vec3f* position, s16* params, bool* pairable);
s32 FieldPopulation78_Enabled(PlayState* play, const Actor* spawner);
s16 FieldPopulation78_Select(PlayState* play, Vec3f* position, s16* params, s16* bubbleFallback, u16* visited,
                             u32 ordinal);
void FieldPopulation78_RecordAmbush(const Vec3f* position, u16* visited);
bool Field83_CanPairAt(PlayState* play, s16 actor, s16 params, const Vec3f* position, const Vec3f* leaderPosition);
bool Field83_IsTwilight(void);
s16 Field83_SelectTwilight(PlayState* play, Vec3f* position, s16* params, u32 ordinal);
// Preserve authored size before either immediate or deferred actor initialization.
Actor* Actor_SpawnFieldEnemy(PlayState* play, s16 id, Vec3f position, s16 yaw, s16 rotZ, s16 params);
void FieldEnemy_KeepNativeSize(Actor* actor);
void EnEncount1_ReleaseLocalActors(Actor* actor, PlayState* play);
#ifdef __cplusplus
}
#endif

typedef enum {
    /* 0 */ SPAWNER_LEEVER,
    /* 1 */ SPAWNER_TEKTITE,
    /* 2 */ SPAWNER_STALCHILDREN,
    /* 3 */ SPAWNER_WOLFOS
} EnEncount1type;

#endif
