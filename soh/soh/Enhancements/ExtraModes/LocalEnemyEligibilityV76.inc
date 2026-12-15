constexpr SpawnPosition rules76IceSlot6[]{{1, 0, -385}, {1, 0, -373}, {-11, 0, -361}};
constexpr EnemyVariantRule iceAmbushToWolfos76{{ACTOR_EN_FZ, -1}, {ACTOR_EN_WF, -255},
                                                OBJECT_FZ, OBJECT_WF, EnemyTerrain::Ground};
constexpr FlexibleSlot rules76BreadthSlots1[]{
    {6, iceAmbushToWolfos76, SpawnProfile::LandHopper, rules76IceSlot6},
};
constexpr std::array<FlexibleRoom, 1> rules76IceRooms{{
    {SCENE_ICE_CAVERN, "scenes/mq/ice_doukutu_scene/ice_doukutu_room_3", true, 2, 1, 12, 7, 19,
     0xc4c129e5c15fa234ULL, rules76BreadthSlots1, "scenes/mq/ice_doukutu_scene/ice_doukutu_room_3", true, "", 1, {}},
}};
constexpr FlexibleRoomExit rules76JabuExits[]{
    {9, 7, 46, {1060, -260, -4683}, -16384, 156},
};
constexpr FlexibleSlot rules76JabuSlots[]{
    {0, stingerToBiri69, SpawnProfile::JabuRoomAir, {}, {}, false, true},
    {0, stingerToBubble69, SpawnProfile::JabuRoomAir, {}, {}, false, true},
    {1, stingerToBiri69, SpawnProfile::JabuRoomAir, {}, {}, false, true},
    {1, stingerToBubble69, SpawnProfile::JabuRoomAir, {}, {}, false, true},
    {2, stingerToBiri69, SpawnProfile::JabuRoomAir, {}, {}, false, true},
    {2, stingerToBubble69, SpawnProfile::JabuRoomAir, {}, {}, false, true},
    {3, stingerToBiri69, SpawnProfile::JabuRoomAir, {}, {}, false, true},
    {3, stingerToBubble69, SpawnProfile::JabuRoomAir, {}, {}, false, true},
};
constexpr std::array<FlexibleRoom, 4> rules76JabuRooms{{
    {SCENE_JABU_JABU, "scenes/nonmq/bdan_scene/bdan_room_9", false, 0, 0, 22, 7, 5,
     0xb5abeb613382b40bULL, rules76JabuSlots, "scenes/nonmq/bdan_scene/bdan_room_9", true, "", 1, rules76JabuExits},
    {SCENE_JABU_JABU, "scenes/nonmq/bdan_scene/bdan_room_9", false, 1, 0, 22, 7, 5,
     0xb5abeb613382b40bULL, rules76JabuSlots, "scenes/nonmq/bdan_scene/bdan_room_9", true, "", 1, rules76JabuExits},
    {SCENE_JABU_JABU, "scenes/nonmq/bdan_scene/bdan_room_9", false, 2, 0, 22, 7, 5,
     0xb5abeb613382b40bULL, rules76JabuSlots, "scenes/nonmq/bdan_scene/bdan_room_9", true, "", 1, rules76JabuExits},
    {SCENE_JABU_JABU, "scenes/nonmq/bdan_scene/bdan_room_9", false, 3, 0, 22, 7, 5,
     0xb5abeb613382b40bULL, rules76JabuSlots, "scenes/nonmq/bdan_scene/bdan_room_9", true, "", 1, rules76JabuExits},
}};
