// Adult-day Master Quest Ice Cavern. Both perches have completed native combat.
constexpr SpawnPosition rules58IcePerch5[]{{-1776, 0, -832}};
constexpr SpawnPosition rules58IcePerch6[]{{-1602, 0, -638}};
constexpr FlexibleSlot rules58IceSlots[] {
    {5, iceKeeseToResidentPerch, SpawnProfile::ResidentKeesePerch, rules58IcePerch5},
    {6, iceKeeseToResidentPerch, SpawnProfile::ResidentKeesePerch, rules58IcePerch6},
};
constexpr FlexibleRoom rules58Rooms[] {
    {SCENE_ICE_CAVERN, "scenes/mq/ice_doukutu_scene/ice_doukutu_room_5", true, 2, 1, 12, 7, 18,
     0x84cfac07b2d3186dULL, rules58IceSlots, "", true},
};
