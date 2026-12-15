#ifndef GLOBAL_WORLD_SHUFFLE_H
#define GLOBAL_WORLD_SHUFFLE_H

#include "z64save.h"

typedef enum {
#define WORLD_PAIR(outbound, inbound, startA, destinationB, startB, destinationA) GLOBAL_PAIR_##outbound,
#include "GlobalWorldPairs.inc"
#undef WORLD_PAIR
    GLOBAL_WORLD_MANIFEST_SIZE
} GlobalWorldPairId;

static inline int GlobalWorldPair_RequiresVanilla(u8 pair) {
    // The dive routes lack compatible land approaches. The Lake-to-Domain
    // route also has a child-only return because adult Domain is frozen.
    return pair == GLOBAL_PAIR_ENTR_ZORAS_RIVER_UNDERWATER_SHORTCUT ||
           pair == GLOBAL_PAIR_ENTR_ZORAS_DOMAIN_UNDERWATER_SHORTCUT;
}

static inline int GlobalWorldAssignments_Valid(const u8* assignments) {
    u32 seen = 0;
    for (u8 source = 0; source < NEW_GAME_GLOBAL_WORLD_PAIR_COUNT; ++source) {
        const u8 target = assignments[source];
        if (target >= NEW_GAME_GLOBAL_WORLD_PAIR_COUNT || (seen & (1u << target)) ||
            (GlobalWorldPair_RequiresVanilla(source) && source != target)) {
            return 0;
        }
        seen |= 1u << target;
    }
    return 1;
}

#endif
