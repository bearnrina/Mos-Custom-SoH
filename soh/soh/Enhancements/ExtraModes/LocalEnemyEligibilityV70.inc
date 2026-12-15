constexpr EnemyVariantRule guayToWolfos70{
    {ACTOR_EN_CROW, 0}, {ACTOR_EN_WF, static_cast<s16>(0xFF00)}, OBJECT_CROW, OBJECT_WF, EnemyTerrain::Ground};
constexpr auto rules70RanchSlots = [] {
    constexpr auto count = std::ranges::count_if(rules69RanchSlots, [](const auto& slot) {
        return slot.contract.target.actorId == ACTOR_EN_TITE;
    });
    std::array<FlexibleSlot, rules69RanchSlots.size() + count> slots{};
    auto next = std::ranges::copy(rules69RanchSlots, slots.begin()).out;
    for (const auto& slot : rules69RanchSlots) {
        if (slot.contract.target.actorId == ACTOR_EN_TITE) {
            *next++ = {slot.slot, guayToWolfos70, SpawnProfile::LandHopper, slot.zone, {}, false, true};
        }
    }
    return slots;
}();
constexpr auto rules70RegionalRooms = [] {
    auto rooms = rules69RegionalRooms;
    for (auto& room : rooms) {
        if (room.scene == SCENE_LON_LON_RANCH) room.candidates = rules70RanchSlots;
    }
    return rooms;
}();
