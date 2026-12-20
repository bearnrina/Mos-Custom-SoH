// EnHy supplies the native item exchange and animation. Share LH5's page renderer.
extern "C" int Fish_BuyerStart(PlayState* p, Actor* a) {
    auto l=GET_PLAYER(p);
    if (!l || l->actionFunc!=Player_Action_ExchangeItem || l->talkActor!=a) return 0;
    talk={};
    talk.play=p;
    talk.owner=a;
    talk.page=Page::Buyer;
    talk.format=1;
    auto& offer=talk.quote;
    if (!SnapshotOffer(p,Kind::Buyer,offer)) {
        talk.text="I can't buy that from you.";
    } else if (!offer.credit) {
        talk.text="Your wallet can't hold any\nmore. Keep your bottle!";
    } else {
        const char* item=l->itemAction==PLAYER_IA_BOTTLE_FAIRY ? "fairy" :
                         l->itemAction==PLAYER_IA_BOTTLE_BUG ? "bugs" :
                         l->itemAction==PLAYER_IA_BOTTLE_FIRE ? "Blue Fire" : "fish";
        talk.format=2;
        talk.text=std::string(item)+" for "+std::to_string(offer.full)+" Rupees?\n"+
                  (offer.credit<offer.full ? Limit(offer) : "What do you say?")+
                  "\nSell for "+std::to_string(offer.credit)+" Rupees\nNo thanks";
        p->msgCtx.choiceIndex=0;
    }
    return 0x7B90+talk.format;
}
extern "C" int Fish_BuyerUpdate(PlayState* p, Actor* a) {
    auto& msg=p->msgCtx;
    auto l=GET_PLAYER(p);
    if (talk.owner!=a || talk.play!=p || talk.page!=Page::Buyer || !l || l->talkActor!=a ||
        l->actionFunc!=Player_Action_ExchangeItem || p->transitionMode || p->transitionTrigger ||
        msg.msgMode==MSGMODE_TEXT_CLOSING || (l->stateFlags1 & PLAYER_STATE1_DEAD)) {
        Loach_EndTalk(a);
        return 0;
    }
    if (msg.textId!=a->textId || msg.talkActor!=&l->actor) return 1;
    auto state=Message_GetState(&msg);
    auto pressed=p->state.input[0].press.button;
    if (!(pressed & (BTN_A|BTN_B))) return 1;
    if (talk.format==2 && state==TEXT_STATE_CHOICE) {
        if (!(pressed & BTN_B) && !msg.choiceIndex) {
            talk.format=1; // consume authorization before calling any hooks
            bool ok=Fish_BuyerAllowed(a) && ApplyOffer(p,a,talk.quote,{});
            talk.text=ok ? "Thanks! Come back anytime!" : "No deal. You keep it.";
            a->textId=0x7B91;
            Message_ContinueTextbox(p,a->textId);
            return ok ? 2 : 1;
        }
        Sfx_PlaySfxCentered(NA_SE_SY_CANCEL);
    } else if (talk.format==1 && state==TEXT_STATE_EVENT) {
        Sfx_PlaySfxCentered(NA_SE_SY_DECIDE);
    } else return 1;
    Message_CloseTextbox(p);
    return 1;
}
