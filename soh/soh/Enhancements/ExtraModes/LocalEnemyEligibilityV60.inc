// Adult-day Original Ice Cavern. Both elevated anchors completed native combat and retirement.
constexpr SpawnPosition rules60IceFlight17[]{{-1585, 374, 560}};
constexpr SpawnPosition rules60IceFlight18[]{{-1532, 337, 310}};
constexpr FlexibleSlot rules60IceSlots[] {
    {17, freezardToIceKeese, SpawnProfile::ElevatedIceKeese, rules60IceFlight17},
    {18, freezardToIceKeese, SpawnProfile::ElevatedIceKeese, rules60IceFlight18},
};
constexpr FlexibleRoom rules60Rooms[] {
    {SCENE_ICE_CAVERN, "scenes/nonmq/ice_doukutu_scene/ice_doukutu_room_6", false, 2, 1, 12, 7, 19,
     0x839c95b16df152abULL, rules60IceSlots, "", true},
};
