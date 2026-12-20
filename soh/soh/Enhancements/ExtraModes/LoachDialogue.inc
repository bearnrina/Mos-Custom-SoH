// Included inside LoachQuest in the private LH5 build only.
enum class Page { Entry, Intro, Accept, Accepted, Greeting, Main, More, Single, Batch, Progress, Finish,
                  Empty, Ordinary, Collection, Question, Info, Dawn, Dusk, Midnight, Catching,
                  Fish, Bye, Failed, Retry, Offer, Confirm, Declined, Paid, NoFish, Full, PaymentFailed, Buyer, Rare, Name, Edit, NameFail, Care };
struct Conversation {
    PlayState* play;
    Actor* owner;
    Request ticket;
    Page page, resume;
    unsigned line, lines;
    int format;
    bool revealingWithB, fishingOnRelease, inspection;
    Quote quote{};
    ExceptionalFish::Entry entry{};
    unsigned remaining{}, specimen{}, key{};
    int direction{}, repeat{};
    bool invalid{};
    uint64_t revision{};
    std::string text;
};
static Conversation talk;
static struct {
    PlayState* play;
    Actor* actor;
    Request ticket;
} reward;

static bool RewardReady(PlayState* p, Actor* a) {
    return p && p == gPlayState && p == reward.play && a && a == reward.actor && Bound() &&
           live.Owns(reward.ticket) && live.state.Pending() && live.state.Valid(Bottles(), ITEM_FISH) &&
           p->sceneNum == SCENE_FISHING_POND && !p->transitionTrigger && !p->transitionMode &&
           !gSaveContext.gameMode && gSaveContext.health && a->update && a->id == ACTOR_FISHING &&
           a->params == 1 && GET_PLAYER(p) && !(GET_PLAYER(p)->stateFlags1 & PLAYER_STATE1_DEAD);
}
extern "C" int Loach_OfferReward(PlayState* p, Actor* a) {
    if (!RewardReady(p,a)) return 0;
    if (!p->msgCtx.msgMode) {
        auto entry = ItemTable_Retrieve(GI_BOTTLE);
        entry.textId = LOACH_REWARD_TEXT;
        GiveItemEntryFromActor(a,p,entry,2000.0f,1000.0f);
    }
    return 1;
}
// Commit at native acceptance, before parenting, animation or fanfare.
extern "C" int Loach_Claim(PlayState* p, Actor* a) {
    if (!RewardReady(p,a)) return 0;
    reward = {};
    const auto before = live.state;
    const auto ticket = live.Begin();
    live.state.bonusItem = ITEM_BOTTLE;
    live.state.showBonus = 1;
    bool ok = false;
    try { ok = SaveManager::Instance->SaveHuntProgress(ticket.file); }
    catch (const std::exception&) {}
    if (!live.Owns(ticket)) return 0;
    if (!ok) live.state = before;
    ++live.revision;
    Record(ok ? "Claim" : "ClaimFailed");
    return ok;
}

static bool Recipient(PlayState* p, Actor* actor) {
    return p && p == gPlayState && Bound() && (LINK_IS_CHILD || live.state.Pending() || Trading()) && !gSaveContext.gameMode &&
           gSaveContext.health && p->sceneNum == SCENE_FISHING_POND && !p->transitionTrigger &&
           !p->transitionMode && actor && actor->update && actor->id == ACTOR_FISHING && actor->params == 1 &&
           GET_PLAYER(p) && !(GET_PLAYER(p)->stateFlags1 & PLAYER_STATE1_DEAD) &&
           GET_PLAYER(p)->talkActor == actor && p->msgCtx.talkActor == actor &&
           p->msgCtx.msgMode && p->msgCtx.msgMode != MSGMODE_TEXT_CLOSING;
}

// EVENT keeps the actor in control of transactions. Only actual endings use the end cue.
extern "C" int Loach_Continues(unsigned id) {
    if (talk.inspection) return Loach_Message(id) == 1 && talk.line == 0;
    return talk.owner && Loach_Message(id) == 1 && talk.format == 1 && talk.page != Page::Bye &&
           talk.page != Page::Failed && talk.page != Page::Declined && talk.page != Page::Buyer && !(talk.page == Page::Accepted && talk.line + 1 == talk.lines);
}

static int Show(Page page, unsigned line = 0) {
    talk.page = page;
    talk.line = line;
    talk.lines = 1;
    talk.format = 1;
    auto script = [&](const auto& pages) {
        talk.lines = ARRAY_COUNT(pages);
        talk.text = pages[line];
    };
    const auto& q = live.state;
    switch (page) {
        case Page::Entry:
            talk.format = 3;
            talk.text = "Hylian Loach Hunt\nGo fishing\nGoodbye";
            break;
        case Page::Intro: script(Script::Intro); break;
        case Page::Accept:
            talk.format = 2;
            talk.text = "Well, kid? Think you're up\nto it?\nI'll catch them!\nMaybe later.";
            break;
        case Page::Accepted: script(Script::Accepted); break;
        case Page::Greeting:
            if (!q.active) script(Script::Welcome);
            else if (q.Complete()) script(Script::CompletedGreeting);
            else script(Script::Greeting);
            break;
        case Page::Main:
            talk.format = 4;
            talk.text = q.Complete() ? "Sell fish\nLoach information\nLoach collection\nNext"
                                     : "Deliver loaches\nLoach information\nLoach collection\nNext";
            break;
        case Page::More:
            talk.format = 3;
            talk.text = "Go fishing\nGo back\nGoodbye";
            break;
        case Page::Offer: {
            const auto& t=talk.quote;
            if (t.kind==Kind::Sale) {
                if (t.rareCount) {
                    talk.text = std::to_string(t.rareCount) + " rare fish, 20 lb each\n" +
                                std::to_string(t.rareCount * ExceptionalFish::Price) + " Rupees for the rare fish";
                    if (t.count > t.rareCount)
                        talk.text += "\n" + std::to_string(t.count - t.rareCount) + " ordinary, " +
                                     std::to_string(t.ordinaryPounds) + " lb, " +
                                     std::to_string(5 * t.ordinaryPounds) + " Rupees";
                    talk.text += "\nTotal value " + std::to_string(t.full) + " Rupees";
                } else talk.text="Well, let's see what you've\ncaught! " + std::to_string(t.count) + " fish weighing\n" +
                          std::to_string(t.pounds) + (t.pounds==1 ? " pound" : " pounds") + " in all.\n" + Payment(t);
            } else {
                talk.text="Deliver " + std::to_string(t.count) + (t.count==1 ? " loach?" : " loaches?");
                if (t.awards) talk.text+="\n" + std::to_string(t.awards) +
                    (t.awards==1 ? " Huge Rupee" : " Huge Rupees") + " (" + std::to_string(t.full) + " Rupees)";
                if (t.delivered+t.count==5) talk.text+="\nYou'll earn a fifth bottle!";
            }
            break;
        }
        case Page::Confirm: {
            const auto& t=talk.quote;
            talk.format=2;
            talk.text=t.credit<t.full ? "Worth " + std::to_string(t.full) + " Rupees, but\n" + Limit(t)
                                      : t.full ? Payment(t)+"\nIs that all right?" : "Ready to deliver the last\nloach for your bottle?";
            talk.text+=t.kind==Kind::Sale ? "\nSell fish\nNo thanks" : "\nDeliver\nNo thanks";
            break;
        }
        case Page::Rare: {
            talk.lines=2;
            talk.text=line ? "A fish this special deserves\na name. What do you think\nwe should call it?"
                           : "Well, would you look at that!\nThat's a rare fish you've\ncaught there!\n100 Rupees in value.";
            break;
        }
        case Page::Name:
            talk.format=2;
            talk.text="Name this fish?\n\nGive it a name\nKeep " + OrdinaryFish::live.names[talk.specimen-1];
            break;
        case Page::Edit:
            talk.text="Name your fish";
            break;
        case Page::NameFail:
            talk.format=2;
            talk.text="Name wasn't saved.\n\nTry again\nKeep default";
            break;
        case Page::Care:
            talk.text="I'll take good care of\n"+OrdinaryFish::live.names[talk.specimen-1]+
                      "! Come back and\ncatch it anytime!";
            break;
        case Page::Declined:
            talk.text="Ok, you don't have to sell\nthe fish if you don't\nwant to...";
            break;
        case Page::Paid:
            talk.text="Much appreciated, kid!\nBring me any more fish\nyou catch.";
            break;
        case Page::NoFish: talk.text="You haven't got any fish\nfor me right now!"; break;
        case Page::Full: talk.text="Your wallet can't hold any\nmore. Keep your fish!"; break;
        case Page::PaymentFailed: talk.text="Couldn't finish the deal.\nYou've kept your bottles.\nLet's try again."; break;
        case Page::Buyer: break; // Rendered by the native exchange actor.
        case Page::Single: script(Script::Single); break;
        case Page::Batch: script(Script::Batch); break;
        case Page::Progress: {
            static const char* totals[] = {
                "", "You've brought me one loach\nalready, kid! Only four more\nto go!",
                "You've brought me two loaches\nalready, kid! Only three more\nto go!",
                "You've brought me three\nloaches already, kid! Only\ntwo more to go!",
                "You've brought me four loaches\nalready, kid! Just one more\nto go!"
            };
            talk.text = totals[q.Count()];
            break;
        }
        case Page::Finish: script(Script::Finish); break;
        case Page::Empty: script(Script::NoneHeld); break;
        case Page::Ordinary: script(Script::Ordinary); break;
        case Page::Collection: {
            talk.lines = 2;
            auto ids = NamedIds(q);
            talk.text.clear();
            // Native 75% glyph widths plus MESSAGE_SHIFT put every status at x + 60.
            constexpr int nameWidths[] = { 27, 24, 28, 31, 38 };
            for (int i = line ? 3 : 0; i < (line ? 5 : 3); ++i) {
                if (!talk.text.empty()) talk.text += '\n';
                talk.text += Names[i];
                talk.text += static_cast<char>(MESSAGE_SHIFT);
                talk.text += static_cast<char>(60 - nameWidths[i]);
                talk.text += q.delivered & State::Bit(ids[i]) ? "Collected" : "Missing";
            }
            if (line == 1) talk.text += "\nLoaches collected: " + std::to_string(q.Count()) + "/5";
            break;
        }
        case Page::Question: script(Script::Question); break;
        case Page::Info:
            talk.format = 4;
            talk.text = "Dawn loaches\nDusk loaches\nMidnight loach\nCatching loaches";
            break;
        case Page::Dawn: script(Script::Dawn); break;
        case Page::Dusk: script(Script::Dusk); break;
        case Page::Midnight: script(Script::Midnight); break;
        case Page::Catching: script(Script::Catching); break;
        case Page::Fish: script(Script::Fishing); break;
        case Page::Bye: script(Script::Bye); break;
        case Page::Failed: talk.text = "Hold on, kid! Let's try that\nagain."; break;
        case Page::Retry:
            talk.text = "Couldn't save, kid! Progress\nis in memory only. A retries.\nIf you leave, save before\nquitting!";
            break;
    }
    if (talk.format > 1) talk.play->msgCtx.choiceIndex = 0;
    Record(talk.text.substr(0, talk.text.find('\n')).c_str());
    if (talk.play->msgCtx.msgMode == MSGMODE_TEXT_START)
        Message_StartTextbox(talk.play, 0x7B90 + talk.format, talk.owner);
    else
        Message_ContinueTextbox(talk.play, 0x7B90 + talk.format);
    return 0;
}

extern "C" int Loach_WritePage(char* buffer, size_t capacity) {
    if (!talk.owner || talk.text.size() + 2 > capacity) {
        buffer[0] = MESSAGE_END;
        return 1;
    }
    int n = 0;
    for (char c : talk.text) buffer[n++] = c == '\n' ? MESSAGE_NEWLINE : c;
    buffer[n++] = talk.format == 1 ? MESSAGE_EVENT : talk.format == 2 ? MESSAGE_TWO_CHOICE :
                  talk.format == 3 ? MESSAGE_THREE_CHOICE : MESSAGE_FOUR_CHOICE;
    buffer[n++] = MESSAGE_END;
    return n;
}

extern "C" void Loach_EndTalk(Actor* owner) {
    if (reward.actor == owner) reward = {};
    if (talk.owner == owner) talk = {};
}

// The native hoist owns the camera. Borrow only the LH5 prose renderer, never the
// quest transaction controller or its Child-only recipient checks.
extern "C" int Loach_InspectCatch(PlayState* p, Actor* fish, int id, int start) {
    static constexpr const char* reactions[] = {
        "Well, look at that! You\ncaught Bessi! She's always\nbeen a slippery one.",
        "Hey, that's Maki! You've\ngotten pretty good at\ncatching him!",
        "That's Tetra, all right! You\ncan recognize that golden\nshade anywhere.",
        "Ha! You caught Kappa! He\nusually makes a fool out of\nfishermen.",
        "Well, I'll be! You caught\nChapun! That little ghost is\na rare sight, even around\nhere."
    };
    if (start) {
        if (talk.owner || !Bound()) return 1;
        if (id>=6 && id<=9) {
            const auto& fishState=OrdinaryFish::live;
            if (!OrdinaryFish::Active() || !(fishState.sold & ExceptionalFish::Bit(id-5)) ||
                !ExceptionalFish::ValidName(fishState.names[id-6])) return 1;
            talk={};
            talk.play=p; talk.owner=fish; talk.inspection=true; talk.format=1;
            talk.text="Oh, hey! That's "+fishState.names[id-6]+"!\n"+
                std::to_string(Fish_PondVisitorPounds(LINK_IS_CHILD))+" pounds! Looks like it's\ndoing just fine in here.";
            Message_StartTextbox(p,0x7B91,nullptr);
            return 0;
        }
        if (!State::Bit(id)) return 1;
        auto ids = NamedIds(live.state);
        for (int i = 0; i < 5; ++i) {
            if (ids[i] != id) continue;
            talk = {};
            talk.play = p;
            talk.owner = fish;
            talk.inspection = true;
            talk.format = 1;
            talk.text = reactions[i];
            Message_StartTextbox(p, 0x7B91, nullptr);
            return 0;
        }
        return 1;
    }
    if (!talk.inspection || talk.owner != fish || talk.play != p) return 1;
    if (!p->msgCtx.msgMode || p->msgCtx.msgMode == MSGMODE_TEXT_CLOSING || p->msgCtx.textId != 0x7B91) {
        Loach_EndTalk(fish);
        return 1;
    }
    // A fresh press after reveal prevents held skip from dismissing both pages.
    if (Message_GetState(&p->msgCtx) != TEXT_STATE_EVENT ||
        !(p->state.input[0].press.button & (BTN_A | BTN_B))) return 0;
    if (!talk.line) {
        Message_ShouldAdvance(p);
        talk.line = 1;
        talk.text = id>=6 ? "Let's put it back, shall we?" : "Let's put this one back in\nthe pond, shall we?";
        Message_ContinueTextbox(p, 0x7B91);
        return 0;
    }
    Sfx_PlaySfxCentered(NA_SE_SY_DECIDE);
    Message_CloseTextbox(p);
    Loach_EndTalk(fish);
    return 1;
}

extern "C" int Loach_StartTalk(PlayState* p, Actor* owner) {
    if (!Bound() || (!LINK_IS_CHILD && !live.state.Pending() && !Trading()) || live.writing || !live.state.Valid(Bottles(), ITEM_FISH)) return 0;
    // NPC talk can be accepted several frames before Player_SetupTalk opens the textbox.
    // No ticket exists until both links belong to the same, fully opened conversation.
    if (!Recipient(p, owner)) {
        if (GET_PLAYER(p) && GET_PLAYER(p)->talkActor == owner &&
            (GET_PLAYER(p)->actor.flags & ACTOR_FLAG_TALK) && !p->msgCtx.msgMode &&
            !p->transitionTrigger && !p->transitionMode) return 2;
        return 0;
    }
    talk = {};
    talk.play = p;
    talk.owner = owner;
    talk.ticket = live.Begin();
    Show(Page::Greeting);
    return 1;
}

static int Publish(Page next) {
    talk.resume = next;
    bool ok = false;
    try {
        ok = SaveManager::Instance->SaveHuntProgress(live.file);
    } catch (const std::exception&) {
        // The live commit stands. A retry may only publish it, never deliver twice.
    }
    Record(ok ? "FishermanSaved" : "FishermanSaveFailed");
    return Show(ok ? next : Page::Retry);
}

static int AcceptOrDeliver(bool activate) {
    unsigned mask = 0;
    bool ordinary = false;
    for (int i = 0; i < 4; ++i) {
        if (talk.ticket.expected[i]) mask |= 1u << i;
        else if (Bottles()[i] == ITEM_FISH) ordinary = true;
    }
    if (!activate && !mask) return Show(ordinary ? Page::Ordinary : Page::Empty);
    if (!activate) {
        if (!SnapshotOffer(talk.play,Kind::Delivery,talk.quote) || talk.quote.mask!=mask)
            return Show(Page::PaymentFailed);
        return Show(Page::Offer);
    }
    if (!FishermanTransaction(talk.play, talk.owner, talk.ticket, mask, activate)) return Show(Page::Failed);
    talk.ticket = live.Begin();
    return Publish(Page::Accepted);
}

static int NextRare() {
    if (!talk.remaining) return Show(Page::Main);
    for(unsigned id:talk.quote.rare) {
        if (!(talk.remaining & ExceptionalFish::Bit(id))) continue;
        talk.remaining &= ~ExceptionalFish::Bit(id);
        talk.specimen=id;
        talk.entry={};
        talk.key=0; talk.direction=talk.repeat=0; talk.invalid=false;
        talk.revision=OrdinaryFish::live.revision;
        return Show(Page::Rare);
    }
    return Show(Page::Main);
}
static int SaveName() {
    auto& fish=OrdinaryFish::live;
    if (!talk.entry.used) return Show(Page::Care);
    if (!talk.entry.Acceptable()) { talk.invalid=true; return Show(Page::Edit); }
    auto& name=fish.names[talk.specimen-1];
    auto before=name;
    name=talk.entry.Value();
    ++fish.revision;
    bool ok=false;
    try { ok=SaveManager::Instance->SaveHuntProgress(live.file); } catch (const std::exception&) {}
    if (fish.lifetime!=talk.quote.lifetime) { Loach_EndTalk(talk.owner); return -1; }
    if (!ok) name=before;
    talk.revision=fish.revision;
    return Show(ok?Page::Care:Page::NameFail);
}
// Read-only view for the native message renderer. No File Select state is borrowed.
extern "C" int Fish_NameGrid(PlayState* play, char* preview, int* selected, int* invalid) {
    if (talk.play!=play || !talk.owner || talk.page!=Page::Edit || play->msgCtx.textId!=0x7B91 ||
        Message_GetState(&play->msgCtx)!=TEXT_STATE_EVENT) return 0;
    for (unsigned i=0;i<talk.entry.used;++i) preview[i]=talk.entry.buffer[i];
    preview[talk.entry.used]=0;
    *selected=talk.key;
    *invalid=talk.invalid;
    return 1;
}
static int EditName(PlayState* p) {
    const auto& input=p->state.input[0];
    const auto buttons=input.press.button;
    const auto arrows=CVarGetInteger(CVAR_SETTING("DpadInText"),0) ? input.cur.button : 0;
    int dir=input.rel.stick_y>=30 || (arrows&BTN_DUP) ? -13 :
            input.rel.stick_y<=-30 || (arrows&BTN_DDOWN) ? 13 :
            input.rel.stick_x>=30 || (arrows&BTN_DRIGHT) ? 1 :
            input.rel.stick_x<=-30 || (arrows&BTN_DLEFT) ? -1 : 0;
    if (buttons&BTN_B) {
        Sfx_PlaySfxCentered(NA_SE_SY_CANCEL);
        if (!talk.entry.used) return Show(Page::Care);
        talk.entry.Backspace(); talk.invalid=false;
    } else if (buttons&BTN_START) {
        talk.key=66;
        Sfx_PlaySfxCentered(NA_SE_SY_CURSOR);
    } else if (buttons&BTN_A) {
        if (talk.key==66) {
            Sfx_PlaySfxCentered(NA_SE_SY_DECIDE);
            return SaveName();
        }
        if (talk.key==65) {
            talk.entry.Backspace(); talk.invalid=false;
            Sfx_PlaySfxCentered(NA_SE_SY_CANCEL);
        } else if (talk.entry.Type(talk.key)) {
            talk.invalid=false;
            Sfx_PlaySfxCentered(NA_SE_SY_DECIDE);
            if (talk.entry.used==8) talk.key=66;
        } else Sfx_PlaySfxCentered(NA_SE_SY_ERROR);
    } else if (dir && (dir!=talk.direction || --talk.repeat<=0)) {
        talk.repeat=dir==talk.direction?4:11;
        int row=talk.key/13, col=talk.key%13;
        if (dir==1 || dir==-1) {
            if (row==5) talk.key=65+(talk.key==65);
            else talk.key=row*13+(col+dir+13)%13;
        } else {
            int next=(row+(dir>0?1:5))%6;
            if (row==5) col=talk.key==65?9:12;
            talk.key=next==5 ? (col<10?65:66) : next*13+col;
        }
        if (talk.key==62) talk.key=dir==-1?61:63;
        Sfx_PlaySfxCentered(NA_SE_SY_CURSOR);
    }
    talk.direction=dir;
    return 0;
}
// -1 closes, 0 retains ownership, 1 hands the original text and fee flow back to Fishing.
extern "C" int Loach_UpdateTalk(PlayState* p, Actor* owner) {
    auto& msg = p->msgCtx;
    auto close = [&]() {
        if (msg.talkActor == owner && Loach_Message(msg.textId) && msg.msgMode &&
            msg.msgMode != MSGMODE_TEXT_CLOSING) Message_CloseTextbox(p);
        Loach_EndTalk(owner);
        return -1;
    };
    if (p != talk.play || talk.owner != owner || !Recipient(p, owner) ||
        Loach_Message(msg.textId) != talk.format || !live.Owns(talk.ticket) ||
        !live.state.Valid(Bottles(), ITEM_FISH)) return close();
    const auto& pad = p->state.input[0];
    const auto buttons = pad.press.button;
    const Page page = talk.page;
    if (page>=Page::Rare && (!Trading() || !OrdinaryFish::Active() ||
        talk.quote.lifetime!=OrdinaryFish::live.lifetime || talk.revision!=OrdinaryFish::live.revision ||
        !(OrdinaryFish::live.sold & ExceptionalFish::Bit(talk.specimen)))) return close();
    const auto state = Message_GetState(&msg);
    if (!(pad.cur.button & BTN_B) || (buttons & BTN_B)) talk.revealingWithB = false;

    // While text is drawing, Message_Update owns B, including the owner's SkipText setting.
    // A reveal press cannot also dismiss the finished page or back out of a menu.
    if (state != (talk.format == 1 ? TEXT_STATE_EVENT : TEXT_STATE_CHOICE)) {
        if (buttons & BTN_B) talk.revealingWithB = true;
        return 0;
    }
    if (page==Page::Edit) return EditName(p);
    if (talk.fishingOnRelease) {
        if (pad.cur.button & BTN_B) return 0;
        Loach_EndTalk(owner);
        return 1;
    }
    if (state == TEXT_STATE_CHOICE) {
        if (buttons & BTN_B) {
            Sfx_PlaySfxCentered(NA_SE_SY_CANCEL);
            if (page==Page::Name || page==Page::Edit || page==Page::NameFail) return Show(Page::Care);
            if (page == Page::Confirm && talk.quote.kind == Kind::Sale) return Show(Page::Declined);
            return page == Page::Info || page == Page::More || page == Page::Confirm ? Show(Page::Main) : close();
        }
        if (msg.choiceIndex >= talk.format) return close();
        if (!(buttons & BTN_A)) return 0;
    } else if (page == Page::Declined) {
        // The cancellation press may accelerate the reply, but cannot dismiss it.
        if (!(buttons & (BTN_A | BTN_B))) return 0;
    } else if (page == Page::Retry) {
        // Never turn a held skip into a disk retry. Only a fresh A publishes again.
        if (buttons & BTN_B) {
            Sfx_PlaySfxCentered(NA_SE_SY_CANCEL);
            return close();
        }
        if (!(buttons & BTN_A)) return 0;
    } else if (!(buttons & BTN_A) && (talk.revealingWithB || !Message_ShouldAdvanceSilent(p))) {
        return 0;
    }
    if (state == TEXT_STATE_CHOICE || page == Page::Retry || !Loach_Continues(msg.textId))
        Sfx_PlaySfxCentered(NA_SE_SY_DECIDE);
    else
        Message_ShouldAdvance(p); // Native pass cue after the reveal and ownership guards.
    if (pad.cur.button & BTN_B) talk.revealingWithB = true;
    if (talk.line + 1 < talk.lines) return Show(page, talk.line + 1);
    int choice = msg.choiceIndex;
    switch (page) {
        case Page::Entry: return Show(choice == 0 ? Page::Intro : choice == 1 ? Page::Fish : Page::Bye);
        case Page::Intro: return Show(Page::Accept);
        case Page::Accept: return choice ? close() : AcceptOrDeliver(true);
        case Page::Greeting:
            if (live.state.Pending()) return Show(Page::Finish);
            return Show(live.state.active ? Page::Main : Page::Entry);
        case Page::Finish: {
            if (!live.state.Pending()) return close();
            const auto ticket = talk.ticket;
            close();
            reward = {p, owner, ticket};
            return 2;
        }
        case Page::Main:
            if (Trading() && choice==0) {
                if (!SnapshotOffer(p,Kind::Sale,talk.quote)) return Show(Page::PaymentFailed);
                return Show(!talk.quote.count ? Page::NoFish : !talk.quote.credit ? Page::Full : Page::Offer);
            }
            switch (choice) {
                case 0: return AcceptOrDeliver(false);
                case 1: return Show(Page::Question);
                case 2: return Show(Page::Collection);
                default: return Show(Page::More);
            }
        case Page::Rare: return Show(Page::Name);
        case Page::Name: return Show(choice?Page::Care:Page::Edit);
        case Page::NameFail: return choice?Show(Page::Care):SaveName();
        case Page::Care: return NextRare();
        case Page::Offer: return Show(Page::Confirm);
        case Page::Confirm:
            if (choice) return Show(talk.quote.kind == Kind::Sale ? Page::Declined : Page::Main);
            if (!ApplyOffer(p,owner,talk.quote,talk.ticket)) return Show(Page::PaymentFailed);
            talk.ticket=live.Begin();
            if (talk.quote.kind==Kind::Sale) {
                talk.remaining=talk.quote.rareMask;
                return talk.remaining ? NextRare() : Show(Page::Paid);
            }
            if (talk.quote.awards) Audio_PlayFanfare(NA_BGM_ITEM_GET | 0x900);
            return Show(talk.quote.count>1 ? Page::Batch : Page::Single);
        case Page::More: return Show(choice == 0 ? Page::Fish : choice == 1 ? Page::Main : Page::Bye);
        case Page::Single: case Page::Batch:
            return Show(live.state.Complete() ? Page::Finish : Page::Progress);
        case Page::Question: return Show(Page::Info);
        case Page::Info: {
            constexpr Page topics[] = { Page::Dawn, Page::Dusk, Page::Midnight, Page::Catching };
            return Show(topics[choice]);
        }
        case Page::Dawn: case Page::Dusk: case Page::Midnight: case Page::Catching:
            return Show(Page::Info);
        case Page::Fish:
            if (pad.cur.button & BTN_B) {
                talk.fishingOnRelease = true;
                return 0;
            }
            Loach_EndTalk(owner);
            return 1;
        case Page::Retry: return Publish(talk.resume);
        case Page::Failed: case Page::Bye: case Page::Accepted: return close();
        default: return Show(Page::Main);
    }
}
