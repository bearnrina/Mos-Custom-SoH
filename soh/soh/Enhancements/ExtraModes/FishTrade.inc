// Included in LoachQuest. Quotes live only for the current conversation.
using FishTrade::Kind;
using FishTrade::Quote;
static_assert(ITEM_FAIRY==0x18 && ITEM_FISH==0x19 && ITEM_BLUE_FIRE==0x1c && ITEM_BUG==0x1d);
static bool Trading() { return Bound() && live.state.active && live.state.Complete() && live.state.Owned(); }
static bool SnapshotOffer(PlayState* p, Kind kind, Quote& out) {
    if (!p || p!=gPlayState || !OrdinaryFish::Active() || OrdinaryFish::writing || live.writing ||
        !GET_PLAYER(p) || gSaveContext.gameMode || !gSaveContext.health || p->transitionTrigger ||
        p->transitionMode || (GET_PLAYER(p)->stateFlags1 & PLAYER_STATE1_DEAD) ||
        gSaveContext.rupeeAccumulator || BankHylia_IsCountingRupees(p)) return false;
    if (gSaveContext.ship.newGameConfig.loachEnabled && (!Bound() || !live.state.Valid(Bottles(),ITEM_FISH)))
        return false;
    if (kind==Kind::Sale && !Trading()) return false;
    if (kind==Kind::Delivery && (!Bound() || !LINK_IS_CHILD || !live.state.active || live.state.Complete()))
        return false;
    out={};
    out.kind=kind;
    out.balance=gSaveContext.rupees;
    out.capacity=ForestSwordQuest_RequiresWallet() && !ForestSwordQuest_HasWallet() ? 0 : CUR_CAPACITY(UPG_WALLET);
    out.lifetime=OrdinaryFish::live.lifetime;
    out.revision=OrdinaryFish::live.revision;
    out.weights=OrdinaryFish::live.held;
    out.rare=OrdinaryFish::live.rare;
    out.sold=OrdinaryFish::live.sold;
    if (Bound()) {
        out.named=live.state.bottles;
        out.huntRevision=live.revision;
        out.delivered=live.state.Count();
    }
    std::copy_n(Bottles(),4,out.items.begin());
    out.items[4]=Loach_BonusItem();
    int selected=-1;
    if (kind==Kind::Buyer) {
        auto l=GET_PLAYER(p);
        out.button=l->heldItemButton;
        if (out.button<1 || out.button>ARRAY_COUNT(gSaveContext.equips.cButtonSlots)) return false;
        auto item=gSaveContext.equips.buttonItems[out.button];
        selected=OrdinaryFish::Equipped(l,item);
        if (selected<0 || l->actionFunc!=Player_Action_ExchangeItem) return false;
        switch (l->itemAction) {
            case PLAYER_IA_BOTTLE_FISH: if (item!=ITEM_FISH) return false; break;
            case PLAYER_IA_BOTTLE_FIRE: if (item!=ITEM_BLUE_FIRE) return false; break;
            case PLAYER_IA_BOTTLE_BUG: if (item!=ITEM_BUG) return false; break;
            case PLAYER_IA_BOTTLE_FAIRY: if (item!=ITEM_FAIRY) return false; break;
            default: return false;
        }
    }
    return out.Calculate(selected);
}
static bool ApplyOffer(PlayState* p, Actor* a, const Quote& quote, const Request& request) {
    Quote now;
    if (!a || !a->update || GET_PLAYER(p)->talkActor!=a ||
        !SnapshotOffer(p,quote.kind,now) || !quote.Same(now) || !now.count ||
        (!now.credit && now.kind!=Kind::Delivery)) return false;
    auto& save=gSaveContext;
    auto& fish=OrdinaryFish::live;
    auto l=GET_PLAYER(p);
    const auto priorHunt=live;
    const auto priorFish=fish;
    const auto current=save.equips, child=save.childEquips, adult=save.adultEquips;
    const auto cursor=p->pauseCtx.cursorItem[PAUSE_ITEM];
    const auto action=l->itemAction;
    const int button=now.button;
    const int statusIndex=button>=4 ? button+1 : button;
    const auto status=save.buttonStatus[statusIndex];
    const auto collected=save.ship.stats.count[COUNT_RUPEES_COLLECTED];
    bool ok=false;
    if (now.kind==Kind::Delivery) {
        if (!FishermanTransaction(p,a,request,now.mask,false)) return false;
    } else if (now.kind==Kind::Buyer) {
        // Keep native bottle hooks, button state, veto and fifth-bottle handling.
        OrdinaryFish::writing=true;
        Player_UpdateBottleHeld(p,l,ITEM_BOTTLE,PLAYER_IA_BOTTLE);
        OrdinaryFish::writing=false;
        if (fish.lifetime!=now.lifetime || p!=gPlayState) return false;
    } else {
        for (int i=0;i<4;++i) if (now.mask & (1u<<i)) Bottles()[i]=ITEM_BOTTLE;
        if (now.mask & 16) {
            OrdinaryFish::writing=true;
            Loach_SetBonus(ITEM_BOTTLE);
            OrdinaryFish::writing=false;
        }
    }
    bool valid=save.rupees==now.balance && !save.rupeeAccumulator;
    for (int i=0;i<5;++i) {
        int slot=i==4 ? LOACH_BONUS_SLOT : SLOT_BOTTLE_1+i;
        bool sold=(now.mask & (1u<<i))!=0;
        if (OrdinaryFish::Item(slot)!=(sold ? ITEM_BOTTLE : now.items[i])) valid=false;
        if (!sold) continue;
        if (now.rare[i]) {
            const unsigned id=now.rare[i];
            fish.rare[i]=0;
            fish.sold|=ExceptionalFish::Bit(id);
            fish.names[id-1]=ExceptionalFish::Roster[id-1].name;
            ++fish.revision;
        }
        OrdinaryFish::Forget(slot);
        for (auto e : {&save.equips,&save.childEquips,&save.adultEquips})
            for (int b=0;b<ARRAY_COUNT(e->cButtonSlots);++b)
                if (e->cButtonSlots[b]==slot) e->buttonItems[b+1]=ITEM_BOTTLE;
    }
    if (valid) {
        // Publish the settled balance. HUD counting is cosmetic and never becomes a second credit.
        save.rupees+=now.credit;
        save.ship.stats.count[COUNT_RUPEES_COLLECTED]+=now.credit;
        try { ok=SaveManager::Instance->SaveHuntProgress(save.fileNum); }
        catch (const std::exception&) {}
    }
    if (!ok) {
        live=priorHunt;
        fish=priorFish;
        save.equips=current;
        save.childEquips=child;
        save.adultEquips=adult;
        std::copy_n(now.items.begin(),4,Bottles());
        save.rupees=now.balance;
        save.ship.stats.count[COUNT_RUPEES_COLLECTED]=collected;
        save.buttonStatus[statusIndex]=status;
        l->itemAction=action;
        p->pauseCtx.cursorItem[PAUSE_ITEM]=cursor;
    } else if (now.credit) {
        auto& hud=p->interfaceCtx;
        hud.shopRupeesFile=save.fileNum;
        hud.shopRupeesTarget=save.rupees;
        hud.shopRupeesRemaining=-now.credit;
    }
    for (int b=0;b<ARRAY_COUNT(save.equips.cButtonSlots);++b) {
        int k=OrdinaryFish::LogicalSlot(save.equips.cButtonSlots[b],Loach_BonusItem()!=ITEM_NONE);
        if (k>=0 && (now.mask & (1u<<k))) Interface_LoadItemIcon1(p,b+1);
    }
    return ok;
}
static std::string Payment(const Quote& q) {
    return "I'll give you " + std::to_string(q.full) + " Rupees.";
}
static std::string Limit(const Quote& q) {
    return "Only " + std::to_string(q.credit) + (q.credit==1 ? " Rupee fits." : " Rupees fit.");
}
