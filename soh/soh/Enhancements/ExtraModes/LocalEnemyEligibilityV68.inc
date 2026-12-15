// Use the native room bank and unchanged positions for independent adult Market enemies.
// Preserve the source's no-freeze and switch flags. Sitting variants keep their authored behavior.
constexpr EnemyVariantRule marketRedeadToGibdo68{
    {ACTOR_EN_RD, -32512}, {ACTOR_EN_RD, -32514}, OBJECT_RD, OBJECT_RD, EnemyTerrain::Ground};
constexpr FlexibleSlot rules68Market[] {
    {0, marketRedeadToGibdo68, SpawnProfile::GroundCrawler, {}, {}, true},
    {1, marketRedeadToGibdo68, SpawnProfile::GroundCrawler, {}, {}, true},
    {2, marketRedeadToGibdo68, SpawnProfile::GroundCrawler, {}, {}, true},
    {4, marketRedeadToGibdo68, SpawnProfile::GroundCrawler, {}, {}, true},
    {7, marketRedeadToGibdo68, SpawnProfile::GroundCrawler, {}, {}, true},
};
constexpr SpawnPosition rules68Trail10[]{{-1996, 397, 767}, {-1940, 397, 767},
                                         {-2024, 393, 795}, {-1968, 393, 795}};
constexpr SpawnPosition rules68Trail12[]{{-1776, 724, -131}, {-1720, 724, -131},
                                         {-1804, 719, -159}, {-1748, 723, -159}};
constexpr FlexibleSlot rules68TrailChild[] {
    {10, trailRedBlue63, SpawnProfile::LandHopper, rules68Trail10, {}, true},
    {12, trailRedBlue63, SpawnProfile::LandHopper, rules68Trail12, {}, true},
};
constexpr FlexibleSlot rules68TrailAdult[] {
    {6, trailRedBlue63, SpawnProfile::LandHopper, {}, {}, true},
};
constexpr FlexibleRoom rules68Rooms[] {
    {SCENE_MARKET_RUINS, "scenes/shared/market_ruins_scene/market_ruins_room_0", {}, 2, 4, 0, 6, 8,
     0xfbaec305dc7e1bf3ULL, rules68Market, "", false, "", 0},
    {SCENE_DEATH_MOUNTAIN_TRAIL, "scenes/shared/spot16_scene/spot16_room_0", {}, 0, 0, 0, 8, 52,
     0xe3e4fea1d6f2da74ULL, rules68TrailChild, "", false, "", 0},
    {SCENE_DEATH_MOUNTAIN_TRAIL, "scenes/shared/spot16_scene/spot16_room_0", false, 2, 0, 0, 7, 54,
     0xa0f2b65fbd6de9e5ULL, rules68TrailAdult, "scenes/shared/spot16_scene/spot16_room_0Set_0003F0", false, "", 0},
    {SCENE_DEATH_MOUNTAIN_TRAIL, "scenes/shared/spot16_scene/spot16_room_0", true, 2, 0, 0, 7, 54,
     0xa0f2b65fbd6de9e5ULL, rules68TrailAdult, "scenes/shared/spot16_scene/spot16_room_0Set_000470", false,
     "scenes/shared/spot16_scene/spot16_room_0Set_0003F0", 0},
};

// Ranch variants share the Blue Tektite bank already reserved for the other Guays.
constexpr SpawnPosition rules68Ranch10[]{{-1056, 0, 962}, {-1084, 0, 934},
                                         {-1084, 0, 990}, {-1028, 0, 934}};
constexpr auto rules68RanchSlots = [] {
    std::array<FlexibleSlot, rules67RanchSlots.size() + 1> slots{};
    std::ranges::copy(rules67RanchSlots, slots.begin());
    slots.back() = {10, guayToTektite66, SpawnProfile::LandHopper, rules68Ranch10, {}, false, true};
    return slots;
}();
constexpr auto rules68RegionalRooms = [] {
    auto rooms = rules67Rooms;
    for (auto& room : rooms) {
        if (room.scene == SCENE_LON_LON_RANCH) room.candidates = rules68RanchSlots;
    }
    return rooms;
}();
