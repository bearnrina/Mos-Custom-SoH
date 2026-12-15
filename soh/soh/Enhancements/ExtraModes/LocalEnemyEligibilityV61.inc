// Adult-day stock setups. The native object banks and the exact source
// parameters are part of each directional compatibility contract.
constexpr EnemyVariantRule redToBlueTektite{
    {ACTOR_EN_TITE, -1}, {ACTOR_EN_TITE, -2}, OBJECT_TITE, OBJECT_TITE, EnemyTerrain::Ground};
constexpr EnemyVariantRule fireToNormalKeese{
    {ACTOR_EN_FIREFLY, 0}, {ACTOR_EN_FIREFLY, 2}, OBJECT_FIREFLY, OBJECT_FIREFLY, EnemyTerrain::JabuAir};
constexpr EnemyVariantRule fireToPerchingKeese61{
    {ACTOR_EN_FIREFLY, 0}, {ACTOR_EN_FIREFLY, 3}, OBJECT_FIREFLY, OBJECT_FIREFLY, EnemyTerrain::JabuAir};
constexpr EnemyVariantRule iceToNormalKeese61{
    {ACTOR_EN_FIREFLY, 4}, {ACTOR_EN_FIREFLY, 2}, OBJECT_FIREFLY, OBJECT_FIREFLY, EnemyTerrain::JabuAir};
constexpr EnemyVariantRule wolfosToWhiteWolfos61{
    {ACTOR_EN_WF, -256}, {ACTOR_EN_WF, -255}, OBJECT_WF, OBJECT_WF, EnemyTerrain::Ground};
constexpr EnemyVariantRule gibdoToRedead61{
    {ACTOR_EN_RD, 32766}, {ACTOR_EN_RD, 32512}, OBJECT_RD, OBJECT_RD, EnemyTerrain::Ground};

constexpr SpawnPosition rules61FirePerch3[]{{1225, 160, 28}};
constexpr SpawnPosition rules61FirePerch17[]{{1905, 20, 11}};
constexpr FlexibleSlot rules61FireRoom1[]{
    {3, fireToPerchingKeese61, SpawnProfile::PerchingFlight, rules61FirePerch3, {}, true},
    {8, fireToNormalKeese, SpawnProfile::AuthoredKeeseFlight, {}, {}, true},
    {17, fireToPerchingKeese61, SpawnProfile::PerchingFlight, rules61FirePerch17, {}, true},
};
constexpr FlexibleSlot rules61CastleRoom3[]{
    {0, iceToNormalKeese61, SpawnProfile::AuthoredKeeseFlight, {}, {}, true},
};
constexpr FlexibleSlot rules61CastleRoom18[]{
    {6, gibdoToRedead61, SpawnProfile::GroundCrawler, {}, {}, true},
};
constexpr FlexibleSlot rules61SpiritRoom14[]{
    {0, wolfosToWhiteWolfos61, SpawnProfile::GroundCrawler, {}, {}, true},
};
constexpr SpawnPosition rules61IceFlight14[]{{921, 222, -2168}};
constexpr FlexibleSlot rules61IceRoom9[]{
    {1, iceToNormalKeese61, SpawnProfile::AuthoredKeeseFlight, {}, {}, true},
    {14, freezardToIceKeese, SpawnProfile::ElevatedIceKeese, rules61IceFlight14},
};
constexpr FlexibleSlot rules61Trail[]{
    {6, redToBlueTektite, SpawnProfile::LandHopper, {}, {}, true},
};

constexpr FlexibleRoom rules61Rooms[]{
    {SCENE_FIRE_TEMPLE, "scenes/nonmq/HIDAN_scene/HIDAN_room_1", false, 2, 3, 37, 6, 30,
     0x36d1a229590f278cULL, rules61FireRoom1, "", true},
    {SCENE_INSIDE_GANONS_CASTLE, "scenes/mq/ganontika_scene/ganontika_room_3", true, 2, 1, 21, 6, 18,
     0xc7bd9a76f3bd67c8ULL, rules61CastleRoom3, "", true},
    {SCENE_INSIDE_GANONS_CASTLE, "scenes/mq/ganontika_scene/ganontika_room_18", true, 2, 0, 21, 6, 31,
     0x1378eedd0eb1d147ULL, rules61CastleRoom18, "", true},
    {SCENE_SPIRIT_TEMPLE, "scenes/nonmq/jyasinzou_scene/jyasinzou_room_14", false, 2, 0, 33, 6, 4,
     0xa32296c82927df05ULL, rules61SpiritRoom14, "", true},
    {SCENE_ICE_CAVERN, "scenes/nonmq/ice_doukutu_scene/ice_doukutu_room_9", false, 2, 1, 12, 7, 16,
     0xb9d4e059a6827dafULL, rules61IceRoom9, "", true},
    {SCENE_DEATH_MOUNTAIN_TRAIL, "scenes/shared/spot16_scene/spot16_room_0", false, 2, 0, 0, 7, 54,
     0xa0f2b65fbd6de9e5ULL, rules61Trail, "scenes/shared/spot16_scene/spot16_room_0Set_0003F0", true},
};
