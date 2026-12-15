#include "GregforceFragments.h"
#include "Gregforce.h"
#include "soh/Enhancements/randomizer/LocalWorldShuffle.h"
#include "soh/ActorDB.h"
#include "soh/frame_interpolation.h"
#include "soh/Enhancements/item-tables/ItemTableManager.h"
#include "assets/soh_assets.h"
#include "message_data_fmt.h"
#include <cmath>
#include <cstring>

namespace GregforceFragments {
namespace {
constexpr Position kKokiriGrassRupee{-590, 120, 1635};
constexpr Position kLostWoodsGrassRupee{1256, -152, 194};
const std::array<Placement, 3> kPlacements = {{
    {Group::Forest, 0, SCENE_KOKIRI_FOREST, 2, kKokiriGrassRupee, 0},
    {Group::Forest, 2, SCENE_LOST_WOODS, 1, kLostWoodsGrassRupee, 0},
    {Group::Water, 2, SCENE_ZORAS_FOUNTAIN, 0, {1325, 906, 1775}, static_cast<s16>(0x8000)},
}};

// Authority: owner-approved November 6, 2026 twelve-row contract, independently
// checked by GREGFORCE-Fragment-Identity-Verification-2026-11-06.md and
// GREGFORCE-Five-Unresolved-Locations-Screenshot-Audit-2026-11-06.md.
// Evidence is static source/extracted scene data, not gameplay validation.
// Grass replacement matches the exact authored actors in Gregforce_ReplaceGrassRupee.
const std::array<Site, 12> kSites = {{
    {Group::Forest, 0, 0x01, "Kokiri Forest: regenerating green rupee in the grass nearest the sword crawlspace",
     Status::Unresolved,
     "En_Wonder_Item 0x123F at (-590, 120, 1635), one proximity green rupee without a switch",
     "Native rupee is replaced only for an eligible hunt", {}},
    {Group::Forest, 1, 0x01, "Kokiri Forest: Song of Storms grotto chest near Lost Woods entrance",
     Status::Verified,
     "Static audit: kakusiana_room_0 En_Torch #0 generates En_Box 0x59CC at (43,-36,-473); "
     "Kokiri Forest / 0x2C; NEVER Lost Woods / 0x14 / chest 0x59B4", "",
     {SCENE_GROTTOS, 0, ACTOR_EN_BOX, 0x59CC, {43, -36, -473}, {true, SCENE_KOKIRI_FOREST, 0x2C}}},
    {Group::Forest, 2, 0x01, "Lost Woods: regenerating green rupee nearest the ladder in Skull Kid clearing", Status::Unresolved,
     "En_Wonder_Item 0x123F at (1256, -152, 194), one proximity green rupee without a switch",
     "Native rupee is replaced only for an eligible hunt", {}},
    {Group::Forest, 3, 0x01, "Sacred Forest Meadow: entrance Wolfos grotto chest", Status::Verified,
     "Supplied reconciliation: room 7, En_Box 0x7AB1 at (1188,-118,807), native chest 0x11; "
     "current grotto table corroborates Sacred Forest Meadow / 0xED", "",
     {SCENE_GROTTOS, 7, ACTOR_EN_BOX, 0x7AB1, {1188, -118, 807}, {true, SCENE_SACRED_FOREST_MEADOW, 0xED}}},
    {Group::Fire, 0, 0x02, "Death Mountain Trail: Goron City entrance Storms grotto existing chest",
     Status::Verified,
     "Supplied reconciliation: room 0, En_Box 0x5AD7 at (43,-36,-473), native chest 0x17; "
     "current grotto table corroborates Death Mountain Trail / 0x57", "",
     {SCENE_GROTTOS, 0, ACTOR_EN_BOX, 0x5AD7, {43, -36, -473}, {true, SCENE_DEATH_MOUNTAIN_TRAIL, 0x57}}},
    {Group::Fire, 1, 0x02, "Death Mountain Crater: Goron City entrance silver-boulder grotto LEFT scrub",
     Status::Verified,
     "Static audit: kakusiana_room_12 #0, original En_Shopnuts 0x0000 at (4490,-20,889); "
     "Crater / 0xF9; transformed En_Dns is a separate actor", "",
     {SCENE_GROTTOS, 12, ACTOR_EN_SHOPNUTS, 0x0000, {4490, -20, 889},
      {true, SCENE_DEATH_MOUNTAIN_CRATER, 0xF9}}},
    {Group::Fire, 2, 0x02, "Distinct Goron City entrance grotto RIGHT scrub", Status::Verified,
     "Static audit: kakusiana_room_12 #1, original En_Shopnuts 0x0005 at (5099,-20,882); "
     "Goron City / 0xFB, distinct from Crater and Lake Hylia", "",
     {SCENE_GROTTOS, 12, ACTOR_EN_SHOPNUTS, 0x0005, {5099, -20, 882}, {true, SCENE_GORON_CITY, 0xFB}}},
    {Group::Fire, 3, 0x02, "Gerudo Valley: across bridge chest behind boulders", Status::Verified,
     "Supplied reconciliation: scene 90, room 0, En_Box 0x5AA0 at (-1341,76,858), native chest 0x00",
     "Access boulder set unresolved; not required to identify this chest",
     {SCENE_GERUDO_VALLEY, 0, ACTOR_EN_BOX, 0x5AA0, {-1341, 76, 858}, {}}},
    {Group::Water, 0, 0x04, "Zora's River: entrance Storms grotto entrance-facing LEFT scrub", Status::Verified,
     "Static audit and owner confirmation: kakusiana_room_9 #0, original En_Shopnuts 0x0007 at (2362,0,707); "
     "Zora's River / 0xEB; NOT type 0x0008 at (2463,0,847)", "",
     {SCENE_GROTTOS, 9, ACTOR_EN_SHOPNUTS, 0x0007, {2362, 0, 707}, {true, SCENE_ZORAS_RIVER, 0xEB}}},
    {Group::Water, 1, 0x04, "Zora's Domain: lone-island Zora, intended 99-rupee sale", Status::Verified,
     "Static audit: spot07_room_1 #1, En_Zo 0xFFC0 at (-786,14,-486), rotation (0,-182,0); "
     "island/ladder collision corroborates identity; normal child header only, absent from adult header; sale is design only",
     "", {SCENE_ZORAS_DOMAIN, 1, ACTOR_EN_ZO, 0xFFC0, {-786, 14, -486}, {}}},
    {Group::Water, 2, 0x04, "Zora's Fountain: secret alcove behind silver boulder, treasure at top",
     Status::Unresolved, "Static audit: scene 89, room 0, collision polygon 190 shelf at Y=96; no existing treasure actor",
     "Approved shelf placement for a new native-opening small chest; no native actor criteria",
     {}},
    {Group::Water, 3, 0x04, "Lake Hylia: small-island gravestone grotto MIDDLE scrub", Status::Verified,
     "Static audit: kakusiana_room_12 #2, original En_Shopnuts 0x0006 at (4785,-20,593); "
     "Lake Hylia / 0xEF; child En_Dns conversion to type 3 is NOT the original identity", "",
     {SCENE_GROTTOS, 12, ACTOR_EN_SHOPNUTS, 0x0006, {4785, -20, 593}, {true, SCENE_LAKE_HYLIA, 0xEF}}},
}};
} // namespace

const std::array<Site, 12>& GetSites() {
    return kSites;
}

const Site* GetSite(Group group, uint8_t savedIndex) {
    for (const auto& site : kSites) {
        if (site.group == group && site.savedIndex == savedIndex) {
            return &site;
        }
    }
    return nullptr;
}

bool MatchesSite(Group group, uint8_t index, bool gregforceActive, const ActorIdentity& actor) {
    const Site* site = GetSite(group, index);
    if (!gregforceActive || site == nullptr || site->status != Status::Verified) {
        return false;
    }
    const auto& expected = site->criteria;
    // Exact original placement only: no tolerances or closest-actor fallback.
    if (actor.scene != expected.scene || actor.room != expected.room || actor.actorId != expected.actorId ||
        actor.params != expected.params || actor.spawnPosition.x != expected.spawnPosition.x ||
        actor.spawnPosition.y != expected.spawnPosition.y || actor.spawnPosition.z != expected.spawnPosition.z) {
        return false;
    }
    if (expected.grotto.known) {
        return actor.grotto.known && actor.grotto.parentScene == expected.grotto.parentScene &&
               actor.grotto.content == expected.grotto.content;
    }
    return !actor.grotto.known;
}

bool IsSelected(Group group, uint8_t index, bool gregforceActive, bool locationsInitialized, uint8_t savedIndex) {
    return gregforceActive && locationsInitialized && savedIndex < 4 &&
           GetSite(group, index) != nullptr && index == savedIndex;
}

const std::array<Placement, 3>& GetPlacements() {
    return kPlacements;
}

const Site* GetAvailableSite(Group group, bool gregforceActive, bool locationsInitialized, bool unlocked,
                             uint8_t savedIndex, uint8_t acquiredFlags) {
    if (!unlocked || !IsSelected(group, savedIndex, gregforceActive, locationsInitialized, savedIndex)) {
        return nullptr;
    }
    const Site* site = GetSite(group, savedIndex);
    return (acquiredFlags & site->flagBit) == 0 ? site : nullptr;
}

namespace {
struct GrottoEntry {
    const PlayState* source = nullptr;
    GrottoContext context;
    int32_t entrance = -1;
    int32_t file = -1;
    bool committed = false;
};

GrottoEntry pendingGrotto;
GrottoContext currentGrotto;

constexpr u16 kFragmentText = 0x7FC0;
constexpr u16 kScrubOffer = 0x7FC1;
constexpr u16 kZoraOffer = 0x7FC2;
constexpr u16 kZoraDecline = 0x7FC3;
constexpr u16 kFragmentPrice = 99;
constexpr s16 kShelfParams = (5 << 12) | (GI_HEART_PIECE << 5);
constexpr const char* kModels[] = {
    "__OTR__custom/mo_gregforce_gold/object_triforce_piece_0/gTriforcePiece0DL",
    "__OTR__custom/mo_gregforce_gold/object_triforce_piece_1/gTriforcePiece1DL",
    "__OTR__custom/mo_gregforce_gold/object_triforce_piece_2/gTriforcePiece2DL",
};

struct FragmentDelivery {
    PlayState* play = nullptr;
    Actor* carrier = nullptr;
    const Site* site = nullptr;
    s32 file = -1;
    s16 scene = -1;
    s8 room = -1;
    s16 treasureFlag = -1;
    u16 price = 0;
    bool accepted = false;
};

FragmentDelivery delivery;
Actor* shelfChest = nullptr;
s16 terrainActorId = -1;
bool grassRupeeReplacedThisVisit = false;

struct MerchantInteraction {
    Actor* actor = nullptr;
    const Site* site = nullptr;
    s32 file = -1;
    u16 text = 0;
    bool give = false;
};
MerchantInteraction merchant;

bool ShelfSelected() {
    const auto& save = gSaveContext.ship;
    return Gregforce_IsActive() && save.gregLocationsInitialized && save.gregFragmentsUnlocked &&
           save.gregWaterLocation == kPlacements[2].savedIndex;
}

const Site* Available(Group group) {
    const auto& save = gSaveContext.ship;
    const u8 slots[] = {save.gregForestLocation, save.gregFireLocation, save.gregWaterLocation};
    return GetAvailableSite(group, Gregforce_IsActive(), save.gregLocationsInitialized, save.gregFragmentsUnlocked,
                            slots[static_cast<unsigned>(group)], save.gregFragmentFlags);
}

const Site* ChestSite(PlayState* play, Actor* chest) {
    if (!Gregforce_IsActive()) {
        return nullptr;
    }
    if (chest == shelfChest && play->sceneNum == SCENE_ZORAS_FOUNTAIN && chest->room == 0) {
        const Site* site = Available(Group::Water);
        return site && site->savedIndex == 2 ? site : nullptr;
    }
    const auto& pos = chest->home.pos;
    const ActorIdentity identity{play->sceneNum, chest->room, chest->id, static_cast<u16>(chest->params),
                                 {pos.x, pos.y, pos.z}, GetCurrentGrotto()};
    for (Group group : {Group::Forest, Group::Fire}) {
        const Site* site = Available(group);
        if (site && MatchesSite(group, site->savedIndex, true, identity)) {
            return site;
        }
    }
    return nullptr;
}

const Site* TerrainSite(PlayState* play, Actor* actor) {
    if (!Gregforce_IsActive() || terrainActorId < 0 || actor->id != terrainActorId) {
        return nullptr;
    }
    const Site* site = Available(Group::Forest);
    for (const auto& placement : kPlacements) {
        if (site && placement.group == Group::Forest && placement.savedIndex == site->savedIndex &&
            placement.scene == play->sceneNum && placement.room == actor->room &&
            placement.savedIndex == actor->params) {
            return site;
        }
    }
    return nullptr;
}

const Site* MatchMerchant(PlayState* play, Actor* actor, u8 siteCode) {
    if (!Gregforce_IsActive()) {
        return nullptr;
    }
    if (actor->id == ACTOR_EN_DNS && siteCode != 0 && siteCode <= kSites.size()) {
        const auto& site = kSites[siteCode - 1];
        const auto context = GetCurrentGrotto();
        if (site.criteria.actorId == ACTOR_EN_SHOPNUTS && &site == Available(site.group) &&
            play->sceneNum == site.criteria.scene && actor->room == site.criteria.room && context.known &&
            context.parentScene == site.criteria.grotto.parentScene && context.content == site.criteria.grotto.content) {
            return &site;
        }
    }
    if (actor->id == ACTOR_EN_ZO) {
        const Site* site = Available(Group::Water);
        const auto& pos = actor->home.pos;
        if (site && site->savedIndex == 1 &&
            MatchesSite(Group::Water, 1, true,
                        {play->sceneNum, actor->room, actor->id, static_cast<u16>(actor->params), {pos.x, pos.y, pos.z},
                         GetCurrentGrotto()})) {
            return site;
        }
    }
    return nullptr;
}

} // namespace
} // namespace GregforceFragments

// The display macros declare engine functions at block scope.
static void DrawFragment(PlayState* play, GetItemEntry* entry) {
    using namespace GregforceFragments;
    const unsigned group = entry->drawItemId;
    if (group >= std::size(kModels)) {
        return;
    }
    OPEN_DISPS(play->state.gfxCtx);
    Gfx_SetupDL_25Xlu(play->state.gfxCtx);
    Matrix_Push();
    constexpr f32 kFragmentItemGetScale = 0.018f;
    Matrix_Scale(kFragmentItemGetScale, kFragmentItemGetScale, kFragmentItemGetScale, MTXMODE_APPLY);
    gSPMatrix(POLY_XLU_DISP++, MATRIX_NEWMTX(play->state.gfxCtx), G_MTX_NOPUSH | G_MTX_LOAD | G_MTX_MODELVIEW);
    gSPDisplayList(POLY_XLU_DISP++, reinterpret_cast<Gfx*>(const_cast<char*>(kModels[group])));
    Matrix_Pop();
    CLOSE_DISPS(play->state.gfxCtx);
}

namespace GregforceFragments {
namespace {
s32 OfferFragment(PlayState* play, Actor* carrier, const Site* site, bool nativeChest, s16 flag, u16 price = 0,
                  f32 range = 60.0f, f32 verticalRange = 20.0f) {
    if (delivery.accepted || play->transitionTrigger != TRANS_TRIGGER_OFF) {
        return false;
    }
    GetItemEntry entry = ItemTableManager::Instance->RetrieveItemEntry(MOD_NONE, GI_HEART_PIECE);
    entry.itemId = ITEM_NONE;
    entry.textId = kFragmentText;
    entry.getItemId = nativeChest ? -GI_HEART_PIECE : GI_HEART_PIECE;
    entry.drawItemId = static_cast<u16>(site->group);
    entry.drawFunc = DrawFragment;
    if (!GiveItemEntryFromActor(carrier, play, entry, range, verticalRange)) {
        return false;
    }
    delivery = {play, carrier, site, gSaveContext.fileNum, play->sceneNum, carrier->room, flag, price, false};
    return true;
}

bool CanPay() {
    return gSaveContext.rupeeAccumulator == 0 && gSaveContext.rupees >= kFragmentPrice;
}

void TerrainInit(Actor* actor, PlayState*) {
    actor->flags &= ~ACTOR_FLAG_ATTENTION_ENABLED;
}

void TerrainUpdate(Actor* actor, PlayState* play) {
    const Site* site = TerrainSite(play, actor);
    if (!site && !(delivery.accepted && delivery.carrier == actor)) {
        Actor_Kill(actor);
    } else if (site && actor->room == play->roomCtx.curRoom.num) {
        // Match the proximity envelope of the native rupee being replaced.
        OfferFragment(play, actor, site, false, -1, 0, 50.0f, 30.0f);
    }
}
} // namespace

GrottoContext GetCurrentGrotto() {
    return Gregforce_IsActive() ? currentGrotto : GrottoContext{};
}
} // namespace GregforceFragments

void Gregforce_FragmentActorRemoved(Actor* actor) {
    using namespace GregforceFragments;
    if (delivery.carrier == actor) {
        delivery = {};
    }
    if (merchant.actor == actor) {
        merchant = {};
    }
    if (shelfChest == actor) {
        shelfChest = nullptr;
    }
}

s32 Gregforce_NeedsAccessRock(PlayState* play) {
    const auto& save = gSaveContext.ship;
    return Gregforce_IsActive() && save.gregLocationsInitialized && save.gregFragmentsUnlocked &&
           ((play->sceneNum == SCENE_DEATH_MOUNTAIN_CRATER && save.gregFireLocation == 1) ||
            (play->sceneNum == SCENE_GERUDO_VALLEY && save.gregFireLocation == 3) ||
            (play->sceneNum == SCENE_ZORAS_FOUNTAIN && save.gregWaterLocation == 2));
}

s32 Gregforce_GetAccessRockParams(PlayState* play, const ActorEntry* entry) {
    if (!Gregforce_NeedsAccessRock(play)) {
        return -1;
    }
    const auto& pos = entry->pos;
    if (play->sceneNum == SCENE_DEATH_MOUNTAIN_CRATER && play->roomCtx.curRoom.num == 1 &&
        entry->id == ACTOR_OBJ_HAMISHI && entry->params == 0x0017 && pos.x == -1699 && pos.y == 722 &&
        pos.z == -472) {
        return 0x17;
    }
    if (play->sceneNum == SCENE_ZORAS_FOUNTAIN && play->roomCtx.curRoom.num == 0 &&
        entry->id == ACTOR_EN_ISHI && static_cast<u16>(entry->params) == 0xFF21 && pos.x == 316 && pos.y == 50 &&
        pos.z == 2634) {
        return 0x3C;
    }
    if (play->sceneNum == SCENE_GERUDO_VALLEY && play->roomCtx.curRoom.num == 0 &&
        entry->id == ACTOR_OBJ_HAMISHI) {
        // The adult room header places this cluster around the selected chest.
        struct ValleyRock {
            s16 flag;
            Vec3s position;
        };
        constexpr ValleyRock rocks[] = {
            {0x0B, {-1352, 69, 767}},
            {0x09, {-1291, 65, 787}},
            {0x0D, {-1416, 59, 778}},
            {0x10, {-1256, 55, 856}},
        };
        for (const auto& rock : rocks) {
            if (entry->params == rock.flag && pos.x == rock.position.x && pos.y == rock.position.y &&
                pos.z == rock.position.z) {
                return rock.flag;
            }
        }
    }
    return -1;
}

void Gregforce_PrepareGrottoEntry(PlayState* play, u16 doorParams) {
    using namespace GregforceFragments;
    if (Gregforce_IsActive()) {
        pendingGrotto = {play, {true, play->sceneNum, static_cast<u8>(doorParams)}, play->nextEntranceIndex,
                         gSaveContext.fileNum, false};
    }
}

void Gregforce_CommitGrottoEntry(PlayState* play) {
    using namespace GregforceFragments;
    pendingGrotto.committed = Gregforce_IsActive() && pendingGrotto.source == play &&
                              pendingGrotto.file == gSaveContext.fileNum &&
                              pendingGrotto.entrance == play->nextEntranceIndex &&
                              pendingGrotto.context.parentScene == play->sceneNum;
}

void Gregforce_EnterScene(PlayState* play) {
    using namespace GregforceFragments;
    currentGrotto = {};
    grassRupeeReplacedThisVisit = false;
    if (Gregforce_IsActive() && play->sceneNum == SCENE_GROTTOS && pendingGrotto.committed &&
        pendingGrotto.file == gSaveContext.fileNum && pendingGrotto.entrance == gSaveContext.entranceIndex &&
        gSaveContext.respawnFlag == 0) {
        currentGrotto = pendingGrotto.context;
    }
    pendingGrotto = {};
    delivery = {};
    shelfChest = nullptr;
    merchant = {};
}

s32 Gregforce_ReplaceGrassRupee(PlayState* play, const ActorEntry* entry) {
    using namespace GregforceFragments;
    if (!Gregforce_IsActive() || entry->id != ACTOR_EN_WONDER_ITEM || entry->params != 0x123F || entry->rot.z != 1) {
        return false;
    }
    for (const auto& placement : kPlacements) {
        const auto& pos = placement.position;
        if (placement.group != Group::Forest || placement.scene != play->sceneNum ||
            placement.room != play->roomCtx.curRoom.num || entry->pos.x != pos.x || entry->pos.y != pos.y ||
            entry->pos.z != pos.z) {
            continue;
        }
        // Keep the rupee absent through room reloads until a new scene visit starts.
        grassRupeeReplacedThisVisit = grassRupeeReplacedThisVisit ||
                                     Available(Group::Forest) == GetSite(Group::Forest, placement.savedIndex);
        return grassRupeeReplacedThisVisit;
    }
    return false;
}

s32 Gregforce_IsFragmentChest(PlayState* play, Actor* chest) {
    return GregforceFragments::ChestSite(play, chest) != nullptr;
}

s32 Gregforce_IsShelfChest(PlayState* play, Actor* chest) {
    using namespace GregforceFragments;
    if (!Gregforce_IsActive() || play->sceneNum != SCENE_ZORAS_FOUNTAIN || chest->room != 0 ||
        chest->params != kShelfParams) {
        return false;
    }
    const auto& p = kPlacements[2].position;
    const auto& pos = chest->home.pos;
    return pos.x == p.x && pos.y == p.y && pos.z == p.z;
}

s32 Gregforce_IsShelfChestOpen(PlayState* play, Actor* chest) {
    using namespace GregforceFragments;
    return Gregforce_IsShelfChest(play, chest) && ShelfSelected() &&
           (gSaveContext.ship.gregFragmentFlags & GetSite(Group::Water, kPlacements[2].savedIndex)->flagBit);
}

s32 Gregforce_OfferChestFragment(PlayState* play, Actor* chest, s32 alreadyOpen) {
    using namespace GregforceFragments;
    const Site* site = ChestSite(play, chest);
    if (!site) {
        return false;
    }
    if (alreadyOpen) {
        Actor_OfferGetItem(chest, play, GI_NONE, 40.0f, 15.0f);
    } else {
        OfferFragment(play, chest, site, true, chest == shelfChest ? -1 : chest->params & 0x1F);
    }
    return true;
}

s32 Gregforce_CanCheckFragment(PlayState* play, Actor* actor) {
    using namespace GregforceFragments;
    if (!Gregforce_IsActive() || !actor || play->transitionTrigger != TRANS_TRIGGER_OFF ||
        delivery.accepted || actor->room != play->roomCtx.curRoom.num) {
        return false;
    }
    return actor->id == ACTOR_EN_BOX && ChestSite(play, actor) &&
           (!LocalWorldShuffle_HasCheck(actor, play, actor->params) ||
            LocalWorldShuffle_IsCollected(actor, play, actor->params)) && actor->xzDistToPlayer < 40.0f &&
           std::fabs(actor->yDistToPlayer) < 15.0f && Player_IsFacingActor(actor, 0x3000, play);
}

s32 Gregforce_BeginFragmentCheck(PlayState* play, Actor* actor) {
    using namespace GregforceFragments;
    if (!Gregforce_CanCheckFragment(play, actor)) {
        return false;
    }
    const s16 flag = actor->params & 0x1F;
    return OfferFragment(play, actor, ChestSite(play, actor), false,
                         actor == shelfChest || LocalWorldShuffle_HasCheck(actor, play, actor->params) ||
                         Flags_GetTreasure(play, flag) ? -1 : flag);
}

s32 Gregforce_IsFragmentEntry(GetItemEntry entry) {
    return entry.drawFunc == DrawFragment;
}

void Gregforce_AcceptFragment(PlayState* play, Actor* actor, GetItemEntry entry) {
    using namespace GregforceFragments;
    if (Gregforce_IsFragmentEntry(entry) && delivery.play == play && delivery.carrier == actor &&
        delivery.file == gSaveContext.fileNum) {
        delivery.accepted = true;
    }
}

s32 Gregforce_DeliverFragment(PlayState* play, GetItemEntry entry) {
    using namespace GregforceFragments;
    const FragmentDelivery receipt = delivery;
    delivery = {};
    if (!Gregforce_IsFragmentEntry(entry) || !receipt.accepted || !receipt.site || receipt.play != play ||
        receipt.file != gSaveContext.fileNum || receipt.scene != play->sceneNum ||
        receipt.room != play->roomCtx.curRoom.num || play->transitionTrigger != TRANS_TRIGGER_OFF ||
        entry.drawItemId != static_cast<u16>(receipt.site->group) || Available(receipt.site->group) != receipt.site ||
        !receipt.carrier->update || receipt.room != receipt.carrier->room) {
        return false;
    }
    if (receipt.price != 0) {
        const auto siteCode = static_cast<u8>(receipt.site - kSites.data() + 1);
        if (!CanPay() || merchant.actor != receipt.carrier || merchant.site != receipt.site ||
            merchant.file != receipt.file || !merchant.give ||
            MatchMerchant(play, receipt.carrier, siteCode) != receipt.site) {
            return false;
        }
    } else if (ChestSite(play, receipt.carrier) != receipt.site && TerrainSite(play, receipt.carrier) != receipt.site) {
        return false;
    }
    gSaveContext.rupees -= receipt.price;
    if (receipt.treasureFlag >= 0) {
        Flags_SetTreasure(play, receipt.treasureFlag);
    }
    gSaveContext.ship.gregFragmentFlags |= receipt.site->flagBit;
    if (receipt.price != 0) {
        Interface_AnimateCommittedShopDebit(play, receipt.price);
    }
    return true;
}

void Gregforce_UpdateFragments(PlayState* play) {
    using namespace GregforceFragments;
    if (!Gregforce_IsActive()) {
        return;
    }
    if (delivery.accepted && !(GET_PLAYER(play)->stateFlags1 & PLAYER_STATE1_GETTING_ITEM)) {
        delivery = {};
    }
    if (shelfChest && !ShelfSelected() && !(GET_PLAYER(play)->stateFlags1 & PLAYER_STATE1_GETTING_ITEM)) {
        Actor_Kill(shelfChest);
    }
    for (const auto& placement : kPlacements) {
        const Site* site = placement.group == Group::Water
                               ? (ShelfSelected() ? GetSite(Group::Water, placement.savedIndex) : nullptr)
                               : Available(placement.group);
        // The adult Lost Woods room has no native grass rupee to replace.
        if (play->sceneNum != placement.scene || play->roomCtx.curRoom.num != placement.room ||
            !site || site->savedIndex != placement.savedIndex ||
            (placement.group == Group::Forest && !grassRupeeReplacedThisVisit &&
             !(placement.scene == SCENE_LOST_WOODS && LINK_IS_ADULT))) {
            continue;
        }
        const auto& p = placement.position;
        if (placement.group == Group::Water) {
            if (!shelfChest) {
                shelfChest = Actor_Spawn(&play->actorCtx, play, ACTOR_EN_BOX, p.x, p.y, p.z, 0, placement.yaw,
                                         0, kShelfParams);
            }
        } else {
            if (terrainActorId < 0) {
                ActorDBInit actor;
                actor.name = "En_GregforceTerrain";
                actor.desc = "Gregforce terrain fragment";
                actor.category = ACTORCAT_PROP;
                actor.flags = ACTOR_FLAG_UPDATE_CULLING_DISABLED;
                actor.objectId = OBJECT_GAMEPLAY_KEEP;
                actor.init = TerrainInit;
                actor.update = TerrainUpdate;
                terrainActorId = ActorDB::Instance->AddEntry(actor).entry.id;
            }
            if (!Actor_Find(&play->actorCtx, terrainActorId, ACTORCAT_PROP)) {
                Actor_Spawn(&play->actorCtx, play, terrainActorId, p.x, p.y, p.z, 0, 0, 0, placement.savedIndex);
            }
        }
    }
}

u8 Gregforce_IdentifyFragmentScrub(PlayState* play, Actor* actor) {
    using namespace GregforceFragments;
    if (!Gregforce_IsActive()) {
        return 0;
    }
    const auto& pos = actor->home.pos;
    const ActorIdentity identity{play->sceneNum, actor->room, actor->id, static_cast<u16>(actor->params),
                                 {pos.x, pos.y, pos.z}, GetCurrentGrotto()};
    for (const auto& site : kSites) {
        if (site.criteria.actorId == ACTOR_EN_SHOPNUTS &&
            MatchesSite(site.group, site.savedIndex, true, identity)) {
            return static_cast<u8>(&site - kSites.data() + 1);
        }
    }
    return 0;
}

s32 Gregforce_MerchantUpdate(PlayState* play, Actor* actor, u8 siteCode, f32 talkRange) {
    using namespace GregforceFragments;
    const bool scrub = actor->id == ACTOR_EN_DNS;
    if (merchant.actor == actor && merchant.file == gSaveContext.fileNum &&
        (gSaveContext.ship.gregFragmentFlags & merchant.site->flagBit) != 0) {
        if (!(GET_PLAYER(play)->stateFlags1 & PLAYER_STATE1_GETTING_ITEM)) {
            actor->parent = nullptr;
            merchant = {};
            return scrub ? 2 : 0;
        }
        return 1;
    }
    const Site* site = MatchMerchant(play, actor, siteCode);
    if (!site || play->transitionTrigger != TRANS_TRIGGER_OFF) {
        if (merchant.actor == actor) {
            merchant = {};
        }
        return false;
    }
    auto& msg = play->msgCtx;
    actor->textId = scrub ? kScrubOffer : kZoraOffer;
    if (merchant.actor != actor) {
        if (Actor_ProcessTalkRequest(actor, play)) {
            merchant = {actor, site, gSaveContext.fileNum, actor->textId, false};
        } else {
            Actor_OfferTalk(actor, play, talkRange);
        }
        return 1;
    }
    if (merchant.give) {
        if (msg.msgMode == MSGMODE_NONE && !(GET_PLAYER(play)->stateFlags1 & PLAYER_STATE1_GETTING_ITEM)) {
            if (!CanPay() || actor->xzDistToPlayer >= talkRange || actor->parent) {
                actor->parent = nullptr;
                merchant = {};
            } else {
                OfferFragment(play, actor, site, false, -1, kFragmentPrice, talkRange);
            }
        }
        return 1;
    }
    if (msg.textId == merchant.text && msg.talkActor == actor && Message_GetState(&msg) == TEXT_STATE_CHOICE &&
        Message_ShouldAdvance(play)) {
        if (msg.choiceIndex == 0 && CanPay()) {
            merchant.give = true;
            Message_CloseTextbox(play);
        } else {
            merchant.text = msg.choiceIndex == 0 ? 0x10A5 : scrub ? 0x10A4 : kZoraDecline;
            Message_ContinueTextbox(play, merchant.text);
        }
    } else if (msg.msgMode == MSGMODE_NONE || msg.talkActor != actor) {
        merchant = {};
    }
    return 1;
}

size_t Gregforce_WriteFragmentText(u16 id, char* buffer, size_t capacity) {
    using namespace GregforceFragments;
    const char* text;
    switch (id) {
        case kFragmentText: text = "Triforce fragment"; break;
        case kScrubOffer:
            text = "All right! You win! In return for\nsparing me, I will sell you\nthis gold fragment!"
                   "\fOne fragment for 99 Rupees.\nLet's make a deal!\nYes\nNo";
            break;
        case kZoraOffer:
            text = "Hey kid, look what I found while\ndiving!\fIf you want, I'll sell it to you\nfor 99 rupees.\nYes\nNo";
            break;
        case kZoraDecline: text = "Oh well..."; break;
        default: return 0;
    }
    const bool choice = id == kScrubOffer || id == kZoraOffer;
    const size_t length = std::strlen(text);
    if (length + choice + 1 > capacity) {
        return 0;
    }
    size_t used = 0;
    for (size_t i = 0; i < length; i++) {
        if (choice && text[i] == '\n' && std::strcmp(text + i, "\nYes\nNo") == 0) {
            buffer[used++] = MESSAGE_TWO_CHOICE;
        }
        buffer[used++] = text[i] == '\f' ? MESSAGE_BOX_BREAK : text[i] == '\n' ? MESSAGE_NEWLINE : text[i];
    }
    buffer[used++] = MESSAGE_END;
    return used;
}
