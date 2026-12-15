// The eastern landing was certified separately from the Rules 44 western landing.
constexpr SpawnPosition fireHallEastRules50[]{{-2078, 4180, -886}};
constexpr FlexibleSlot fireHallRules50[]{
    fireHallFlex[0],
    {1, fireKeeseToSlug, SpawnProfile::GroundCrawler, fireHallEastRules50},
};
constexpr FlexibleRoom rules50Rooms[]{
    {SCENE_FIRE_TEMPLE, "scenes/nonmq/HIDAN_scene/HIDAN_room_14", false, 2, 2, 37, 6, 10,
     0x939f4c79bc33afc0ULL, fireHallRules50},
};
