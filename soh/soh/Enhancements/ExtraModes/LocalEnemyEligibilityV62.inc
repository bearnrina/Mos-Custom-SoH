// Authenticated stock day setups with independent progression.
// These variants keep the authored spawn position and use the source actor's native bank.
constexpr FlexibleSlot rules62Room0[]{
    {0, gibdoToRedead61, SpawnProfile::GroundCrawler, {}, {}, true},
};
constexpr FlexibleSlot rules62Room1[]{
    {4, fireToNormalKeese, SpawnProfile::AuthoredKeeseFlight, {}, {}, true},
};
constexpr EnemyVariantRule redeadToGibdo62{{ACTOR_EN_RD, 32512}, {ACTOR_EN_RD, 32766}, OBJECT_RD, OBJECT_RD, EnemyTerrain::Ground};
constexpr FlexibleSlot rules62Room2[]{
    {0, redeadToGibdo62, SpawnProfile::GroundCrawler, {}, {}, true},
    {1, redeadToGibdo62, SpawnProfile::GroundCrawler, {}, {}, true},
    {2, redeadToGibdo62, SpawnProfile::GroundCrawler, {}, {}, true},
};
constexpr FlexibleSlot rules62Room5[]{
    {0, fireToNormalKeese, SpawnProfile::AuthoredKeeseFlight, {}, {}, true},
    {1, fireToNormalKeese, SpawnProfile::AuthoredKeeseFlight, {}, {}, true},
    {2, fireToNormalKeese, SpawnProfile::AuthoredKeeseFlight, {}, {}, true},
};
constexpr FlexibleSlot rules62Room6[]{
    {6, fireToNormalKeese, SpawnProfile::AuthoredKeeseFlight, {}, {}, true},
};
constexpr FlexibleSlot rules62Room7[]{
    {5, fireToNormalKeese, SpawnProfile::AuthoredKeeseFlight, {}, {}, true},
    {6, fireToNormalKeese, SpawnProfile::AuthoredKeeseFlight, {}, {}, true},
};
constexpr FlexibleSlot rules62Room8[]{
    {3, fireToNormalKeese, SpawnProfile::AuthoredKeeseFlight, {}, {}, true},
    {4, fireToNormalKeese, SpawnProfile::AuthoredKeeseFlight, {}, {}, true},
};
constexpr FlexibleSlot rules62Room9[]{
    {1, fireToNormalKeese, SpawnProfile::AuthoredKeeseFlight, {}, {}, true},
    {2, fireToNormalKeese, SpawnProfile::AuthoredKeeseFlight, {}, {}, true},
};
constexpr FlexibleSlot rules62Room10[]{
    {0, fireToNormalKeese, SpawnProfile::AuthoredKeeseFlight, {}, {}, true},
    {1, fireToNormalKeese, SpawnProfile::AuthoredKeeseFlight, {}, {}, true},
};
constexpr FlexibleSlot rules62Room11[]{
    {0, redeadToGibdo62, SpawnProfile::GroundCrawler, {}, {}, true},
    {1, redeadToGibdo62, SpawnProfile::GroundCrawler, {}, {}, true},
    {2, redeadToGibdo62, SpawnProfile::GroundCrawler, {}, {}, true},
};
constexpr FlexibleRoom rules62Rooms[]{
    {SCENE_BOTTOM_OF_THE_WELL, "scenes/mq/HAKAdanCH_scene/HAKAdanCH_room_2", true, 2, 0, 15, 6, 12,
      0x28ea83f95ad08dccULL, rules62Room0, "", true, "", 1},
    {SCENE_BOTTOM_OF_THE_WELL, "scenes/mq/HAKAdanCH_scene/HAKAdanCH_room_2", true, 0, 0, 15, 6, 12,
      0x28ea83f95ad08dccULL, rules62Room0, "", true, "", 1},
    {SCENE_DODONGOS_CAVERN, "scenes/mq/ddan_scene/ddan_room_1", true, 2, 0, 23, 6, 27,
      0xca15dcf457afe68fULL, rules62Room1, "", true, "", 1},
    {SCENE_ROYAL_FAMILYS_TOMB, "scenes/shared/hakaana_ouke_scene/hakaana_ouke_room_1", true, 2, 1, 2, 7, 3,
      0xf322534b35b05b2fULL, rules62Room2, "", true, "", 0},
    {SCENE_BOTTOM_OF_THE_WELL, "scenes/nonmq/HAKAdanCH_scene/HAKAdanCH_room_3", false, 2, 0, 15, 6, 7,
      0xf1d73cb71cefd843ULL, rules62Room5, "", true, "", 1},
    {SCENE_BOTTOM_OF_THE_WELL, "scenes/nonmq/HAKAdanCH_scene/HAKAdanCH_room_3", false, 0, 0, 15, 6, 7,
      0xf1d73cb71cefd843ULL, rules62Room5, "", true, "", 1},
    {SCENE_FIRE_TEMPLE, "scenes/nonmq/HIDAN_scene/HIDAN_room_1", false, 2, 3, 37, 6, 30,
      0x36d1a229590f278cULL, rules62Room6, "", true, "", 1},
    {SCENE_DODONGOS_CAVERN, "scenes/nonmq/ddan_scene/ddan_room_0", false, 2, 0, 23, 6, 30,
      0xaa69351ce872c943ULL, rules62Room7, "", true, "", 1},
    {SCENE_DODONGOS_CAVERN, "scenes/nonmq/ddan_scene/ddan_room_5", false, 2, 0, 23, 6, 11,
      0xc802a9559bc931e5ULL, rules62Room8, "", true, "", 1},
    {SCENE_DODONGOS_CAVERN, "scenes/nonmq/ddan_scene/ddan_room_7", false, 2, 0, 23, 6, 8,
      0xa0bbf04280728485ULL, rules62Room9, "", true, "", 1},
    {SCENE_DODONGOS_CAVERN, "scenes/nonmq/ddan_scene/ddan_room_8", false, 2, 0, 23, 6, 8,
      0x4d4826f218beb268ULL, rules62Room10, "", true, "", 1},
    {SCENE_ROYAL_FAMILYS_TOMB, "scenes/shared/hakaana_ouke_scene/hakaana_ouke_room_1", false, 2, 1, 2, 7, 3,
      0xf322534b35b05b2fULL, rules62Room11, "", true, "", 0},
};


