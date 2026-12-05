// Exact adult-day stock room contracts. Each anchor has completed native combat.
constexpr EnemyVariantRule fireKeeseToResidentPerch{
    {ACTOR_EN_FIREFLY, 0}, {ACTOR_EN_FIREFLY, 3}, OBJECT_FIREFLY, OBJECT_FIREFLY, EnemyTerrain::JabuAir};
constexpr EnemyVariantRule iceKeeseToResidentPerch{
    {ACTOR_EN_FIREFLY, 4}, {ACTOR_EN_FIREFLY, 3}, OBJECT_FIREFLY, OBJECT_FIREFLY, EnemyTerrain::JabuAir};
constexpr SpawnPosition rules57CastlePerch[]{{3083, -320, -1030}};
constexpr SpawnPosition rules57IcePerch0[]{{405, 22, -2385}};
constexpr SpawnPosition rules57IcePerch2[]{{891, 22, -2046}};
constexpr FlexibleSlot rules57CastleSlots[] {
    {5, fireKeeseToResidentPerch, SpawnProfile::ResidentKeesePerch, rules57CastlePerch},
};
constexpr FlexibleSlot rules57IceSlots[] {
    {0, iceKeeseToResidentPerch, SpawnProfile::ResidentKeesePerch, rules57IcePerch0},
    {2, iceKeeseToResidentPerch, SpawnProfile::ResidentKeesePerch, rules57IcePerch2},
};
constexpr FlexibleRoom rules57Rooms[] {
    {SCENE_INSIDE_GANONS_CASTLE, "scenes/mq/ganontika_scene/ganontika_room_3", true, 2, 1, 21, 6, 18,
     0xc7bd9a76f3bd67c8ULL, rules57CastleSlots, "", true},
    {SCENE_ICE_CAVERN, "scenes/nonmq/ice_doukutu_scene/ice_doukutu_room_9", false, 2, 1, 12, 7, 16,
     0xb9d4e059a6827dafULL, rules57IceSlots, "", true},
};
