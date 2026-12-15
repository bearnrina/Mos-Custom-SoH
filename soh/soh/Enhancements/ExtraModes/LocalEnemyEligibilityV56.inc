// Adult-day Original Fire Temple room 10 with the prior two placements retained.
constexpr SpawnPosition fireTemplePerch14[]{{-1866, 2800, -1029}};
constexpr FlexibleSlot rules56FireSlots[]{
    {14, fireKeeseToPerchingKeese, SpawnProfile::PerchingFlight, fireTemplePerch14},
    rules54FireSlots[0],
    rules54FireSlots[1],
};
constexpr FlexibleRoom rules56Rooms[]{
    {SCENE_FIRE_TEMPLE, "scenes/nonmq/HIDAN_scene/HIDAN_room_10", false, 2, 2, 37, 6, 62,
     0x9b083690ddbf3761ULL, rules56FireSlots, "", true},
};
