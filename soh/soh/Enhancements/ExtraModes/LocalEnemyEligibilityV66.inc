// Rules 66 extends the Guay pool at the exact Rules 65 destinations.
constexpr EnemyVariantRule guayToTektite66{
    {ACTOR_EN_CROW, 0}, {ACTOR_EN_TITE, -2}, OBJECT_CROW, OBJECT_TITE, EnemyTerrain::Ground};
constexpr SpawnPosition rules66Anchor4[]{{-1056, 0, 962}};
constexpr SpawnPosition rules66Anchor5[]{{-587, 0, 1203}};
constexpr SpawnPosition rules66Anchor6[]{{-727, 0, 789}};
constexpr SpawnPosition rules66Anchor7[]{{-1318, 0, 554}};
constexpr SpawnPosition rules66Anchor8[]{{-1865, 0, 687}};
constexpr SpawnPosition rules66Anchor9[]{{-70, 0, -2055}};
constexpr SpawnPosition rules66Anchor10[]{{-341, 0, -1892}};
constexpr SpawnPosition rules66Anchor11[]{{-708, 0, -2159}};
constexpr SpawnPosition rules66Anchor12[]{{-1108, 0, -884}};
constexpr SpawnPosition rules66Anchor13[]{{-1337, 0, -602}};
constexpr SpawnPosition rules66Anchor14[]{{1841, 0, 273}};
constexpr SpawnPosition rules66Anchor15[]{{1752, 0, 718}};
constexpr SpawnPosition rules66Anchor16[]{{1645, 0, 1207}};
constexpr SpawnPosition rules66Anchor17[]{{1343, 0, 1133}};
constexpr SpawnPosition rules66Anchor18[]{{-243, 0, 1670}};
constexpr SpawnPosition rules66ColossusGround[]{{-601, 427, 245}, {-601, 431, 209}, {-601, 435, 173}};
constexpr SpawnPosition rules66ColossusFlight[]{{-601, 492, 245}, {-601, 496, 209}, {-601, 500, 173}};
constexpr FlexibleSlot rules66Slots1[]{
    {8, guayToKeese65, SpawnProfile::OpenKeeseFlight, rules66ColossusFlight, {}, false, true},
    {8, guayToTektite66, SpawnProfile::LandHopper, rules66ColossusGround, {}, false, true},
    {9, guayToKeese65, SpawnProfile::OpenKeeseFlight, rules65Anchor2, {}, false, true},
    {10, guayToKeese65, SpawnProfile::OpenKeeseFlight, rules65Anchor3, {}, false, true},
};
constexpr FlexibleSlot rules66Slots2[]{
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
    {11, guayToTektite66, SpawnProfile::LandHopper, rules66Anchor5, {}, false, true},
    {12, guayToTektite66, SpawnProfile::LandHopper, rules66Anchor6, {}, false, true},
    {14, guayToTektite66, SpawnProfile::LandHopper, rules66Anchor8, {}, false, true},
    {15, guayToTektite66, SpawnProfile::LandHopper, rules66Anchor9, {}, false, true},
    {16, guayToTektite66, SpawnProfile::LandHopper, rules66Anchor10, {}, false, true},
    {17, guayToTektite66, SpawnProfile::LandHopper, rules66Anchor11, {}, false, true},
    {18, guayToTektite66, SpawnProfile::LandHopper, rules66Anchor12, {}, false, true},
    {19, guayToTektite66, SpawnProfile::LandHopper, rules66Anchor13, {}, false, true},
    {20, guayToTektite66, SpawnProfile::LandHopper, rules66Anchor14, {}, false, true},
    {21, guayToTektite66, SpawnProfile::LandHopper, rules66Anchor15, {}, false, true},
    {22, guayToTektite66, SpawnProfile::LandHopper, rules66Anchor16, {}, false, true},
    {23, guayToTektite66, SpawnProfile::LandHopper, rules66Anchor17, {}, false, true},
    {24, guayToTektite66, SpawnProfile::LandHopper, rules66Anchor18, {}, false, true},
};
constexpr FlexibleRoom rules66Rooms[]{
    {SCENE_GERUDO_VALLEY, "scenes/shared/spot09_scene/spot09_room_0", false, 2, 4, 0, 6, 51,
     0x89200d123130eb86ULL, rules65Slots0, "scenes/shared/spot09_scene/spot09_room_0Set_000310", true, "scenes/shared/spot09_scene/spot09_room_0Set_000500", 0},
    {SCENE_GERUDO_VALLEY, "scenes/shared/spot09_scene/spot09_room_0", false, 3, 4, 0, 6, 51,
     0x89200d123130eb86ULL, rules65Slots0, "scenes/shared/spot09_scene/spot09_room_0Set_000310", true, "scenes/shared/spot09_scene/spot09_room_0Set_000500", 0},
    {SCENE_DESERT_COLOSSUS, "scenes/shared/spot11_scene/spot11_room_0", false, 2, 2, 0, 7, 41,
     0x666149996e21f3ffULL, rules66Slots1, "scenes/shared/spot11_scene/spot11_room_0Set_000410", true, "", 0},
    {SCENE_DESERT_COLOSSUS, "scenes/shared/spot11_scene/spot11_room_0", false, 3, 2, 0, 7, 41,
     0x666149996e21f3ffULL, rules66Slots1, "scenes/shared/spot11_scene/spot11_room_0Set_000410", true, "", 0},
    {SCENE_LON_LON_RANCH, "scenes/shared/spot20_scene/spot20_room_0", false, 1, 4, 0, 6, 30,
     0x8ead3a16f11df9d1ULL, rules66Slots2, "scenes/shared/spot20_scene/spot20_room_0Set_000630", true, "", 0},
    {SCENE_GERUDO_VALLEY, "scenes/shared/spot09_scene/spot09_room_0", true, 2, 4, 0, 6, 51,
     0x89200d123130eb86ULL, rules65Slots0, "scenes/shared/spot09_scene/spot09_room_0Set_000500", true, "scenes/shared/spot09_scene/spot09_room_0Set_000310", 0},
    {SCENE_GERUDO_VALLEY, "scenes/shared/spot09_scene/spot09_room_0", true, 3, 4, 0, 6, 51,
     0x89200d123130eb86ULL, rules65Slots0, "scenes/shared/spot09_scene/spot09_room_0Set_000500", true, "scenes/shared/spot09_scene/spot09_room_0Set_000310", 0},
    {SCENE_DESERT_COLOSSUS, "scenes/shared/spot11_scene/spot11_room_0", true, 2, 2, 0, 7, 41,
     0x666149996e21f3ffULL, rules66Slots1, "scenes/shared/spot11_scene/spot11_room_0Set_000410", true, "", 0},
    {SCENE_DESERT_COLOSSUS, "scenes/shared/spot11_scene/spot11_room_0", true, 3, 2, 0, 7, 41,
     0x666149996e21f3ffULL, rules66Slots1, "scenes/shared/spot11_scene/spot11_room_0Set_000410", true, "", 0},
    {SCENE_LON_LON_RANCH, "scenes/shared/spot20_scene/spot20_room_0", true, 1, 4, 0, 6, 30,
     0x8ead3a16f11df9d1ULL, rules66Slots2, "scenes/shared/spot20_scene/spot20_room_0Set_000630", true, "", 0},
};
