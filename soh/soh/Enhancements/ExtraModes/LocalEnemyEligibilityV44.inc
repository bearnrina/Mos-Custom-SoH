// The destination signatures and optional landing points are from stock room resources.
constexpr EnemyVariantRule fireKeeseToSlug{
    {ACTOR_EN_FIREFLY, 0}, {ACTOR_EN_BW, -1}, OBJECT_FIREFLY, OBJECT_BW, EnemyTerrain::Ground};
constexpr EnemyVariantRule iceKeeseToFreezard{
    {ACTOR_EN_FIREFLY, 4}, {ACTOR_EN_FZ, 0}, OBJECT_FIREFLY, OBJECT_FZ, EnemyTerrain::Ground};
constexpr EnemyVariantRule witheredToScrub{
    {ACTOR_EN_KAREBABA, 1}, {ACTOR_EN_DEKUNUTS, -256}, OBJECT_DEKUBABA, OBJECT_DEKUNUTS, EnemyTerrain::Ground};

constexpr SpawnPosition fireEntryWest[]{{-186, 200, -42}, {-150, 200, -42}};
constexpr SpawnPosition fireEntryEast[]{{185, 200, -17}, {149, 200, -17}};
constexpr SpawnPosition fireUpperNorth[]{{-1456, 4600, -520}};
constexpr SpawnPosition fireUpperSouth[]{{-1395, 4520, 440}};
constexpr SpawnPosition fireHallFloor[]{{-2172, 4180, -991}};
constexpr FlexibleSlot fireEntryFlex[]{
    {0, fireKeeseToSlug, SpawnProfile::GroundCrawler, fireEntryWest},
    {4, fireKeeseToSlug, SpawnProfile::GroundCrawler, fireEntryEast},
};
constexpr FlexibleSlot fireUpperFlex[]{
    {8, fireKeeseToSlug, SpawnProfile::GroundCrawler, fireUpperNorth},
    {9, fireKeeseToSlug, SpawnProfile::GroundCrawler, fireUpperSouth},
};
constexpr FlexibleSlot fireHallFlex[]{{0, fireKeeseToSlug, SpawnProfile::GroundCrawler, fireHallFloor}};

constexpr FlexibleSlot iceEntryFlex[]{
    {10, freezardToIceKeese, SpawnProfile::PerchingFlight, {}},
    {11, freezardToIceKeese, SpawnProfile::PerchingFlight, {}},
    {12, freezardToIceKeese, SpawnProfile::PerchingFlight, {}},
};
constexpr FlexibleSlot iceKeeseRoomFlex[]{
    {3, iceKeeseToFreezard, SpawnProfile::GroundCrawler, {}},
    {4, iceKeeseToFreezard, SpawnProfile::GroundCrawler, {}},
    {5, iceKeeseToFreezard, SpawnProfile::GroundCrawler, {}},
};
constexpr FlexibleSlot dekuScrubFlex[]{{0, witheredToScrub, SpawnProfile::GroundCrawler, {}}};

constexpr FlexibleRoom rules44Rooms[]{
    {SCENE_FIRE_TEMPLE, "scenes/nonmq/HIDAN_scene/HIDAN_room_0", false, 2, 2, 37, 6, 8,
     0xf5a8a056b3000f00ULL, fireEntryFlex},
    {SCENE_FIRE_TEMPLE, "scenes/nonmq/HIDAN_scene/HIDAN_room_13", false, 2, 2, 37, 6, 16,
     0x94a321b83b346d8cULL, fireUpperFlex},
    {SCENE_FIRE_TEMPLE, "scenes/nonmq/HIDAN_scene/HIDAN_room_14", false, 2, 2, 37, 6, 10,
     0x939f4c79bc33afc0ULL, fireHallFlex},
    {SCENE_ICE_CAVERN, "scenes/nonmq/ice_doukutu_scene/ice_doukutu_room_1", false, 2, 1, 12, 7, 14,
     0x70462222898563afULL, iceEntryFlex},
    {SCENE_ICE_CAVERN, "scenes/nonmq/ice_doukutu_scene/ice_doukutu_room_5", false, 2, 1, 12, 7, 20,
     0xc2154acb204ddbe3ULL, iceKeeseRoomFlex},
    {SCENE_DEKU_TREE, "scenes/mq/ydan_scene/ydan_room_3", true, 0, 0, 12, 6, 21,
     0xe547313cfa8be1f5ULL, dekuScrubFlex},
    {SCENE_DEKU_TREE, "scenes/mq/ydan_scene/ydan_room_7", true, 0, 0, 12, 6, 37,
     0xef1a047ab01bb2b4ULL, dekuScrubFlex},
};
