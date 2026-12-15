// Exact Rules 75 room and actor-list contracts.
// Both signed low bytes use the same standing behavior. The high byte preserves the native switch and flags.
constexpr EnemyVariantRule gibdoToStandingRedead75{{ACTOR_EN_RD, 0x7FFE}, {ACTOR_EN_RD, 0x7FFF},
                                                   OBJECT_RD, OBJECT_RD, EnemyTerrain::Ground};
constexpr FlexibleSlot rules75Slots0[]{
    {0, gibdoToStandingRedead75, SpawnProfile::StandingRedead, {}, {}, true},
    {1, gibdoToStandingRedead75, SpawnProfile::StandingRedead, {}, {}, true},
};
constexpr FlexibleRoomExit rules75Exits0[]{
    {18, 20, 46, {4388, -1363, -646}, -32768, 127},
    {21, 20, 9, {4388, -1363, -1406}, 0, 149},
};
constexpr FlexibleRoomExit rules75Exits1[]{
    {5, 7, 46, {3358, -543, 536}, 0, 127},
};
constexpr FlexibleSlot rules75Slots1[]{
    {0, gibdoToStandingRedead75, SpawnProfile::StandingRedead, {}, {}, true},
};
constexpr FlexibleRoomExit rules75Exits2[]{
    {20, 18, 9, {4388, -1363, -646}, 0, 63},
    {21, 20, 9, {4388, -1363, -1406}, 0, 149},
};
constexpr std::array<FlexibleRoom, 12> rules75ResidentRooms{{
    {SCENE_SHADOW_TEMPLE, "scenes/nonmq/HAKAdan_scene/HAKAdan_room_20", false, 2, 0, 23, 6, 11,
     0x46e523b103d4cd48ULL, rules75Slots0, "scenes/nonmq/HAKAdan_scene/HAKAdan_room_20", true, "", 1, rules75Exits0},
    {SCENE_SHADOW_TEMPLE, "scenes/nonmq/HAKAdan_scene/HAKAdan_room_20", false, 3, 0, 23, 6, 11,
     0x46e523b103d4cd48ULL, rules75Slots0, "scenes/nonmq/HAKAdan_scene/HAKAdan_room_20", true, "", 1, rules75Exits0},
    {SCENE_SHADOW_TEMPLE, "scenes/nonmq/HAKAdan_scene/HAKAdan_room_7", false, 2, 0, 23, 6, 5,
     0xe9f6dacb924fbdbdULL, rules75Slots0, "scenes/nonmq/HAKAdan_scene/HAKAdan_room_7", true, "", 1, rules75Exits1},
    {SCENE_SHADOW_TEMPLE, "scenes/nonmq/HAKAdan_scene/HAKAdan_room_7", false, 3, 0, 23, 6, 5,
     0xe9f6dacb924fbdbdULL, rules75Slots0, "scenes/nonmq/HAKAdan_scene/HAKAdan_room_7", true, "", 1, rules75Exits1},
    {SCENE_BOTTOM_OF_THE_WELL, "scenes/nonmq/HAKAdanCH_scene/HAKAdanCH_room_2", false, 0, 0, 15, 6, 15,
     0x269f2eebe8990e02ULL, rules75Slots1, "scenes/nonmq/HAKAdanCH_scene/HAKAdanCH_room_2", true, "", 1, {}},
    {SCENE_BOTTOM_OF_THE_WELL, "scenes/nonmq/HAKAdanCH_scene/HAKAdanCH_room_2", false, 1, 0, 15, 6, 15,
     0x269f2eebe8990e02ULL, rules75Slots1, "scenes/nonmq/HAKAdanCH_scene/HAKAdanCH_room_2", true, "", 1, {}},
    {SCENE_SHADOW_TEMPLE, "scenes/mq/HAKAdan_scene/HAKAdan_room_20", true, 2, 0, 23, 6, 11,
     0x0a6c8e841946acd9ULL, rules75Slots0, "scenes/mq/HAKAdan_scene/HAKAdan_room_20", true, "", 1, rules75Exits2},
    {SCENE_SHADOW_TEMPLE, "scenes/mq/HAKAdan_scene/HAKAdan_room_20", true, 3, 0, 23, 6, 11,
     0x0a6c8e841946acd9ULL, rules75Slots0, "scenes/mq/HAKAdan_scene/HAKAdan_room_20", true, "", 1, rules75Exits2},
    {SCENE_SHADOW_TEMPLE, "scenes/mq/HAKAdan_scene/HAKAdan_room_7", true, 2, 0, 23, 6, 6,
     0x2b34d7acc421730aULL, rules75Slots0, "scenes/mq/HAKAdan_scene/HAKAdan_room_7", true, "", 1, rules75Exits1},
    {SCENE_SHADOW_TEMPLE, "scenes/mq/HAKAdan_scene/HAKAdan_room_7", true, 3, 0, 23, 6, 6,
     0x2b34d7acc421730aULL, rules75Slots0, "scenes/mq/HAKAdan_scene/HAKAdan_room_7", true, "", 1, rules75Exits1},
    {SCENE_SPIRIT_TEMPLE, "scenes/mq/jyasinzou_scene/jyasinzou_room_21", true, 2, 0, 33, 6, 4,
     0xf3a64d6b261d4991ULL, rules75Slots1, "scenes/mq/jyasinzou_scene/jyasinzou_room_21", true, "", 1, {}},
    {SCENE_SPIRIT_TEMPLE, "scenes/mq/jyasinzou_scene/jyasinzou_room_21", true, 3, 0, 33, 6, 4,
     0xf3a64d6b261d4991ULL, rules75Slots1, "scenes/mq/jyasinzou_scene/jyasinzou_room_21", true, "", 1, {}},
}};
