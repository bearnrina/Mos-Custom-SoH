#pragma once

// Reserved actor parameter for Hyrule Field miniboss combat.
#define MO_FIELD_MINIBOSS_PARAMS 0x7F40

void BossGoma_RetreatField(Actor* actor, PlayState* play);
void BossGanondrof_RetreatField(Actor* actor, PlayState* play);

static inline int MoFieldMiniboss_IsActive(const Actor* actor) {
    return actor->params == MO_FIELD_MINIBOSS_PARAMS &&
           (actor->id == ACTOR_BOSS_GOMA || actor->id == ACTOR_BOSS_GANONDROF);
}
