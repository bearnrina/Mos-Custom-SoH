// Rules 73 stock room and actor-list contracts.
constexpr EnemyVariantRule smallToBig73{{ACTOR_EN_ST, 0}, {ACTOR_EN_ST, 1}, OBJECT_ST, OBJECT_ST, EnemyTerrain::Ground};
constexpr EnemyVariantRule bigToSmall73{{ACTOR_EN_ST, 1}, {ACTOR_EN_ST, 0}, OBJECT_ST, OBJECT_ST, EnemyTerrain::Ground};
constexpr FlexibleSlot rules73Slots0[]{
    {0, smallToBig73, SpawnProfile::CeilingSkulltula, {}, {}, true},
};
constexpr FlexibleSlot rules73Slots1[]{
    {1, smallToBig73, SpawnProfile::CeilingSkulltula, {}, {}, true},
    {2, smallToBig73, SpawnProfile::CeilingSkulltula, {}, {}, true},
};
constexpr FlexibleSlot rules73Slots2[]{
    {4, smallToBig73, SpawnProfile::CeilingSkulltula, {}, {}, true},
};
constexpr FlexibleSlot rules73Slots3[]{
    {4, smallToBig73, SpawnProfile::CeilingSkulltula, {}, {}, true},
};
constexpr FlexibleSlot rules73Slots4[]{
    {1, smallToBig73, SpawnProfile::CeilingSkulltula, {}, {}, true},
};
constexpr FlexibleSlot rules73Slots5[]{
    {0, smallToBig73, SpawnProfile::CeilingSkulltula, {}, {}, true},
    {1, smallToBig73, SpawnProfile::CeilingSkulltula, {}, {}, true},
    {2, smallToBig73, SpawnProfile::CeilingSkulltula, {}, {}, true},
};
constexpr FlexibleSlot rules73Slots6[]{
    {0, bigToSmall73, SpawnProfile::CeilingSkulltula, {}, {}, true},
};
constexpr FlexibleSlot rules73Slots7[]{
    {1, smallToBig73, SpawnProfile::CeilingSkulltula, {}, {}, true},
    {2, smallToBig73, SpawnProfile::CeilingSkulltula, {}, {}, true},
    {5, smallToBig73, SpawnProfile::CeilingSkulltula, {}, {}, true},
    {6, smallToBig73, SpawnProfile::CeilingSkulltula, {}, {}, true},
};
constexpr FlexibleSlot rules73Slots8[]{
    {0, smallToBig73, SpawnProfile::CeilingSkulltula, {}, {}, true},
    {1, bigToSmall73, SpawnProfile::CeilingSkulltula, {}, {}, true},
};
constexpr FlexibleSlot rules73Slots9[]{
    {3, smallToBig73, SpawnProfile::CeilingSkulltula, {}, {}, true},
    {4, smallToBig73, SpawnProfile::CeilingSkulltula, {}, {}, true},
    {5, smallToBig73, SpawnProfile::CeilingSkulltula, {}, {}, true},
};
constexpr FlexibleSlot rules73Slots10[]{
    {1, smallToBig73, SpawnProfile::CeilingSkulltula, {}, {}, true},
};
constexpr FlexibleSlot rules73Slots11[]{
    {2, smallToBig73, SpawnProfile::CeilingSkulltula, {}, {}, true},
    {3, smallToBig73, SpawnProfile::CeilingSkulltula, {}, {}, true},
};
constexpr FlexibleSlot rules73Slots12[]{
    {2, bigToSmall73, SpawnProfile::CeilingSkulltula, {}, {}, true},
};
constexpr FlexibleSlot rules73Slots13[]{
    {0, smallToBig73, SpawnProfile::CeilingSkulltula, {}, {}, true},
    {1, smallToBig73, SpawnProfile::CeilingSkulltula, {}, {}, true},
    {2, smallToBig73, SpawnProfile::CeilingSkulltula, {}, {}, true},
    {3, smallToBig73, SpawnProfile::CeilingSkulltula, {}, {}, true},
    {5, bigToSmall73, SpawnProfile::CeilingSkulltula, {}, {}, true},
    {6, bigToSmall73, SpawnProfile::CeilingSkulltula, {}, {}, true},
    {7, bigToSmall73, SpawnProfile::CeilingSkulltula, {}, {}, true},
    {8, bigToSmall73, SpawnProfile::CeilingSkulltula, {}, {}, true},
};
constexpr FlexibleSlot rules73Slots14[]{
    {0, bigToSmall73, SpawnProfile::CeilingSkulltula, {}, {}, true},
};
constexpr FlexibleSlot rules73Slots15[]{
    {1, smallToBig73, SpawnProfile::CeilingSkulltula, {}, {}, true},
};
constexpr FlexibleSlot shadowMQRoom6Slots82[]{
    {0, smallToBig73, SpawnProfile::CeilingSkulltula, {}, {}, true},
    {1, smallToBig73, SpawnProfile::CeilingSkulltula, {}, {}, true},
    {2, smallToBig73, SpawnProfile::CeilingSkulltula, {}, {}, true},
    {3, bigToSmall73, SpawnProfile::CeilingSkulltula, {}, {}, true},
};
constexpr FlexibleRoomExit shadowMQRoom6Exits82[]{
    {5, 6, ACTOR_DOOR_SHUTTER, {3358, -543, -426}, -32768, 127},
    {6, 21, ACTOR_EN_HOLL, {3983, -783, -1226}, -16384, 191},
};
constexpr std::array<FlexibleRoom, 17> rules73CeilingRooms{{
    {SCENE_FOREST_TEMPLE, "scenes/nonmq/Bmori1_scene/Bmori1_room_1", false, 2, 0, 29, 6, 1,
     0x5164dc76af6d7596ULL, rules73Slots0, "scenes/nonmq/Bmori1_scene/Bmori1_room_1", false, "", 1},
    {SCENE_FOREST_TEMPLE, "scenes/nonmq/Bmori1_scene/Bmori1_room_15", false, 2, 0, 29, 6, 7,
     0xb124f06826bcf5adULL, rules73Slots1, "scenes/nonmq/Bmori1_scene/Bmori1_room_15", false, "", 1},
    {SCENE_FOREST_TEMPLE, "scenes/nonmq/Bmori1_scene/Bmori1_room_3", false, 2, 0, 29, 6, 5,
     0x4146aaa5884aa591ULL, rules73Slots2, "scenes/nonmq/Bmori1_scene/Bmori1_room_3", false, "", 1},
    {SCENE_FOREST_TEMPLE, "scenes/nonmq/Bmori1_scene/Bmori1_room_5", false, 2, 0, 29, 6, 5,
     0x1a545835a4351695ULL, rules73Slots3, "scenes/nonmq/Bmori1_scene/Bmori1_room_5", false, "", 1},
    {SCENE_DEKU_TREE, "scenes/nonmq/ydan_scene/ydan_room_7", false, 0, 0, 12, 6, 12,
     0x95c703a135667db7ULL, rules73Slots4, "scenes/nonmq/ydan_scene/ydan_room_7", false, "", 1},
    {SCENE_FOREST_TEMPLE, "scenes/mq/Bmori1_scene/Bmori1_room_1", true, 2, 0, 29, 6, 4,
     0xa3a0051a25b37b35ULL, rules73Slots5, "scenes/mq/Bmori1_scene/Bmori1_room_1", false, "", 1},
    {SCENE_FOREST_TEMPLE, "scenes/mq/Bmori1_scene/Bmori1_room_10", true, 2, 0, 29, 6, 3,
     0x9513441afd52519fULL, rules73Slots6, "scenes/mq/Bmori1_scene/Bmori1_room_10", false, "", 1},
    {SCENE_FOREST_TEMPLE, "scenes/mq/Bmori1_scene/Bmori1_room_15", true, 2, 0, 29, 6, 12,
     0x98d0d6e868e93fffULL, rules73Slots7, "scenes/mq/Bmori1_scene/Bmori1_room_15", false, "", 1},
    {SCENE_FOREST_TEMPLE, "scenes/mq/Bmori1_scene/Bmori1_room_17", true, 2, 0, 29, 6, 15,
     0x2a6c7cbe10fd8073ULL, rules73Slots8, "scenes/mq/Bmori1_scene/Bmori1_room_17", false, "", 1},
    {SCENE_DODONGOS_CAVERN, "scenes/mq/ddan_scene/ddan_room_10", true, 0, 0, 23, 6, 20,
     0x10303674831c6494ULL, rules73Slots9, "scenes/mq/ddan_scene/ddan_room_10", false, "", 1},
    {SCENE_DODONGOS_CAVERN, "scenes/mq/ddan_scene/ddan_room_15", true, 0, 0, 23, 6, 20,
     0x459213951642a2f6ULL, rules73Slots10, "scenes/mq/ddan_scene/ddan_room_15", false, "", 1},
    {SCENE_DODONGOS_CAVERN, "scenes/mq/ddan_scene/ddan_room_2", true, 0, 0, 23, 6, 44,
     0x6218e8c03bebf6c2ULL, rules73Slots11, "scenes/mq/ddan_scene/ddan_room_2", false, "", 1},
    {SCENE_BOTTOM_OF_THE_WELL, "scenes/mq/HAKAdanCH_scene/HAKAdanCH_room_0", true, 0, 0, 15, 6, 54,
     0x44e7010afc44ca9aULL, rules73Slots12, "scenes/mq/HAKAdanCH_scene/HAKAdanCH_room_0", false, "", 1},
    {SCENE_SPIRIT_TEMPLE, "scenes/mq/jyasinzou_scene/jyasinzou_room_12", true, 2, 0, 33, 6, 11,
     0x98ce87ebe1ac307dULL, rules73Slots13, "scenes/mq/jyasinzou_scene/jyasinzou_room_12", false, "", 1},
    {SCENE_SPIRIT_TEMPLE, "scenes/mq/jyasinzou_scene/jyasinzou_room_9", true, 2, 0, 33, 6, 7,
     0x5241c134115e06f8ULL, rules73Slots14, "scenes/mq/jyasinzou_scene/jyasinzou_room_9", false, "", 1},
    {SCENE_DEKU_TREE, "scenes/mq/ydan_scene/ydan_room_5", true, 0, 0, 12, 6, 18,
     0x621f19fd990224efULL, rules73Slots15, "scenes/mq/ydan_scene/ydan_room_5", false, "", 1},
    // The silver-rupee gate covers the combat approach to the eastern ceiling slot.
    {SCENE_SHADOW_TEMPLE, "scenes/mq/HAKAdan_scene/HAKAdan_room_6", true, 2, 0, 23, 6, 16,
     0x751d67ca13d2d599ULL, shadowMQRoom6Slots82, "scenes/mq/HAKAdan_scene/HAKAdan_room_6", true, "", 1,
     shadowMQRoom6Exits82, {}, {}, NEW_GAME_HYBRID_ENEMY_RULES_V82, 1},
}};

constexpr SpawnPosition rules73WaterOriginalAnchor23[]{{-2511, -1313, 8249}, {-2511, -1313, 8389}, {-2707, -1313, 8305}, {-2539, -1313, 8137}};
constexpr FlexibleSlot rules73WaterOriginal[]{
    {23, enemyVariants[1], SpawnProfile::WaterTurret, rules73WaterOriginalAnchor23, lakeChildOctorok64},
};
constexpr SpawnPosition rules73WaterMqAnchor23[]{{-2511, -1313, 8249}, {-2511, -1313, 8389}, {-2707, -1313, 8305}, {-2539, -1313, 8137}};
constexpr FlexibleSlot rules73WaterMq[]{
    {23, enemyVariants[1], SpawnProfile::WaterTurret, rules73WaterMqAnchor23, lakeChildOctorok64},
};
constexpr std::array<FlexibleRoom, 4> rules73AquaticRooms{{
    {SCENE_LAKE_HYLIA, "scenes/shared/spot06_scene/spot06_room_0", false, 2, 0, 0, 6, 44,
     0x21921dad14d99cedULL, rules73WaterOriginal, "scenes/shared/spot06_scene/spot06_room_0Set_000520", true, "", 0},
    {SCENE_LAKE_HYLIA, "scenes/shared/spot06_scene/spot06_room_0", false, 3, 0, 0, 6, 44,
     0x21921dad14d99cedULL, rules73WaterOriginal, "scenes/shared/spot06_scene/spot06_room_0Set_000520", true, "", 0},
    {SCENE_LAKE_HYLIA, "scenes/shared/spot06_scene/spot06_room_0", true, 2, 0, 0, 6, 44,
     0x21921dad14d99cedULL, rules73WaterMq, "scenes/shared/spot06_scene/spot06_room_0Set_000520", true, "", 0},
    {SCENE_LAKE_HYLIA, "scenes/shared/spot06_scene/spot06_room_0", true, 3, 0, 0, 6, 44,
     0x21921dad14d99cedULL, rules73WaterMq, "scenes/shared/spot06_scene/spot06_room_0Set_000520", true, "", 0},
}};
