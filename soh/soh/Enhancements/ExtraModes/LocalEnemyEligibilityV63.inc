// Authenticated Rules 63 stock room setups and authored-position variant contracts.
constexpr EnemyVariantRule trailRedBlue63{{ACTOR_EN_TITE, -1}, {ACTOR_EN_TITE, -2}, OBJECT_TITE, OBJECT_TITE, EnemyTerrain::Ground};
constexpr EnemyVariantRule babaNormal63{{ACTOR_EN_DEKUBABA, 1}, {ACTOR_EN_DEKUBABA, 0}, OBJECT_DEKUBABA, OBJECT_DEKUBABA, EnemyTerrain::Ground};

constexpr FlexibleSlot rules63Room2[]{
    {5, babaNormal63, SpawnProfile::GroundCrawler, {}, {}, true},
};
constexpr FlexibleSlot rules63Room6[]{
    {4, babaNormal63, SpawnProfile::GroundCrawler, {}, {}, true},
    {5, babaNormal63, SpawnProfile::GroundCrawler, {}, {}, true},
};
constexpr FlexibleSlot rules63Room8[]{
    {2, babaNormal63, SpawnProfile::GroundCrawler, {}, {}, true},
    {3, babaNormal63, SpawnProfile::GroundCrawler, {}, {}, true},
    {5, babaNormal63, SpawnProfile::GroundCrawler, {}, {}, true},
    {6, babaNormal63, SpawnProfile::GroundCrawler, {}, {}, true},
    {7, babaNormal63, SpawnProfile::GroundCrawler, {}, {}, true},
};
constexpr FlexibleSlot rules63Room9[]{
    {9, trailRedBlue63, SpawnProfile::LandHopper, {}, {}, true},
    {11, trailRedBlue63, SpawnProfile::LandHopper, {}, {}, true},
};
constexpr FlexibleSlot rules63Room11[]{
    {8, trailRedBlue63, SpawnProfile::LandHopper, {}, {}, true},
};

constexpr FlexibleRoom rules63Rooms[]{
    {SCENE_FOREST_TEMPLE, "scenes/nonmq/Bmori1_scene/Bmori1_room_7", false, 2, 0, 29, 6, 11,
     0xe11487fdbe26c758ULL, rules63Room2, "", true, "", 1},
    {SCENE_FOREST_TEMPLE, "scenes/nonmq/Bmori1_scene/Bmori1_room_7", false, 3, 0, 29, 6, 11,
     0xe11487fdbe26c758ULL, rules63Room2, "", true, "", 1},
    {SCENE_FOREST_TEMPLE, "scenes/nonmq/Bmori1_scene/Bmori1_room_8", false, 2, 0, 29, 6, 11,
     0xeac1ae60ac756778ULL, rules63Room6, "", true, "", 1},
    {SCENE_FOREST_TEMPLE, "scenes/nonmq/Bmori1_scene/Bmori1_room_8", false, 3, 0, 29, 6, 11,
     0xeac1ae60ac756778ULL, rules63Room6, "", true, "", 1},
    {SCENE_KOKIRI_FOREST, "scenes/shared/spot04_scene/spot04_room_1", false, 2, 0, 0, 6, 10,
     0xf1f7a77dbc9d5eccULL, rules63Room8, "scenes/shared/spot04_scene/spot04_room_1Set_000140", true, "", 0},
    {SCENE_DEATH_MOUNTAIN_TRAIL, "scenes/shared/spot16_scene/spot16_room_0", false, 0, 0, 0, 8, 52,
     0xe3e4fea1d6f2da74ULL, rules63Room9, "", true, "", 0},
    {SCENE_DEATH_MOUNTAIN_TRAIL, "scenes/shared/spot16_scene/spot16_room_0", false, 1, 0, 0, 8, 52,
     0xe3e4fea1d6f2da74ULL, rules63Room9, "", true, "", 0},
    {SCENE_DEATH_MOUNTAIN_TRAIL, "scenes/shared/spot16_scene/spot16_room_0", false, 2, 0, 0, 7, 54,
     0xa0f2b65fbd6de9e5ULL, rules63Room11, "scenes/shared/spot16_scene/spot16_room_0Set_0003F0", true, "", 0},
    {SCENE_DEATH_MOUNTAIN_TRAIL, "scenes/shared/spot16_scene/spot16_room_0", false, 3, 0, 0, 7, 54,
     0xa0f2b65fbd6de9e5ULL, rules63Room11, "scenes/shared/spot16_scene/spot16_room_0Set_0003F0", true, "", 0},
    {SCENE_FOREST_TEMPLE, "scenes/mq/Bmori1_scene/Bmori1_room_7", true, 2, 0, 29, 6, 18,
     0xb5332c8759157381ULL, rules63Room6, "", true, "", 1},
    {SCENE_FOREST_TEMPLE, "scenes/mq/Bmori1_scene/Bmori1_room_7", true, 3, 0, 29, 6, 18,
     0xb5332c8759157381ULL, rules63Room6, "", true, "", 1},
    {SCENE_KOKIRI_FOREST, "scenes/shared/spot04_scene/spot04_room_1", true, 2, 0, 0, 6, 10,
     0xf1f7a77dbc9d5eccULL, rules63Room8, "scenes/shared/spot04_scene/spot04_room_1Set_000160", true, "scenes/shared/spot04_scene/spot04_room_1Set_000140", 0},
    {SCENE_DEATH_MOUNTAIN_TRAIL, "scenes/shared/spot16_scene/spot16_room_0", true, 0, 0, 0, 8, 52,
     0xe3e4fea1d6f2da74ULL, rules63Room9, "", true, "", 0},
    {SCENE_DEATH_MOUNTAIN_TRAIL, "scenes/shared/spot16_scene/spot16_room_0", true, 1, 0, 0, 8, 52,
     0xe3e4fea1d6f2da74ULL, rules63Room9, "", true, "", 0},
    {SCENE_DEATH_MOUNTAIN_TRAIL, "scenes/shared/spot16_scene/spot16_room_0", true, 2, 0, 0, 7, 54,
     0xa0f2b65fbd6de9e5ULL, rules63Room11, "scenes/shared/spot16_scene/spot16_room_0Set_000470", true, "scenes/shared/spot16_scene/spot16_room_0Set_0003F0", 0},
    {SCENE_DEATH_MOUNTAIN_TRAIL, "scenes/shared/spot16_scene/spot16_room_0", true, 3, 0, 0, 7, 54,
     0xa0f2b65fbd6de9e5ULL, rules63Room11, "scenes/shared/spot16_scene/spot16_room_0Set_000470", true, "scenes/shared/spot16_scene/spot16_room_0Set_0003F0", 0},
};
