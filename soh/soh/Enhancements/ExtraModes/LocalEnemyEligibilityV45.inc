// Stock overworld room signatures with nearby alternatives for the live terrain checks.
constexpr RegionalSpawnDonor ranchGuayDonor{SCENE_LON_LON_RANCH, 0, "scenes/shared/spot20_scene/spot20_room_0"};
constexpr RegionalSpawnDonor craterBubbleDonor{
    SCENE_DEATH_MOUNTAIN_CRATER, 1, "scenes/shared/spot17_scene/spot17_room_1"};

constexpr EnemyVariantRule fieldPeahatToGuay{
    {ACTOR_EN_PEEHAT, -1}, {ACTOR_EN_CROW, 0}, OBJECT_PEEHAT, OBJECT_CROW, EnemyTerrain::JabuAir};
constexpr EnemyVariantRule trailTektiteToBubble{
    {ACTOR_EN_TITE, -1}, {ACTOR_EN_BB, -2}, OBJECT_TITE, OBJECT_BB, EnemyTerrain::JabuAir};
constexpr EnemyVariantRule gravePoeToKeese{
    {ACTOR_EN_POH, 0}, {ACTOR_EN_FIREFLY, 3}, OBJECT_POH, OBJECT_FIREFLY, EnemyTerrain::JabuAir};

constexpr SpawnPosition fieldWest[]{{-1097, -388, 9882}, {-1097, -402, 10002}};
constexpr SpawnPosition fieldSouth[]{{523, -429, 11286}, {595, -419, 11214}};
constexpr SpawnPosition fieldSoutheast[]{{1451, -457, 12374}, {1523, -451, 12302}};
constexpr SpawnPosition fieldEast[]{{3185, -197, 7642}, {3257, -186, 7570}};
constexpr FlexibleSlot fieldFlex[]{
    {5, fieldPeahatToGuay, SpawnProfile::OpenFlight, fieldWest, ranchGuayDonor},
    {6, fieldPeahatToGuay, SpawnProfile::OpenFlight, fieldSouth, ranchGuayDonor},
    {7, fieldPeahatToGuay, SpawnProfile::OpenFlight, fieldSoutheast, ranchGuayDonor},
    {8, fieldPeahatToGuay, SpawnProfile::OpenFlight, fieldEast, ranchGuayDonor},
};
constexpr SpawnPosition trailLowerShelf[]{{-1902, 263, 1914}, {-1902, 263, 1938}};
constexpr FlexibleSlot trailFlex[]{
    {7, trailTektiteToBubble, SpawnProfile::PerchingFlight, trailLowerShelf, craterBubbleDonor},
};
constexpr SpawnPosition graveWestPoe[]{{-390, 61, 673}, {-366, 61, 673}};
constexpr SpawnPosition graveEastPoe[]{{520, 180, 310}, {520, 180, 334}};
constexpr FlexibleSlot graveDayFlex[]{
    {12, gravePoeToKeese, SpawnProfile::PerchingFlight, graveWestPoe},
    {14, gravePoeToKeese, SpawnProfile::PerchingFlight, graveEastPoe},
};
constexpr FlexibleSlot graveNightFlex[]{
    {14, gravePoeToKeese, SpawnProfile::PerchingFlight, graveWestPoe},
    {12, gravePoeToKeese, SpawnProfile::PerchingFlight, graveEastPoe},
};
constexpr FlexibleSlot fountainFlex[]{{50, enemyVariants[1], SpawnProfile::WaterTurret, {}}};

constexpr FlexibleRoom rules45Rooms[]{
    {SCENE_HYRULE_FIELD, "scenes/shared/spot00_scene/spot00_room_0", std::nullopt, 1, 0, 0, 7, 71,
     0x72d699344aa3480cULL, fieldFlex, "scenes/shared/spot00_scene/spot00_room_0Set_000C50", true},
    {SCENE_DEATH_MOUNTAIN_TRAIL, "scenes/shared/spot16_scene/spot16_room_0", false, 2, 0, 0, 7, 54,
     0xa0f2b65fbd6de9e5ULL, trailFlex, "scenes/shared/spot16_scene/spot16_room_0Set_0003F0"},
    {SCENE_DEATH_MOUNTAIN_TRAIL, "scenes/shared/spot16_scene/spot16_room_0", true, 2, 0, 0, 7, 54,
     0xa0f2b65fbd6de9e5ULL, trailFlex, "scenes/shared/spot16_scene/spot16_room_0Set_000470"},
    {SCENE_GRAVEYARD, "scenes/shared/spot02_scene/spot02_room_1", false, 2, 0, 0, 6, 57,
     0x7267bab6f04843c7ULL, graveDayFlex, "scenes/shared/spot02_scene/spot02_room_1Set_000360", true},
    {SCENE_GRAVEYARD, "scenes/shared/spot02_scene/spot02_room_1", true, 2, 0, 0, 6, 57,
     0x7267bab6f04843c7ULL, graveDayFlex, "scenes/shared/spot02_scene/spot02_room_1Set_000490", true},
    {SCENE_GRAVEYARD, "scenes/shared/spot02_scene/spot02_room_1", false, 3, 0, 0, 6, 57,
     0x6208d4d989177dc0ULL, graveNightFlex, "scenes/shared/spot02_scene/spot02_room_1Set_000750", true},
    {SCENE_GRAVEYARD, "scenes/shared/spot02_scene/spot02_room_1", true, 3, 0, 0, 6, 57,
     0x6208d4d989177dc0ULL, graveNightFlex, "scenes/shared/spot02_scene/spot02_room_1Set_000880", true},
    {SCENE_ZORAS_FOUNTAIN, "scenes/shared/spot08_scene/spot08_room_0", std::nullopt, 2, 1, 0, 6, 54,
     0x6a84e2a9101a27faULL, fountainFlex, "scenes/shared/spot08_scene/spot08_room_0Set_000330"},
};
