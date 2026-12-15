// Exact stock setups with independently qualified native variants.
constexpr EnemyVariantRule guayToKeese65{
    {ACTOR_EN_CROW, 0}, {ACTOR_EN_FIREFLY, 2}, OBJECT_CROW, OBJECT_FIREFLY, EnemyTerrain::Ground};
constexpr SpawnPosition rules65Anchor0[]{{-107, -2800, 1675}, {-179, -2800, 1627}, {61, -2800, 1531}};
constexpr SpawnPosition rules65Anchor1[]{{-72, -2200, -498}, {-48, -2200, -522}};
constexpr SpawnPosition rules65Anchor2[]{{1535, 205, 121}};
constexpr SpawnPosition rules65Anchor3[]{{2464, 156, -485}};
constexpr SpawnPosition rules65Anchor4[]{{-1056, 65, 962}};
constexpr SpawnPosition rules65Anchor5[]{{-587, 65, 1203}};
constexpr SpawnPosition rules65Anchor6[]{{-727, 65, 789}};
constexpr SpawnPosition rules65Anchor7[]{{-1318, 65, 554}};
constexpr SpawnPosition rules65Anchor8[]{{-1865, 65, 687}};
constexpr SpawnPosition rules65Anchor9[]{{-70, 65, -2055}};
constexpr SpawnPosition rules65Anchor10[]{{-341, 65, -1892}};
constexpr SpawnPosition rules65Anchor11[]{{-708, 65, -2159}};
constexpr SpawnPosition rules65Anchor12[]{{-1108, 65, -884}};
constexpr SpawnPosition rules65Anchor13[]{{-1337, 65, -602}};
constexpr SpawnPosition rules65Anchor14[]{{1841, 65, 273}};
constexpr SpawnPosition rules65Anchor15[]{{1752, 65, 718}};
constexpr SpawnPosition rules65Anchor16[]{{1645, 65, 1207}};
constexpr SpawnPosition rules65Anchor17[]{{1343, 65, 1133}};
constexpr SpawnPosition rules65Anchor18[]{{-243, 65, 1670}};
constexpr FlexibleSlot rules65Slots0[]{
    {5, enemyVariants[0], SpawnProfile::ShallowHopper, rules65Anchor0, {}, false, true},
    {6, enemyVariants[0], SpawnProfile::ShallowHopper, rules65Anchor1, {}, false, true},
};
constexpr FlexibleSlot rules65Slots1[]{
    {9, guayToKeese65, SpawnProfile::OpenKeeseFlight, rules65Anchor2, {}, false, true},
    {10, guayToKeese65, SpawnProfile::OpenKeeseFlight, rules65Anchor3, {}, false, true},
};
constexpr FlexibleSlot rules65Slots2[]{
    {10, guayToKeese65, SpawnProfile::OpenKeeseFlight, rules65Anchor4, {}, false, true},
    {11, guayToKeese65, SpawnProfile::OpenKeeseFlight, rules65Anchor5, {}, false, true},
    {12, guayToKeese65, SpawnProfile::OpenKeeseFlight, rules65Anchor6, {}, false, true},
    {13, guayToKeese65, SpawnProfile::OpenKeeseFlight, rules65Anchor7, {}, false, true},
    {14, guayToKeese65, SpawnProfile::OpenKeeseFlight, rules65Anchor8, {}, false, true},
    {15, guayToKeese65, SpawnProfile::OpenKeeseFlight, rules65Anchor9, {}, false, true},
    {16, guayToKeese65, SpawnProfile::OpenKeeseFlight, rules65Anchor10, {}, false, true},
    {17, guayToKeese65, SpawnProfile::OpenKeeseFlight, rules65Anchor11, {}, false, true},
    {18, guayToKeese65, SpawnProfile::OpenKeeseFlight, rules65Anchor12, {}, false, true},
    {19, guayToKeese65, SpawnProfile::OpenKeeseFlight, rules65Anchor13, {}, false, true},
    {20, guayToKeese65, SpawnProfile::OpenKeeseFlight, rules65Anchor14, {}, false, true},
    {21, guayToKeese65, SpawnProfile::OpenKeeseFlight, rules65Anchor15, {}, false, true},
    {22, guayToKeese65, SpawnProfile::OpenKeeseFlight, rules65Anchor16, {}, false, true},
    {23, guayToKeese65, SpawnProfile::OpenKeeseFlight, rules65Anchor17, {}, false, true},
    {24, guayToKeese65, SpawnProfile::OpenKeeseFlight, rules65Anchor18, {}, false, true},
};
constexpr FlexibleRoom rules65Rooms[]{
    {SCENE_GERUDO_VALLEY, "scenes/shared/spot09_scene/spot09_room_0", false, 2, 4, 0, 6, 51,
     0x89200d123130eb86ULL, rules65Slots0, "scenes/shared/spot09_scene/spot09_room_0Set_000310", true, "scenes/shared/spot09_scene/spot09_room_0Set_000500", 0},
    {SCENE_GERUDO_VALLEY, "scenes/shared/spot09_scene/spot09_room_0", false, 3, 4, 0, 6, 51,
     0x89200d123130eb86ULL, rules65Slots0, "scenes/shared/spot09_scene/spot09_room_0Set_000310", true, "scenes/shared/spot09_scene/spot09_room_0Set_000500", 0},
    {SCENE_DESERT_COLOSSUS, "scenes/shared/spot11_scene/spot11_room_0", false, 2, 2, 0, 7, 41,
     0x666149996e21f3ffULL, rules65Slots1, "scenes/shared/spot11_scene/spot11_room_0Set_000410", true, "", 0},
    {SCENE_DESERT_COLOSSUS, "scenes/shared/spot11_scene/spot11_room_0", false, 3, 2, 0, 7, 41,
     0x666149996e21f3ffULL, rules65Slots1, "scenes/shared/spot11_scene/spot11_room_0Set_000410", true, "", 0},
    {SCENE_LON_LON_RANCH, "scenes/shared/spot20_scene/spot20_room_0", false, 1, 4, 0, 6, 30,
     0x8ead3a16f11df9d1ULL, rules65Slots2, "scenes/shared/spot20_scene/spot20_room_0Set_000630", true, "", 0},
    {SCENE_GERUDO_VALLEY, "scenes/shared/spot09_scene/spot09_room_0", true, 2, 4, 0, 6, 51,
     0x89200d123130eb86ULL, rules65Slots0, "scenes/shared/spot09_scene/spot09_room_0Set_000500", true, "scenes/shared/spot09_scene/spot09_room_0Set_000310", 0},
    {SCENE_GERUDO_VALLEY, "scenes/shared/spot09_scene/spot09_room_0", true, 3, 4, 0, 6, 51,
     0x89200d123130eb86ULL, rules65Slots0, "scenes/shared/spot09_scene/spot09_room_0Set_000500", true, "scenes/shared/spot09_scene/spot09_room_0Set_000310", 0},
    {SCENE_DESERT_COLOSSUS, "scenes/shared/spot11_scene/spot11_room_0", true, 2, 2, 0, 7, 41,
     0x666149996e21f3ffULL, rules65Slots1, "scenes/shared/spot11_scene/spot11_room_0Set_000410", true, "", 0},
    {SCENE_DESERT_COLOSSUS, "scenes/shared/spot11_scene/spot11_room_0", true, 3, 2, 0, 7, 41,
     0x666149996e21f3ffULL, rules65Slots1, "scenes/shared/spot11_scene/spot11_room_0Set_000410", true, "", 0},
    {SCENE_LON_LON_RANCH, "scenes/shared/spot20_scene/spot20_room_0", true, 1, 4, 0, 6, 30,
     0x8ead3a16f11df9d1ULL, rules65Slots2, "scenes/shared/spot20_scene/spot20_room_0Set_000630", true, "", 0},
};
