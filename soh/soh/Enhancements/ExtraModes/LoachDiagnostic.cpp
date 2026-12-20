#ifdef MO_LH2
#include "LoachDiagnostic.h"
#include "LoachWater.h"
#include "FishSession.h"
#include "FishHooks.h"
#include "WildFishSize.h"
#include <chrono>
#include "overlays/actors/ovl_En_Fish/z_en_fish.h"
#include "objects/gameplay_keep/gameplay_keep.h"
#include "soh/ActorDB.h"
#include "soh/ResourceManagerHelpers.h"
#include "soh/cvar_prefixes.h"
#include "objects/object_fish/object_fish.h"
#include <ship/Context.h>
#include <ship/window/Window.h>
#include <ship/window/gui/Gui.h>
#include <fast/resource/type/DisplayList.h>
#include <vector>
#include <cmath>
#include <cstdio>

extern "C" float GameInteractor_MovementSpeedMultiplier();
extern "C" void Player_Action_Roll(Player*, PlayState*);
extern "C" void Player_Action_SwingBottle(Player*, PlayState*);

#ifdef MO_LH4
#include "LoachRelease.h"
#ifdef MO_LH5
#include "LoachDialogue.h"
#include "FishTrade.h"
#include "soh/Enhancements/randomizer/ForestSwordQuest.h"
extern "C" void Player_Action_ExchangeItem(Player*, PlayState*);
extern "C" s32 BankHylia_IsCountingRupees(PlayState*);
#include "LoachScript.h"
#include "LoachNames.h"
#include "LoachPond.h"
#include "LoachPondState.h"
#include "message_data_fmt.h"
#endif
#include "soh/SaveManager.h"
extern "C" GetItemEntry ItemTable_Retrieve(int16_t getItemID);

namespace LoachQuest {
static bool Bound() {
    return IS_LOCAL_WORLD_SHUFFLE && gSaveContext.ship.newGameConfig.loachEnabled == 1 &&
           gSaveContext.ship.newGameConfig.policy == NEW_GAME_CONFIG_LOCKED &&
           live.file >= 0 && live.file < 3 && live.file == gSaveContext.fileNum && live.state.rule == 1;
}
static Byte* Bottles() { return &gSaveContext.inventory.items[SLOT_BOTTLE_1]; }
static void Record(const char* reason) {
    if (!CVarGetInteger("gDeveloperTools.LH4",0)) return;
    FILE* out = nullptr;
    if (fopen_s(&out,"LH4.log","a") || !out) return;
    auto& q = live.state;
    fprintf(out,"%s file=%d rev=%llu seed=%u windows=%d%d%d%d%d active=%d slots=%d%d%d%d delivered=%d pending=%d\n",
            reason,live.file,(unsigned long long)live.revision,q.seed,q.windows[0],q.windows[1],q.windows[2],
            q.windows[3],q.windows[4],q.active,q.bottles[0],q.bottles[1],q.bottles[2],q.bottles[3],
            q.delivered,q.Pending());
    fclose(out);
}
static bool Commit(PlayState* p, const Request& request, unsigned selected) {
    if (!live.Deliver(request,selected,Bottles(),ITEM_FISH,ITEM_BOTTLE)) return false;
    for (auto* e : {&gSaveContext.equips,&gSaveContext.childEquips,&gSaveContext.adultEquips}) {
        for (int i=0;i<ARRAY_COUNT(e->cButtonSlots);++i) {
            int k=e->cButtonSlots[i]-SLOT_BOTTLE_1;
            if (k<0 || k>=4 || !(selected & (1u<<k)) || e->buttonItems[i+1]!=ITEM_FISH) continue;
            e->buttonItems[i+1]=ITEM_BOTTLE;
            if (e==&gSaveContext.equips) Interface_LoadItemIcon1(p,i+1);
        }
    }
    return true;
}
// LH5 must retain the ticket from the same conversation and call only after explicit acceptance.
bool FishermanTransaction(PlayState* p, Actor* actor, const Request& request, unsigned slots, bool activate) {
    if (!p || p!=gPlayState || !Bound() || !LINK_IS_CHILD || p->sceneNum!=SCENE_FISHING_POND ||
        !actor || !GET_PLAYER(p) || p->msgCtx.talkActor!=actor || GET_PLAYER(p)->talkActor!=actor ||
        !p->msgCtx.msgMode || p->transitionMode || p->transitionTrigger || !actor->update ||
        actor->id!=ACTOR_FISHING || actor->params!=1 || !live.state.Valid(Bottles(),ITEM_FISH)) return false;
    return activate ? !slots && live.Activate(request) : Commit(p,request,slots);
}

#ifdef SOH_ENABLE_LAKE_DIAGNOSTICS
// Private LH4 setup commands are separate from NPC transactions.
static void Diagnostic(PlayState* p) {
    if (!Bound() || !CVarGetInteger("gDeveloperTools.LH4",0) || !LINK_IS_CHILD || live.writing ||
        gSaveContext.gameMode || !GET_PLAYER(p) || !gSaveContext.health) return;
    static uint64_t shown = UINT64_MAX;
    if (shown != live.revision) { shown=live.revision; Record("State"); }
    const auto& pad = p->state.input[0];
    static bool latch = false;
    if (!(pad.cur.button & BTN_L)) { latch=false; return; }
    int cmd = pad.press.button & (BTN_DUP|BTN_DDOWN|BTN_DLEFT|BTN_DRIGHT);
    if (latch || !cmd || (cmd & (cmd-1)) || p->transitionTrigger || p->transitionMode ||
        p->pauseCtx.state || p->csCtx.state || p->msgCtx.msgMode || Play_InCsMode(p) ||
        !live.state.Valid(Bottles(),ITEM_FISH)) return;
    latch = true;
    if (GET_PLAYER(p)->actionFunc == Player_Action_SwingBottle) return;
    if (cmd == BTN_DUP) {
        if (!live.Activate(live.Begin())) return;
        Record("Activate");
    } else if (cmd != BTN_DDOWN) {
        Player* player=GET_PLAYER(p);
        if (player->actionFunc==Player_Action_SwingBottle || (player->stateFlags1 & PLAYER_STATE1_DEAD)) return;
        unsigned selected=0;
        for (int i=0;i<4;++i) {
            if (!live.state.bottles[i]) continue;
            selected |= 1u<<i;
            if (cmd==BTN_DLEFT) break;
        }
        if (!Commit(p,live.Begin(),selected)) return;
        Record("Deliver");
    }
    SaveManager::Instance->SaveFile(live.file);
    Record("SaveRequested");
}
#endif
}
#ifdef MO_LH5
#include "FishRuntime.inc"
// Game thread only. Do not consume assignment, movement, visitor or engine RNG.
extern "C" int Fish_NewWildWeight() {
    static uint32_t state = static_cast<uint32_t>(std::chrono::steady_clock::now().time_since_epoch().count());
    uint32_t x = (state += 0x9e3779b9u);
    x = (x ^ (x >> 16)) * 0x7feb352du;
    x = (x ^ (x >> 15)) * 0x846ca68bu;
    return WildFishSize::Draw(LINK_IS_CHILD, x ^ (x >> 16));
}
static bool WildModelReady() {
    auto h=reinterpret_cast<FlexSkeletonHeader*>(ResourceMgr_LoadSkeletonByName(gFishingFishSkel,nullptr));
    return h && h->sh.limbCount==15 && h->sh.segment && h->dListCount==12 &&
           ResourceMgr_GetResourceDataByNameHandlingMQ(gFishingFishAnim);
}
extern "C" int Fish_InitWildModel(Actor* actor, PlayState* play) {
    if (!OrdinaryFish::Active() || !WildModelReady()) return 0;
    auto f=reinterpret_cast<EnFish*>(actor);
    SkelAnime_InitFlex(play,&f->skelAnime,(FlexSkeletonHeader*)gFishingFishSkel,
                       (AnimationHeader*)gFishingFishAnim,f->wildJoints,f->wildMorph,16);
    return actor->params==FISH_DROPPED ? OrdinaryFish::UnknownSize : Fish_NewWildWeight();
}
namespace LoachQuest {
#include "FishTrade.inc"
#include "LoachDialogue.inc"
#include "FishBuyer.inc"
}
// Re-evaluate on every name draw. Adjacent bottles share the native Fish ID.
extern "C" const char* Fish_PauseName(int slot, int item) {
    using namespace OrdinaryFish;
    if (item != ITEM_FISH || !Active()) return nullptr;
    if (slot == SLOT_TRADE_ADULT && Loach_ShowBonus()) slot = LOACH_BONUS_SLOT;
    int k = LogicalSlot(slot, Loach_BonusItem() != ITEM_NONE);
    if (k < 0 || Item(slot) != ITEM_FISH || live.held[k]) return nullptr;
    const auto& hunt = LoachQuest::live.state;
    if (Named(slot)) {
        return !live.rare[k] && hunt.active && hunt.Valid(&gSaveContext.inventory.items[SLOT_BOTTLE_1], ITEM_FISH)
                   ? "Hylian Loach" : nullptr;
    }
    unsigned id = live.rare[k];
    if (!ExceptionalFish::Bit(id) || (live.sold & ExceptionalFish::Bit(id))) return nullptr;
    for (int i = 0; i < 5; ++i)
        if (i != k && live.rare[i] == id) return nullptr;
    return "Big Fish";
}
extern "C" void Fish_GrantWeight(int slot) {
    if (!OrdinaryFish::Active() || OrdinaryFish::writing || OrdinaryFish::Item(slot)!=ITEM_FISH ||
        OrdinaryFish::Named(slot)) return;
    int k=OrdinaryFish::LogicalSlot(slot,Loach_BonusItem()!=ITEM_NONE);
    if (k>=0 && !OrdinaryFish::live.rare[k] && !OrdinaryFish::live.held[k]) {
        OrdinaryFish::live.held[k]=OrdinaryFish::UnknownSize;
        ++OrdinaryFish::live.revision;
    }
}
extern "C" int Loach_BonusItem(void) {
    return LoachQuest::Bound() ? LoachQuest::live.state.bonusItem : ITEM_NONE;
}
extern "C" int Loach_ShowBonus(void) {
    return Loach_BonusItem() != ITEM_NONE && (LINK_IS_CHILD || LoachQuest::live.state.showBonus ||
           gSaveContext.inventory.items[SLOT_TRADE_ADULT] == ITEM_NONE);
}
extern "C" void Loach_SelectBonus(int visible) {
    if (Loach_BonusItem() != ITEM_NONE) LoachQuest::live.state.showBonus = !!visible;
}
extern "C" int Loach_SetBonus(int item) {
    using namespace LoachQuest;
    if (Loach_BonusItem() == ITEM_NONE || item < ITEM_BOTTLE || item > ITEM_POE || item == ITEM_LETTER_RUTO) return 0;
    if (Fish_Protected(LOACH_BONUS_SLOT)) return 0;
    OrdinaryFish::Forget(LOACH_BONUS_SLOT);
    live.state.bonusItem = static_cast<Byte>(item);
    if (item==ITEM_FISH) Fish_GrantWeight(LOACH_BONUS_SLOT);
    for (auto* eq : {&gSaveContext.equips, &gSaveContext.childEquips, &gSaveContext.adultEquips}) {
        for (int i=0; i<7; ++i) if (eq->cButtonSlots[i] == LOACH_BONUS_SLOT) {
            eq->buttonItems[i+1] = static_cast<Byte>(item);
            if (eq == &gSaveContext.equips && gPlayState) Interface_LoadItemIcon1(gPlayState,i+1);
        }
    }
    return 1;
}
// The bottle animation opens the acquisition box after the native write and the Hunt commit.
extern "C" int Loach_BottledSpecimen(PlayState* play, Actor* actor) {
    using namespace LoachQuest;
    Player* player = GET_PLAYER(play);
    if (!player || actor != &player->actor || player->actionFunc != Player_Action_SwingBottle ||
        !player->av1.bottleCatchType || player->av2.startedTextbox || !Bound() || live.writing ||
        !live.state.Valid(Bottles(), ITEM_FISH)) return 0;
    const auto& equips = gSaveContext.equips;
    int button = player->heldItemButton;
    if (button < 1 || button > ARRAY_COUNT(equips.cButtonSlots)) return 0;
    int slot = equips.cButtonSlots[button - 1] - SLOT_BOTTLE_1;
    return slot >= 0 && slot < 4 && live.state.bottles[slot] != 0;
}
#endif
extern "C" void Loach_BottleWrite(int slot) {
    OrdinaryFish::Forget(slot);
    using namespace LoachQuest;
    if (!Bound() || slot<SLOT_BOTTLE_1 || slot>SLOT_BOTTLE_4) return;
    auto& tag=live.state.bottles[slot-SLOT_BOTTLE_1];
    if (tag) { tag=0; ++live.revision; Record("Lost"); }
}
#endif

namespace {
using namespace LH2;
using namespace LH2::Water;
struct Fish {
    Actor actor;
    SkelAnime skel;
    Vec3s joints[16], morph[16];
    Vec3f previous;
    float wave, amplitude, sway;
    s16 bend[3];
    int file, blocked;
    int rare;
    uint64_t binding;
    Window shade;
    Swim swim;
    bool registered, pending;
    int flee;
};
struct Population {
    int actorId = -1;
    Fish* live = nullptr;
    bool captured = false, failed = false;
    int respawn = 0;
};
Population population[2];
ExceptionalFish::Encounter rareVisit;
PlayState* owner;
int visitFile = -1;
int settledTicks;
int site = -1;
const Habitat& Waters(int index) { return site==0 && index ? Ordinary : *Territories[site]; }
#ifdef MO_LH4
Hunt Assignments() {
    Hunt h{};
    for (int i=0;i<5;++i) h.bySite[i]=static_cast<Window>(LoachQuest::live.state.windows[i]);
    return h;
}
#else
const Hunt& Assignments() {
    // Process-local diagnostic snapshot. Only an explicit restart changes the seed.
    static const Hunt hunt=Assign(CVarGetInteger("gDeveloperTools.LH3Seed",0));
    return hunt;
}
#endif
void Trace(const char* event, PlayState* p, int index) {
    if (!CVarGetInteger("gDeveloperTools.LH2Trace", 0)) return;
    Fish* live = population[index].live;
    FILE* out = nullptr;
    if (fopen_s(&out, index ? "Fish.log" : "LH2.log", "a") || !out) return;
    Player* l = GET_PLAYER(p);
    if (l && live) {
        auto pos = live->actor.world.pos;
        auto v = l->actor.world.pos;
        fprintf(out, "%s %u %04x %.2f %.2f %.2f %d %.2f %.2f %.2f %.2f %x %x %d %d %d %d %d %d %d %d %.2f\n",
                event, p->gameplayFrames, gSaveContext.dayTime, pos.x, pos.y, pos.z, live->swim.quiet,
                v.x, v.y, v.z, l->actor.yDistToWater, l->actor.bgCheckFlags, l->stateFlags1,
                l->heldItemId, l->heldItemAction, l->heldItemButton, l->actionFunc == Player_Action_SwingBottle,
                l->interactRangeActor == &live->actor, static_cast<int>(live->swim.mode), live->swim.bank,
                live->swim.refuge, live->swim.speed);
    } else fprintf(out, "%s %u\n", event, p->gameplayFrames);
    fclose(out);
}

bool SiteActive(PlayState* p) {
#ifdef MO_LH4
    return Site(LoachQuest::Bound(),p->sceneNum,p->roomCtx.curRoom.num,gSaveContext.sceneLayer,
                LINK_IS_CHILD,gSaveContext.gameMode==0,gSaveContext.fileNum);
#else
    return Site(CVarGetInteger("gDeveloperTools.LH2", 0) == 1, p->sceneNum, p->roomCtx.curRoom.num,
                gSaveContext.sceneLayer, LINK_IS_CHILD, IS_VANILLA && gSaveContext.gameMode == 0, gSaveContext.fileNum);
#endif
}
bool Eligible(PlayState* p, int index) {
    auto& slot = population[index];
    Player* link = GET_PLAYER(p);
    if (!SiteActive(p) || owner!=p || visitFile!=gSaveContext.fileNum ||
        site!=Location(p->sceneNum,p->roomCtx.curRoom.num,gSaveContext.sceneLayer)) return false;
    if (index && !Fish_SourceReady(OrdinaryFish::Shore(OrdinaryFish::Habitat::Companion,site,LINK_IS_CHILD)))
        return false;
    bool open=Open(Assignments().bySite[site],gSaveContext.dayTime);
#ifdef MO_LH4
    const auto& quest=LoachQuest::live.state;
    return Wildlife(site,index,open,!quest.Available(site+1) || LoachQuest::released.Has(site+1),quest.delivered & (1<<site),quest.Complete()) &&
           link && !(link->stateFlags1 & PLAYER_STATE1_DEAD) && gSaveContext.health > 0 &&
#else
    int delivered=CVarGetInteger("gDeveloperTools.LH3Delivered",0);
    return Wildlife(site,index,open,population[0].captured,delivered & (1<<site),delivered==31) && link && !(link->stateFlags1 & PLAYER_STATE1_DEAD) && gSaveContext.health > 0 &&
           !CVarGetInteger(CVAR_ENHANCEMENT("FastBottles"), 0) && !ResourceMgr_IsAltAssetsEnabled() &&
#endif
           !slot.captured && !slot.failed;
}
bool Suspended(PlayState* p) {
    return p->roomCtx.status != 0 || p->transitionTrigger || p->transitionMode || p->pauseCtx.state ||
           p->csCtx.state || p->msgCtx.msgMode || Play_InCsMode(p) ||
           Ship::Context::GetRawInstance()->GetWindow()->GetGui()->GetMenuOrMenubarVisible();
}
bool FishResources() {
    if (OrdinaryFish::Active()) return WildModelReady();
    static const char* names[] = {
        dgFishSkel, dgFishInWaterAnim, dgFishBodyTex, dgFishTailTex,
#define PART(x) "__OTR__objects/gameplay_keep/gFishSkelLimbsLimb_" #x
        PART(019420), PART(01942C), PART(019438), PART(019444), PART(019450), PART(01945C),
        PART(01945CDL_018D50), PART(019450DL_018DF0), PART(019438DL_018F08)
#undef PART
    };
    for (auto name : names) if (!ResourceMgr_FileExists(name)) return false;
    for (auto name : names) if (!ResourceMgr_GetResourceDataByNameHandlingMQ(name)) return false;
    auto h = reinterpret_cast<FlexSkeletonHeader*>(ResourceMgr_LoadSkeletonByName(gFishSkel, nullptr));
    if (!h || h->sh.skeletonType != SKELANIME_TYPE_FLEX || h->sh.limbCount != 6 ||
        h->dListCount != 3 || !h->sh.segment) return false;
    for (int i=0; i<6; ++i) if (!h->sh.segment[i]) return false;
    return true;
}
bool Resources() {
    static const char* names[] = {
        dgFishingLoachSkel, dgFishingLoachAnim,
        dgFishingLoachDL_00DED0, dgFishingLoachDL_00DFA8, dgFishingLoachDL_00E048, dgFishingLoachDL_00E168,
        dgFishingLoachDL_00E460, dgFishingLoachDL_00E500, dgFishingLoachDL_00E808, dgFishingLoachDL_00E8B0,
        dgFishingLoachDL_00EB28, dgFishingLoachDL_00EBC8, dgFishingLoachDL_00EC68,
        dgFishingLoachTex_00ED28, dgFishingLoachTex_00F528, dgFishingLoachTex_00FD28, dgFishingLoachTex_010528,
        dgFishingLoachTex_010D28, dgFishingLoachTex_010DA8,
#define LIMB(x) "__OTR__objects/object_fish/gFishingLoachLimb_" #x
        LIMB(010FA8), LIMB(010FB4), LIMB(010FC0), LIMB(010FCC), LIMB(010FD8), LIMB(010FE4),
        LIMB(010FF0), LIMB(010FFC), LIMB(011008), LIMB(011014), LIMB(011020)
#undef LIMB
    };
    // The archive carries an empty table marker. The actual list is in the skeleton.
    if (!ResourceMgr_FileExists("__OTR__objects/object_fish/gFishingLoachSkelLimbs")) return false;
    for (auto name : names) if (!ResourceMgr_FileExists(name)) return false;
    for (auto name : names) if (!ResourceMgr_GetResourceDataByNameHandlingMQ(name)) return false;
    auto h = reinterpret_cast<FlexSkeletonHeader*>(ResourceMgr_LoadSkeletonByName(gFishingLoachSkel, nullptr));
    if (!h || h->sh.skeletonType != SKELANIME_TYPE_FLEX || h->sh.limbCount != 11 || h->dListCount != 11 || !h->sh.segment) return false;
    for (int i = 0; i < 11; ++i) if (!h->sh.segment[i]) return false;
    return true;
}
void ClearOffer(Actor* a, PlayState* p) {
    Player* link = GET_PLAYER(p);
    if (link && link->interactRangeActor == a) {
        link->interactRangeActor = nullptr;
        link->getItemId = GI_NONE;
    }
}
void Destroy(Actor* a, PlayState* p) {
    auto f = reinterpret_cast<Fish*>(a);
    if (f->registered) ResourceMgr_UnregisterSkeleton(&f->skel); // inline poses, never arena-free
    for (auto& slot : population) {
        if (slot.live == f) {
            ClearOffer(a, p);
            slot.live = nullptr;
        }
    }
}
int Species(Actor* a) {
    if (a && a->id >= 0) {
        for (int i=0; i<2; ++i) if (a->id == population[i].actorId) return i;
    }
    return -1;
}
// Only the diagnostic override references these private stock command copies.
// Keep them alive through deferred rendering. Never mutate a resource or a hash payload.
struct Material {
    std::vector<Gfx> limbs[11];
    bool ready=false;
};
Material materials[3];
bool Prepare(Window shade) {
    auto& target=materials[static_cast<int>(shade)];
    if (target.ready) return true;
    static const char* const names[]={
        dgFishingLoachDL_00DED0,dgFishingLoachDL_00DFA8,dgFishingLoachDL_00E168,
        dgFishingLoachDL_00E460,dgFishingLoachDL_00E808,dgFishingLoachDL_00E8B0,
        dgFishingLoachDL_00E500,dgFishingLoachDL_00E048,dgFishingLoachDL_00EBC8,
        dgFishingLoachDL_00EB28,dgFishingLoachDL_00EC68
    };
    // Alpha here controls texture contribution, never output transparency.
    static constexpr uint32_t tones[]={0x070b1160u,0xc89f55a0u,0xe6e8ea70u};
    for (int i=0;i<11;++i) {
        auto list=std::dynamic_pointer_cast<Fast::DisplayList>(ResourceMgr_GetResourceByNameHandlingMQ(names[i]));
        if (!list || list->GetInitData()->IsCustom || list->Instructions.empty()) return false;
        auto& copy=target.limbs[i];
        copy.assign(list->Instructions.begin(),list->Instructions.end());
        bool color=false,combine=false;
        for (auto& cmd:copy) {
            if (cmd.words.w0==0xfc127e60 && cmd.words.w1==0xfffff3f8) {
                gDPSetCombineLERP(&cmd, TEXEL0, 0, SHADE, 0,
                                  0, 0, 0, TEXEL0, COMBINED, PRIMITIVE, PRIMITIVE_ALPHA, PRIMITIVE, 0, 0, 0, COMBINED);
                combine=true;
            } else if (cmd.words.w0==0xfa000080) {
                cmd.words.w1=tones[static_cast<int>(shade)];
                color=true;
            }
        }
        if (!combine || !color) return false;
    }
    target.ready=true;
    return true;
}
void InitPose(Fish* f, PlayState* p) {
    Actor* a=&f->actor;
    Actor_SetScale(a, 34.f * .000065f);
    a->scale.x = a->scale.y = a->scale.z * 1.1f;
    auto anim = (AnimationHeader*)gFishingLoachAnim;
    SkelAnime_InitFlex(p, &f->skel, (FlexSkeletonHeader*)gFishingLoachSkel, anim, f->joints, f->morph, 12);
    f->registered = true;
    Animation_MorphToLoop(&f->skel, anim, 0);
    SkelAnime_Update(&f->skel);
}
void Init(Actor* a, PlayState* p) {
    int index = Species(a);
    if (index < 0 || !Eligible(p,index) || a->params != Param(site,index)) {
        Actor_Kill(a);
        return;
    }
    auto& slot = population[index];
    if (slot.live || !(index ? FishResources() : Resources() && Prepare(Assignments().bySite[site]))) {
        if (!slot.live) { slot.failed = true; Trace("Rejected", p,index); }
        Actor_Kill(a);
        return;
    }
    auto f = reinterpret_cast<Fish*>(a);
    slot.live = f;
    f->shade=Assignments().bySite[site];
    f->file = gSaveContext.fileNum;
    f->previous = GET_PLAYER(p)->actor.world.pos;
    f->swim.random = (0x9e3779b9u*site) ^ p->gameplayFrames ^ gSaveContext.dayTime ^ (index ? 0xb27e51f9u : 0x48ca9421u);
    f->swim.Schedule(true);
    Trace("Init",p,index);
    if (index) {
        if (OrdinaryFish::Active()) {
            Actor_SetScale(a, WildFishSize::Scale(true,Fish_NewWildWeight()));
            SkelAnime_InitFlex(p,&f->skel,(FlexSkeletonHeader*)gFishingFishSkel,
                               (AnimationHeader*)gFishingFishAnim,f->joints,f->morph,16);
        } else {
            Actor_SetScale(a, .01f);
            SkelAnime_InitFlex(p,&f->skel,(FlexSkeletonHeader*)gFishSkel,(AnimationHeader*)gFishInWaterAnim,
                               f->joints,f->morph,7);
        }
        f->registered = true;
        SkelAnime_Update(&f->skel);
        return;
    }
    InitPose(f,p);
}
s32 Bend(PlayState*, s32 limb, Gfx** display, Vec3f*, Vec3s* rot, void* data) {
    if (*display && limb>=1 && limb<=11)
        *display=materials[static_cast<int>(static_cast<Fish*>(data)->shade)].limbs[limb-1].data();
    if (limb >= 3 && limb <= 5) rot->y += static_cast<Fish*>(data)->bend[limb - 3];
    return 0;
}
void DrawPose(Fish* f, PlayState* p) {
    Actor* a=&f->actor;
    auto& v = a->world.pos;
    Matrix_Translate(v.x, v.y, v.z, MTXMODE_NEW);
    Matrix_RotateY(a->shape.rot.y * (3.14159265f / 32768), MTXMODE_APPLY);
    Matrix_RotateX(a->shape.rot.x * (3.14159265f / 32768), MTXMODE_APPLY);
    Matrix_Scale(a->scale.x, a->scale.y, a->scale.z, MTXMODE_APPLY);
    Matrix_Translate(0, 0, 3000, MTXMODE_APPLY);
    Matrix_RotateY(f->sway * (3.14159265f / 32768), MTXMODE_APPLY);
    Matrix_Translate(0, 0, -3000, MTXMODE_APPLY);
    Matrix_RotateY(-3.14159265f / 2, MTXMODE_APPLY);
    SkelAnime_DrawSkeletonOpa(p, &f->skel, Bend, nullptr, f);
}
void Draw(Actor* a, PlayState* p) {
    auto f = reinterpret_cast<Fish*>(a);
    int index = Species(a);
    if (index < 0 || population[index].live != f || !Eligible(p,index) ||
        f->skel.limbCount != (index ? (OrdinaryFish::Active()?16:7) : 12)) return;
    if (!(p->gameplayFrames % 40)) Trace("Draw", p,index);
    Gfx_SetupDL_25Opa(p->state.gfxCtx);
    if (index) {
        if (f->skel.limbCount==16) Matrix_RotateY(-3.14159265f/2,MTXMODE_APPLY);
        SkelAnime_DrawSkeletonOpa(p, &f->skel, nullptr, nullptr, nullptr);
        return;
    }
    DrawPose(f,p);
}
bool Access(Actor* a, Player* l) {
    return Reach(Math_Vec3f_DistXZ(&a->world.pos, &l->actor.world.pos), a->world.pos.y - l->actor.world.pos.y,
                 l->actor.bgCheckFlags & BGCHECKFLAG_GROUND, l->stateFlags1 & PLAYER_STATE1_IN_WATER,
                 l->actor.yDistToWater, l->ageProperties->unk_2C);
}
bool Safe(PlayState* p, Actor* a, Vec3f next, bool deep) {
    WaterBox* box;
    float surface;
    CollisionPoly* poly;
    int bg;
    Vec3f hit;
    if (!WaterBox_GetSurface1(p, &p->colCtx, next.x, next.z, &surface, &box) || surface != Sites[site].surface || surface - next.y < 5) return false;
    Vec3f top{next.x, surface + 1, next.z};
    float bottom = BgCheck_EntityRaycastFloor4(&p->colCtx, &poly, &bg, a, &top);
    return (!deep || surface - bottom > 32) && bottom > BGCHECK_Y_MIN && next.y - bottom > 5 &&
           !BgCheck_EntityLineTest1(&p->colCtx, &a->world.pos, &next, &hit, &poly, true, true, true, false, &bg);
}
void Animate(Fish* f,bool flee,float effort) {
    Math_ApproachF(&f->amplitude, flee ? 4000 : 600 + 900 * effort, .2f, 200);
    f->wave += .8f * (.25f + .34f * effort);
    for (int i = 0; i < 3; ++i) f->bend[i] = static_cast<s16>(cosf(f->wave + 2.1f * i) * f->amplitude * 2);
    f->sway = cosf(f->wave + .4f) * f->amplitude * 1.2f;
    SkelAnime_Update(&f->skel);
}
#include "LakeWildlife.inc"

void Update(Actor* a, PlayState* p) {
    auto f = reinterpret_cast<Fish*>(a);
    int index = Species(a);
    if (index < 0 || population[index].live != f || owner != p || f->file != gSaveContext.fileNum ||
        !Eligible(p,index)) {
        ClearOffer(a, p);
        Actor_Kill(a);
        return;
    }
    Player* l = GET_PLAYER(p);
    auto& pos = a->world.pos;
    auto& player = l->actor.world.pos;
    float move = Math_Vec3f_DistXZ(&player, &f->previous);
    f->previous = player;
    if (Suspended(p)) return;
    const float run = R_RUN_SPEED_LIMIT * .01f * R_UPDATE_RATE * .5f * GameInteractor_MovementSpeedMultiplier();
    bool alarm = Disturbed(Math_Vec3f_DistXZ(&pos, &player), move, run,
                           l->actor.yDistToWater > 0, l->stateFlags1 & PLAYER_STATE1_IN_WATER,
                           l->actionFunc == Player_Action_Roll, l->actionFunc == Player_Action_SwingBottle);
    const auto& water = Waters(index);
    auto& motion = f->swim;
    Swim nextMotion = motion;
    nextMotion.Advance(water, {player.x,player.z}, alarm, R_UPDATE_RATE);
    Point target = nextMotion.Position(water);
    Vec3f next{ target.x, Sites[site].surface-nextMotion.Depth(water), target.z };
    bool flee = nextMotion.quiet && nextMotion.mode != Mode::Shelter;
    if (Safe(p,a,next, !nextMotion.OnBranch())) {
        if (Math_Vec3f_DistXZ(&pos,&next) > .01f)
            Math_SmoothStepToS(&a->shape.rot.y, Math_Vec3f_Yaw(&pos,&next), 3, flee ? 0x1500 : 0xb00, 1);
        motion = nextMotion;
        pos = next;
        f->blocked = 0;
    } else {
        // No advance through a failed sweep. Back out along the last qualified leg.
        if (!f->blocked++) Trace("Blocked",p,index);
        motion.Obstructed(nextMotion);
    }
    float effort = fminf(1.4f, motion.speed * .45f);
    Animate(f,flee,effort);
    if (!motion.quiet && motion.OnBranch() && Access(a, l)) Actor_OfferGetItem(a, p, GI_MAX, 80, 20);
    else ClearOffer(a, p);
    if (!(p->gameplayFrames % 10) || l->actionFunc == Player_Action_SwingBottle) Trace(alarm ? "Alarm" : "Tick", p,index);
}
#ifdef MO_LH4
// Released specimens use the same pose, materials and bottle bridge, but no authored route.
int releaseType = -1;
bool Released(Actor* a) { return a && releaseType >= 0 && a->id == releaseType; }
bool Present(Actor* a, PlayState* p) {
    auto f = reinterpret_cast<Fish*>(a);
    if (f->rare) return rareVisit.releases.Owns(f->rare,a) && OrdinaryFish::Active() &&
        p==gPlayState && f->binding==OrdinaryFish::live.lifetime && a->room==p->roomCtx.curRoom.num &&
        a->update && GET_PLAYER(p) && gSaveContext.health>0 &&
        ExceptionalFish::Available(f->rare,OrdinaryFish::live.rare,OrdinaryFish::live.sold,0);
    return LoachQuest::released.Owns(a->params,a) && p==gPlayState && LoachQuest::Bound() &&
           f->file==gSaveContext.fileNum && a->room==p->roomCtx.curRoom.num && a->update &&
           GET_PLAYER(p) && gSaveContext.health>0 && !(GET_PLAYER(p)->stateFlags1 & PLAYER_STATE1_DEAD) &&
           LoachQuest::live.state.Available(a->params);
}
void ReleaseInit(Actor* a, PlayState* p) {
    auto f = reinterpret_cast<Fish*>(a);
    if (a->params>=6 && a->params<=9 && OrdinaryFish::Active()) {
        auto skel=reinterpret_cast<FlexSkeletonHeader*>(ResourceMgr_LoadSkeletonByName(gFishingFishSkel,nullptr));
        if (!skel || skel->sh.limbCount!=15 || !skel->sh.segment || skel->dListCount!=12 ||
            !ResourceMgr_GetResourceDataByNameHandlingMQ(gFishingFishAnim)) { Actor_Kill(a); return; }
        f->rare=a->params-5;
        f->binding=OrdinaryFish::live.lifetime;
        f->file=gSaveContext.fileNum;
        f->previous=GET_PLAYER(p)->actor.world.pos;
        a->room=p->roomCtx.curRoom.num;
        Actor_SetScale(a,ExceptionalFish::Roster[f->rare-1].Scale(false));
        auto anim=(AnimationHeader*)gFishingFishAnim;
        SkelAnime_InitFlex(p,&f->skel,(FlexSkeletonHeader*)gFishingFishSkel,anim,f->joints,f->morph,16);
        f->registered=true;
        Animation_MorphToLoop(&f->skel,anim,0);
        SkelAnime_Update(&f->skel);
        return;
    }
    if (!LoachQuest::State::Bit(a->params) || !LoachQuest::Bound()) { Actor_Kill(a); return; }
    f->shade = Assignments().bySite[a->params-1];
    if (!Resources() || !Prepare(f->shade)) { Actor_Kill(a); return; }
    f->file = gSaveContext.fileNum;
    f->previous = GET_PLAYER(p)->actor.world.pos;
    a->room = p->roomCtx.curRoom.num;
    InitPose(f,p);
}
void ReleaseDestroy(Actor* a,PlayState* p) {
    if (reinterpret_cast<Fish*>(a)->rare && rareVisit.releases.Owns(a->params-5,a)) rareVisit.Retire(a);
    LoachQuest::released.Drop(a);
    ClearOffer(a,p);
    Destroy(a,p);
}
void ReleaseDraw(Actor* a,PlayState* p) {
    if (!Present(a,p)) return;
    Gfx_SetupDL_25Opa(p->state.gfxCtx);
    auto f=reinterpret_cast<Fish*>(a);
    if (f->rare) {
        Matrix_RotateY(f->sway*(3.14159265f/32768)-3.14159265f/2,MTXMODE_APPLY);
        Fish_PondTint(p,f->rare+5,1);
        SkelAnime_DrawSkeletonOpa(p,&f->skel,Lake::Fin,nullptr,f);
        Fish_PondTint(p,f->rare+5,0);
    } else DrawPose(f,p);
}
bool Bed(PlayState* p, Actor* a, Vec3f v, float& top, float& floor) {
    CollisionPoly* poly; int bg;
    WaterBox* box;
    bool wet=WaterBox_GetSurface1(p,&p->colCtx,v.x,v.z,&top,&box);
    v.y+=4;
    floor=BgCheck_EntityRaycastFloor4(&p->colCtx,&poly,&bg,a,&v);
    return wet && floor>BGCHECK_Y_MIN && top-floor>4 && v.y<=top+12;
}
bool SwimStep(PlayState* p,Actor* a,s16 yaw,float speed,float surface) {
    Vec3f v=a->world.pos;
    v.x+=Math_SinS(yaw)*speed;
    v.z+=Math_CosS(yaw)*speed;
    float top,bottom;
    if (!Bed(p,a,v,top,bottom) || fabsf(top-surface)>1) return false;
    auto rare=reinterpret_cast<Fish*>(a)->rare;
    float depth=fminf(5.f,(top-bottom)*.5f);
    if (rare) {
        // Keep the belly off the bottom. Check the turn footprint too, since
        // the released actor has no prequalified patrol or shoreline.
        const float height=1030.f*a->scale.x+.5f;
        const float radius=2550.f*a->scale.x+1.f;
        for (int k=0;k<8;++k) {
            Vec3f edge={v.x+radius*Math_SinS(k*0x2000),v.y,v.z+radius*Math_CosS(k*0x2000)};
            float level,bed;
            if (!Bed(p,a,edge,level,bed) || fabsf(level-top)>1) return false;
            bottom=fmaxf(bottom,bed);
        }
        if (top-bottom<height+2) return false;
        depth=fminf(height+1,top-bottom-height);
        v.y=fmaxf(v.y,bottom+height);
    }
    Math_StepToF(&v.y,top-depth,1.f);
    if (v.y<bottom+2 || v.y>top-2) return false;
    CollisionPoly* poly; int bg; Vec3f hit;
    if (BgCheck_EntityLineTest1(&p->colCtx,&a->world.pos,&v,&hit,&poly,true,true,true,false,&bg)) return false;
    a->world.pos=v;
    a->world.rot.y=yaw;
    return true;
}
void ReleaseUpdate(Actor* a,PlayState* p) {
    auto f=reinterpret_cast<Fish*>(a);
    if (!Present(a,p)) {
        LoachQuest::released.Drop(a);
        ClearOffer(a,p);
        Actor_Kill(a);
        return;
    }
    if (Suspended(p)) { ClearOffer(a,p); return; }
    auto l=GET_PLAYER(p);
    auto& player=l->actor.world.pos;
    auto& v=a->world.pos;
    float top=0,bottom=0;
    bool water=Bed(p,a,v,top,bottom);
    float delta=Math_Vec3f_DistXZ(&player,&f->previous);
    f->previous=player;
    const bool alarm=water && Math_Vec3f_DistXZ(&v,&player)<130 && delta>.45f &&
                     l->actionFunc!=Player_Action_SwingBottle;
    if (alarm) f->flee=22;
    else if (f->flee) --f->flee;
    bool moving=false;
    float lift=f->rare ? 1030.f*a->scale.x+.5f : 2.f;
    if (f->rare && water && top-bottom<lift+2) water=false;
    if (water && v.y<=top-2) {
        f->blocked=0;
        s16 yaw=a->world.rot.y;
        if (f->flee) yaw=Math_Vec3f_Yaw(&player,&v);
        else if (Math_Vec3f_DistXZ(&v,&a->home.pos)>55)
            yaw=Math_Vec3f_Yaw(&v,&a->home.pos);
        else yaw+=320;
        for (int turn : {0,0x1800,-0x1800,0x3800,-0x3800,0x5800,-0x5800,0x8000}) {
            if (SwimStep(p,a,yaw+turn,f->flee ? 3.6f : 1.1f,top)) { moving=true; break; }
        }
        Math_SmoothStepToS(&a->shape.rot.y,a->world.rot.y,3,0x1500,1);
        a->shape.rot.x=0;
    } else {
        // Fall from the hand. A dry landing keeps the same skeleton and bounces above its floor.
        if (bottom<=BGCHECK_Y_MIN && !water) {
            ClearOffer(a,p);
            Actor_Kill(a);
            return;
        }
        a->velocity.y=fmaxf(-4.f,a->velocity.y-.65f);
        v.y+=a->velocity.y;
        if (water) v.y=fmaxf(v.y,top-fminf(5.f,(top-bottom)*.5f));
        else if (v.y<=bottom+lift) {
            v.y=bottom+lift;
            a->velocity.y=2.6f;
            a->shape.rot.y+=0x780;
        }
        a->shape.rot.x=(s16)(a->velocity.y*1700);
    }
    Animate(f,f->flee || !water,moving?1.1f:.55f);
    if (f->rare ? (p->sceneNum!=SCENE_FISHING_POND && Lake::NearBody(a,l) && !f->flee) : Access(a,l))
        Actor_OfferGetItem(a,p,GI_MAX,f->rare?100.f:80.f,f->rare?20.f+lift:20.f);
    else ClearOffer(a,p);
    if (CVarGetInteger("gDeveloperTools.LH2Trace",0) && (alarm || !(p->gameplayFrames%10))) {
        FILE* out=nullptr;
        if (!fopen_s(&out,"Release.log","a") && out) {
            fprintf(out,"%u %d %d %d %d %.2f %.2f %.2f %.6f %d %d\n",p->gameplayFrames,a->params,
                    water,alarm,moving,v.x,v.y,v.z,a->scale.z,l->interactRangeActor==a,(int)f->shade);
            fclose(out);
        }
    }
}
#endif
}
#ifdef MO_LH4
// Native En_Fish keeps bottle offers, Jabu cutscenes, flopping and fade-out.
// Only the draw matrix changes. Restore it before native collision updates.
extern "C" void Fish_DrawWildModel(Actor* actor, PlayState* play) {
    auto f=reinterpret_cast<EnFish*>(actor);
    float factor=WildFishSize::Scale(LINK_IS_CHILD,f->wildWeight)/.01f;
    Matrix_Push();
    Matrix_Scale(factor,factor,factor,MTXMODE_APPLY);
    Matrix_RotateY(-3.14159265f/2,MTXMODE_APPLY);
    const auto* region=Lake::visit.play==play ? Lake::Regional() : nullptr;
    if (region) {
        const auto& c=region->ordinary;
        gDPSetGrayscaleColor(play->state.gfxCtx->polyOpa.p++,c.r,c.g,c.b,152);
        gSPGrayscale(play->state.gfxCtx->polyOpa.p++,true);
    }
    SkelAnime_DrawSkeletonOpa(play,&f->skelAnime,nullptr,nullptr,nullptr);
    if (region) { gSPGrayscale(play->state.gfxCtx->polyOpa.p++,false); }
    Matrix_Pop();
}
int Loach_Release(PlayState* p,Player* l,Vec3f* pos) {
    int rare=Fish_HeldRare(l);
    if (!rare && OrdinaryFish::Drop(p,l,pos)) return true;
    using namespace LoachQuest;
    if ((!rare && !Bound()) || GET_PLAYER(p)!=l || p!=gPlayState) return rare!=0;
    if (rare && (p->sceneNum==SCENE_FISHING_POND || OrdinaryFish::writing || live.writing ||
                 rareVisit.releases.Has(rare))) return true;
    int b=l->heldItemButton;
    auto& e=gSaveContext.equips;
    if (b<1 || b>ARRAY_COUNT(e.cButtonSlots)) return false;
    int k=e.cButtonSlots[b-1]-SLOT_BOTTLE_1;
    if (!rare && (k<0 || k>=4 || !live.state.bottles[k])) return false;
    int id=rare?rare+5:live.state.bottles[k];
    if (!rare) {
    if (live.writing || released.Has(id) || e.buttonItems[b]!=ITEM_FISH ||
        !live.state.Valid(Bottles(),ITEM_FISH)) return true;
    // Preserve the vanilla fish consumed by Jabu's feeding cutscene.
    Vec3f feeding{-1589.f,53.f,-43.f};
    if (p->sceneNum==SCENE_ZORAS_FOUNTAIN && Math_Vec3f_DistXZ(&feeding,&l->actor.world.pos)<300 &&
        Actor_Find(&p->actorCtx,ACTOR_EN_JJ,ACTORCAT_ITEMACTION)) return false;
    }
    if (releaseType<0) {
        ActorDBInit db;
        db.name="En_LH4Release";
        db.desc="Released Hylian Loach";
        db.category=ACTORCAT_PROP;
        db.flags=ACTOR_FLAG_UPDATE_CULLING_DISABLED;
        db.objectId=OBJECT_GAMEPLAY_KEEP;
        db.instanceSize=sizeof(Fish);
        db.init=ReleaseInit;
        db.destroy=ReleaseDestroy;
        db.update=ReleaseUpdate;
        db.draw=ReleaseDraw;
        releaseType=ActorDB::Instance->AddEntry(db).entry.id;
    }
    if (rare) {
        auto& state=OrdinaryFish::live;
        int index=OrdinaryFish::Equipped(l,ITEM_FISH);
        if (index<0 || state.rare[index]!=rare) return true;
        auto token=state.Begin(index);
        Actor* drop=Actor_Spawn(&p->actorCtx,p,releaseType,pos->x,pos->y,pos->z,0,l->actor.shape.rot.y,0,id);
        if (!drop || !drop->update || !reinterpret_cast<Fish*>(drop)->registered ||
            !state.Matches(token,index) || OrdinaryFish::Equipped(l,ITEM_FISH)!=index) {
            if (drop) Actor_Kill(drop);
            return true;
        }
        auto after=state.rare;
        after[index]=0;
        if (!rareVisit.Register(after,state.sold,rare,drop)) { Actor_Kill(drop); return true; }
        if (!OrdinaryFish::Transition(p,l,index,false)) {
            rareVisit.Retire(drop);
            Actor_Kill(drop);
            return true;
        }
        state.rare[index]=0;
        ++state.revision;
        return true;
    }
    auto ticket=live.Begin();
    Actor* a=Actor_Spawn(&p->actorCtx,p,releaseType,pos->x,pos->y,pos->z,0,l->actor.shape.rot.y,0,id);
    if (!a || !a->update || !reinterpret_cast<Fish*>(a)->registered || !live.Owns(ticket) ||
        e.cButtonSlots[b-1]!=k+SLOT_BOTTLE_1) {
        if (a) Actor_Kill(a);
        return true; // No viable actor. Retain the bottled specimen.
    }
    live.writing=true;
    Player_UpdateBottleHeld(p,l,ITEM_BOTTLE,PLAYER_IA_BOTTLE);
    live.writing=false;
    if (!Bound() || live.file!=ticket.file || Bottles()[k]!=ITEM_BOTTLE ||
        !released.Acquire(live.state,id,a)) {
        Actor_Kill(a);
    } else Record("Release");
    return true;
}
#endif
static ExceptionalFish::Visit pondVisit;
void Loach_Reset() {
    pondVisit={};
    rareVisit.Reset();
    Lake::visit={};
    Lake::RedPatrol::trip={};
    Lake::PearlPatrol::trip={};
    Lake::OnyxPatrol::journey.Unload();
#ifdef MO_LH4
    LoachQuest::released={};
#endif
    site = -1;
    owner = nullptr;
    visitFile = -1;
    settledTicks = 0;
    for (auto& slot : population) slot = Population{slot.actorId};
}
#ifdef MO_LH5
extern "C" int Loach_PondPopulation(PlayState* p) {
    using namespace LoachQuest;
    if (!Loach_PondLocked(p) || p != gPlayState || !Bound()) return 0;
    const State& q = live.state;
    int mask = PondMask(q, live.file, !p->envCtx.timeIncrement && !gTimeSpeed, gSaveContext.dayTime);
    // The draw belongs to Play_Init, including visits that begin with no sales.
    // The independent engine never consumes a seed, game or quest random value.
    static std::mt19937 engine([] {
        try { return static_cast<unsigned>(std::random_device{}()); }
        catch (...) { return static_cast<unsigned>(osGetTime()); }
    }());
    auto rare=pondVisit.Select(OrdinaryFish::Active()?OrdinaryFish::live.sold:0,engine);
    int extra=rare ? 1<<(4+rare) : 0;
    if (!mask) return extra;
    // A valid pair shares one material. Prepare keeps private command copies alive across draws.
    for (int id = 1; id <= 5; ++id) {
        if (mask & State::Bit(id)) {
            auto shade = static_cast<LH2::Window>(q.windows[id - 1]);
            return extra | (Prepare(shade) ? mask : 0);
        }
    }
    return 0;
}
extern "C" float Fish_PondScale(int siteId) {
    if (siteId<6 || siteId>9) return 0;
    // Display only. Keep the Pond's fixed weight and fight logic intact.
    return ExceptionalFish::Roster[siteId-6].Scale(false)*(LINK_IS_CHILD ? 1.f : 1.5f);
}
extern "C" void Fish_PondTint(PlayState* p,int siteId,int enable) {
    if (siteId<6 || siteId>9) return;
    auto& c=ExceptionalFish::Roster[siteId-6];
    if (enable) gDPSetGrayscaleColor(p->state.gfxCtx->polyOpa.p++,c.red,c.green,c.blue,255);
    gSPGrayscale(p->state.gfxCtx->polyOpa.p++,enable);
}
extern "C" int Loach_PondSlot(int id) { return LoachQuest::PondSlot(LoachQuest::live.state, id); }
extern "C" void Loach_PondLimb(int id, int limb, Gfx** display) {
    if (id==6 && display && *display) {
        if (auto pearl=Lake::PearlLimb(limb)) *display=pearl;
        return;
    }
    if (!*display || limb < 1 || limb > 11 || !LoachQuest::State::Bit(id) || !LoachQuest::Bound()) return;
    auto shade = LoachQuest::live.state.windows[id - 1];
    if (shade < 3 && materials[shade].ready) *display = materials[shade].limbs[limb - 1].data();
}
#endif

void Loach_Tick(PlayState* p) {
    Lake::Tick(p);
#if defined(MO_LH4) && defined(SOH_ENABLE_LAKE_DIAGNOSTICS)
    LoachQuest::Diagnostic(p);
#endif
    int here=SiteActive(p)?Location(p->sceneNum,p->roomCtx.curRoom.num,gSaveContext.sceneLayer):-1;
    if (here<0 || here!=site || owner != p || visitFile != gSaveContext.fileNum) {
        site=here;
        for (auto& slot : population) {
            slot.captured = slot.failed = false;
            slot.respawn = 0;
        }
        settledTicks = 0;
        owner = p;
        visitFile = gSaveContext.fileNum;
    }
    if (!SiteActive(p) || !GET_PLAYER(p) || Suspended(p)) return;
    if (settledTicks < 15) { settledTicks += R_UPDATE_RATE; return; }
    for (int i=0; i<2; ++i) {
        auto& slot = population[i];
        if (slot.respawn > 0 && (slot.respawn -= R_UPDATE_RATE) <= 0) slot.captured=false;
        if (slot.live || !Eligible(p,i)) continue;
        // Wait for the outgoing actor's destroy callback, including a just-committed catch.
        if (!Sites[site].companion && population[1-i].live) continue;
        if (slot.actorId < 0) {
            ActorDBInit db;
            db.name = i ? "En_LH2Fish" : "En_LH2Loach";
            db.desc = i ? "Diagnostic fish" : "Diagnostic loach";
            db.category = ACTORCAT_PROP;
            db.flags = ACTOR_FLAG_UPDATE_CULLING_DISABLED;
            db.objectId = OBJECT_GAMEPLAY_KEEP;
            db.instanceSize = sizeof(Fish);
            db.init = Init;
            db.destroy = Destroy;
            db.update = Update;
            db.draw = Draw;
            slot.actorId = ActorDB::Instance->AddEntry(db).entry.id;
        }
        Point start = Waters(i).ring.At(0);
        if (!Actor_Find(&p->actorCtx,slot.actorId,ACTORCAT_PROP))
            Actor_Spawn(&p->actorCtx,p,slot.actorId,start.x,Sites[site].surface-20,start.z,0,0,0,Param(site,i));
    }
}
int Loach_IsActor(Actor* a) { 
#ifdef MO_LH4
    if (Released(a)) return true;
#endif
    return Lake::Is(a) || Species(a)>=0; }
int Loach_CanCatch(PlayState* p, Player* l, Actor* a) {
    int index=Species(a);
#ifdef MO_LH4
    if (Released(a)) {
        if (!Present(a,p) || GET_PLAYER(p)!=l || l->interactRangeActor!=a || Suspended(p) ||
            reinterpret_cast<Fish*>(a)->pending) return false;
        auto drop=reinterpret_cast<Fish*>(a);
        if (drop->rare) {
            if (p->sceneNum==SCENE_FISHING_POND || drop->flee || !Lake::NearBody(a,l)) return false;
            index=1;
        } else if (!Access(a,l)) return false;
    } else
#endif
    if (Lake::Is(a)) {
        if (!Lake::Offer(a,p,l) || l->interactRangeActor!=a) return false;
        index=1;
    } else {
    if (index<0) return false;
    Fish* live=population[index].live;
    if (!live || &live->actor != a || p != owner || GET_PLAYER(p) != l || l->interactRangeActor != a ||
        live->file != gSaveContext.fileNum || !a->update || site<0 || a->room != Sites[site].room || a->params != Param(site,index) ||
        live->pending || live->swim.quiet || !live->swim.OnBranch() || !Eligible(p,index) || Suspended(p) || !Access(a, l)) return false;
    }
    if (l->actionFunc != Player_Action_SwingBottle || l->heldItemAction != PLAYER_IA_BOTTLE ||
        l->heldItemId != ITEM_BOTTLE) return false;
    int b = l->heldItemButton;
    auto& e = gSaveContext.equips;
    if (b < 1 || b > ARRAY_COUNT(e.cButtonSlots)) return false;
    int slot = e.cButtonSlots[b - 1];
    if (slot == LOACH_BONUS_SLOT)
        return index > 0 && Loach_BonusItem() == ITEM_BOTTLE && e.buttonItems[b] == ITEM_BOTTLE;
    return slot >= SLOT_BOTTLE_1 && slot <= SLOT_BOTTLE_4 &&
           Empty(b, slot, e.buttonItems[b], gSaveContext.inventory.items[slot], ITEM_BOTTLE);
}
int Loach_Catch(PlayState* p, Player* l, Actor* a) {
    if (!Loach_CanCatch(p, l, a)) return false;
    int index=Species(a);
    const bool lake=Lake::Is(a);
    if (lake) index=1;
    if ((lake || Released(a)) && reinterpret_cast<Fish*>(a)->rare) {
        auto& state=OrdinaryFish::live;
        auto f=reinterpret_cast<Fish*>(a);
        int k=OrdinaryFish::Equipped(l,ITEM_BOTTLE);
        if (k<0 || OrdinaryFish::writing || LoachQuest::live.writing || f->binding!=state.lifetime) return false;
        ExceptionalFish::Encounter::Offer token{state.Begin(k),rareVisit.generation,unsigned(f->rare),a,!lake};
        if (!rareVisit.CanTake(token,state,state.rare,state.sold,k,a,LINK_IS_CHILD,true,true) ||
            !OrdinaryFish::Transition(p,l,k,true)) return false;
        state.rare[k]=f->rare;
        ++state.revision;
        if (!lake) rareVisit.Retire(a);
        f->pending=true;
        ClearOffer(a,p);
        Actor_Kill(a);
        return true;
    }
    if (index>0 && IS_LOCAL_WORLD_SHUFFLE) {
        unsigned source=lake ? Lake::Source(a->params) :
            OrdinaryFish::Shore(OrdinaryFish::Habitat::Companion,site,LINK_IS_CHILD);
        auto model=OrdinaryFish::Model::Shore;
        if (!source || !OrdinaryFish::Capture(p,l,a,OrdinaryFish::Pounds(model,LINK_IS_CHILD,a->scale.x),source))
            return false;
        ClearOffer(a,p);
        Actor_Kill(a);
        return true;
    }
    const bool dropped=index<0;
    if (dropped) index=0;
    auto& encounter=lake?Lake::visit.slots[a->params]:population[index];
    Fish* f = reinterpret_cast<Fish*>(a);
    f->pending = true;
    int b = l->heldItemButton;
    auto& e = gSaveContext.equips;
    int slot = e.cButtonSlots[b - 1];
    auto cursor = p->pauseCtx.cursorItem[PAUSE_ITEM];
    auto status = gSaveContext.buttonStatus[b >= 4 ? b + 1 : b];
    auto action = l->itemAction;
#ifdef MO_LH4
    auto& session=LoachQuest::live;
    // Hunt-off saves intentionally bind an empty session with no assignment.
    // Only ordinary lake captures can occur without a bound quest.
    if (session.writing || ((!lake || gSaveContext.ship.newGameConfig.loachEnabled) &&
                            !session.state.Valid(LoachQuest::Bottles(),ITEM_FISH))) {
        f->pending=false;
        return false;
    }
    auto revision=session.revision;
    session.writing=true;
#endif
    Player_UpdateBottleHeld(p, l, ITEM_FISH, PLAYER_IA_BOTTLE_FISH);
#ifdef MO_LH4
    session.writing=false;
#endif
    if ((!dropped && (encounter.live != f || (lake ? !Lake::Current(a,p) : owner != p))) || f->file != gSaveContext.fileNum) return false;
    f->pending = false;
#ifdef MO_LH4
    // The native call can run hooks. Only undo our own write in the original file.
    if (!index && gSaveContext.inventory.items[slot] == ITEM_FISH) {
        if (revision != session.revision || !(dropped ? Present(a,p) : Eligible(p,index)) || e.cButtonSlots[b-1]!=slot ||
            !session.state.Capture(slot-SLOT_BOTTLE_1,dropped ? a->params : site+1,LoachQuest::Bottles(),ITEM_FISH)) {
            if (revision != session.revision || e.cButtonSlots[b-1]!=slot) return false;
            gSaveContext.inventory.items[slot]=ITEM_BOTTLE;
        } else {
            ++session.revision;
            if (dropped) {
                LoachQuest::released.Drop(a);
                LoachQuest::Record("Recapture");
                ClearOffer(a,p);
                Actor_Kill(a);
                return true;
            }
            LoachQuest::Record("Capture");
        }
    }
#endif
    if ((slot == LOACH_BONUS_SLOT ? Loach_BonusItem() : gSaveContext.inventory.items[slot]) != ITEM_FISH) {
        // Native inventory veto still updates the icon and held action.
        e.buttonItems[b] = l->heldItemId = ITEM_BOTTLE;
        l->heldItemAction = PLAYER_IA_BOTTLE;
        l->itemAction = action;
        p->pauseCtx.cursorItem[PAUSE_ITEM] = cursor;
        gSaveContext.buttonStatus[b >= 4 ? b + 1 : b] = status;
        Interface_LoadItemIcon1(p, b);
        return false;
    }
    if (lake) {
        encounter.captured=true;
        ClearOffer(a,p);
        Actor_Kill(a);
        return true;
    }
    Trace("Caught", p,index);
    if (CVarGetInteger("gDeveloperTools.LH2Trace",0)) {
        FILE* log=nullptr;
        if (!fopen_s(&log,"LH3-catches.log","a") && log) {
            fprintf(log,"file=%d habitat=%d ordinary=%d physicalSlot=%d frame=%u\n",f->file,Sites[site].id,index,slot,p->gameplayFrames);
            fclose(log);
        }
    }
#ifdef MO_LH4
    encounter.captured = index != 0; // Held or delivered status owns loach suppression.
#else
    encounter.captured = true;
#endif
    if (index) encounter.respawn = Recovery;
    ClearOffer(a, p);
    Actor_Kill(a);
    return true;
}
#endif
