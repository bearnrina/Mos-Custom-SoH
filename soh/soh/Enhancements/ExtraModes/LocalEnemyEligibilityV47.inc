constexpr EnemyVariantRule iceTektiteToFreezard{
    {ACTOR_EN_TITE, -2}, {ACTOR_EN_FZ, 0}, OBJECT_TITE, OBJECT_FZ, EnemyTerrain::Ground};

constexpr FlexibleSlot kokiriRules47Flex[]{
    {6, kokiriScrubToBaba, SpawnProfile::GroundCrawler, {}},
    kokiriAdultFlex[0], kokiriAdultFlex[1], kokiriAdultFlex[2], kokiriAdultFlex[3],
};
constexpr EnemyVariantRule lakeTektiteToGuay{
    {ACTOR_EN_TITE, -2}, {ACTOR_EN_CROW, 0}, OBJECT_TITE, OBJECT_CROW, EnemyTerrain::JabuAir};
constexpr FlexibleSlot lakeRules47Flex[]{
    lakeAdultFlex[0],
    {22, lakeTektiteToGuay, SpawnProfile::OpenFlight, {}},
    {26, lakeTektiteToGuay, SpawnProfile::OpenFlight, {}},
};
constexpr FlexibleSlot iceMQEntryFlex[]{
    {1, iceTektiteToFreezard, SpawnProfile::GroundCrawler, {}},
    {2, iceTektiteToFreezard, SpawnProfile::GroundCrawler, {}},
};
constexpr FlexibleRoom rules47Rooms[]{
    {SCENE_KOKIRI_FOREST, "scenes/shared/spot04_scene/spot04_room_0", std::nullopt, 2, 0, 0, 6, 36,
     0x09a68054ca81718bULL, kokiriRules47Flex, "scenes/shared/spot04_scene/spot04_room_0Set_0005A0",
     true, "scenes/shared/spot04_scene/spot04_room_0Set_0006B0"},
    {SCENE_LAKE_HYLIA, "scenes/shared/spot06_scene/spot06_room_0", std::nullopt, 2, 0, 0, 6, 44,
     0x21921dad14d99cedULL, lakeRules47Flex, "scenes/shared/spot06_scene/spot06_room_0Set_000520"},
    {SCENE_ICE_CAVERN, "scenes/mq/ice_doukutu_scene/ice_doukutu_room_1", true, 2, 1, 12, 7, 12,
     0x18612d172b974b07ULL, iceMQEntryFlex},
};
