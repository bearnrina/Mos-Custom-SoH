// Ordinary fish custody. Called from the game thread, independently of Hunt activation.
namespace OrdinaryFish {
static bool Active() {
    return IS_LOCAL_WORLD_SHUFFLE && boundFile>=0 && boundFile<3 && gSaveContext.fileNum==boundFile;
}
static int Item(int slot) {
    if (slot==LOACH_BONUS_SLOT) return Loach_BonusItem();
    return slot>=SLOT_BOTTLE_1 && slot<=SLOT_BOTTLE_4 ? gSaveContext.inventory.items[slot] : ITEM_NONE;
}
static bool Named(int slot) {
    return slot>=SLOT_BOTTLE_1 && slot<=SLOT_BOTTLE_4 && LoachQuest::Bound() &&
           LoachQuest::live.state.bottles[slot-SLOT_BOTTLE_1];
}
static int Equipped(Player* player, int expected) {
    int b=player->heldItemButton;
    auto& eq=gSaveContext.equips;
    if (b<1 || b>ARRAY_COUNT(eq.cButtonSlots) || eq.buttonItems[b]!=expected) return -1;
    int slot=eq.cButtonSlots[b-1];
    return Item(slot)==expected && !Named(slot) ? LogicalSlot(slot,Loach_BonusItem()!=ITEM_NONE) : -1;
}
static void Forget(int physical) {
    if (!Active() || writing) return;
    int k=LogicalSlot(physical,true);
    if (k>=0 && live.held[k]) live.Remove(live.Begin(k),k,true);
}
static Ticket notice{};
static bool Transition(PlayState* p, Player* player, int k, bool catchFish) {
    int b=player->heldItemButton;
    auto& eq=gSaveContext.equips;
    int slot=eq.cButtonSlots[b-1];
    auto old=eq.buttonItems[b];
    auto held=player->heldItemId;
    auto heldAction=player->heldItemAction;
    auto action=player->itemAction;
    auto cursor=p->pauseCtx.cursorItem[PAUSE_ITEM];
    auto status=gSaveContext.buttonStatus[b>=4?b+1:b];
    auto t=live.Begin(k);
    int target=catchFish ? ITEM_FISH : ITEM_BOTTLE;
    writing=true;
    Player_UpdateBottleHeld(p,player,target,catchFish ? PLAYER_IA_BOTTLE_FISH : PLAYER_IA_BOTTLE);
    writing=false;
    if (!Active() || !live.Matches(t,k) || p!=gPlayState) return false;
    if (Item(slot)==target) return true; // the committed physical slot owns this write
    if (eq.cButtonSlots[b-1]==slot && Item(slot)==old) {
        eq.buttonItems[b]=old;
        player->heldItemId=held;
        player->heldItemAction=heldAction;
        player->itemAction=action;
        p->pauseCtx.cursorItem[PAUSE_ITEM]=cursor;
        gSaveContext.buttonStatus[b>=4?b+1:b]=status;
        Interface_LoadItemIcon1(p,b);
    }
    return false;
}
static bool Capture(PlayState* p,Player* l,Actor* a,Weight weight,unsigned source) {
    if (!Active() || writing || LoachQuest::live.writing || p!=gPlayState || GET_PLAYER(p)!=l ||
        !a || !a->update || a->parent || l->interactRangeActor!=a || l->actionFunc!=Player_Action_SwingBottle ||
        l->heldItemId!=ITEM_BOTTLE || l->heldItemAction!=PLAYER_IA_BOTTLE || !weight || weight>20 ||
        (source && !live.population.Available(source))) return false;
    int k=Equipped(l,ITEM_BOTTLE);
    if (k<0 || live.rare[k] || live.held[k]) return false;
    auto t=live.Begin(k);
    if (!Transition(p,l,k,true) || !live.Catch(t,k,true,weight,source)) return false;
    notice=live.Begin(k);
    return true;
}
static bool Drop(PlayState* p,Player* l,Vec3f* pos) {
    if (!Active()) return false;
    if (p!=gPlayState || GET_PLAYER(p)!=l || writing || LoachQuest::live.writing) return true;
    int b=l->heldItemButton;
    if (b<1 || b>ARRAY_COUNT(gSaveContext.equips.cButtonSlots)) return true;
    if (Named(gSaveContext.equips.cButtonSlots[b-1])) return false;
    int k=Equipped(l,ITEM_FISH);
    if (k<0 || live.rare[k]) return true;
    auto ticket=live.Begin(k);
    Weight pounds=live.held[k] ? live.held[k] : UnknownSize;
    writing=true;
    auto drop=Actor_Spawn(&p->actorCtx,p,ACTOR_EN_FISH,pos->x,pos->y,pos->z,0x4000,l->actor.shape.rot.y,0,FISH_DROPPED);
    writing=false;
    if (!drop || !drop->update || drop->id!=ACTOR_EN_FISH || !Active() || !live.Matches(ticket,k) ||
        Equipped(l,ITEM_FISH)!=k || !Transition(p,l,k,false)) {
        if (drop) Actor_Kill(drop);
        return true;
    }
    auto released=reinterpret_cast<EnFish*>(drop);
    released->releasedWeight=pounds;
    if (released->wildWeight) released->wildWeight=pounds;
    live.Remove(ticket,k,true);
    return true;
}
}
extern "C" int Fish_CatchNative(PlayState* p,Player* l,Actor* a) {
    if (!a || a->id!=ACTOR_EN_FISH || a->room!=p->roomCtx.curRoom.num) return false;
    auto f=reinterpret_cast<EnFish*>(a);
    auto weight=a->params==FISH_DROPPED ? (f->releasedWeight ? f->releasedWeight : OrdinaryFish::UnknownSize)
        : f->wildWeight ? f->wildWeight : OrdinaryFish::Pounds(OrdinaryFish::Model::Native,LINK_IS_CHILD,a->scale.x);
    if (!OrdinaryFish::Capture(p,l,a,weight,f->sourceId)) return false;
    if (f->sourceId) {
        // Do not detach a school member from its proximity owner on a same-frame room exit.
        f->dormant=1;
        a->draw=nullptr;
    } else a->parent=&l->actor;
    return true;
}
extern "C" int Fish_WeightMessage(PlayState* p,Actor* actor) {
    using namespace OrdinaryFish;
    auto l=GET_PLAYER(p);
    if (!Active() || !l || actor!=&l->actor || l->actionFunc!=Player_Action_SwingBottle ||
        !l->av1.bottleCatchType || l->av2.startedTextbox) return 0;
    int k=Equipped(l,ITEM_FISH);
    return k>=0 && live.Matches(notice,k) ? live.held[k] : 0;
}
extern "C" int Fish_Protected(int slot) {
    int k=OrdinaryFish::LogicalSlot(slot,true);
    return k>=0 && OrdinaryFish::Active() && !OrdinaryFish::writing && OrdinaryFish::live.rare[k];
}
extern "C" int Fish_HeldRare(Player* l) {
    if (!l || !OrdinaryFish::Active()) return 0;
    int k=OrdinaryFish::Equipped(l,ITEM_FISH);
    return k>=0 ? OrdinaryFish::live.rare[k] : 0;
}
extern "C" int Fish_HeldQuest(Player* l) {
    if (!l || !OrdinaryFish::Active()) return false;
    if (Fish_HeldRare(l)) return true;
    int b=l->heldItemButton;
    return b>0 && b<=ARRAY_COUNT(gSaveContext.equips.cButtonSlots) &&
           OrdinaryFish::Named(gSaveContext.equips.cButtonSlots[b-1]);
}
extern "C" void Fish_NaturalStep(unsigned short elapsed) {
    if (OrdinaryFish::Active()) OrdinaryFish::live.population.Advance(elapsed);
}
extern "C" int Fish_SourceReady(int id) {
    return !id || !OrdinaryFish::Active() || OrdinaryFish::live.population.Available(id);
}
extern "C" int Fish_SchoolMember(PlayState* p,Actor* group,int index) {
    if (!OrdinaryFish::Active() || gSaveContext.sceneLayer>3 || gSaveContext.gameMode!=GAMEMODE_NORMAL) return 0;
    auto v=group->home.pos;
    if (v.x!=floorf(v.x) || v.y!=floorf(v.y) || v.z!=floorf(v.z)) return 0;
    return OrdinaryFish::Member(p->sceneNum,group->room,int(v.x),int(v.y),int(v.z),static_cast<u16>(group->params),index);
}
extern "C" int Fish_FixedSite(PlayState* p,Actor* a) {
    if (!OrdinaryFish::Active() || p->sceneNum!=SCENE_GROTTOS || gSaveContext.sceneLayer>3 ||
        gSaveContext.gameMode!=GAMEMODE_NORMAL) return 0;
    auto& ret=gSaveContext.respawn[RESPAWN_MODE_RETURN];
    if (ret.playerParams!=0x4FF) return 0;
    auto v=a->home.pos;
    return OrdinaryFish::Grotto(a->room,int(v.x),int(v.y),int(v.z),a->params,static_cast<u8>(ret.data));
}
