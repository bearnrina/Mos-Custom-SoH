// Each zone is tied to one signed room and authored actor slot.
using LocalEnemyShuffle::SpawnPosition;
constexpr SpawnPosition lakeShallows[]{{-1358, -1313, 6861}, {-1310, -1313, 6813}};
constexpr SpawnPosition lakeBirdShore[]{{-3047, -1113, 5007}, {-3047, -1113, 4959}};
constexpr SpawnPosition riverLowerPool[]{{-149, 60, -37}, {-117, 60, -37}};
constexpr SpawnPosition riverWestPool[]{{-138, 180, -1268}, {-138, 180, -1236}, {-106, 180, -1268}};
constexpr SpawnPosition riverEastPool[]{{346, 180, -1156}, {378, 180, -1124}, {314, 180, -1188}};
constexpr SpawnPosition meadowWestLedge[]{{-283, 0, 176}, {-263, 0, 176}};
constexpr SpawnPosition meadowEastLedge[]{{394, 0, 538}, {394, 0, 558}};
constexpr SpawnPosition meadowWestWalkway[]{{-402, 0, 1137}, {-402, 0, 1157}};

constexpr FlexibleSlot lakeFlex[]{{5, enemyVariants[0], SpawnProfile::ShallowHopper, lakeShallows}};
constexpr EnemyVariantRule shoreGuayToHopper{
    {ACTOR_EN_CROW, 0}, {ACTOR_EN_TITE, -2}, OBJECT_CROW, OBJECT_TITE, EnemyTerrain::Ground};
constexpr FlexibleSlot lakeAdultFlex[]{{15, shoreGuayToHopper, SpawnProfile::LandHopper, lakeBirdShore}};
constexpr FlexibleSlot riverFlex[]{
    {4, enemyVariants[0], SpawnProfile::ShallowHopper, riverLowerPool},
    {42, enemyVariants[1], SpawnProfile::WaterTurret, riverWestPool},
    {43, enemyVariants[1], SpawnProfile::WaterTurret, riverEastPool},
};
constexpr FlexibleSlot spiritBubbleFlex[]{
    {2, fireBubbleAdultDayAlternatives[0], SpawnProfile::PerchingFlight, {}},
    {2, fireBubbleAdultDayAlternatives[1], SpawnProfile::GroundCrawler, {}},
    {3, fireBubbleAdultDayAlternatives[0], SpawnProfile::PerchingFlight, {}},
    {3, fireBubbleAdultDayAlternatives[1], SpawnProfile::GroundCrawler, {}},
    {4, fireBubbleAdultDayAlternatives[0], SpawnProfile::PerchingFlight, {}},
    {4, fireBubbleAdultDayAlternatives[1], SpawnProfile::GroundCrawler, {}},
};
constexpr FlexibleSlot iceFlex[]{{8, freezardToIceKeese, SpawnProfile::PerchingFlight, {}}};
constexpr EnemyVariantRule madScrubToWithered{
    {ACTOR_EN_DEKUNUTS, -256}, {ACTOR_EN_KAREBABA, 1}, OBJECT_DEKUNUTS, OBJECT_DEKUBABA, EnemyTerrain::Ground};
constexpr EnemyVariantRule tripleScrubToWithered{
    {ACTOR_EN_DEKUNUTS, 768}, {ACTOR_EN_KAREBABA, 1}, OBJECT_DEKUNUTS, OBJECT_DEKUBABA, EnemyTerrain::Ground};
constexpr RegionalSpawnDonor meadowDonor{SCENE_KOKIRI_FOREST, 1, "scenes/shared/spot04_scene/spot04_room_1"};
constexpr FlexibleSlot meadowFlex[]{
    {5, madScrubToWithered, SpawnProfile::GroundCrawler, meadowWestLedge, meadowDonor},
    {6, madScrubToWithered, SpawnProfile::GroundCrawler, meadowEastLedge, meadowDonor},
    {7, tripleScrubToWithered, SpawnProfile::GroundCrawler, meadowWestWalkway, meadowDonor},
    {10, tripleScrubToWithered, SpawnProfile::GroundCrawler, {}, meadowDonor},
};

constexpr FlexibleRoom rules43Rooms[]{
    {SCENE_LAKE_HYLIA, "scenes/shared/spot06_scene/spot06_room_0", std::nullopt,
     0, 0, 0, 7, 56, 0x650c74af6cba024aULL, lakeFlex},
    {SCENE_LAKE_HYLIA, "scenes/shared/spot06_scene/spot06_room_0", std::nullopt,
     2, 0, 0, 6, 44, 0x21921dad14d99cedULL, lakeAdultFlex,
     "scenes/shared/spot06_scene/spot06_room_0Set_000520"},
    {SCENE_ZORAS_RIVER, "scenes/shared/spot03_scene/spot03_room_0", std::nullopt,
     0, 0, 0, 7, 66, 0xbd0e322569b4e73fULL, riverFlex},
    {SCENE_SACRED_FOREST_MEADOW, "scenes/shared/spot05_scene/spot05_room_0", std::nullopt,
     0, 0, 0, 7, 27, 0x1bd213eea5fb0ea0ULL, meadowFlex},
    {SCENE_SPIRIT_TEMPLE, "scenes/mq/jyasinzou_scene/jyasinzou_room_8", true,
     2, 0, 33, 6, 26, 0xb6d870e8cdfc8baaULL, spiritBubbleFlex},
    {SCENE_ICE_CAVERN, "scenes/nonmq/ice_doukutu_scene/ice_doukutu_room_8", false,
     2, 1, 12, 7, 11, 0x3148ae83ab6d08a5ULL, iceFlex},
};
