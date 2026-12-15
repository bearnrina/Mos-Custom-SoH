constexpr SpawnPosition rules69JabuGround14Slot0[]{{1100, -1293, -2521}, {1072, -1293, -2549}, {1128, -1293, -2549}, {1044, -1293, -2521}, {1100, -1293, -2577}, {1156, -1293, -2521}};
constexpr SpawnPosition rules69JabuGround14Slot1[]{{936, -1293, -2277}, {908, -1293, -2305}, {908, -1293, -2249}, {964, -1293, -2305}, {964, -1293, -2249}, {880, -1293, -2277}};
constexpr SpawnPosition rules69JabuGround14Slot2[]{{1264, -1293, -2281}, {1236, -1293, -2309}, {1236, -1293, -2253}, {1292, -1293, -2309}, {1292, -1293, -2253}, {1208, -1293, -2281}};
constexpr SpawnPosition rules69JabuGround5Slot1[]{{1374, -440, -1323}, {1346, -440, -1351}, {1346, -440, -1295}, {1402, -440, -1351}, {1402, -440, -1295}, {1318, -440, -1323}};
constexpr SpawnPosition rules69JabuGround5Slot2[]{{1626, -440, -1829}, {1598, -440, -1801}, {1654, -440, -1801}, {1570, -440, -1829}, {1626, -440, -1773}, {1570, -440, -1773}};
// Stock Jabu-Jabu rooms with independent doors and native room-owned banks.
constexpr EnemyVariantRule stingerToBiri69{{ACTOR_EN_EIYER, 10}, {ACTOR_EN_BILI, -1}, OBJECT_EI, OBJECT_BL, EnemyTerrain::JabuAir};
constexpr EnemyVariantRule stingerToBubble69{{ACTOR_EN_EIYER, 10}, {ACTOR_EN_BUBBLE, -1}, OBJECT_EI, OBJECT_BUBBLE, EnemyTerrain::JabuAir};
constexpr FlexibleSlot rules69JabuSlots0[] {
    {2, jabuVariants[1], SpawnProfile::JabuRoomAir, {}, {}, false, true},
    {3, jabuVariants[1], SpawnProfile::JabuRoomAir, {}, {}, false, true},
    {4, jabuVariants[1], SpawnProfile::JabuRoomAir, {}, {}, false, true},
    {7, jabuVariants[1], SpawnProfile::JabuRoomAir, {}, {}, false, true},
    {9, jabuVariants[1], SpawnProfile::JabuRoomAir, {}, {}, false, true},
    {10, jabuVariants[1], SpawnProfile::JabuRoomAir, {}, {}, false, true},
};
constexpr FlexibleSlot rules69JabuSlots1[] {
    {0, stingerToBiri69, SpawnProfile::JabuRoomAir, rules69JabuGround14Slot0, {}, false, true},
    {0, stingerToBubble69, SpawnProfile::JabuRoomAir, rules69JabuGround14Slot0, {}, false, true},
    {1, stingerToBiri69, SpawnProfile::JabuRoomAir, rules69JabuGround14Slot1, {}, false, true},
    {1, stingerToBubble69, SpawnProfile::JabuRoomAir, rules69JabuGround14Slot1, {}, false, true},
    {2, stingerToBiri69, SpawnProfile::JabuRoomAir, rules69JabuGround14Slot2, {}, false, true},
    {2, stingerToBubble69, SpawnProfile::JabuRoomAir, rules69JabuGround14Slot2, {}, false, true},
    {13, jabuVariants[1], SpawnProfile::JabuRoomAir, {}, {}, false, true},
    {16, jabuVariants[1], SpawnProfile::JabuRoomAir, {}, {}, false, true},
};
constexpr FlexibleSlot rules69JabuSlots2[] {
    {1, jabuVariants[0], SpawnProfile::JabuRoomAir, rules69JabuGround5Slot1, {}, false, true},
    {1, biriToAirStinger, SpawnProfile::JabuRoomAir, rules69JabuGround5Slot1, {}, false, true},
    {2, jabuVariants[0], SpawnProfile::JabuRoomAir, rules69JabuGround5Slot2, {}, false, true},
};
constexpr FlexibleSlot rules69JabuSlots3[] {
    {0, jabuVariants[0], SpawnProfile::JabuRoomAir, {}, {}, false, true},
    {1, jabuVariants[0], SpawnProfile::JabuRoomAir, {}, {}, false, true},
};
constexpr FlexibleSlot rules69JabuSlots4[] {
    {3, jabuVariants[0], SpawnProfile::JabuRoomAir, {}, {}, false, true},
};
constexpr FlexibleRoom rules69Rooms[] {
    {SCENE_JABU_JABU, "scenes/nonmq/bdan_scene/bdan_room_12", false, 0, 0, 22, 7, 11,
     0x7ceff7af171d2071ULL, rules69JabuSlots0, "", false, "", 1},
    {SCENE_JABU_JABU, "scenes/nonmq/bdan_scene/bdan_room_14", false, 0, 0, 22, 7, 17,
     0x014b5831e956098fULL, rules69JabuSlots1, "", false, "", 1},
    {SCENE_JABU_JABU, "scenes/nonmq/bdan_scene/bdan_room_5", false, 0, 0, 22, 7, 8,
     0x8844368276033455ULL, rules69JabuSlots2, "", false, "", 1},
    {SCENE_JABU_JABU, "scenes/nonmq/bdan_scene/bdan_room_6", false, 0, 0, 22, 7, 9,
     0x2a91b37e0bec3039ULL, rules69JabuSlots3, "", false, "", 1},
    {SCENE_JABU_JABU, "scenes/mq/bdan_scene/bdan_room_3", true, 0, 0, 22, 7, 23,
     0xbc1c40862f5bb1f0ULL, rules69JabuSlots4, "", false, "", 1},
};

// The Field and Ranch are in the same approved Local region. A normal Poe
// uses the already verified Field bank and each qualified Ranch ground anchor.
constexpr EnemyVariantRule guayToPoe69{
    {ACTOR_EN_CROW, 0}, {ACTOR_EN_POH, 0}, OBJECT_CROW, OBJECT_POH, EnemyTerrain::Ground};
constexpr auto rules69RanchSlots = [] {
    constexpr auto groundedCount = std::ranges::count_if(rules68RanchSlots, [](const auto& slot) {
        return slot.contract.target.actorId == ACTOR_EN_TITE;
    });
    std::array<FlexibleSlot, rules68RanchSlots.size() + groundedCount> slots{};
    auto next = std::ranges::copy(rules68RanchSlots, slots.begin()).out;
    for (const auto& slot : rules68RanchSlots) {
        if (slot.contract.target.actorId == ACTOR_EN_TITE) {
            *next++ = {slot.slot, guayToPoe69, SpawnProfile::LandHopper, slot.zone, {}, false, true};
        }
    }
    return slots;
}();
constexpr auto rules69RegionalRooms = [] {
    auto rooms = rules68RegionalRooms;
    for (auto& room : rooms) {
        if (room.scene == SCENE_LON_LON_RANCH) room.candidates = rules69RanchSlots;
    }
    return rooms;
}();
