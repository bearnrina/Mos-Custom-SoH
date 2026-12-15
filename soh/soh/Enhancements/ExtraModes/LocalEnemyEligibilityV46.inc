// These shared overworld rooms can resolve either stock archive's alternate header.
constexpr EnemyVariantRule kokiriBabaToScrub{
    {ACTOR_EN_DEKUBABA, 1}, {ACTOR_EN_DEKUNUTS, -256}, OBJECT_DEKUBABA, OBJECT_DEKUNUTS, EnemyTerrain::Ground};

constexpr SpawnPosition kokiriShelf[]{{-732, 120, 498}, {-756, 120, 474}};
constexpr FlexibleSlot kokiriAdultFlex[]{
    {7, kokiriBabaToScrub, SpawnProfile::GroundCrawler, {}},
    {8, kokiriBabaToScrub, SpawnProfile::GroundCrawler, kokiriShelf},
    {9, kokiriBabaToScrub, SpawnProfile::GroundCrawler, {}},
    {10, kokiriBabaToScrub, SpawnProfile::GroundCrawler, {}},
};

constexpr RegionalSpawnDonor fountainTektiteDonor{
    SCENE_ZORAS_FOUNTAIN, 0, "scenes/shared/spot08_scene/spot08_room_0"};
constexpr FlexibleSlot riverAdultFlex[]{
    {7, enemyVariants[0], SpawnProfile::ShallowHopper, {}, fountainTektiteDonor},
    {8, enemyVariants[0], SpawnProfile::ShallowHopper, {}, fountainTektiteDonor},
};

constexpr FlexibleRoom rules46Rooms[]{
    {SCENE_DEATH_MOUNTAIN_TRAIL, "scenes/shared/spot16_scene/spot16_room_0", std::nullopt, 2, 0, 0, 7, 54,
     0xa0f2b65fbd6de9e5ULL, trailFlex, "scenes/shared/spot16_scene/spot16_room_0Set_0003F0",
     false, "scenes/shared/spot16_scene/spot16_room_0Set_000470"},
    {SCENE_GRAVEYARD, "scenes/shared/spot02_scene/spot02_room_1", std::nullopt, 2, 0, 0, 6, 57,
     0x7267bab6f04843c7ULL, graveDayFlex, "scenes/shared/spot02_scene/spot02_room_1Set_000360",
     true, "scenes/shared/spot02_scene/spot02_room_1Set_000490"},
    {SCENE_GRAVEYARD, "scenes/shared/spot02_scene/spot02_room_1", std::nullopt, 3, 0, 0, 6, 57,
     0x6208d4d989177dc0ULL, graveNightFlex, "scenes/shared/spot02_scene/spot02_room_1Set_000750",
     true, "scenes/shared/spot02_scene/spot02_room_1Set_000880"},
    {SCENE_KOKIRI_FOREST, "scenes/shared/spot04_scene/spot04_room_0", std::nullopt, 2, 0, 0, 6, 36,
     0x09a68054ca81718bULL, kokiriAdultFlex, "scenes/shared/spot04_scene/spot04_room_0Set_0005A0",
     true, "scenes/shared/spot04_scene/spot04_room_0Set_0006B0"},
    {SCENE_ZORAS_RIVER, "scenes/shared/spot03_scene/spot03_room_0", std::nullopt, 2, 0, 0, 6, 29,
     0xdc3021e9e4360c25ULL, riverAdultFlex, "scenes/shared/spot03_scene/spot03_room_0Set_000580"},
};
