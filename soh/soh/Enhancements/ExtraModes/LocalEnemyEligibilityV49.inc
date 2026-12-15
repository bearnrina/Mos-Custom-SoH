// Regional extensions for the signed stock room setups in Rules 49.
constexpr FlexibleSlot meadowRules49[]{
    meadowFlex[0], meadowFlex[1], meadowFlex[2], meadowFlex[3],
    {9, tripleScrubToWithered, SpawnProfile::GroundCrawler, {}, meadowDonor},
};
constexpr SpawnPosition graveCentralRules49[]{{-378, 121, -212}, {-402, 120, -188}};
constexpr FlexibleSlot graveNightRules49[]{
    graveNightFlex[0], graveNightFlex[1],
    {13, gravePoeToKeese, SpawnProfile::PerchingFlight, graveCentralRules49},
};
constexpr FlexibleRoom rules49Rooms[]{
    {SCENE_SACRED_FOREST_MEADOW, "scenes/shared/spot05_scene/spot05_room_0", std::nullopt,
     0, 0, 0, 7, 27, 0x1bd213eea5fb0ea0ULL, meadowRules49},
    {SCENE_GRAVEYARD, "scenes/shared/spot02_scene/spot02_room_1", std::nullopt, 3, 0, 0, 6, 57,
     0x6208d4d989177dc0ULL, graveNightRules49, "scenes/shared/spot02_scene/spot02_room_1Set_000750",
     true, "scenes/shared/spot02_scene/spot02_room_1Set_000880"},
};
