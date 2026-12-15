// Authenticated stock rooms with native Keese banks and independent shutters.
constexpr EnemyVariantRule perchToFlight71{{ACTOR_EN_FIREFLY, 3}, {ACTOR_EN_FIREFLY, 2}, OBJECT_FIREFLY, OBJECT_FIREFLY, EnemyTerrain::JabuAir};
constexpr EnemyVariantRule perchToIce71{{ACTOR_EN_FIREFLY, 3}, {ACTOR_EN_FIREFLY, 4}, OBJECT_FIREFLY, OBJECT_FIREFLY, EnemyTerrain::JabuAir};
constexpr SpawnPosition rules71Slots0Anchor1[]{{4983, -1078, 2686}, {4955, -1078, 2686}, {5011, -1078, 2686}, {4983, -1078, 2658}};
constexpr SpawnPosition rules71Slots0Anchor2[]{{5089, -1078, 1581}, {5061, -1078, 1581}, {5117, -1078, 1581}, {5089, -1078, 1609}};
constexpr FlexibleSlot rules71Slots0[]{
    {1, perchToFlight71, SpawnProfile::OpenKeeseFlight, rules71Slots0Anchor1, {}, true},
    {1, perchToIce71, SpawnProfile::OpenKeeseFlight, rules71Slots0Anchor1, {}, true},
    {2, perchToFlight71, SpawnProfile::OpenKeeseFlight, rules71Slots0Anchor2, {}, true},
    {2, perchToIce71, SpawnProfile::OpenKeeseFlight, rules71Slots0Anchor2, {}, true},
};
constexpr SpawnPosition rules71Slots5Anchor0[]{{-4160, -1298, -2657}, {-4188, -1298, -2657}, {-4132, -1298, -2657}, {-4160, -1298, -2629}};
constexpr SpawnPosition rules71Slots5Anchor1[]{{-4456, -1298, -2658}, {-4484, -1298, -2658}, {-4428, -1298, -2658}, {-4456, -1298, -2630}};
constexpr SpawnPosition rules71Slots5Anchor2[]{{-4207, -1298, -2364}, {-4235, -1298, -2364}, {-4179, -1298, -2364}, {-4207, -1298, -2392}};
constexpr SpawnPosition rules71Slots5Anchor3[]{{-4443, -1298, -2367}, {-4471, -1298, -2367}, {-4415, -1298, -2367}, {-4443, -1298, -2395}};
constexpr FlexibleSlot rules71Slots5[]{
    {0, perchToFlight71, SpawnProfile::OpenKeeseFlight, rules71Slots5Anchor0, {}, true},
    {0, perchToIce71, SpawnProfile::OpenKeeseFlight, rules71Slots5Anchor0, {}, true},
    {1, perchToFlight71, SpawnProfile::OpenKeeseFlight, rules71Slots5Anchor1, {}, true},
    {1, perchToIce71, SpawnProfile::OpenKeeseFlight, rules71Slots5Anchor1, {}, true},
    {2, perchToFlight71, SpawnProfile::OpenKeeseFlight, rules71Slots5Anchor2, {}, true},
    {2, perchToIce71, SpawnProfile::OpenKeeseFlight, rules71Slots5Anchor2, {}, true},
    {3, perchToFlight71, SpawnProfile::OpenKeeseFlight, rules71Slots5Anchor3, {}, true},
    {3, perchToIce71, SpawnProfile::OpenKeeseFlight, rules71Slots5Anchor3, {}, true},
};
constexpr SpawnPosition rules71Slots6Anchor0[]{{4983, -1078, 2686}, {4955, -1078, 2686}, {5011, -1078, 2686}, {4983, -1078, 2658}};
constexpr SpawnPosition rules71Slots6Anchor1[]{{5089, -1078, 1581}, {5061, -1078, 1581}, {5117, -1078, 1581}, {5089, -1078, 1609}};
constexpr FlexibleSlot rules71Slots6[]{
    {0, perchToFlight71, SpawnProfile::OpenKeeseFlight, rules71Slots6Anchor0, {}, true},
    {0, perchToIce71, SpawnProfile::OpenKeeseFlight, rules71Slots6Anchor0, {}, true},
    {1, perchToFlight71, SpawnProfile::OpenKeeseFlight, rules71Slots6Anchor1, {}, true},
    {1, perchToIce71, SpawnProfile::OpenKeeseFlight, rules71Slots6Anchor1, {}, true},
};
constexpr FlexibleRoom rules71Rooms[]{
    {SCENE_SHADOW_TEMPLE, "scenes/nonmq/HAKAdan_scene/HAKAdan_room_16", false, 2, 0, 23, 6, 13,
     0xf4b1f10c5753d368ULL, rules71Slots0, "scenes/nonmq/HAKAdan_scene/HAKAdan_room_16", false, "", 1},
    {SCENE_SHADOW_TEMPLE, "scenes/mq/HAKAdan_scene/HAKAdan_room_13", true, 2, 0, 23, 6, 13,
     0x206f4c9fb3df21ccULL, rules71Slots5, "scenes/mq/HAKAdan_scene/HAKAdan_room_13", false, "", 1},
    {SCENE_SHADOW_TEMPLE, "scenes/mq/HAKAdan_scene/HAKAdan_room_16", true, 2, 0, 23, 6, 23,
     0xe46797be2005d4a3ULL, rules71Slots6, "scenes/mq/HAKAdan_scene/HAKAdan_room_16", false, "", 1},
};
