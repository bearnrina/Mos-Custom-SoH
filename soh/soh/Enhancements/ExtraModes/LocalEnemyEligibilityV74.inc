// Rules 74 exact stock room contracts.
constexpr EnemyVariantRule wallToCeiling74{{ACTOR_EN_SW, 0}, {ACTOR_EN_ST, 0}, OBJECT_ST, OBJECT_ST, EnemyTerrain::Ground};
constexpr SpawnPosition rules74WallRoomsSlots0Anchor1[]{{-1090, 583, -995}};
constexpr FlexibleSlot rules74WallRoomsSlots0[]{
    {1, wallToCeiling74, SpawnProfile::CeilingSkulltula, rules74WallRoomsSlots0Anchor1, {}, true},
};
constexpr FlexibleSlot rules74ClearRoomsSlots0[]{
    {2, fireToNormalKeese, SpawnProfile::AuthoredKeeseFlight, {}, {}, true},
    {3, fireToNormalKeese, SpawnProfile::AuthoredKeeseFlight, {}, {}, true},
};
constexpr FlexibleRoomExit rules74ShadowRoom14Exits[]{
    {14, 11, ACTOR_DOOR_SHUTTER, {1978, -1343, 1084}, 16384, 456},
};
constexpr SpawnPosition rules74AquaticRoomsSlots0Anchor25[]{{746, -1313, 3325}, {774, -1313, 3297}, {774, -1313, 3269}, {774, -1313, 3325}};
constexpr FlexibleSlot rules74AquaticRoomsSlots0[]{
    {25, enemyVariants[1], SpawnProfile::WaterTurret, rules74AquaticRoomsSlots0Anchor25, lakeChildOctorok64, false},
};
constexpr std::array<FlexibleRoom, 2> rules74ClearRooms{{
    {SCENE_SHADOW_TEMPLE, "scenes/nonmq/HAKAdan_scene/HAKAdan_room_14", false, 2, 0, 23, 6, 13,
     0xbf30674ee3eb36edULL, rules74ClearRoomsSlots0, "scenes/nonmq/HAKAdan_scene/HAKAdan_room_14", true, "", 1,
     rules74ShadowRoom14Exits},
    {SCENE_SHADOW_TEMPLE, "scenes/nonmq/HAKAdan_scene/HAKAdan_room_14", false, 3, 0, 23, 6, 13,
     0xbf30674ee3eb36edULL, rules74ClearRoomsSlots0, "scenes/nonmq/HAKAdan_scene/HAKAdan_room_14", true, "", 1,
     rules74ShadowRoom14Exits},
}};
constexpr std::array<FlexibleRoom, 2> rules74WallRooms{{
    {SCENE_SPIRIT_TEMPLE, "scenes/nonmq/jyasinzou_scene/jyasinzou_room_4", false, 2, 0, 33, 6, 14,
     0xe8a2b79f9e07db53ULL, rules74WallRoomsSlots0, "scenes/nonmq/jyasinzou_scene/jyasinzou_room_4", true, "", 1},
    {SCENE_SPIRIT_TEMPLE, "scenes/nonmq/jyasinzou_scene/jyasinzou_room_4", false, 3, 0, 33, 6, 14,
     0xe8a2b79f9e07db53ULL, rules74WallRoomsSlots0, "scenes/nonmq/jyasinzou_scene/jyasinzou_room_4", true, "", 1},
}};
constexpr std::array<FlexibleRoom, 4> rules74AquaticRooms{{
    {SCENE_LAKE_HYLIA, "scenes/shared/spot06_scene/spot06_room_0", false, 2, 0, 0, 6, 44,
     0x21921dad14d99cedULL, rules74AquaticRoomsSlots0, "scenes/shared/spot06_scene/spot06_room_0Set_000520", true, "", 0},
    {SCENE_LAKE_HYLIA, "scenes/shared/spot06_scene/spot06_room_0", false, 3, 0, 0, 6, 44,
     0x21921dad14d99cedULL, rules74AquaticRoomsSlots0, "scenes/shared/spot06_scene/spot06_room_0Set_000520", true, "", 0},
    {SCENE_LAKE_HYLIA, "scenes/shared/spot06_scene/spot06_room_0", true, 2, 0, 0, 6, 44,
     0x21921dad14d99cedULL, rules74AquaticRoomsSlots0, "scenes/shared/spot06_scene/spot06_room_0Set_000520", true, "", 0},
    {SCENE_LAKE_HYLIA, "scenes/shared/spot06_scene/spot06_room_0", true, 3, 0, 0, 6, 44,
     0x21921dad14d99cedULL, rules74AquaticRoomsSlots0, "scenes/shared/spot06_scene/spot06_room_0Set_000520", true, "", 0},
}};
