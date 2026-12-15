// Rules 72 stock room and actor-list contracts.
constexpr SpawnPosition rules72Slots0Anchor5[]{{-861, -265, -5771}, {-861, -265, -5799}, {-889, -265, -5771}, {-889, -265, -5799}};
constexpr SpawnPosition rules72Slots0Anchor6[]{{-716, -265, -5439}, {-688, -265, -5439}, {-744, -265, -5411}, {-912, -265, -5607}};
constexpr SpawnPosition rules72Slots0Anchor8[]{{-445, -265, -5823}, {-445, -265, -5851}, {-445, -265, -5795}, {-417, -265, -5823}};
constexpr FlexibleSlot rules72Slots0[]{
    {5, jabuVariants[1], SpawnProfile::JabuRoomAir, rules72Slots0Anchor5, {}, false, true},
    {6, jabuVariants[1], SpawnProfile::JabuRoomAir, rules72Slots0Anchor6, {}, false, true},
    {8, jabuVariants[1], SpawnProfile::JabuRoomAir, rules72Slots0Anchor8, {}, false, true},
};
constexpr SpawnPosition rules72Slots1Anchor10[]{{556, -1085, -3239}, {556, -1085, -3211}, {528, -1085, -3239}, {528, -1085, -3211}};
constexpr SpawnPosition rules72Slots1Anchor11[]{{1078, -1099, -3091}, {1078, -1099, -3063}, {1106, -1099, -3119}, {1078, -1099, -3035}};
constexpr SpawnPosition rules72Slots1Anchor12[]{{1092, -1176, -1910}, {1064, -1176, -1910}, {1120, -1176, -1910}, {1092, -1176, -1938}};
constexpr FlexibleSlot rules72Slots1[]{
    {10, jabuVariants[1], SpawnProfile::JabuRoomAir, rules72Slots1Anchor10, {}, false, true},
    {11, jabuVariants[1], SpawnProfile::JabuRoomAir, rules72Slots1Anchor11, {}, false, true},
    {12, jabuVariants[1], SpawnProfile::JabuRoomAir, rules72Slots1Anchor12, {}, false, true},
};
constexpr SpawnPosition rules72Slots2Anchor5[]{{-138, -325, -3038}, {-110, -325, -3010}, {-138, -325, -3066}, {-138, -325, -3010}};
constexpr FlexibleSlot rules72Slots2[]{
    {5, jabuVariants[0], SpawnProfile::JabuRoomAir, rules72Slots2Anchor5, {}, false, true},
    {5, biriToAirStinger, SpawnProfile::JabuRoomAir, rules72Slots2Anchor5, {}, false, true},
};
constexpr SpawnPosition rules72Slots3Anchor1[]{{-69, -1038, -3530}, {-97, -1038, -3530}, {-69, -1038, -3502}, {-41, -1038, -3530}};
constexpr SpawnPosition rules72Slots3Anchor2[]{{69, -1125, -3380}, {41, -1127, -3380}, {69, -1127, -3408}, {69, -1127, -3352}};
constexpr SpawnPosition rules72Slots3Anchor4[]{{112, -1127, -2936}, {84, -1126, -2936}, {112, -1129, -2964}, {112, -1128, -2908}};
constexpr FlexibleSlot rules72Slots3[]{
    {1, jabuVariants[0], SpawnProfile::JabuRoomAir, rules72Slots3Anchor1, {}, false, true},
    {1, biriToAirStinger, SpawnProfile::JabuRoomAir, rules72Slots3Anchor1, {}, false, true},
    {2, jabuVariants[0], SpawnProfile::JabuRoomAir, rules72Slots3Anchor2, {}, false, true},
    {2, biriToAirStinger, SpawnProfile::JabuRoomAir, rules72Slots3Anchor2, {}, false, true},
    {4, jabuVariants[0], SpawnProfile::JabuRoomAir, rules72Slots3Anchor4, {}, false, true},
    {4, biriToAirStinger, SpawnProfile::JabuRoomAir, rules72Slots3Anchor4, {}, false, true},
};
constexpr SpawnPosition rules72Slots4Anchor5[]{{1141, -245, -1606}, {1113, -245, -1606}, {1141, -245, -1634}, {1113, -245, -1634}};
constexpr FlexibleSlot rules72Slots4[]{
    {5, jabuVariants[0], SpawnProfile::JabuRoomAir, rules72Slots4Anchor5, {}, false, true},
    {5, biriToAirStinger, SpawnProfile::JabuRoomAir, rules72Slots4Anchor5, {}, false, true},
};
constexpr SpawnPosition rules72Slots5Anchor0[]{{5666, -1078, 2520}, {5666, -1078, 2492}, {5666, -1078, 2548}, {5638, -1078, 2520}};
constexpr FlexibleSlot rules72Slots5[]{
    {0, perchToFlight71, SpawnProfile::OpenKeeseFlight, rules72Slots5Anchor0, {}, true},
    {0, perchToIce71, SpawnProfile::OpenKeeseFlight, rules72Slots5Anchor0, {}, true},
};
constexpr SpawnPosition rules72Slots6Anchor0[]{{275, 65, -970}, {303, 65, -970}, {331, 65, -970}, {107, 65, -998}};
constexpr SpawnPosition rules72Slots6Anchor1[]{{232, 65, -1239}, {36, 65, -1323}, {36, 65, -1099}, {36, 65, -1351}};
constexpr SpawnPosition rules72Slots6Anchor2[]{{454, 65, -956}, {482, 65, -984}, {454, 65, -928}, {482, 65, -956}};
constexpr SpawnPosition rules72Slots6Anchor3[]{{477, 65, -1106}, {477, 65, -1134}, {365, 65, -826}, {337, 65, -826}};
constexpr FlexibleSlot rules72Slots6[]{
    {0, perchToFlight71, SpawnProfile::OpenKeeseFlight, rules72Slots6Anchor0, {}, true},
    {1, perchToFlight71, SpawnProfile::OpenKeeseFlight, rules72Slots6Anchor1, {}, true},
    {2, perchToFlight71, SpawnProfile::OpenKeeseFlight, rules72Slots6Anchor2, {}, true},
    {3, perchToFlight71, SpawnProfile::OpenKeeseFlight, rules72Slots6Anchor3, {}, true},
};
constexpr SpawnPosition rules72Slots7Anchor1[]{{1328, -6, 672}, {1440, 1, 560}, {1468, 4, 532}, {1188, -6, 364}};
constexpr FlexibleSlot rules72Slots7[]{
    {1, perchToFlight71, SpawnProfile::OpenKeeseFlight, rules72Slots7Anchor1, {}, true},
    {1, perchToIce71, SpawnProfile::OpenKeeseFlight, rules72Slots7Anchor1, {}, true},
};
constexpr SpawnPosition rules72Slots8Anchor2[]{{-61, -265, -3267}, {-61, -265, -3295}, {-61, -265, -3239}, {-33, -265, -3267}};
constexpr SpawnPosition rules72Slots8Anchor3[]{{-261, -265, -3066}, {-289, -265, -3066}, {-261, -265, -3094}, {-261, -265, -3038}};
constexpr FlexibleSlot rules72Slots8[]{
    {2, jabuVariants[0], SpawnProfile::JabuRoomAir, rules72Slots8Anchor2, {}, false, true},
    {3, jabuVariants[0], SpawnProfile::JabuRoomAir, rules72Slots8Anchor3, {}, false, true},
};
constexpr SpawnPosition rules72Slots9Anchor10[]{{-2, -1074, -3480}, {54, -1131, -3452}, {-30, -1074, -3480}, {82, -1131, -3480}};
constexpr FlexibleSlot rules72Slots9[]{
    {10, jabuVariants[1], SpawnProfile::JabuRoomAir, rules72Slots9Anchor10, {}, false, true},
};
constexpr SpawnPosition rules72Slots10Anchor1[]{{3301, 536, -1084}, {3301, 536, -1056}, {3273, 536, -1084}, {3357, 596, -1000}};
constexpr FlexibleSlot rules72Slots10[]{
    {1, perchToFlight71, SpawnProfile::OpenKeeseFlight, rules72Slots10Anchor1, {}, true},
};
constexpr SpawnPosition rules72Slots11Anchor3[]{{2817, -217, -589}, {2817, -212, -561}, {2789, -255, -617}, {2845, -255, -617}};
constexpr FlexibleSlot rules72Slots11[]{
    {3, perchToFlight71, SpawnProfile::OpenKeeseFlight, rules72Slots11Anchor3, {}, true},
};
constexpr SpawnPosition rules72Slots12Anchor2[]{{5666, -1078, 2520}, {5666, -1078, 2492}, {5666, -1078, 2548}, {5638, -1078, 2520}};
constexpr FlexibleSlot rules72Slots12[]{
    {2, perchToFlight71, SpawnProfile::OpenKeeseFlight, rules72Slots12Anchor2, {}, true},
    {2, perchToIce71, SpawnProfile::OpenKeeseFlight, rules72Slots12Anchor2, {}, true},
};
constexpr FlexibleSlot rules72Slots13[]{
    {8, babaNormal63, SpawnProfile::GroundCrawler, {}, {}, true},
};
constexpr std::array<FlexibleRoom, 7> rules72ResidentRooms{{
    {SCENE_SHADOW_TEMPLE, "scenes/nonmq/HAKAdan_scene/HAKAdan_room_16", false, 2, 0, 23, 6, 13,
     0xf4b1f10c5753d368ULL, rules72Slots5, "scenes/nonmq/HAKAdan_scene/HAKAdan_room_16", false, "", 1},
    {SCENE_BOTTOM_OF_THE_WELL, "scenes/nonmq/HAKAdanCH_scene/HAKAdanCH_room_5", false, 0, 0, 15, 6, 6,
     0x34a74601523779acULL, rules72Slots6, "scenes/nonmq/HAKAdanCH_scene/HAKAdanCH_room_5", false, "", 1},
    {SCENE_ICE_CAVERN, "scenes/nonmq/ice_doukutu_scene/ice_doukutu_room_11", false, 2, 1, 12, 7, 29,
     0xbba0c4aceded6ff8ULL, rules72Slots7, "scenes/nonmq/ice_doukutu_scene/ice_doukutu_room_11", false, "", 1},
    {SCENE_DODONGOS_CAVERN, "scenes/mq/ddan_scene/ddan_room_12", true, 0, 0, 23, 6, 12,
     0x8dcf2b0d2bea711fULL, rules72Slots10, "scenes/mq/ddan_scene/ddan_room_12", false, "", 1},
    {SCENE_INSIDE_GANONS_CASTLE, "scenes/mq/ganontika_scene/ganontika_room_3", true, 2, 1, 21, 6, 18,
     0xc7bd9a76f3bd67c8ULL, rules72Slots11, "scenes/mq/ganontika_scene/ganontika_room_3", false, "", 1},
    {SCENE_SHADOW_TEMPLE, "scenes/mq/HAKAdan_scene/HAKAdan_room_16", true, 2, 0, 23, 6, 23,
     0xe46797be2005d4a3ULL, rules72Slots12, "scenes/mq/HAKAdan_scene/HAKAdan_room_16", false, "", 1},
    {SCENE_DEKU_TREE, "scenes/mq/ydan_scene/ydan_room_3", true, 0, 0, 12, 6, 21,
     0xe547313cfa8be1f5ULL, rules72Slots13, "scenes/mq/ydan_scene/ydan_room_3", false, "", 1},
}};
constexpr std::array<FlexibleRoom, 7> rules72JabuRooms{{
    {SCENE_JABU_JABU, "scenes/nonmq/bdan_scene/bdan_room_12", false, 0, 0, 22, 7, 11,
     0x7ceff7af171d2071ULL, rules72Slots0, "scenes/nonmq/bdan_scene/bdan_room_12", false, "", 1},
    {SCENE_JABU_JABU, "scenes/nonmq/bdan_scene/bdan_room_14", false, 0, 0, 22, 7, 17,
     0x014b5831e956098fULL, rules72Slots1, "scenes/nonmq/bdan_scene/bdan_room_14", false, "", 1},
    {SCENE_JABU_JABU, "scenes/nonmq/bdan_scene/bdan_room_2", false, 0, 0, 22, 7, 8,
     0x3137ee2f3d64ea70ULL, rules72Slots2, "scenes/nonmq/bdan_scene/bdan_room_2", false, "", 1},
    {SCENE_JABU_JABU, "scenes/nonmq/bdan_scene/bdan_room_3", false, 0, 0, 22, 7, 8,
     0xea8cdb427fe3e628ULL, rules72Slots3, "scenes/nonmq/bdan_scene/bdan_room_3", false, "", 1},
    {SCENE_JABU_JABU, "scenes/nonmq/bdan_scene/bdan_room_5", false, 0, 0, 22, 7, 8,
     0x8844368276033455ULL, rules72Slots4, "scenes/nonmq/bdan_scene/bdan_room_5", false, "", 1},
    {SCENE_JABU_JABU, "scenes/mq/bdan_scene/bdan_room_2", true, 0, 0, 22, 7, 14,
     0x74df8dcec7bbee43ULL, rules72Slots8, "scenes/mq/bdan_scene/bdan_room_2", false, "", 1},
    {SCENE_JABU_JABU, "scenes/mq/bdan_scene/bdan_room_3", true, 0, 0, 22, 7, 23,
     0xbc1c40862f5bb1f0ULL, rules72Slots9, "scenes/mq/bdan_scene/bdan_room_3", false, "", 1},
}};
