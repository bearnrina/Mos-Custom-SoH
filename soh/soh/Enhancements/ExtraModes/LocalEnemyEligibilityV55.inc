// Signed adult-day Master Quest placements.

constexpr EnemyVariantRule rules55WolfosToWhite{
    {ACTOR_EN_WF, -256}, {ACTOR_EN_WF, -255}, OBJECT_WF, OBJECT_WF, EnemyTerrain::Ground};
constexpr FlexibleSlot rules55IceSlots[]{
    {12, rules55WolfosToWhite, SpawnProfile::LandHopper, {}},
};

constexpr RegionalSpawnDonor rules55RiverOctorokDonor{
    SCENE_ZORAS_RIVER, 0, "scenes/shared/spot03_scene/spot03_room_0"};
constexpr FlexibleSlot rules55FountainSlots[]{
    {50, enemyVariants[1], SpawnProfile::WaterTurret, {}, rules55RiverOctorokDonor},
};

constexpr FlexibleRoom rules55Rooms[]{
    {SCENE_ICE_CAVERN, "scenes/mq/ice_doukutu_scene/ice_doukutu_room_11", true, 2, 1, 12, 7, 17,
     0x9bc823ceac4ae142ULL, rules55IceSlots, "", true},
    {SCENE_ZORAS_FOUNTAIN, "scenes/shared/spot08_scene/spot08_room_0", true, 2, 1, 0, 6, 54,
     0x6a84e2a9101a27faULL, rules55FountainSlots, "scenes/shared/spot08_scene/spot08_room_0Set_000330", true},
};
