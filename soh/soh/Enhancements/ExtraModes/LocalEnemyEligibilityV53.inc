// Exact stock layouts and setup layers qualified at H9 checkpoints.
// Diagnostic checkpoint evidence. Release progression and lifecycle gates remain open.
constexpr FlexibleSlot h9ContinuationTrial0[]{
    {12, fireBubbleToKeese, SpawnProfile::PerchingFlight, {}},
    {13, fireBubbleToKeese, SpawnProfile::PerchingFlight, {}},
    {14, fireBubbleToKeese, SpawnProfile::PerchingFlight, {}},
    {15, fireBubbleToKeese, SpawnProfile::PerchingFlight, {}},
    {16, fireBubbleToKeese, SpawnProfile::PerchingFlight, {}},
};
constexpr FlexibleSlot h9ContinuationTrial1[]{
    {2, fireBubbleToKeese, SpawnProfile::PerchingFlight, {}},
    {4, fireBubbleToKeese, SpawnProfile::PerchingFlight, {}},
};

// Dependent on experimental stock-bank reservations. Release and transition gates remain open.
constexpr FlexibleSlot h9BankProbeTrial0[]{
    {0, mqDekuEntranceVariant, SpawnProfile::GroundCrawler, {}},
};
constexpr FlexibleSlot h9BankProbeTrial1[]{
    {4, tektiteToShellBlade, SpawnProfile::GroundCrawler, {}},
    {4, tektiteToSpike, SpawnProfile::GroundCrawler, {}},
    {6, tektiteToSpike, SpawnProfile::GroundCrawler, {}},
};
constexpr FlexibleSlot h9BankProbeTrial2[]{
    {1, tektiteToShellBlade, SpawnProfile::GroundCrawler, {}},
    {1, tektiteToSpike, SpawnProfile::GroundCrawler, {}},
};
constexpr FlexibleSlot h9BankProbeTrial3[]{
    {3, tektiteToShellBlade, SpawnProfile::GroundCrawler, {}},
    {3, tektiteToSpike, SpawnProfile::GroundCrawler, {}},
};

constexpr FlexibleRoom rules53Rooms[]{
    {SCENE_FIRE_TEMPLE, "scenes/nonmq/HIDAN_scene/HIDAN_room_1", false, 2, 3, 37, 6, 30, 0x36d1a229590f278cULL, h9ContinuationTrial0, "", true},
    {SCENE_FIRE_TEMPLE, "scenes/nonmq/HIDAN_scene/HIDAN_room_16", false, 2, 3, 37, 6, 10, 0x8f29dfeeb80f04a3ULL, h9ContinuationTrial1, "", true},
    {SCENE_DEKU_TREE, "scenes/mq/ydan_scene/ydan_room_0", true, 0, 0, 12, 6, 33, 0xefc8a664b5bd7954ULL, h9BankProbeTrial0, "", true},
    {SCENE_WATER_TEMPLE, "scenes/nonmq/MIZUsin_scene/MIZUsin_room_12", false, 2, 0, 27, 6, 12, 0x1ba1c4fba7bcb4e2ULL, h9BankProbeTrial1, "", true},
    {SCENE_WATER_TEMPLE, "scenes/nonmq/MIZUsin_scene/MIZUsin_room_15", false, 2, 0, 27, 6, 6, 0xcfc1308a76f342b8ULL, h9BankProbeTrial2, "", true},
    {SCENE_WATER_TEMPLE, "scenes/nonmq/MIZUsin_scene/MIZUsin_room_3", false, 2, 0, 27, 6, 15, 0xbe6de535a28c27a8ULL, h9BankProbeTrial3, "", true},
};
