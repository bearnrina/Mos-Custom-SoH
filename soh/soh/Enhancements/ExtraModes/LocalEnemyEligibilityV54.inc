// Original River retains the two Rules 46 edges alongside the new signed slots.
constexpr FlexibleSlot rules54RiverSlots[]{
    {3, enemyVariants[0], SpawnProfile::ShallowHopper, {}, fountainTektiteDonor},
    {4, enemyVariants[0], SpawnProfile::ShallowHopper, {}, fountainTektiteDonor},
    {6, enemyVariants[0], SpawnProfile::ShallowHopper, {}, fountainTektiteDonor},
    {7, enemyVariants[0], SpawnProfile::ShallowHopper, {}, fountainTektiteDonor},
    {8, enemyVariants[0], SpawnProfile::ShallowHopper, {}, fountainTektiteDonor},
    {9, enemyVariants[0], SpawnProfile::ShallowHopper, {}, fountainTektiteDonor},
};

constexpr EnemyVariantRule fireKeeseToPerchingKeese{
    {ACTOR_EN_FIREFLY, 0}, {ACTOR_EN_FIREFLY, 3}, OBJECT_FIREFLY, OBJECT_FIREFLY, EnemyTerrain::JabuAir};
constexpr EnemyVariantRule fireKeeseToIceKeese{
    {ACTOR_EN_FIREFLY, 0}, {ACTOR_EN_FIREFLY, 4}, OBJECT_FIREFLY, OBJECT_FIREFLY, EnemyTerrain::JabuAir};
constexpr SpawnPosition castlePerch10[]{{-637, 150, 532}};
constexpr SpawnPosition castlePerch11[]{{-991, 150, 712}};
constexpr FlexibleSlot rules54CastleSlots[]{
    {10, fireKeeseToPerchingKeese, SpawnProfile::PerchingFlight, castlePerch10},
    {10, fireKeeseToIceKeese, SpawnProfile::PerchingFlight, castlePerch10},
    {11, fireKeeseToPerchingKeese, SpawnProfile::PerchingFlight, castlePerch11},
};
constexpr SpawnPosition fireTemplePerch25[]{{-1580, 2800, 738}};
constexpr SpawnPosition fireTemplePerch44[]{{-862, 2800, -341}};
constexpr FlexibleSlot rules54FireSlots[]{
    {25, fireKeeseToPerchingKeese, SpawnProfile::PerchingFlight, fireTemplePerch25},
    {44, fireKeeseToPerchingKeese, SpawnProfile::PerchingFlight, fireTemplePerch44},
};
constexpr FlexibleRoom rules54Rooms[]{
    {SCENE_FIRE_TEMPLE, "scenes/nonmq/HIDAN_scene/HIDAN_room_10", false, 2, 2, 37, 6, 62,
     0x9b083690ddbf3761ULL, rules54FireSlots, "", true},
    {SCENE_ZORAS_RIVER, "scenes/shared/spot03_scene/spot03_room_0", false, 2, 0, 0, 6, 29,
     0xdc3021e9e4360c25ULL, rules54RiverSlots, "scenes/shared/spot03_scene/spot03_room_0Set_000580", true},
    {SCENE_INSIDE_GANONS_CASTLE, "scenes/mq/ganontika_scene/ganontika_room_17", true, 2, 0, 21, 6, 20,
     0x205aa5b629fcc395ULL, rules54CastleSlots, "", true},
};

