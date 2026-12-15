// Stock signed MQ destinations with independently tested native combat.
constexpr SpawnPosition spiritLandingRules51[]{{790, 1543, -146}};
constexpr FlexibleSlot spiritHallRules51[]{{5, fireKeeseToSlug, SpawnProfile::GroundCrawler, spiritLandingRules51}};
constexpr FlexibleSlot shadowHallRules51[]{{3, likeLikeToPerchingKeese, SpawnProfile::PerchingFlight, {}}};
constexpr FlexibleRoom rules51Rooms[]{
    {SCENE_SPIRIT_TEMPLE, "scenes/mq/jyasinzou_scene/jyasinzou_room_23", true, 2, 0, 33, 6, 22,
     0x2e254429a783452eULL, spiritHallRules51},
    {SCENE_SHADOW_TEMPLE, "scenes/mq/HAKAdan_scene/HAKAdan_room_16", true, 2, 0, 23, 6, 23,
     0xe46797be2005d4a3ULL, shadowHallRules51},
};

