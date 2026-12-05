// Adult-day Master Quest Ice Cavern. Flight variants keep their authored transforms.
constexpr EnemyVariantRule iceKeeseToResidentFlight{
    {ACTOR_EN_FIREFLY, 4}, {ACTOR_EN_FIREFLY, 2}, OBJECT_FIREFLY, OBJECT_FIREFLY, EnemyTerrain::JabuAir};
constexpr FlexibleSlot rules59IceSlots[] {
    {3, iceKeeseToResidentFlight, SpawnProfile::ResidentKeeseFlight, {}},
    {4, iceKeeseToResidentFlight, SpawnProfile::ResidentKeeseFlight, {}},
};
constexpr FlexibleRoom rules59Rooms[] {
    {SCENE_ICE_CAVERN, "scenes/mq/ice_doukutu_scene/ice_doukutu_room_6", true, 2, 1, 12, 7, 7,
     0xaef963fd859b9c89ULL, rules59IceSlots, "", true},
};
