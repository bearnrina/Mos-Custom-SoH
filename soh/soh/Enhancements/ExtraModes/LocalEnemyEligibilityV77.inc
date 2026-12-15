// MQ Training Ground room 7. Leave the authored timer, switch chest, Armos,
// and existing Lizalfos and Dinolfos in their native roles.
constexpr FlexibleRoomExit trainingGroundRoom7Exits77[]{
    {7, 0, ACTOR_DOOR_SHUTTER, {860, -80, -180}, -16384, 154},
    {6, 7, ACTOR_DOOR_SHUTTER, {1480, -79, -600}, 0, 158},
};
constexpr EnemyVariantRule adultDodongoToLizalfos77{
    {ACTOR_EN_DODONGO, -1}, {ACTOR_EN_ZF, -1}, OBJECT_DODONGO, OBJECT_ZF, EnemyTerrain::Ground};
constexpr EnemyVariantRule adultDodongoToDinolfos77{
    {ACTOR_EN_DODONGO, -1}, {ACTOR_EN_ZF, -2}, OBJECT_DODONGO, OBJECT_ZF, EnemyTerrain::Ground};
constexpr FlexibleSlot trainingGroundRoom7Slots77[]{
    {3, adultDodongoToLizalfos77, SpawnProfile::GroundCrawler, {}},
    {3, adultDodongoToDinolfos77, SpawnProfile::GroundCrawler, {}},
    {4, adultDodongoToLizalfos77, SpawnProfile::GroundCrawler, {}},
    {4, adultDodongoToDinolfos77, SpawnProfile::GroundCrawler, {}},
};
constexpr FlexibleRoomExit ganonRoom9Exits77[]{
    {9, 9, ACTOR_DOOR_SHUTTER, {-1919, -240, -840}, 16384, 127},
    {1, 9, ACTOR_DOOR_SHUTTER, {-1319, -240, -840}, -16384, 63},
    {8, 9, ACTOR_DOOR_SHUTTER, {-2257, -240, -840}, 16384, 725},
};
constexpr EnemyVariantRule torchSlugToDinolfos77{
    {ACTOR_EN_BW, -1}, {ACTOR_EN_ZF, -2}, OBJECT_BW, OBJECT_ZF, EnemyTerrain::Ground};
constexpr EnemyVariantRule dinolfosToTorchSlug77{
    {ACTOR_EN_ZF, -2}, {ACTOR_EN_BW, -1}, OBJECT_ZF, OBJECT_BW, EnemyTerrain::Ground};
constexpr FlexibleSlot ganonRoom9Slots77[]{
    {6, torchSlugToDinolfos77, SpawnProfile::GroundCrawler, {}},
    {7, torchSlugToDinolfos77, SpawnProfile::GroundCrawler, {}},
    {8, dinolfosToTorchSlug77, SpawnProfile::GroundCrawler, {}},
};
constexpr RegionalSpawnDonor ganonDinolfosDonor77{
    SCENE_INSIDE_GANONS_CASTLE, 9, "scenes/mq/ganontika_scene/ganontika_room_9", 2};
constexpr FlexibleRoomExit ganonRoom14Exits77[]{
    {1, 14, ACTOR_DOOR_SHUTTER, {-616, 150, -1907}, -27307, 63},
    {15, 14, ACTOR_DOOR_SHUTTER, {-1952, 153, -3861}, 5461, 129},
};
constexpr FlexibleSlot ganonRoom14Slots77[]{
    {1, torchSlugToDinolfos77, SpawnProfile::GroundCrawler, {}, ganonDinolfosDonor77},
    {2, torchSlugToDinolfos77, SpawnProfile::GroundCrawler, {}, ganonDinolfosDonor77},
};
constexpr RegionalSpawnDonor trainingGroundLizalfosDonor77{
    SCENE_GERUDO_TRAINING_GROUND, 7, "scenes/mq/men_scene/men_room_7", 2};
constexpr FlexibleRoomExit trainingGroundRoom5Exits77[]{
    {4, 5, ACTOR_DOOR_SHUTTER, {823, -81, -2748}, 16384, 153},
    {6, 5, ACTOR_DOOR_SHUTTER, {1443, -81, -2408}, -32768, 153},
};
constexpr EnemyVariantRule torchSlugToLizalfos77{
    {ACTOR_EN_BW, -1}, {ACTOR_EN_ZF, -1}, OBJECT_BW, OBJECT_ZF, EnemyTerrain::Ground};
constexpr FlexibleSlot trainingGroundRoom5Slots77[]{
    {2, torchSlugToLizalfos77, SpawnProfile::GroundCrawler, {}, trainingGroundLizalfosDonor77},
};
constexpr RegionalSpawnDonor waterTempleLizalfosDonor77{
    SCENE_WATER_TEMPLE, 10, "scenes/mq/MIZUsin_scene/MIZUsin_room_10", 2};
constexpr FlexibleRoomExit waterTempleRoom14Exits77[]{
    {12, 14, ACTOR_DOOR_SHUTTER, {-180, 0, -3170}, -32768, 104},
    {14, 15, ACTOR_DOOR_SHUTTER, {-680, 120, -3670}, -16384, 486},
};
constexpr FlexibleSlot waterTempleRoom14Slots77[]{
    {1, adultDodongoToLizalfos77, SpawnProfile::GroundCrawler, {}, waterTempleLizalfosDonor77},
};
constexpr RegionalSpawnDonor spiritTorchSlugDonor77{
    SCENE_SPIRIT_TEMPLE, 22, "scenes/nonmq/jyasinzou_scene/jyasinzou_room_22", 2};
constexpr EnemyVariantRule enemyArmosToTorchSlug77{
    {ACTOR_EN_AM, -1}, {ACTOR_EN_BW, -1}, OBJECT_AM, OBJECT_BW, EnemyTerrain::Ground};
constexpr EnemyVariantRule lizalfosToTorchSlug77{
    {ACTOR_EN_ZF, -1}, {ACTOR_EN_BW, -1}, OBJECT_ZF, OBJECT_BW, EnemyTerrain::Ground};
constexpr FlexibleRoomExit spiritOriginalRoom0Exits77[]{
    {15, 0, ACTOR_DOOR_SHUTTER, {1060, 0, -586}, 0, 717},
    {13, 0, ACTOR_DOOR_SHUTTER, {1372, 30, -559}, -10923, 142},
    {14, 0, ACTOR_DOOR_SHUTTER, {748, 30, -559}, 10923, 142},
    {0, 1, ACTOR_EN_HOLL, {-627, -50, -1}, -16384, 63},
    {6, 0, ACTOR_EN_HOLL, {0, 377, -61}, -32768, 191},
};
constexpr FlexibleSlot spiritOriginalRoom0Slots77[]{
    {0, enemyArmosToTorchSlug77, SpawnProfile::GroundCrawler, {}, spiritTorchSlugDonor77},
    {1, enemyArmosToTorchSlug77, SpawnProfile::GroundCrawler, {}, spiritTorchSlugDonor77},
};
constexpr FlexibleRoomExit spiritOriginalRoom4Exits77[]{
    {4, 1, ACTOR_DOOR_SHUTTER, {-1060, 40, -1110}, 0, 734},
    {5, 4, ACTOR_DOOR_SHUTTER, {-660, 480, -850}, -16384, 163},
};
constexpr FlexibleSlot spiritOriginalRoom4Slots77[]{
    {4, lizalfosToTorchSlug77, SpawnProfile::GroundCrawler, {}, spiritTorchSlugDonor77},
    {5, lizalfosToTorchSlug77, SpawnProfile::GroundCrawler, {}, spiritTorchSlugDonor77},
};
constexpr RegionalSpawnDonor trainingGroundOriginalTorchSlugDonor77{
    SCENE_GERUDO_TRAINING_GROUND, 5, "scenes/nonmq/men_scene/men_room_5", 2};
constexpr RegionalSpawnDonor trainingGroundOriginalDinolfosDonor77{
    SCENE_GERUDO_TRAINING_GROUND, 7, "scenes/nonmq/men_scene/men_room_7", 2};
constexpr EnemyVariantRule stalfosToTorchSlug77{
    {ACTOR_EN_TEST, 2}, {ACTOR_EN_BW, -1}, OBJECT_SK2, OBJECT_BW, EnemyTerrain::Ground};
constexpr FlexibleRoomExit trainingGroundOriginalRoom1Exits77[]{
    {2, 1, ACTOR_DOOR_SHUTTER, {-1580, -80, -620}, 0, 159},
    {1, 0, ACTOR_DOOR_SHUTTER, {-980, -80, -180}, 16384, 63},
};
constexpr FlexibleSlot trainingGroundOriginalRoom1Slots77[]{
    {1, stalfosToTorchSlug77, SpawnProfile::GroundCrawler, {}, trainingGroundOriginalTorchSlugDonor77},
};
constexpr EnemyVariantRule wolfosToDinolfos77{
    {ACTOR_EN_WF, -256}, {ACTOR_EN_ZF, -2}, OBJECT_WF, OBJECT_ZF, EnemyTerrain::Ground};
constexpr EnemyVariantRule whiteWolfosToTorchSlug77{
    {ACTOR_EN_WF, -255}, {ACTOR_EN_BW, -1}, OBJECT_WF, OBJECT_BW, EnemyTerrain::Ground};
constexpr FlexibleRoomExit trainingGroundOriginalRoom3Exits77[]{
    {3, 2, ACTOR_DOOR_SHUTTER, {-1579, 160, -2167}, 0, 156},
    {10, 3, ACTOR_DOOR_SHUTTER, {-1577, 159, -3497}, 0, 143},
    {3, 4, ACTOR_DOOR_SHUTTER, {-777, 239, -2747}, 16384, 63},
};
constexpr FlexibleSlot trainingGroundOriginalRoom3Slots77[]{
    {1, wolfosToDinolfos77, SpawnProfile::GroundCrawler, {}, trainingGroundOriginalDinolfosDonor77},
    {2, wolfosToDinolfos77, SpawnProfile::GroundCrawler, {}, trainingGroundOriginalDinolfosDonor77},
    {5, whiteWolfosToTorchSlug77, SpawnProfile::GroundCrawler, {}, trainingGroundOriginalTorchSlugDonor77},
};
constexpr RegionalSpawnDonor cavernLizalfosDonor77{
    SCENE_DODONGOS_CAVERN, 8, "scenes/mq/ddan_scene/ddan_room_8", 2};
constexpr FlexibleRoomExit cavernRoom5Exits77[]{
    {5, 2, ACTOR_DOOR_SHUTTER, {-1960, 531, -732}, -32768, 165},
    {0, 5, ACTOR_DOOR_SHUTTER, {-1548, 531, -320}, -16384, 127},
};
constexpr FlexibleSlot cavernRoom5Slots77[]{
    {4, adultDodongoToLizalfos77, SpawnProfile::GroundCrawler, {}, cavernLizalfosDonor77},
    {5, adultDodongoToLizalfos77, SpawnProfile::GroundCrawler, {}, cavernLizalfosDonor77},
    {6, adultDodongoToLizalfos77, SpawnProfile::GroundCrawler, {}, cavernLizalfosDonor77},
};
constexpr RegionalSpawnDonor fireTempleTorchSlugDonor77{
    SCENE_FIRE_TEMPLE, 7, "scenes/mq/HIDAN_scene/HIDAN_room_7", 2};
constexpr FlexibleRoomExit fireTempleRoom4Exits77[]{
    {5, 4, ACTOR_EN_HOLL, {2080, 2450, -640}, 16384, 191},
    {4, 21, ACTOR_EN_DOOR, {3070, 2060, 0}, 16384, 63},
    {5, 4, ACTOR_EN_DOOR, {2580, 2800, 0}, -16384, 63},
};
constexpr FlexibleSlot fireTempleRoom4Slots77[]{
    {3, lizalfosToTorchSlug77, SpawnProfile::GroundCrawler, {}, fireTempleTorchSlugDonor77},
};
constexpr FlexibleRoomExit fireTempleRoom5Exits77[]{
    {5, 4, ACTOR_EN_HOLL, {2080, 2450, -640}, 16384, 191},
    {23, 5, ACTOR_DOOR_SHUTTER, {1780, 2800, -1500}, 0, 190},
    {6, 5, ACTOR_DOOR_SHUTTER, {1550, 2800, -330}, -32768, 191},
    {5, 7, ACTOR_EN_DOOR, {1580, 4000, -590}, 0, 63},
    {5, 4, ACTOR_EN_DOOR, {2580, 2800, 0}, -16384, 63},
    {16, 5, ACTOR_EN_DOOR, {1460, 2940, -630}, 16384, 154},
};
constexpr FlexibleSlot fireTempleRoom5Slots77[]{
    {8, lizalfosToTorchSlug77, SpawnProfile::GroundCrawler, {}, fireTempleTorchSlugDonor77},
    {9, lizalfosToTorchSlug77, SpawnProfile::GroundCrawler, {}, fireTempleTorchSlugDonor77},
    {10, lizalfosToTorchSlug77, SpawnProfile::GroundCrawler, {}, fireTempleTorchSlugDonor77},
    {11, lizalfosToTorchSlug77, SpawnProfile::GroundCrawler, {}, fireTempleTorchSlugDonor77},
};
constexpr EnemyVariantRule jabuLizalfosToLikeLike77{
    {ACTOR_EN_ZF, -1}, {ACTOR_EN_RR, -1}, OBJECT_ZF, OBJECT_RR, EnemyTerrain::Ground};
constexpr FlexibleRoomExit jabuRoom14ChildExits77[]{
    {14, 3, ACTOR_DOOR_SHUTTER, {460, -1033, -3223}, -16384, 188},
    {14, 1, ACTOR_DOOR_SHUTTER, {313, -1153, -1703}, -16384, 63},
};
constexpr FlexibleSlot jabuRoom14ChildSlots77[]{
    {4, jabuLizalfosToLikeLike77, SpawnProfile::GroundCrawler, {}},
};
constexpr EnemyVariantRule armosToLikeLike77{
    {ACTOR_EN_AM, -1}, {ACTOR_EN_RR, -1}, OBJECT_AM, OBJECT_RR, EnemyTerrain::Ground};
constexpr EnemyVariantRule armosToWolfos77{
    {ACTOR_EN_AM, -1}, {ACTOR_EN_WF, -256}, OBJECT_AM, OBJECT_WF, EnemyTerrain::Ground};
constexpr EnemyVariantRule torchSlugToWolfos77{
    {ACTOR_EN_BW, -1}, {ACTOR_EN_WF, -256}, OBJECT_BW, OBJECT_WF, EnemyTerrain::Ground};
constexpr RegionalSpawnDonor spiritLikeLikeDonor77{
    SCENE_SPIRIT_TEMPLE, 12, "scenes/nonmq/jyasinzou_scene/jyasinzou_room_12", 2};
constexpr RegionalSpawnDonor spiritWolfosDonor77{
    SCENE_SPIRIT_TEMPLE, 14, "scenes/nonmq/jyasinzou_scene/jyasinzou_room_14", 2};
constexpr FlexibleRoomExit spiritOriginalRoom18Exits77[]{
    {21, 18, ACTOR_DOOR_SHUTTER, {1890, 843, -410}, 0, 150},
    {19, 18, ACTOR_DOOR_SHUTTER, {1960, 843, 470}, -32768, 175},
    {18, 17, ACTOR_DOOR_SHUTTER, {1700, 843, 150}, -16384, 127},
};
constexpr LocalEnemyShuffle::SpawnPosition spiritRoom18Slot0Zone77[]{{1937, 843, -7}};
constexpr LocalEnemyShuffle::SpawnPosition spiritRoom18Slot1Zone77[]{{1943, 843, 135}};
constexpr LocalEnemyShuffle::SpawnPosition spiritRoom18Slot2Zone77[]{{2140, 843, 231}};
constexpr FlexibleSlot spiritOriginalRoom18Slots77[]{
    {0, armosToLikeLike77, SpawnProfile::GroundCrawler, spiritRoom18Slot0Zone77, spiritLikeLikeDonor77},
    {1, armosToWolfos77, SpawnProfile::GroundCrawler, spiritRoom18Slot1Zone77, spiritWolfosDonor77},
    {2, armosToLikeLike77, SpawnProfile::GroundCrawler, spiritRoom18Slot2Zone77, spiritLikeLikeDonor77},
};
constexpr RegionalSpawnDonor castleOriginalWolfosDonor77{
    SCENE_INSIDE_GANONS_CASTLE, 5, "scenes/nonmq/ganontika_scene/ganontika_room_5", 2};
constexpr FlexibleRoomExit castleOriginalRoom18Exits77[]{
    {18, 17, ACTOR_DOOR_SHUTTER, {-1253, 150, 691}, 10923, 139},
    {19, 18, ACTOR_DOOR_SHUTTER, {-1296, 150, 1405}, 27307, 153},
    {18, 18, ACTOR_DOOR_SHUTTER, {-1645, 150, 690}, 27307, 154},
};
constexpr LocalEnemyShuffle::SpawnPosition castleRoom18Slot6Zone77[]{{-1433, 150, 530}};
constexpr LocalEnemyShuffle::SpawnPosition castleRoom18Slot7Zone77[]{{-1547, 150, 684}};
constexpr FlexibleSlot castleOriginalRoom18Slots77[]{
    {6, torchSlugToWolfos77, SpawnProfile::GroundCrawler, castleRoom18Slot6Zone77, castleOriginalWolfosDonor77},
    {7, torchSlugToWolfos77, SpawnProfile::GroundCrawler, castleRoom18Slot7Zone77, castleOriginalWolfosDonor77},
};
constexpr FlexibleRoomExit trainingGroundOriginalRoom5Exits77[]{
    {4, 5, ACTOR_DOOR_SHUTTER, {823, -81, -2748}, 16384, 153},
    {6, 5, ACTOR_DOOR_SHUTTER, {1443, -81, -2408}, -32768, 78},
};
constexpr FlexibleSlot trainingGroundOriginalRoom5Slots77[]{
    {1, torchSlugToDinolfos77, SpawnProfile::GroundCrawler, {}, trainingGroundOriginalDinolfosDonor77},
    {2, torchSlugToDinolfos77, SpawnProfile::GroundCrawler, {}, trainingGroundOriginalDinolfosDonor77},
};
constexpr EnemyVariantRule dekuBabaToScrub77{
    {ACTOR_EN_DEKUBABA, 0}, {ACTOR_EN_DEKUNUTS, -256}, OBJECT_DEKUBABA, OBJECT_DEKUNUTS, EnemyTerrain::Ground};
constexpr RegionalSpawnDonor dekuTreeScrubDonor77{
    SCENE_DEKU_TREE, 4, "scenes/mq/ydan_scene/ydan_room_4", 2};
constexpr FlexibleRoomExit dekuTreeRoom7AdultExits77[]{
    {8, 7, ACTOR_DOOR_SHUTTER, {-2420, -760, -453}, 8192, 63},
    {7, 6, ACTOR_DOOR_SHUTTER, {-1855, -760, 770}, 0, 127},
    {7, 3, ACTOR_EN_HOLL, {-1055, -820, 0}, 16384, 319},
};
constexpr LocalEnemyShuffle::SpawnPosition dekuTreeRoom7Slot7Zone77[]{{-2189, -760, -235}};
constexpr FlexibleSlot dekuTreeRoom7AdultSlots77[]{
    {6, dekuBabaToScrub77, SpawnProfile::GroundCrawler, {}, dekuTreeScrubDonor77},
    {7, dekuBabaToScrub77, SpawnProfile::GroundCrawler, dekuTreeRoom7Slot7Zone77, dekuTreeScrubDonor77},
};
constexpr EnemyVariantRule gohmaEggToSmallBaba77{
    {ACTOR_EN_GOMA, 6}, {ACTOR_EN_DEKUBABA, 0}, OBJECT_GOL, OBJECT_DEKUBABA, EnemyTerrain::Ground};
constexpr RegionalSpawnDonor dekuTreeSmallBabaDonor77{
    SCENE_DEKU_TREE, 0, "scenes/mq/ydan_scene/ydan_room_0", 0};
constexpr FlexibleRoomExit dekuTreeRoom1ChildExits77[]{
    {1, 0, ACTOR_DOOR_SHUTTER, {-455, 400, 455}, 24576, 63},
    {2, 1, ACTOR_DOOR_SHUTTER, {-936, 400, 936}, 24576, 140},
};
constexpr FlexibleSlot dekuTreeRoom1ChildSlots77[]{
    {9, gohmaEggToSmallBaba77, SpawnProfile::GroundCrawler, {}, dekuTreeSmallBabaDonor77},
};
constexpr EnemyVariantRule armosToAdultDodongo77{
    {ACTOR_EN_AM, -1}, {ACTOR_EN_DODONGO, -1}, OBJECT_AM, OBJECT_DODONGO, EnemyTerrain::Ground};
constexpr EnemyVariantRule lizalfosToArmos77{
    {ACTOR_EN_ZF, -1}, {ACTOR_EN_AM, -1}, OBJECT_ZF, OBJECT_AM, EnemyTerrain::Ground};
constexpr RegionalSpawnDonor cavernAdultDodongoDonor77{
    SCENE_DODONGOS_CAVERN, 5, "scenes/mq/ddan_scene/ddan_room_5", 2};
constexpr FlexibleRoomExit cavernRoom8Exits77[]{
    {7, 8, ACTOR_EN_HOLL, {620, 76, -2784}, 16384, 63},
    {7, 8, ACTOR_EN_HOLL, {593, 76, -3814}, 16384, 63},
    {8, 14, ACTOR_DOOR_SHUTTER, {1473, 76, -4229}, -32768, 127},
};
constexpr LocalEnemyShuffle::SpawnPosition cavernRoom8Slot1Zone77[]{{1464, 16, -3859}};
constexpr LocalEnemyShuffle::SpawnPosition cavernRoom8Slot15Zone77[]{{1558, 16, -3604}};
constexpr FlexibleSlot cavernRoom8Slots77[]{
    {1, armosToAdultDodongo77, SpawnProfile::GroundCrawler, cavernRoom8Slot1Zone77, cavernAdultDodongoDonor77},
    {15, lizalfosToArmos77, SpawnProfile::GroundCrawler, cavernRoom8Slot15Zone77},
};
constexpr EnemyVariantRule adultDodongoToArmos77{
    {ACTOR_EN_DODONGO, -1}, {ACTOR_EN_AM, -1}, OBJECT_DODONGO, OBJECT_AM, EnemyTerrain::Ground};
constexpr RegionalSpawnDonor cavernOriginalArmosDonor77{
    SCENE_DODONGOS_CAVERN, 14, "scenes/nonmq/ddan_scene/ddan_room_14", 0};
constexpr FlexibleRoomExit cavernOriginalRoom4Exits77[]{
    {4, 3, ACTOR_DOOR_SHUTTER, {2787, 100, -2432}, 10923, 133},
    {4, 13, ACTOR_DOOR_SHUTTER, {2433, 100, -2894}, -32768, 63},
    {0, 4, ACTOR_DOOR_SHUTTER, {1460, 80, -920}, 16384, 161},
};
constexpr LocalEnemyShuffle::SpawnPosition cavernOriginalRoom4Slot1Zone77[]{{1683, 80, -998}};
constexpr LocalEnemyShuffle::SpawnPosition cavernOriginalRoom4Slot2Zone77[]{{2193, 80, -1882}};
constexpr FlexibleSlot cavernOriginalRoom4ChildSlots77[]{
    {0, adultDodongoToArmos77, SpawnProfile::GroundCrawler, {}, cavernOriginalArmosDonor77},
    {1, adultDodongoToArmos77, SpawnProfile::GroundCrawler, cavernOriginalRoom4Slot1Zone77, cavernOriginalArmosDonor77},
    {2, adultDodongoToArmos77, SpawnProfile::GroundCrawler, cavernOriginalRoom4Slot2Zone77, cavernOriginalArmosDonor77},
};
constexpr EnemyVariantRule shadowBeamosToLikeLike77{
    {ACTOR_EN_VM, 1792}, {ACTOR_EN_RR, -1}, OBJECT_VM, OBJECT_RR, EnemyTerrain::Ground};
constexpr RegionalSpawnDonor shadowLikeLikeDonor77{
    SCENE_SHADOW_TEMPLE, 15, "scenes/mq/HAKAdan_scene/HAKAdan_room_15", 2};
constexpr FlexibleRoomExit shadowRoom9Exits77[]{
    {16, 9, ACTOR_EN_DOOR, {4678, -1143, 2555}, 0, 63},
    {11, 9, ACTOR_EN_DOOR, {2478, -1343, 1474}, 0, 151},
    {10, 9, ACTOR_EN_HOLL, {1471, -1343, 3615}, -32768, 319},
    {8, 9, ACTOR_EN_HOLL, {4018, -983, 1364}, -16384, 319},
};
constexpr LocalEnemyShuffle::SpawnPosition shadowRoom9Slot7Zone77[]{{3865, -1143, 3405}};
constexpr FlexibleSlot shadowRoom9Slots77[]{
    {7, shadowBeamosToLikeLike77, SpawnProfile::GroundCrawler, shadowRoom9Slot7Zone77, shadowLikeLikeDonor77},
};
constexpr EnemyVariantRule castleBeamosToArmos77{
    {ACTOR_EN_VM, 1281}, {ACTOR_EN_AM, -1}, OBJECT_VM, OBJECT_AM, EnemyTerrain::Ground};
constexpr RegionalSpawnDonor castleArmosDonor77{
    SCENE_INSIDE_GANONS_CASTLE, 0, "scenes/mq/ganontika_scene/ganontika_room_0", 2};
constexpr FlexibleRoomExit castleRoom12Exits77[]{
    {12, 1, ACTOR_DOOR_SHUTTER, {616, 150, -1907}, -5461, 63},
    {13, 12, ACTOR_DOOR_SHUTTER, {2116, 210, -4505}, -5461, 139},
};
constexpr LocalEnemyShuffle::SpawnPosition castleRoom12Slot7Zone77[]{{1400, 150, -3077}};
constexpr FlexibleSlot castleRoom12Slots77[]{
    {7, castleBeamosToArmos77, SpawnProfile::GroundCrawler, castleRoom12Slot7Zone77, castleArmosDonor77},
};
constexpr EnemyVariantRule cavernOriginalArmosToDodongo78{
    {ACTOR_EN_AM, -1}, {ACTOR_EN_DODONGO, -1}, OBJECT_AM, OBJECT_DODONGO, EnemyTerrain::Ground};
constexpr RegionalSpawnDonor cavernOriginalDodongoDonor78{
    SCENE_DODONGOS_CAVERN, 4, "scenes/nonmq/ddan_scene/ddan_room_4", 2};
constexpr RegionalSpawnDonor cavernOriginalChildDodongoDonor78{
    SCENE_DODONGOS_CAVERN, 4, "scenes/nonmq/ddan_scene/ddan_room_4", 0};
constexpr FlexibleRoomExit cavernOriginalRoom14Exits78[]{
    {8, 14, ACTOR_DOOR_SHUTTER, {1473, 76, -4229}, -32768, 63},
};
constexpr LocalEnemyShuffle::SpawnPosition cavernOriginalRoom14Zone78[]{{1565, 76, -4658}};
constexpr FlexibleSlot cavernOriginalRoom14Slots78[]{
    {0, cavernOriginalArmosToDodongo78, SpawnProfile::GroundCrawler, cavernOriginalRoom14Zone78,
     cavernOriginalDodongoDonor78},
};
constexpr FlexibleSlot cavernOriginalChildRoom14Slots78[]{
    {0, cavernOriginalArmosToDodongo78, SpawnProfile::GroundCrawler, cavernOriginalRoom14Zone78,
     cavernOriginalChildDodongoDonor78},
};

constexpr EnemyVariantRule shadowOriginalBeamosToLikeLike78{
    {ACTOR_EN_VM, 1281}, {ACTOR_EN_RR, -1}, OBJECT_VM, OBJECT_RR, EnemyTerrain::Ground};
constexpr RegionalSpawnDonor shadowOriginalLikeLikeDonor78{
    SCENE_SHADOW_TEMPLE, 16, "scenes/nonmq/HAKAdan_scene/HAKAdan_room_16", 2};
constexpr LocalEnemyShuffle::SpawnPosition shadowOriginalRoom9Zone78[]{{2173, -1343, 3477}};
constexpr FlexibleSlot shadowOriginalRoom9Slots78[]{
    {5, shadowOriginalBeamosToLikeLike78, SpawnProfile::GroundCrawler, shadowOriginalRoom9Zone78,
     shadowOriginalLikeLikeDonor78},
};

constexpr EnemyVariantRule castleOriginalBeamosToWolfos78{
    {ACTOR_EN_VM, 1536}, {ACTOR_EN_WF, -256}, OBJECT_VM, OBJECT_WF, EnemyTerrain::Ground};
constexpr RegionalSpawnDonor castleOriginalWolfosDonor78{
    SCENE_INSIDE_GANONS_CASTLE, 5, "scenes/nonmq/ganontika_scene/ganontika_room_5", 2};
constexpr FlexibleRoomExit castleOriginalRoom17Exits78[]{
    {1, 17, ACTOR_DOOR_SHUTTER, {-616, 150, 227}, -5461, 63},
    {18, 17, ACTOR_DOOR_SHUTTER, {-1253, 150, 691}, 10923, 139},
};
constexpr LocalEnemyShuffle::SpawnPosition castleOriginalRoom17Zone78[]{{-740, 150, 678}};
constexpr FlexibleSlot castleOriginalRoom17Slots78[]{
    {10, castleOriginalBeamosToWolfos78, SpawnProfile::LandHopper, castleOriginalRoom17Zone78,
     castleOriginalWolfosDonor78},
};

constexpr EnemyVariantRule cavernBeamosToScrub78{
    {ACTOR_EN_VM, 1025}, {ACTOR_EN_DEKUNUTS, -256}, OBJECT_VM, OBJECT_DEKUNUTS, EnemyTerrain::Ground};
constexpr EnemyVariantRule cavernBeamosToArmos78{
    {ACTOR_EN_VM, 1025}, {ACTOR_EN_AM, -1}, OBJECT_VM, OBJECT_AM, EnemyTerrain::Ground};
constexpr RegionalSpawnDonor cavernScrubDonor78{
    SCENE_DODONGOS_CAVERN, 13, "scenes/mq/ddan_scene/ddan_room_13", 2};
constexpr RegionalSpawnDonor cavernArmosDonor78{
    SCENE_DODONGOS_CAVERN, 8, "scenes/mq/ddan_scene/ddan_room_8", 2};
constexpr FlexibleRoomExit cavernRoom2Exits78[]{
    {2, 15, ACTOR_DOOR_SHUTTER, {-1960, 0, -740}, 0, 63},
    {5, 2, ACTOR_DOOR_SHUTTER, {-1960, 531, -732}, -32768, 165},
    {2, 0, ACTOR_DOOR_SHUTTER, {-840, 0, -1520}, 16384, 131},
};
constexpr LocalEnemyShuffle::SpawnPosition cavernRoom2Slot7Zone78[]{{-2188, 0, -1451}};
constexpr FlexibleSlot cavernRoom2Slots78[]{
    {7, cavernBeamosToScrub78, SpawnProfile::GroundCrawler, cavernRoom2Slot7Zone78, cavernScrubDonor78},
    {8, cavernBeamosToArmos78, SpawnProfile::GroundCrawler, {}, cavernArmosDonor78},
};
constexpr EnemyVariantRule cavernBeamosToDodongo78{
    {ACTOR_EN_VM, 1025}, {ACTOR_EN_DODONGO, -1}, OBJECT_VM, OBJECT_DODONGO, EnemyTerrain::Ground};
constexpr RegionalSpawnDonor cavernChildScrubDonor78{
    SCENE_DODONGOS_CAVERN, 13, "scenes/mq/ddan_scene/ddan_room_13", 0};
constexpr RegionalSpawnDonor cavernChildDodongoDonor78{
    SCENE_DODONGOS_CAVERN, 5, "scenes/mq/ddan_scene/ddan_room_5", 0};
constexpr LocalEnemyShuffle::SpawnPosition cavernChildRoom2Slot7Zone78[]{{-2244, 0, -1240}};
constexpr FlexibleSlot cavernChildRoom2Slots78[]{
    {7, cavernBeamosToDodongo78, SpawnProfile::GroundCrawler, cavernChildRoom2Slot7Zone78,
     cavernChildDodongoDonor78},
    {8, cavernBeamosToScrub78, SpawnProfile::GroundCrawler, {}, cavernChildScrubDonor78},
};

constexpr RegionalSpawnDonor jabuChildLikeLikeDonor78{
    SCENE_JABU_JABU, 11, "scenes/mq/bdan_scene/bdan_room_11", 0};
constexpr FlexibleRoomExit jabuChildRoom7Exits78[]{
    {7, 2, ACTOR_DOOR_SHUTTER, {0, -260, -3983}, 0, 147},
    {7, 12, ACTOR_DOOR_SHUTTER, {-660, -260, -5183}, -32768, 63},
    {8, 7, ACTOR_DOOR_SHUTTER, {0, -260, -5303}, 0, 141},
    {7, 11, ACTOR_DOOR_SHUTTER, {660, -260, -5183}, -32768, 129},
    {10, 7, ACTOR_DOOR_SHUTTER, {-1060, -260, -4683}, 16384, 63},
    {9, 7, ACTOR_DOOR_SHUTTER, {1060, -260, -4683}, -16384, 63},
};
constexpr FlexibleSlot jabuChildRoom7Slots78[]{
    {0, jabuLizalfosToLikeLike77, SpawnProfile::GroundCrawler, {}, jabuChildLikeLikeDonor78},
};
constexpr EnemyVariantRule jabuWaterStingerToOctorok78{
    {ACTOR_EN_WEIYER, 0}, {ACTOR_EN_OKUTA, -256}, OBJECT_EI, OBJECT_OKUTA, EnemyTerrain::Water};
constexpr RegionalSpawnDonor jabuOctorokDonor78{
    SCENE_JABU_JABU, 0, "scenes/mq/bdan_scene/bdan_room_0", 0};
constexpr FlexibleRoomExit jabuChildRoom13Exits78[]{
    {3, 13, ACTOR_DOOR_SHUTTER, {-581, -1033, -2742}, -8920, 187},
};
constexpr LocalEnemyShuffle::SpawnPosition jabuChildRoom13Slot5Zone78[]{{-987, -1153, -2604}};
constexpr LocalEnemyShuffle::SpawnPosition jabuChildRoom13Slot6Zone78[]{{-871, -1153, -2316}};
constexpr FlexibleSlot jabuChildRoom13Slots78[]{
    {5, jabuWaterStingerToOctorok78, SpawnProfile::WaterTurret, jabuChildRoom13Slot5Zone78, jabuOctorokDonor78},
    {6, jabuWaterStingerToOctorok78, SpawnProfile::WaterTurret, jabuChildRoom13Slot6Zone78, jabuOctorokDonor78},
};

constexpr EnemyVariantRule fireLizalfosToLikeLike78{
    {ACTOR_EN_ZF, -1}, {ACTOR_EN_RR, -1}, OBJECT_ZF, OBJECT_RR, EnemyTerrain::Ground};
constexpr RegionalSpawnDonor fireLikeLikeDonor78{
    SCENE_FIRE_TEMPLE, 17, "scenes/mq/HIDAN_scene/HIDAN_room_17", 2};
constexpr FlexibleRoomExit fireRoom25Exits78[]{
    {25, 10, ACTOR_EN_DOOR, {-1058, 2800, -906}, -8192, 63},
};
constexpr LocalEnemyShuffle::SpawnPosition fireRoom25Zone78[]{{-762, 2800, -1204}};
constexpr FlexibleSlot fireRoom25Slots78[]{
    {0, fireLizalfosToLikeLike78, SpawnProfile::GroundCrawler, fireRoom25Zone78, fireLikeLikeDonor78},
};

constexpr EnemyVariantRule forestStalfosToWolfos78{
    {ACTOR_EN_TEST, -1}, {ACTOR_EN_WF, -256}, OBJECT_SK2, OBJECT_WF, EnemyTerrain::Ground};
constexpr RegionalSpawnDonor forestWolfosDonor78{
    SCENE_FOREST_TEMPLE, 0, "scenes/nonmq/Bmori1_scene/Bmori1_room_0", 2};
constexpr FlexibleRoomExit forestOriginalRoom6Exits78[]{
    {13, 6, ACTOR_DOOR_SHUTTER, {499, 827, -3320}, -16384, 149},
    {12, 6, ACTOR_DOOR_SHUTTER, {-381, 827, -3320}, 16384, 149},
    {4, 6, ACTOR_DOOR_SHUTTER, {119, 467, -3010}, -32768, 127},
};
constexpr FlexibleSlot forestOriginalRoom6Slots78[]{
    {0, forestStalfosToWolfos78, SpawnProfile::GroundCrawler, {}, forestWolfosDonor78},
    {1, forestStalfosToWolfos78, SpawnProfile::GroundCrawler, {}, forestWolfosDonor78},
};

constexpr RegionalSpawnDonor forestMQWolfosDonor78{
    SCENE_FOREST_TEMPLE, 6, "scenes/mq/Bmori1_scene/Bmori1_room_6", 2};
constexpr FlexibleRoomExit forestRoom5Exits78[]{
    {11, 5, ACTOR_DOOR_SHUTTER, {-1367, 383, -1440}, 16384, 127},
    {2, 5, ACTOR_DOOR_SHUTTER, {-761, 383, -1440}, -16384, 127},
};
constexpr FlexibleSlot forestRoom5Slots78[]{
    {4, forestStalfosToWolfos78, SpawnProfile::GroundCrawler, {}, forestMQWolfosDonor78},
};

constexpr EnemyVariantRule castleStalfosToArmos78{
    {ACTOR_EN_TEST, -1}, {ACTOR_EN_AM, -1}, OBJECT_SK2, OBJECT_AM, EnemyTerrain::Ground};
constexpr EnemyVariantRule castleStalfosToTorchSlug78{
    {ACTOR_EN_TEST, -1}, {ACTOR_EN_BW, -1}, OBJECT_SK2, OBJECT_BW, EnemyTerrain::Ground};
constexpr RegionalSpawnDonor castleTorchSlugDonor78{
    SCENE_INSIDE_GANONS_CASTLE, 14, "scenes/mq/ganontika_scene/ganontika_room_14", 2};
constexpr FlexibleRoomExit castleRoom5Exits78[]{
    {6, 5, ACTOR_DOOR_SHUTTER, {1159, 110, 1167}, -27307, 127},
    {1, 5, ACTOR_DOOR_SHUTTER, {616, 150, 227}, 5461, 63},
};
constexpr FlexibleSlot castleRoom5Slots78[]{
    {1, castleStalfosToArmos78, SpawnProfile::GroundCrawler, {}, castleArmosDonor77},
    {2, castleStalfosToTorchSlug78, SpawnProfile::GroundCrawler, {}, castleTorchSlugDonor78},
};

constexpr EnemyVariantRule fireStalfosToLikeLike78{
    {ACTOR_EN_TEST, -1}, {ACTOR_EN_RR, -1}, OBJECT_SK2, OBJECT_RR, EnemyTerrain::Ground};
constexpr FlexibleRoomExit fireRoom14Exits78[]{
    {10, 14, ACTOR_DOOR_SHUTTER, {-1188, 3680, -197}, -24394, 509},
    {14, 13, ACTOR_EN_DOOR, {-2322, 4180, -765}, -8192, 155},
};
constexpr FlexibleSlot fireRoom14Slots78[]{
    {2, fireStalfosToLikeLike78, SpawnProfile::GroundCrawler, {}, fireLikeLikeDonor78},
};
constexpr FlexibleRoomExit fireRoom15Exits78[]{
    {18, 15, ACTOR_DOOR_SHUTTER, {238, 0, -876}, 0, 127},
    {15, 0, ACTOR_EN_DOOR, {280, 0, 140}, 0, 151},
};
constexpr FlexibleSlot fireRoom15Slots78[]{
    {3, fireStalfosToLikeLike78, SpawnProfile::GroundCrawler, {}, fireLikeLikeDonor78},
};

constexpr EnemyVariantRule iceStalfosToWhiteWolfos78{
    {ACTOR_EN_TEST, -1}, {ACTOR_EN_WF, -255}, OBJECT_SK2, OBJECT_WF, EnemyTerrain::Ground};
constexpr RegionalSpawnDonor iceWhiteWolfosDonor78{
    SCENE_ICE_CAVERN, 3, "scenes/mq/ice_doukutu_scene/ice_doukutu_room_3", 2};
constexpr FlexibleRoomExit iceRoom7Exits78[]{
    {7, 10, ACTOR_DOOR_SHUTTER, {-866, 80, 1216}, 8374, 63},
    {6, 7, ACTOR_DOOR_SHUTTER, {-1340, 280, 729}, 8192, 84},
};
constexpr FlexibleSlot iceRoom7Slots78[]{
    {3, iceStalfosToWhiteWolfos78, SpawnProfile::GroundCrawler, {}, iceWhiteWolfosDonor78},
};

constexpr RegionalSpawnDonor shadowOriginalLikeLikeDonor79{
    SCENE_SHADOW_TEMPLE, 16, "scenes/nonmq/HAKAdan_scene/HAKAdan_room_16", 2};
constexpr RegionalSpawnDonor wellOriginalLikeLikeDonor79{
    SCENE_BOTTOM_OF_THE_WELL, 0, "scenes/nonmq/HAKAdanCH_scene/HAKAdanCH_room_0", 2};
constexpr LocalEnemyShuffle::SpawnPosition shadowOriginalLikeLikeSite79[]{{3421, -543, 164}};
constexpr LocalEnemyShuffle::SpawnPosition shadowMQLikeLikeSite79[]{{3467, -543, 118}};
constexpr LocalEnemyShuffle::SpawnPosition wellOriginalLikeLikeSite79[]{{-382, 0, -1118}};
constexpr FlexibleRoomExit shadowOriginalRoom2Exits79[]{
    {2, 0, ACTOR_EN_DOOR, {-94, -63, -185}, -16384, 63},
    {5, 2, ACTOR_EN_HOLL, {2276, -303, 55}, -16384, 319},
};
constexpr FlexibleRoomExit shadowOriginalRoom5Exits79[]{
    {8, 5, ACTOR_EN_DOOR, {3839, -543, 55}, -16384, 150},
    {6, 5, ACTOR_EN_DOOR, {3358, -543, -426}, 0, 63},
    {5, 7, ACTOR_DOOR_SHUTTER, {3358, -543, 536}, 0, 127},
    {5, 2, ACTOR_EN_HOLL, {2276, -303, 55}, -16384, 319},
};
constexpr FlexibleRoomExit shadowMQRoom5Exits79[]{
    {8, 5, ACTOR_EN_DOOR, {3839, -543, 55}, -16384, 150},
    {5, 6, ACTOR_DOOR_SHUTTER, {3358, -543, -426}, -32768, 127},
    {5, 7, ACTOR_DOOR_SHUTTER, {3358, -543, 536}, 0, 127},
    {5, 2, ACTOR_EN_HOLL, {2276, -303, 55}, -16384, 319},
};
constexpr FlexibleRoomExit wellOriginalRoom6Exits79[]{
    {6, 0, ACTOR_EN_DOOR, {-410, 0, -900}, 0, 156},
};
constexpr FlexibleSlot shadowOriginalRoom2Slots79[]{
    {0, {{ACTOR_EN_VM, 3072}, {ACTOR_EN_RR, -1}, OBJECT_VM, OBJECT_RR, EnemyTerrain::Ground},
     SpawnProfile::GroundCrawler, shadowOriginalLikeLikeSite79, shadowOriginalLikeLikeDonor79},
};
constexpr FlexibleSlot shadowOriginalRoom5Slots79[]{
    {0, {{ACTOR_EN_VM, 1280}, {ACTOR_EN_RR, -1}, OBJECT_VM, OBJECT_RR, EnemyTerrain::Ground},
     SpawnProfile::GroundCrawler, shadowOriginalLikeLikeSite79, shadowOriginalLikeLikeDonor79},
};
constexpr FlexibleSlot shadowMQRoom5Slots79[]{
    {0, shadowBeamosToLikeLike77, SpawnProfile::GroundCrawler, shadowMQLikeLikeSite79, shadowLikeLikeDonor77},
};
constexpr FlexibleSlot wellOriginalRoom6Slots79[]{
    {0, {{ACTOR_EN_DEKUBABA, 0}, {ACTOR_EN_RR, -1}, OBJECT_DEKUBABA, OBJECT_RR, EnemyTerrain::Ground},
     SpawnProfile::GroundCrawler, wellOriginalLikeLikeSite79, wellOriginalLikeLikeDonor79},
};
constexpr LocalEnemyShuffle::SpawnPosition dekuMQRoom4BabaSite79[]{{-97, -880, 961}};
constexpr FlexibleRoomExit dekuMQRoom4Exits79[]{
    {4, 3, ACTOR_DOOR_SHUTTER, {-75, -880, 580}, -32768, 469},
    {5, 4, ACTOR_DOOR_SHUTTER, {-335, -880, 960}, 16384, 153},
};
constexpr RegionalSpawnDonor dekuMQBabaDonor79{
    SCENE_DEKU_TREE, 0, "scenes/mq/ydan_scene/ydan_room_0", 2};
constexpr FlexibleSlot dekuMQRoom4Slots79[]{
    {4, {{ACTOR_EN_DEKUNUTS, -256}, {ACTOR_EN_DEKUBABA, 0}, OBJECT_DEKUNUTS, OBJECT_DEKUBABA, EnemyTerrain::Ground},
     SpawnProfile::GroundCrawler, dekuMQRoom4BabaSite79, dekuMQBabaDonor79},
};
constexpr LocalEnemyShuffle::SpawnPosition trainingGroundOriginalRoom3Slot4Site79[]{{-1441, 159, -2795}};
constexpr FlexibleSlot trainingGroundOriginalRoom3Slots79[]{
    trainingGroundOriginalRoom3Slots77[0],
    trainingGroundOriginalRoom3Slots77[1],
    {4, whiteWolfosToTorchSlug77, SpawnProfile::GroundCrawler, trainingGroundOriginalRoom3Slot4Site79,
     trainingGroundOriginalTorchSlugDonor77},
    trainingGroundOriginalRoom3Slots77[2],
};

constexpr EnemyVariantRule fireOriginalTorchSlugToLikeLike80{
    {ACTOR_EN_BW, -1}, {ACTOR_EN_RR, -1}, OBJECT_BW, OBJECT_RR, EnemyTerrain::Ground};
constexpr RegionalSpawnDonor fireOriginalLikeLikeDonor80{
    SCENE_FIRE_TEMPLE, 18, "scenes/nonmq/HIDAN_scene/HIDAN_room_18", 2};
constexpr FlexibleRoomExit fireOriginalRoom15Exits80[]{
    {18, 15, ACTOR_DOOR_SHUTTER, {238, 0, -876}, 0, 127},
    {15, 0, ACTOR_EN_DOOR, {280, 0, 140}, 0, 151},
};
constexpr LocalEnemyShuffle::SpawnPosition fireOriginalRoom15Slot1Site80[]{{-29, 0, -536}};
constexpr LocalEnemyShuffle::SpawnPosition fireOriginalRoom15Slot3Site80[]{{83, 0, -723}};
constexpr LocalEnemyShuffle::SpawnPosition fireOriginalRoom15Slot5Site80[]{{115, 0, -343}};
constexpr LocalEnemyShuffle::SpawnPosition fireOriginalRoom15Slot7Site80[]{{251, 0, -583}};
constexpr FlexibleSlot fireOriginalRoom15Slots80[]{
    {1, fireOriginalTorchSlugToLikeLike80, SpawnProfile::GroundCrawler, fireOriginalRoom15Slot1Site80,
     fireOriginalLikeLikeDonor80},
    {3, fireOriginalTorchSlugToLikeLike80, SpawnProfile::GroundCrawler, fireOriginalRoom15Slot3Site80,
     fireOriginalLikeLikeDonor80},
    {5, fireOriginalTorchSlugToLikeLike80, SpawnProfile::GroundCrawler, fireOriginalRoom15Slot5Site80,
     fireOriginalLikeLikeDonor80},
    {7, fireOriginalTorchSlugToLikeLike80, SpawnProfile::GroundCrawler, fireOriginalRoom15Slot7Site80,
     fireOriginalLikeLikeDonor80},
};

constexpr FlexibleRoomExit cavernMQRoom13Exits81[]{
    {13, 4, ACTOR_DOOR_SHUTTER, {2433, 100, -2894}, 0, 478},
};
constexpr LocalEnemyShuffle::SpawnPosition cavernMQRoom13Slot2Site81[]{{2325, 100, -3188}};
constexpr LocalEnemyShuffle::SpawnPosition cavernMQRoom13Slot3Site81[]{{2546, 100, -3188}};
constexpr FlexibleSlot cavernMQRoom13Slots81[]{
    {2, {{ACTOR_EN_DEKUNUTS, -256}, {ACTOR_EN_ZF, -1}, OBJECT_DEKUNUTS, OBJECT_ZF, EnemyTerrain::Ground},
     SpawnProfile::GroundCrawler, cavernMQRoom13Slot2Site81, cavernLizalfosDonor77},
    {3, {{ACTOR_EN_DEKUNUTS, -256}, {ACTOR_EN_DODONGO, -1}, OBJECT_DEKUNUTS, OBJECT_DODONGO, EnemyTerrain::Ground},
     SpawnProfile::GroundCrawler, cavernMQRoom13Slot3Site81, cavernAdultDodongoDonor77},
};

constexpr EnemyVariantRule forestMQWolfosToDekuBaba81{
    {ACTOR_EN_WF, -256}, {ACTOR_EN_DEKUBABA, 0}, OBJECT_WF, OBJECT_DEKUBABA, EnemyTerrain::Ground};
constexpr RegionalSpawnDonor forestMQDekuBabaDonor81{
    SCENE_FOREST_TEMPLE, 7, "scenes/mq/Bmori1_scene/Bmori1_room_7", 2};
constexpr FlexibleRoomExit forestMQRoom6Exits81[]{
    {13, 6, ACTOR_DOOR_SHUTTER, {499, 827, -3320}, -16384, 149},
    {12, 6, ACTOR_DOOR_SHUTTER, {-381, 827, -3320}, 16384, 149},
    {4, 6, ACTOR_DOOR_SHUTTER, {119, 467, -3010}, -32768, 127},
};
constexpr LocalEnemyShuffle::SpawnPosition forestMQRoom6Slot0Site81[]{{0, 467, -3340}};
constexpr LocalEnemyShuffle::SpawnPosition forestMQRoom6Slot1Site81[]{{250, 467, -3340}};
constexpr FlexibleSlot forestMQRoom6Slots81[]{
    {0, forestMQWolfosToDekuBaba81, SpawnProfile::GroundCrawler, forestMQRoom6Slot0Site81, forestMQDekuBabaDonor81},
    {1, forestMQWolfosToDekuBaba81, SpawnProfile::GroundCrawler, forestMQRoom6Slot1Site81, forestMQDekuBabaDonor81},
};

constexpr FlexibleRoomExit spiritOriginalRoom5Exits81[]{
    {5, 15, ACTOR_DOOR_SHUTTER, {780, 480, -850}, 16384, 143},
    {16, 5, ACTOR_DOOR_SHUTTER, {700, 813, -570}, -32768, 731},
    {6, 5, ACTOR_DOOR_SHUTTER, {60, 413, -650}, -32768, 135},
    {5, 4, ACTOR_DOOR_SHUTTER, {-660, 480, -850}, -16384, 163},
    {7, 5, ACTOR_DOOR_SHUTTER, {-580, 813, -570}, -32768, 136},
    {28, 5, ACTOR_DOOR_SHUTTER, {60, 1007, -1814}, 0, 340},
    {25, 5, ACTOR_EN_HOLL, {60, 1488, -1090}, -32768, 191},
};
constexpr LocalEnemyShuffle::SpawnPosition spiritOriginalRoom5Slot11Site81[]{{661, 480, -944}};
constexpr FlexibleSlot spiritOriginalRoom5Slots81[]{
    {11, enemyArmosToTorchSlug77, SpawnProfile::GroundCrawler, spiritOriginalRoom5Slot11Site81, spiritTorchSlugDonor77},
};

constexpr FlexibleRoomExit cavernArmosRoom5Exits86[]{
    {2, 5, ACTOR_DOOR_SHUTTER, {-1960, 531, -732}, 0, 162},
    {0, 5, ACTOR_DOOR_SHUTTER, {-1548, 531, -320}, -16384, 162},
};
constexpr EnemyVariantRule armosToDodongo86{
    {ACTOR_EN_AM, -1}, {ACTOR_EN_DODONGO, -1}, OBJECT_AM, OBJECT_DODONGO, EnemyTerrain::Ground};
constexpr RegionalSpawnDonor cavernDodongoDonor86{
    SCENE_DODONGOS_CAVERN, 4, "scenes/nonmq/ddan_scene/ddan_room_4", 2};
constexpr LocalEnemyShuffle::SpawnPosition cavernArmosSites86[][3]{
    {{-2083, 531, -376}, {-2113, 531, -338}, {-2106, 531, -289}},
    {{-1915, 531, -455}, {-1960, 531, -474}, {-2004, 531, -486}},
    {{-1838, 531, -265}, {-1808, 531, -303}, {-1796, 531, -246}},
};
constexpr FlexibleSlot cavernArmosSlots86[]{
    {0, armosToDodongo86, SpawnProfile::GroundCrawler, cavernArmosSites86[0], cavernDodongoDonor86},
    {1, armosToDodongo86, SpawnProfile::GroundCrawler, cavernArmosSites86[1], cavernDodongoDonor86},
    {2, armosToDodongo86, SpawnProfile::GroundCrawler, cavernArmosSites86[2], cavernDodongoDonor86},
};
constexpr FlexibleRoom rules77CombatRooms[]{
    {SCENE_DODONGOS_CAVERN, "scenes/nonmq/ddan_scene/ddan_room_5", false, 2, 0, 23, 6, 11,
     0xc802a9559bc931e5ULL, cavernArmosSlots86, "", true, "", 1, cavernArmosRoom5Exits86, 5, {},
     NEW_GAME_HYBRID_ENEMY_RULES_V86, {}, NEW_GAME_HYBRID_ENEMY_RULES_V87},
    {SCENE_DODONGOS_CAVERN, "scenes/mq/ddan_scene/ddan_room_13", true, 2, 0, 23, 6, 6,
     0xea8b0bf5fa9e9447ULL, cavernMQRoom13Slots81, "scenes/mq/ddan_scene/ddan_room_13", true, "", 1,
     cavernMQRoom13Exits81, 13, {}, NEW_GAME_HYBRID_ENEMY_RULES_V81, {}, NEW_GAME_HYBRID_ENEMY_RULES_V90},
    {SCENE_FOREST_TEMPLE, "scenes/mq/Bmori1_scene/Bmori1_room_6", true, 2, 0, 29, 6, 12,
     0x5f71d945b69f4b99ULL, forestMQRoom6Slots81, "scenes/mq/Bmori1_scene/Bmori1_room_6", true, "", 1,
     forestMQRoom6Exits81, 6, {}, NEW_GAME_HYBRID_ENEMY_RULES_V81},
    {SCENE_SPIRIT_TEMPLE, "scenes/nonmq/jyasinzou_scene/jyasinzou_room_5", false, 2, 0, 33, 6, 29,
     0x5aea6dbc4c3e76d3ULL, spiritOriginalRoom5Slots81, "scenes/nonmq/jyasinzou_scene/jyasinzou_room_5", true, "", 1,
     spiritOriginalRoom5Exits81, 5, {}, NEW_GAME_HYBRID_ENEMY_RULES_V81},
    {SCENE_FIRE_TEMPLE, "scenes/nonmq/HIDAN_scene/HIDAN_room_15", false, 2, 2, 37, 6, 8,
     0x8ace95488d177824ULL, fireOriginalRoom15Slots80, "scenes/nonmq/HIDAN_scene/HIDAN_room_15", true, "", 1,
     fireOriginalRoom15Exits80, 15, {}, NEW_GAME_HYBRID_ENEMY_RULES_V80},
    {SCENE_DEKU_TREE, "scenes/mq/ydan_scene/ydan_room_4", true, 2, 0, 12, 6, 12,
     0x248ac08d385ddb52ULL, dekuMQRoom4Slots79, "scenes/mq/ydan_scene/ydan_room_4", true, "", 1,
     dekuMQRoom4Exits79, 4, {}, NEW_GAME_HYBRID_ENEMY_RULES_V79, {}, NEW_GAME_HYBRID_ENEMY_RULES_V90},
    {SCENE_SHADOW_TEMPLE, "scenes/nonmq/HAKAdan_scene/HAKAdan_room_2", false, 2, 0, 23, 6, 16,
     0xd6e0cb79a290a459ULL, shadowOriginalRoom2Slots79, "scenes/nonmq/HAKAdan_scene/HAKAdan_room_2", true, "", 1,
     shadowOriginalRoom2Exits79, 2, {}, NEW_GAME_HYBRID_ENEMY_RULES_V79},
    {SCENE_SHADOW_TEMPLE, "scenes/nonmq/HAKAdan_scene/HAKAdan_room_5", false, 2, 0, 23, 6, 4,
     0x35bb3cac283dd40eULL, shadowOriginalRoom5Slots79, "scenes/nonmq/HAKAdan_scene/HAKAdan_room_5", true, "", 1,
     shadowOriginalRoom5Exits79, 5, {}, NEW_GAME_HYBRID_ENEMY_RULES_V79},
    {SCENE_SHADOW_TEMPLE, "scenes/mq/HAKAdan_scene/HAKAdan_room_5", true, 2, 0, 23, 6, 4,
     0xd738da7d24932065ULL, shadowMQRoom5Slots79, "scenes/mq/HAKAdan_scene/HAKAdan_room_5", true, "", 1,
     shadowMQRoom5Exits79, 5, {}, NEW_GAME_HYBRID_ENEMY_RULES_V79},
    {SCENE_BOTTOM_OF_THE_WELL, "scenes/nonmq/HAKAdanCH_scene/HAKAdanCH_room_6", false, 2, 0, 15, 6, 5,
     0x78ba41506d83251ULL, wellOriginalRoom6Slots79, "scenes/nonmq/HAKAdanCH_scene/HAKAdanCH_room_6", true, "", 1,
     wellOriginalRoom6Exits79, 6, {}, NEW_GAME_HYBRID_ENEMY_RULES_V79},
    {SCENE_GERUDO_TRAINING_GROUND, "scenes/mq/men_scene/men_room_7", true, 2, 0, 22, 6, 10,
     0x83ee03ce375fc2dbULL, trainingGroundRoom7Slots77, "scenes/mq/men_scene/men_room_7", false, "", 1,
     trainingGroundRoom7Exits77},
    {SCENE_INSIDE_GANONS_CASTLE, "scenes/mq/ganontika_scene/ganontika_room_9", true, 2, 0, 21, 6, 12,
     0x8befb9a2527adc51ULL, ganonRoom9Slots77, "scenes/mq/ganontika_scene/ganontika_room_9", false, "", 1,
     ganonRoom9Exits77},
    {SCENE_INSIDE_GANONS_CASTLE, "scenes/mq/ganontika_scene/ganontika_room_14", true, 2, 3, 21, 6, 24,
     0x63e11edb9cf5df92ULL, ganonRoom14Slots77, "scenes/mq/ganontika_scene/ganontika_room_14", false, "", 1,
     ganonRoom14Exits77, 14},
    {SCENE_GERUDO_TRAINING_GROUND, "scenes/mq/men_scene/men_room_5", true, 2, 0, 22, 6, 10,
     0xa2ffe29f9f99aff2ULL, trainingGroundRoom5Slots77, "scenes/mq/men_scene/men_room_5", false, "", 1,
     trainingGroundRoom5Exits77, 5},
    // The lower floor remains authored. Switch 24 floods the upper origin.
    {SCENE_WATER_TEMPLE, "scenes/mq/MIZUsin_scene/MIZUsin_room_14", true, 2, 0, 27, 6, 16,
     0x4563712d0036904dULL, waterTempleRoom14Slots77, "scenes/mq/MIZUsin_scene/MIZUsin_room_14", false, "", 1,
     waterTempleRoom14Exits77, 14, 24},
    {SCENE_SPIRIT_TEMPLE, "scenes/nonmq/jyasinzou_scene/jyasinzou_room_0", false, 2, 0, 33, 6, 17,
     0x05912d6920193369ULL, spiritOriginalRoom0Slots77, "scenes/nonmq/jyasinzou_scene/jyasinzou_room_0", false, "", 1,
     spiritOriginalRoom0Exits77, 0, {}, 0, {}, NEW_GAME_HYBRID_ENEMY_RULES_V90},
    {SCENE_SPIRIT_TEMPLE, "scenes/nonmq/jyasinzou_scene/jyasinzou_room_4", false, 2, 0, 33, 6, 14,
     0xe8a2b79f9e07db53ULL, spiritOriginalRoom4Slots77, "scenes/nonmq/jyasinzou_scene/jyasinzou_room_4", false, "", 1,
     spiritOriginalRoom4Exits77, 4, {}, 0, {}, NEW_GAME_HYBRID_ENEMY_RULES_V90},
    {SCENE_GERUDO_TRAINING_GROUND, "scenes/nonmq/men_scene/men_room_1", false, 2, 0, 22, 6, 6,
     0xb3e75a992d8a2107ULL, trainingGroundOriginalRoom1Slots77, "scenes/nonmq/men_scene/men_room_1", false, "", 1,
     trainingGroundOriginalRoom1Exits77, 1},
    {SCENE_GERUDO_TRAINING_GROUND, "scenes/nonmq/men_scene/men_room_3", false, 2, 0, 22, 6, 14,
     0x33fa591aee4a5e5fULL, trainingGroundOriginalRoom3Slots79, "scenes/nonmq/men_scene/men_room_3", true, "", 1,
     trainingGroundOriginalRoom3Exits77, 3, {}, NEW_GAME_HYBRID_ENEMY_RULES_V79},
    {SCENE_GERUDO_TRAINING_GROUND, "scenes/nonmq/men_scene/men_room_3", false, 2, 0, 22, 6, 14,
     0x33fa591aee4a5e5fULL, trainingGroundOriginalRoom3Slots77, "scenes/nonmq/men_scene/men_room_3", false, "", 1,
     trainingGroundOriginalRoom3Exits77, 3},
    {SCENE_DODONGOS_CAVERN, "scenes/mq/ddan_scene/ddan_room_5", true, 2, 0, 23, 6, 9,
     0xb8259c3c27067cbdULL, cavernRoom5Slots77, "scenes/mq/ddan_scene/ddan_room_5", false, "", 1,
     cavernRoom5Exits77, 5, {}, 0, {}, NEW_GAME_HYBRID_ENEMY_RULES_V90},
    {SCENE_FIRE_TEMPLE, "scenes/mq/HIDAN_scene/HIDAN_room_4", true, 2, 2, 37, 6, 17,
     0x06c290e4f3d04bf3ULL, fireTempleRoom4Slots77, "scenes/mq/HIDAN_scene/HIDAN_room_4", false, "", 1,
     fireTempleRoom4Exits77, 4},
    {SCENE_FIRE_TEMPLE, "scenes/mq/HIDAN_scene/HIDAN_room_5", true, 2, 2, 37, 6, 34,
     0xa712c1b7e779367fULL, fireTempleRoom5Slots77, "scenes/mq/HIDAN_scene/HIDAN_room_5", false, "", 1,
     fireTempleRoom5Exits77, 5},
    {SCENE_JABU_JABU, "scenes/mq/bdan_scene/bdan_room_14", true, 0, 0, 22, 7, 15,
     0xa7a736b7a20d35f3ULL, jabuRoom14ChildSlots77, "scenes/mq/bdan_scene/bdan_room_14", false, "", 1,
     jabuRoom14ChildExits77},
    {SCENE_SPIRIT_TEMPLE, "scenes/nonmq/jyasinzou_scene/jyasinzou_room_18", false, 2, 0, 33, 6, 9,
     0x97d8503f94c9076eULL, spiritOriginalRoom18Slots77, "scenes/nonmq/jyasinzou_scene/jyasinzou_room_18", false,
     "", 1, spiritOriginalRoom18Exits77, 18},
    {SCENE_INSIDE_GANONS_CASTLE, "scenes/nonmq/ganontika_scene/ganontika_room_18", false, 2, 0, 21, 6, 24,
     0x6332373ab890e838ULL, castleOriginalRoom18Slots77, "scenes/nonmq/ganontika_scene/ganontika_room_18", false,
     "", 1, castleOriginalRoom18Exits77, 18},
    {SCENE_GERUDO_TRAINING_GROUND, "scenes/nonmq/men_scene/men_room_5", false, 2, 0, 22, 6, 22,
     0x2d812330fba7a3fbULL, trainingGroundOriginalRoom5Slots77, "scenes/nonmq/men_scene/men_room_5", false,
     "", 1, trainingGroundOriginalRoom5Exits77, 5},
    {SCENE_DEKU_TREE, "scenes/mq/ydan_scene/ydan_room_7", true, 2, 0, 12, 6, 37,
     0xef1a047ab01bb2b4ULL, dekuTreeRoom7AdultSlots77, "scenes/mq/ydan_scene/ydan_room_7", false, "", 1,
     dekuTreeRoom7AdultExits77, 7, {}, 0, {}, NEW_GAME_HYBRID_ENEMY_RULES_V90},
    {SCENE_DEKU_TREE, "scenes/mq/ydan_scene/ydan_room_1", true, 0, 0, 12, 6, 12,
     0x0ecbf61bf37dcd95ULL, dekuTreeRoom1ChildSlots77, "scenes/mq/ydan_scene/ydan_room_1", false, "", 1,
     dekuTreeRoom1ChildExits77, 1, {}, 0, {}, NEW_GAME_HYBRID_ENEMY_RULES_V90},
    {SCENE_DODONGOS_CAVERN, "scenes/mq/ddan_scene/ddan_room_8", true, 2, 0, 23, 6, 33,
     0xfe01eb19d07a0dd0ULL, cavernRoom8Slots77, "scenes/mq/ddan_scene/ddan_room_8", false, "", 1,
     cavernRoom8Exits77, 8},
    {SCENE_DODONGOS_CAVERN, "scenes/nonmq/ddan_scene/ddan_room_4", false, 0, 0, 23, 6, 14,
     0xcc8fa8d07d843c8cULL, cavernOriginalRoom4ChildSlots77, "scenes/nonmq/ddan_scene/ddan_room_4", false, "", 1,
     cavernOriginalRoom4Exits77, 4, {}, 0, {}, NEW_GAME_HYBRID_ENEMY_RULES_V90},
    {SCENE_SHADOW_TEMPLE, "scenes/mq/HAKAdan_scene/HAKAdan_room_9", true, 2, 0, 23, 6, 30,
     0x51144c5ee879f9a3ULL, shadowRoom9Slots77, "scenes/mq/HAKAdan_scene/HAKAdan_room_9", false, "", 1,
     shadowRoom9Exits77, 9},
    {SCENE_INSIDE_GANONS_CASTLE, "scenes/mq/ganontika_scene/ganontika_room_12", true, 2, 0, 21, 6, 22,
     0x5536491754b53964ULL, castleRoom12Slots77, "scenes/mq/ganontika_scene/ganontika_room_12", false, "", 1,
     castleRoom12Exits77, 12},
    {SCENE_DODONGOS_CAVERN, "scenes/nonmq/ddan_scene/ddan_room_14", false, 2, 0, 23, 6, 2,
     0xc9247451f4aa2393ULL, cavernOriginalRoom14Slots78, "scenes/nonmq/ddan_scene/ddan_room_14", false, "", 1,
     cavernOriginalRoom14Exits78, 14, {}, NEW_GAME_HYBRID_ENEMY_RULES_V78},
    {SCENE_DODONGOS_CAVERN, "scenes/nonmq/ddan_scene/ddan_room_14", false, 0, 0, 23, 6, 2,
     0xc9247451f4aa2393ULL, cavernOriginalChildRoom14Slots78, "scenes/nonmq/ddan_scene/ddan_room_14", false, "", 1,
     cavernOriginalRoom14Exits78, 14, {}, NEW_GAME_HYBRID_ENEMY_RULES_V78},
    {SCENE_SHADOW_TEMPLE, "scenes/nonmq/HAKAdan_scene/HAKAdan_room_9", false, 2, 0, 23, 6, 22,
     0xdf0ceda7a33ead2fULL, shadowOriginalRoom9Slots78, "scenes/nonmq/HAKAdan_scene/HAKAdan_room_9", false, "", 1,
     shadowRoom9Exits77, 9, {}, NEW_GAME_HYBRID_ENEMY_RULES_V78},
    {SCENE_INSIDE_GANONS_CASTLE, "scenes/nonmq/ganontika_scene/ganontika_room_17", false, 2, 0, 21, 6, 28,
     0x2b879df50b7e7014ULL, castleOriginalRoom17Slots78, "scenes/nonmq/ganontika_scene/ganontika_room_17", false,
     "", 1, castleOriginalRoom17Exits78, 17, {}, NEW_GAME_HYBRID_ENEMY_RULES_V78},
    {SCENE_DODONGOS_CAVERN, "scenes/mq/ddan_scene/ddan_room_2", true, 2, 0, 23, 6, 44,
     0x6218e8c03bebf6c2ULL, cavernRoom2Slots78, "scenes/mq/ddan_scene/ddan_room_2", false, "", 1,
     cavernRoom2Exits78, 2, {}, NEW_GAME_HYBRID_ENEMY_RULES_V78},
    {SCENE_DODONGOS_CAVERN, "scenes/mq/ddan_scene/ddan_room_2", true, 0, 0, 23, 6, 44,
     0x6218e8c03bebf6c2ULL, cavernChildRoom2Slots78, "scenes/mq/ddan_scene/ddan_room_2", false, "", 1,
     cavernRoom2Exits78, 2, {}, NEW_GAME_HYBRID_ENEMY_RULES_V78},
    {SCENE_JABU_JABU, "scenes/mq/bdan_scene/bdan_room_7", true, 0, 0, 22, 7, 12,
     0x6f7a7ea70c53ea54ULL, jabuChildRoom7Slots78, "scenes/mq/bdan_scene/bdan_room_7", false, "", 1,
     jabuChildRoom7Exits78, 7, {}, NEW_GAME_HYBRID_ENEMY_RULES_V78, {}, NEW_GAME_HYBRID_ENEMY_RULES_V90},
    {SCENE_JABU_JABU, "scenes/mq/bdan_scene/bdan_room_13", true, 0, 0, 22, 7, 11,
     0xea00539ee48f11f7ULL, jabuChildRoom13Slots78, "scenes/mq/bdan_scene/bdan_room_13", false, "", 1,
     jabuChildRoom13Exits78, 13, {}, NEW_GAME_HYBRID_ENEMY_RULES_V78},
    {SCENE_FIRE_TEMPLE, "scenes/mq/HIDAN_scene/HIDAN_room_25", true, 2, 2, 37, 6, 4,
     0x62dd3e36e9fb4643ULL, fireRoom25Slots78, "scenes/mq/HIDAN_scene/HIDAN_room_25", false, "", 1,
     fireRoom25Exits78, 25, {}, NEW_GAME_HYBRID_ENEMY_RULES_V78},
    {SCENE_FOREST_TEMPLE, "scenes/nonmq/Bmori1_scene/Bmori1_room_6", false, 2, 0, 29, 6, 11,
     0xfacc22b4fe95f672ULL, forestOriginalRoom6Slots78, "scenes/nonmq/Bmori1_scene/Bmori1_room_6", false, "", 1,
     forestOriginalRoom6Exits78, 6, {}, NEW_GAME_HYBRID_ENEMY_RULES_V78},
    {SCENE_FOREST_TEMPLE, "scenes/mq/Bmori1_scene/Bmori1_room_5", true, 2, 0, 29, 6, 6,
     0x92f8945d4689d199ULL, forestRoom5Slots78, "scenes/mq/Bmori1_scene/Bmori1_room_5", false, "", 1,
     forestRoom5Exits78, 5, {}, NEW_GAME_HYBRID_ENEMY_RULES_V78},
    {SCENE_INSIDE_GANONS_CASTLE, "scenes/mq/ganontika_scene/ganontika_room_5", true, 2, 0, 21, 6, 5,
     0x2d614a6e44b89783ULL, castleRoom5Slots78, "scenes/mq/ganontika_scene/ganontika_room_5", false, "", 1,
     castleRoom5Exits78, 5, {}, NEW_GAME_HYBRID_ENEMY_RULES_V78},
    {SCENE_FIRE_TEMPLE, "scenes/mq/HIDAN_scene/HIDAN_room_14", true, 2, 2, 37, 6, 5,
     0xee223bfadfa0f83bULL, fireRoom14Slots78, "scenes/mq/HIDAN_scene/HIDAN_room_14", false, "", 1,
     fireRoom14Exits78, 14, {}, NEW_GAME_HYBRID_ENEMY_RULES_V78},
    {SCENE_FIRE_TEMPLE, "scenes/mq/HIDAN_scene/HIDAN_room_15", true, 2, 2, 37, 6, 4,
     0x6fc93a5ccaea3b3eULL, fireRoom15Slots78, "scenes/mq/HIDAN_scene/HIDAN_room_15", false, "", 1,
     fireRoom15Exits78, 15, {}, NEW_GAME_HYBRID_ENEMY_RULES_V78},
    {SCENE_ICE_CAVERN, "scenes/mq/ice_doukutu_scene/ice_doukutu_room_7", true, 2, 1, 12, 7, 4,
     0x3faecbb9cfa68fd9ULL, iceRoom7Slots78, "scenes/mq/ice_doukutu_scene/ice_doukutu_room_7", false, "", 1,
     iceRoom7Exits78, 7, {}, NEW_GAME_HYBRID_ENEMY_RULES_V78},
};
