// Authenticated stock aquatic and lakeshore candidates.
constexpr RegionalSpawnDonor lakeChildOctorok64{SCENE_LAKE_HYLIA, 0, "scenes/shared/spot06_scene/spot06_room_0", 0};
constexpr EnemyVariantRule lakeGuayToTektite64{
    {ACTOR_EN_CROW, 0}, {ACTOR_EN_TITE, -2}, OBJECT_CROW, OBJECT_TITE, EnemyTerrain::Ground};
constexpr SpawnPosition rules64Room0Slot2[]{{1224, 180, -582}, {1248, 180, -606}, {1248, 180, -582}};
constexpr SpawnPosition rules64Room2Slot17[]{{-2053, -1239, 6671}};
constexpr SpawnPosition rules64Room2Slot24[]{{-1747, -1313, 3761}, {-1771, -1313, 3761}, {-1747, -1313, 3737}};
constexpr SpawnPosition rules64Room2Slot27[]{{-628, -1313, 3319}, {-652, -1313, 3319}, {-628, -1313, 3295}};
constexpr SpawnPosition rules64Room4Slot3[]{{1520, 300, -421}, {1544, 300, -445}};
constexpr SpawnPosition rules64Room4Slot4[]{{-666, 60, -33}, {-642, 60, -57}};
constexpr SpawnPosition rules64Room4Slot6[]{{-1130, 60, 9}, {-1106, 60, -15}};
constexpr SpawnPosition rules64Room4Slot9[]{{1116, 180, -1176}, {1140, 180, -1200}};
constexpr FlexibleSlot rules64Room0[]{
    {2, enemyVariants[0], SpawnProfile::ShallowHopper, rules64Room0Slot2, fountainTektiteDonor},
};
constexpr FlexibleSlot rules64Room2[]{
    {17, lakeGuayToTektite64, SpawnProfile::LandHopper, rules64Room2Slot17, {}},
    {24, enemyVariants[1], SpawnProfile::WaterTurret, rules64Room2Slot24, lakeChildOctorok64},
    {27, enemyVariants[1], SpawnProfile::WaterTurret, rules64Room2Slot27, lakeChildOctorok64},
};
constexpr FlexibleSlot rules64Room4[]{
    {2, enemyVariants[0], SpawnProfile::ShallowHopper, rules64Room0Slot2, fountainTektiteDonor},
    {3, enemyVariants[0], SpawnProfile::ShallowHopper, rules64Room4Slot3, fountainTektiteDonor},
    {4, enemyVariants[0], SpawnProfile::ShallowHopper, rules64Room4Slot4, fountainTektiteDonor},
    {6, enemyVariants[0], SpawnProfile::ShallowHopper, rules64Room4Slot6, fountainTektiteDonor},
    {9, enemyVariants[0], SpawnProfile::ShallowHopper, rules64Room4Slot9, fountainTektiteDonor},
};
constexpr FlexibleRoom rules64Rooms[]{
    {SCENE_ZORAS_RIVER, "scenes/shared/spot03_scene/spot03_room_0", false, 2, 0, 0, 6, 29,
     0xdc3021e9e4360c25ULL, rules64Room0, "scenes/shared/spot03_scene/spot03_room_0Set_000580", true, "", 0},
    {SCENE_ZORAS_RIVER, "scenes/shared/spot03_scene/spot03_room_0", false, 3, 0, 0, 6, 29,
     0xdc3021e9e4360c25ULL, rules64Room0, "scenes/shared/spot03_scene/spot03_room_0Set_000580", true, "", 0},
    {SCENE_LAKE_HYLIA, "scenes/shared/spot06_scene/spot06_room_0", false, 2, 0, 0, 6, 44,
     0x21921dad14d99cedULL, rules64Room2, "scenes/shared/spot06_scene/spot06_room_0Set_000520", true, "", 0},
    {SCENE_LAKE_HYLIA, "scenes/shared/spot06_scene/spot06_room_0", false, 3, 0, 0, 6, 44,
     0x21921dad14d99cedULL, rules64Room2, "scenes/shared/spot06_scene/spot06_room_0Set_000520", true, "", 0},
    {SCENE_ZORAS_RIVER, "scenes/shared/spot03_scene/spot03_room_0", true, 2, 0, 0, 6, 29,
     0xdc3021e9e4360c25ULL, rules64Room4, "scenes/shared/spot03_scene/spot03_room_0Set_000580", true, "", 0},
    {SCENE_ZORAS_RIVER, "scenes/shared/spot03_scene/spot03_room_0", true, 3, 0, 0, 6, 29,
     0xdc3021e9e4360c25ULL, rules64Room4, "scenes/shared/spot03_scene/spot03_room_0Set_000580", true, "", 0},
    {SCENE_LAKE_HYLIA, "scenes/shared/spot06_scene/spot06_room_0", true, 2, 0, 0, 6, 44,
     0x21921dad14d99cedULL, rules64Room2, "scenes/shared/spot06_scene/spot06_room_0Set_000520", true, "", 0},
    {SCENE_LAKE_HYLIA, "scenes/shared/spot06_scene/spot06_room_0", true, 3, 0, 0, 6, 44,
     0x21921dad14d99cedULL, rules64Room2, "scenes/shared/spot06_scene/spot06_room_0Set_000520", true, "", 0},
};
