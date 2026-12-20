#include "Gregforce.h"
#include "soh/Enhancements/audio/GregforceFanfare.h"
#include "soh/ActorDB.h"
#include "soh/frame_interpolation.h"
#include "assets/soh_assets.h"
#include "soh/ResourceManagerHelpers.h"
#include <cmath>
#include <cstring>
#include "message_data_fmt.h"

// Existing player idle reset (z_player.c), used only to cancel Greg's not-yet-open Talk.
extern "C" s32 AudioOcarina_SongsDisabled(void);
extern "C" void func_80853080(Player* player, PlayState* play);

namespace {
constexpr u16 kSilenceText = 0x7FED;
constexpr u16 kIntroFirst = 0x7A00;
constexpr u16 kIntroLast = 0x7A11;
constexpr u16 kHintIntroLast = 0x7F63;
constexpr u16 kRestoreMenu = 0x7A65;
constexpr u16 kRestoreNo = 0x7A51;
constexpr u16 kRitualFirst = 0x7A46;
constexpr u16 kRitualPreparation = 0x7A4A;
constexpr u16 kFirstIncantation = 0x7A4B;
constexpr u16 kSecondIncantation = 0x7A4C;
constexpr u16 kRitualSuccess = 0x7A4D;
constexpr u16 kRitualLast = 0x7A50;
constexpr int kPresentationFrames = 20;
constexpr int kJoinFrames = 44;
constexpr int kRevealFrames = 24;
constexpr float kRitualModelScale = 0.016f;
constexpr const char* kCompletedRelic = "__OTR__custom/mo_gregforce_gold/object_triforce_completed/gTriforcePieceCompletedDL";
constexpr const char* kRitualFragments[] = { "__OTR__custom/mo_gregforce_gold/object_triforce_piece_0/gTriforcePiece0DL",
    "__OTR__custom/mo_gregforce_gold/object_triforce_piece_1/gTriforcePiece1DL",
    "__OTR__custom/mo_gregforce_gold/object_triforce_piece_2/gTriforcePiece2DL" };

struct Restoration {
    s16 camera = CAM_ID_NONE;
    int file = -1;
    int pageFrames = 0;
    int revealFrames = 0;
    int spinFrames = 0;
    bool revealed = false;
    bool completed = false;
    Vec3f at = {};
    Vec3f eye = {};
    Vec3f relic = {};
    s16 cameraUid = 0;
};
Restoration sRitual;
int sEndingFile = -1;
constexpr u16 kSealingCutscene = 0xFFF2;
constexpr char kSealingResource[] =
    "__OTR__scenes/shared/kenjyanoma_scene/kenjyanoma_sceneSet_0037D0CutsceneData_001690";
constexpr u16 kInvertedTimeReaction = 0x7A63;
constexpr u16 kLastReaction = 0x7A64;
constexpr u16 kFirstReaction = 0x7A55;
constexpr u16 kHintResponses[] = { 0x7A14, 0x7A19, 0x7A1D, 0x7A25, 0x7A21, 0x7A29, 0x7A2D };
constexpr u16 kCountResponses[] = { 0x7A31, 0x7A34, 0x7A37 };
constexpr u16 kCollectionResponses[] = { 0, 0x7B00, 0x7B01, 0x7B02, 0x7B03, 0x7B04, 0x7B05, 0x7B06 };
// Native song order: six warp songs, then Saria through Storms.
constexpr u16 kSongResponses[] = { 0x7A5D, 0x7A5E, 0x7A5F, 0x7A60, 0x7A61, 0x7A62, 0x7A58, 0x7A59, 0x7A56, 0x7A5B, 0x7A55, 0x7A5C };
u16 sPendingReaction = 0;
u16 sReactionText = 0;
constexpr u16 kGreeting = 0x7FEF;
u16 sTalkText = 0;
u8 sTalkAcknowledgment = 0;
u8 sSummonedFragmentMask = 0;
bool sSummonConfirmed = false;
bool sOpeningTalk = false;
bool sNormalClose = false;
int sActorId = -1; // Registered once; no actor pointer survives a scene.
bool sSummoned = false;
bool sCenterValid = false;
Vec3f sCenter = {};
Vec3f sTrigger = {};
Vec3f sOffset = {};
u8 sNotes[6] = {};
u8 sNoteCount = 0;
int sSilenceDelay = 0;
// Give the recognition chime a short lead while the shards are already visible.
constexpr int kFanfareFrame = 6;
constexpr int kMergeFrame = 46;
constexpr int kFlashFrames = 10;
int sSummonFrame = -1;
constexpr const char* kSummoningShards[] = {
    "__OTR__objects/object_gregforce_fragments/forest/gTriforcePiece0DL",
    "__OTR__objects/object_gregforce_fragments/fire/gTriforcePiece1DL",
    "__OTR__objects/object_gregforce_fragments/water/gTriforcePiece2DL",
};

bool CorrectFountain(PlayState* play) {
    return Gregforce_IsActive() && Gregforce_IsSharedFountain(play);
}

bool FairyVisible(PlayState* play) {
    for (Actor* a = play->actorCtx.actorLists[ACTORCAT_PROP].head; a; a = a->next) {
        // The idle Fairy has a null draw callback. Mere presence is not activation.
        if (a->id == ACTOR_BG_DY_YOSEIZO && a->update && a->draw) return true;
    }
    return false;
}

bool CanExist(PlayState* play) {
    return CorrectFountain(play) && sSummoned && sCenterValid && !FairyVisible(play);
}

bool CanAnimateSummon(PlayState* play) {
    Player* player = GET_PLAYER(play);
    return CorrectFountain(play) && sCenterValid && !FairyVisible(play) && !Flags_GetSwitch(play, 0x38) && player &&
           !(player->stateFlags1 & PLAYER_STATE1_DEAD) && play->csCtx.state == CS_STATE_IDLE &&
           play->transitionTrigger == TRANS_TRIGGER_OFF && play->transitionMode == TRANS_MODE_OFF;
}

void StartSummoning() {
    sSummonConfirmed = false;
    sSummonedFragmentMask = 0;
    for (const char* shard : kSummoningShards) {
        if (!ResourceMgr_LoadGfxByName(shard)) {
            // Keep the native Greg interaction available if an optional visual fails to load.
            sSummoned = true;
            return;
        }
    }
    sSummonFrame = 0;
}

Actor* LiveNpc(PlayState* play) {
    if (!play || sActorId < 0) return nullptr;
    Actor* actor = Actor_Find(&play->actorCtx, sActorId, ACTORCAT_NPC);
    return actor && actor->update ? actor : nullptr;
}

bool Interactable(PlayState* play, Actor* actor) {
    if (!actor || !CanExist(play) || sSummonFrame >= 0 || play->transitionTrigger != TRANS_TRIGGER_OFF ||
        play->transitionMode != TRANS_MODE_OFF || play->csCtx.state != 0) return false;
    Player* player = GET_PLAYER(play);
    if (!player || (player->stateFlags1 & PLAYER_STATE1_DEAD)) return false;
    float dx = player->actor.world.pos.x - actor->world.pos.x;
    float dz = player->actor.world.pos.z - actor->world.pos.z;
    return dx * dx + dz * dz <= 160.0f * 160.0f &&
           std::fabs(player->actor.world.pos.y - actor->world.pos.y) <= 160.0f;
}

struct GregDialoguePage {
    u16 id;
    const char* text;
    u16 nextId;
    u16 returnId;
};

constexpr GregDialoguePage kMenuPages[] = {
#include "GregforceFinalDialogue.inc"
    { kRestoreMenu, "Would you like to restore the Triforce?\n\nYes\nNo", 0, 0 },
    { 0x7FEE, "The Triforce fragments\nTell me a story\nNevermind", 0, 0 },
    { 0x7F20, "Where should I look?\nHow many are left again?\nWhat happens when I find them all?\nBack", 0, 0 },
    { 0x7F21, "Who are you Greg?\nTell me about ancient Hyrule\nHave any strange tales?\nBack", 0, 0 },
    // Greg story pages: numbered script entries, with overflow continuation when needed.
    { 0x7C00, "Who am I? Why, I'm Greg of course!\nGreg the... hmm.", 0x7C01, 0x7F21 },
    { 0x7C01, "Now there's a peculiar question. I\ncould have sworn I had a title\nonce. A rather important one,\ntoo...", 0x7C02, 0x7F21 },
    { 0x7C02, "I've wandered Hyrule for as long\nas I can remember. I've seen the\nrise and fall of ancient\ncivilizations!", 0x7C03, 0x7F21 },
    { 0x7C03, "I've met kings, sages, and heroes\nbeyond counting! Why, I've even\nmisplaced entire centuries!", 0x7C04, 0x7F21 },
    { 0x7C04, "But enough about me, my boy! The\npast is a most unpleasant place to\nget lost in, and I've spent quite\nenough time there already...", 0x0000, 0x7F21 },
    { 0x7C05, "A curious thing happened when you\nrecovered that fragment, my boy.", 0x7C06, 0x7F21 },
    { 0x7C06, "I remembered something! Something\nI haven't thought about in\ncenturies!", 0x7C07, 0x7F21 },
    { 0x7C07, "There was a great temple, you see.\nAnd seven figures gathered around\na magnificent chamber.", 0x7C08, 0x7F21 },
    { 0x7C08, "I was among them! Wearing a rather\nsplendid robe, if memory serves. A\nSage! Yes, I believe I was once a\nSage!", 0x7C09, 0x7F21 },
    { 0x7C09, "Although what became of my robes,\nI haven't the faintest idea.", 0x7C0A, 0x7F21 },
    { 0x7C0A, "Such a shame. They were terribly\nflattering...", 0x0000, 0x7F21 },
    { 0x7C0B, "Ah! More memories have returned! I\nremember a woman... a Gerudo\nwitch.", 0x7C0C, 0x7F21 },
    { 0x7C0C, "An obnoxious creature with a wicked\ntemper and a most unfortunate\ncomplexion. We quarreled over\nsomething terribly important.", 0x7C0E, 0x7F21 },
    { 0x7C0E, "The Sacred Realm, perhaps? Or was\nit a stolen teapot? Whatever it\nwas, she was furious!", 0x7C0F, 0x7F21 },
    { 0x7C0F, "She raised her staff, muttered\nsome ghastly incantation, and\nbefore I could utter a word, there\nwas a flash of green light.", 0x7C10, 0x7F21 },
    { 0x7C10, "And the next thing I knew, I\nwas... a rupee! A GREEN RUPEE!\nImagine that, my boy!", 0x7C11, 0x7F21 },
    { 0x7C11, "Centuries of wisdom and magical\nknowledge, reduced to the value of\na single rupee!", 0x0000, 0x7F21 },
    { 0x7C12, "It's all coming back to me now, my\nboy! I was a Sage, entrusted with\nguarding the secrets of the Sacred\nRealm!", 0x7C13, 0x7F21 },
    { 0x7C13, "That Gerudo witch cursed me,\ntrapping my spirit within this\nridiculous little green body!", 0x7C14, 0x7F21 },
    { 0x7C14, "And there I've remained, watching\nkingdoms rise and fall! But\nperhaps the curse wasn't entirely\nsuccessful.", 0x7C15, 0x7F21 },
    { 0x7C15, "I retained my knowledge of the\nTriforce, and even now, I can feel\nits power stirring within those\nfragments!", 0x7C16, 0x7F21 },
    { 0x7C16, "Remarkable, isn't it? A forgotten\nSage, a courageous young hero, and\nthree pieces of a shattered relic!", 0x7C17, 0x7F21 },
    { 0x7C17, "Why, I believe we may yet make\nhistory together...", 0x0000, 0x7F21 },
    { 0x7C18, "I remember when they first began\nbuilding that magnificent Temple\nof Time.", 0x7C19, 0x7F21 },
    { 0x7C19, "I offered the architects a few\nsuggestions, naturally. Taller\nwindows, wider corridors, perhaps\na lovely fountain at the entrance.", 0x7C1B, 0x7F21 },
    { 0x7C1B, "But did they listen? Of course\nnot! Artists are such stubborn\ncreatures! Funny thing, though...", 0x7C1C, 0x7F21 },
    { 0x7C1C, "I seem to recall another chamber\nbeneath the temple.", 0x7C1D, 0x7F21 },
    { 0x7C1D, "Somewhere the architects weren't\npermitted to enter. What was it\nthey called that place...?", 0x7C1E, 0x7F21 },
    { 0x7C1E, "Blast it, gone again! Oh well.\nWhatever secrets that building\nholds are best left hidden, I\nsuppose...", 0x0000, 0x7F21 },
    { 0x7C1F, "I remember one of the first\nHyrulean kings. I served as his\nadvisor, actually.", 0x7C20, 0x7F21 },
    { 0x7C20, "A most prestigious position. One\nday, I warned his majesty that a\nterrible disaster was approaching!", 0x7C21, 0x7F21 },
    { 0x7C21, "A calamity that would shake the\nvery foundations of Hyrule Castle!\nBut did he heed my warning? Of\ncourse not!", 0x7C22, 0x7F21 },
    { 0x7C22, "Three days later, the castle was\nin absolute chaos!", 0x7C23, 0x7F21 },
    { 0x7C23, "Guards shouting, servants fleeing,\nwater pouring through the corridors!\nWhy, even the royal throne was\nfloating down the grand staircase!", 0x7C25, 0x7F21 },
    { 0x7C25, "Naturally, his majesty summoned\nme. 'Greg!' he cried. 'How could\nyou not have foreseen such a\ncatastrophe?'", 0x7C26, 0x7F21 },
    { 0x7C26, "I said, 'Your Majesty, I've been telling\nyou to repair those dreadful pipes for\nyears!'", 0x0000, 0x7F21 },
    { 0x7C27, "I remember attending the first Council\nof Sages in Hyrule. A most\ndistinguished gathering.", 0x7C28, 0x7F21 },
    { 0x7C28, "Seven of the wisest and most\npowerful elders were there. Terribly\nserious fellows. Couldn't tell a decent\njoke to save their lives!", 0x7C2A, 0x7F21 },
    { 0x7C2A, "They were discussing the fate of\nHyrule, the balance of the\nTriforce, that sort of thing. But\nsomething always bothered me...", 0x7C2B, 0x7F21 },
    { 0x7C2B, "Seven Sages, you see... yet there were\neight chairs! Now who could that\neighth chair have belonged to?", 0x7C2C, 0x7F21 },
    { 0x7C2C, "A forgotten Sage perhaps? Someone\nentrusted with a duty so important\nthat even history itself has forgotten\nhis name!", 0x7C2D, 0x7F21 },
    { 0x7C2D, "Strange... I can almost picture\nhim. A magnificent robe, a rather\nhandsome face, and a voice of\nextraordinary wisdom.", 0x7C2E, 0x7F21 },
    { 0x7C2E, "Why, I believe he even had a\nmustache remarkably similar to my\nown! Good heavens... could it be?", 0x7C2F, 0x7F21 },
    { 0x7C2F, "Could that mysterious eighth Sage\nhave been... ME?! Oh! No, no, that\ncan't be right!", 0x0000, 0x7F21 },
    { 0x7C30, "GOOD HEAVENS! My boy, I've\nremembered!", 0x7C31, 0x7F21 },
    { 0x7C31, "That mysterious eighth chair at\nthe Council of Sages! The answer\nhas been staring me in the face\nall along!", 0x7C32, 0x7F21 },
    { 0x7C32, "The eighth chair belonged to none\nother than...", 0x7C33, 0x7F21 },
    { 0x7C33, "THE GREAT FAIRY! Of course!", 0x7C34, 0x7F21 },
    { 0x7C34, "She was a magnificent creature,\nblessed with ancient wisdom and\npowers beyond mortal\ncomprehension.", 0x7C35, 0x7F21 },
    { 0x7C35, "Naturally, we invited her to join\nthe council. We even commissioned\na special chair!", 0x7C36, 0x7F21 },
    { 0x7C36, "An enormous thing, covered in\ngold, with cushions of the finest\nsilk. But there was one rather\nunfortunate difficulty.", 0x7C37, 0x7F21 },
    { 0x7C37, "You see, she never actually\nattended a meeting. Well, not in\nthe traditional sense...", 0x7C38, 0x7F21 },
    { 0x7C38, "We'd summon her and she'd appear in\na tremendous flash of light, offer\nunsolicited advice, then laugh and\nvanish before we could begin!", 0x7C39, 0x7F21 },
    { 0x7C39, "Eventually, we gave up inviting\nher. Rather embarrassing, really.", 0x7C3A, 0x7F21 },
    { 0x7C3A, "Though I must confess, the\nmeetings were considerably dull\nafterward...", 0x0000, 0x7F21 },
    { 0x7C3B, "Strange tales? Why, I've heard\nmore than I can count!", 0x7C3C, 0x7F21 },
    { 0x7C3C, "Though one in particular comes to\nmind. Have I ever told you about\nthe man who married a Cucco?", 0x7C3D, 0x7F21 },
    { 0x7C3D, "It happened in Kakariko Village,\nmany years ago. A lonely fellow\nbecame convinced", 0x7C3E, 0x7F21 },
    { 0x7C3E, "that his favorite Cucco was\nactually a beautiful princess\nunder an enchantment!", 0x7C3F, 0x7F21 },
    { 0x7C3F, "He consulted witches, scholars,\nand even a traveling fortune\nteller.", 0x7C40, 0x7F21 },
    { 0x7C40, "All agreed that the creature was\nan ordinary Cucco, but the poor\nfellow simply wouldn't hear of it.", 0x7C41, 0x7F21 },
    { 0x7C41, "Eventually, he announced their\nengagement! Half the village\ngathered to witness the ceremony.", 0x7C42, 0x7F21 },
    { 0x7C42, "Well, the moment the priest asked\nwhether anyone objected, the Cucco\nlet out a tremendous squawk!", 0x7C43, 0x7F21 },
    { 0x7C43, "And suddenly, every Cucco in the\nvillage descended upon the\ngathering!", 0x7C44, 0x7F21 },
    { 0x7C44, "Feathers everywhere! Guests\nfleeing! The priest climbed onto\nthe roof!", 0x7C45, 0x7F21 },
    { 0x7C45, "Why, the groom was chased halfway\nto Death Mountain! Naturally, the\nwedding was canceled.", 0x7C46, 0x7F21 },
    { 0x7C46, "The poor fellow was heartbroken.\nThough I understand he went on to\nmarry a rather lovely Rito girl.", 0x7C47, 0x7F21 },
    { 0x7C47, "Beautiful ceremony, I'm told...", 0x0000, 0x7F21 },
    { 0x7C48, "Have I ever told you about the\nfellow who attempted to sell the\nmoon? No? Oh, it's a marvelous\ntale, my boy!", 0x7C49, 0x7F21 },
    { 0x7C49, "A traveling salesman arrived in\nHyrule claiming he'd acquired\nownership of the moon through an\nancient royal decree!", 0x7C4A, 0x7F21 },
    { 0x7C4A, "Always smiling, that fellow. Never\ndid trust a man who smiled quite\nso much!", 0x7C4B, 0x7F21 },
    { 0x7C4B, "Naturally, the townspeople were\nskeptical. But he assured them", 0x7C4C, 0x7F21 },
    { 0x7C4C, "that the moon was an excellent\ninvestment, particularly for\nanyone interested in nighttime\nproperty.", 0x7C4D, 0x7F21 },
    { 0x7C4D, "Before long, several wealthy\nmerchants had purchased individual\nportions of it.", 0x7C4E, 0x7F21 },
    { 0x7C4E, "Everything was going splendidly\nuntil someone asked how the new\nowners were supposed to visit\ntheir properties.", 0x7C4F, 0x7F21 },
    { 0x7C4F, "The salesman merely smiled and\nexplained that transportation was\nnot included in the purchase\nprice.", 0x7C50, 0x7F21 },
    { 0x7C50, "Ha! You should have seen the\ncommotion! The merchants demanded\nrefunds,", 0x7C51, 0x7F21 },
    { 0x7C51, "the guards were summoned, and the\nsalesman vanished without a trace!", 0x7C52, 0x7F21 },
    { 0x7C52, "Strangest part of the whole\naffair? I later heard a most\ndisturbing rumor that the moon had\nonce attempted to visit him!", 0x7C53, 0x7F21 },
    { 0x7C53, "Ridiculous, of course. Moons don't\nsimply fall out of the sky. At\nleast, not in any respectable\nkingdom...", 0x0000, 0x7F21 },
    { 0x7C6B, "Have I ever told you about the\ngreat stone goddess of the desert?\nNo? A magnificent monument!", 0x7C6C, 0x7F21 },
    { 0x7C6C, "Why, scholars have argued over her\nidentity for generations. Some\nclaim she represents an ancient\ngoddess of wisdom.", 0x7C6D, 0x7F21 },
    { 0x7C6D, "Others insist she was a mighty\nGerudo queen, worshipped by her\npeople long before Hyrule was\nfounded.", 0x7C6E, 0x7F21 },
    { 0x7C6E, "But I happen to know the truth.\nYou see, my boy, I was there when\nthe blasted thing was\ncommissioned!", 0x7C6F, 0x7F21 },
    { 0x7C6F, "Many centuries ago, a rather\nambitious sculptor fell hopelessly\nin love with the most beautiful\nwoman in the Gerudo tribe.", 0x7C70, 0x7F21 },
    { 0x7C70, "A magnificent creature, with\nflowing hair, piercing eyes, and a\ntemper that could frighten a\nDodongo!", 0x7C71, 0x7F21 },
    { 0x7C71, "Unfortunately, she wanted\nabsolutely nothing to do with him.\nTurned down his flowers,", 0x7C72, 0x7F21 },
    { 0x7C72, "refused his invitations, and once\nthreatened to throw him into the\ndesert without his trousers! But\nthe fellow was determined.", 0x7C73, 0x7F21 },
    { 0x7C73, "He declared that he would create a\nmonument so magnificent that she\nwould have no choice but to accept\nhis proposal.", 0x7C74, 0x7F21 },
    { 0x7C74, "And so he began his work. For\nseven long years, he carved an\nenormous likeness of his beloved\ninto the mountainside.", 0x7C75, 0x7F21 },
    { 0x7C75, "A statue so grand that travelers\ncould see it from miles away.", 0x7C76, 0x7F21 },
    { 0x7C76, "When the masterpiece was finally\ncompleted, he summoned the entire\ntribe to witness his declaration\nof love.", 0x7C77, 0x7F21 },
    { 0x7C77, "There she stood, beneath that\nmagnificent stone face, as the\nsculptor fell to one knee and\nasked for her hand in marriage.", 0x7C78, 0x7F21 },
    { 0x7C78, "She gazed up at the statue,\nstudied it for a moment, and asked\nhim a single question...", 0x7C79, 0x7F21 },
    { 0x7C79, "'Is that supposed to be my nose!?'\nHa! You should have seen his face!", 0x7C7A, 0x7F21 },
    { 0x7C7A, "Apparently, the poor fellow had\nmade her nose considerably larger\nthan it actually was!", 0x7C7B, 0x7F21 },
    { 0x7C7B, "She was absolutely furious! Chased\nhim halfway across the desert,\nthreatening to feed him to the\nLeevers!", 0x7C7C, 0x7F21 },
    { 0x7C7C, "Why, I don't believe the fellow\never returned!", 0x7C7D, 0x7F21 },
    { 0x7C7D, "Naturally, the Gerudo were left\nwith an enormous statue and\nabsolutely no idea what to do with\nit.", 0x7C7E, 0x7F21 },
    { 0x7C7E, "So they decided to declare it a\nsacred monument! Sacrilegious, if\nyou ask me...", 0x0000, 0x7F21 },
    { 0x7F3F, "Who am I? Why, I'm Greg, of\ncourse! Greg the... hmm. Now\nthere's a peculiar question. I\ncould have sworn I had a", 0x7F40, 0x7F21 },
    { 0x7F40, "title once. A rather important\none, too! I've wandered Hyrule for\nas long as I can remember,\nstudying ancient", 0x7F41, 0x7F21 },
    { 0x7F41, "civilizations, collecting stories,\nand occasionally misplacing entire\ncenturies! I've known kings,\nsages, and", 0x7F42, 0x7F21 },
    { 0x7F42, "heroes beyond counting! Though I\nmust confess, they all begin to\nlook rather similar after the\nfirst few hundred", 0x7F43, 0x7F21 },
    { 0x7F43, "years. But enough about me, my boy!\nThe past is a dreadful place to get\nlost in, and I've spent quite enough\ntime there already!", 0x0000, 0x7F21 },
    { 0x7F45, "I remember when they first began\nbuilding that magnificent Temple\nof Time! I offered the architects\na few", 0x7F46, 0x7F21 },
    { 0x7F46, "suggestions, naturally. Taller\nwindows, wider corridors, perhaps\na lovely fountain in the entrance\nhall! But did", 0x7F47, 0x7F21 },
    { 0x7F47, "they listen? Of course not!\nArtists are such stubborn\ncreatures! Funny thing, though...\nI seem to recall another", 0x7F48, 0x7F21 },
    { 0x7F48, "chamber beneath the temple.\nSomewhere the architects weren't\npermitted to enter. What was it\nthey called that", 0x7F49, 0x7F21 },
    { 0x7F49, "place...? Blast it, gone again! Oh\nwell. Whatever secrets that\nbuilding holds are best remain\nhidden I suppose...", 0x0000, 0x7F21 },
    { 0x7F4A, "Strange tales? Why, I've heard\nmore than I can count! Though one\nin particular comes to mind. Have\nI ever told you", 0x7F4B, 0x7F21 },
    { 0x7F4B, "about the man who married a Cucco?\nIt happened in Kakariko Village,\nmany years ago. A lonely fellow\nbecame convinced", 0x7F4C, 0x7F21 },
    { 0x7F4C, "that his favorite Cucco was\nactually a beautiful princess\nunder an enchantment! He consulted\nwitches, scholars, and even", 0x7F4D, 0x7F21 },
    { 0x7F4D, "a traveling fortune teller. All\nagreed that the creature was an\nordinary Cucco, but the poor\nfellow simply wouldn't hear", 0x7F4E, 0x7F21 },
    { 0x7F4E, "of it. Eventually, he announced\ntheir engagement! Invitations were\nsent, flowers arranged, and half\nthe village", 0x7F4F, 0x7F21 },
    { 0x7F4F, "gathered to witness the ceremony.\nWell, the moment the priest asked\nwhether anyone objected, the Cucco\nlet out a", 0x7F50, 0x7F21 },
    { 0x7F50, "tremendous squawk! And suddenly,\nevery Cucco in the village\ndescended upon the gathering!\nFeathers everywhere! Guests", 0x7F51, 0x7F21 },
    { 0x7F51, "fleeing! The priest climbed onto\nthe roof! Why, the groom was\nchased halfway to Death Mountain!\nNaturally, the", 0x7F52, 0x7F21 },
    { 0x7F52, "wedding was canceled. The poor\nfellow was heartbroken. Though I\nunderstand he went on to marry a\nrather lovely Rito", 0x7F53, 0x7F21 },
    { 0x7F53, "girl. Beautiful ceremony, I'm\ntold...", 0x0000, 0x7F21 },
    { 0x7F54, "Farewell, young hero. May the\nthreads of time be kind to you.", 0x0000, 0x0000 },
    { 0x7F30, "Ah yes, a most excellent question. Let\nme see if I can recall...\n\n(Greg enters a trance-like state)", 0x7F60, 0x0 },
    { 0x7F60, "One in the forest... one in the fire...\none in the water...\n\n(Greg awakens from his trance)", 0x7F61, 0x0 },
    { 0x7F61, "Oh, good heavens! Where was I?\nRight, the fragments!", 0x7F62, 0x0000 },
    { 0x7F62, "Well, I do hope that was helpful, my\nboy. Now then, what else would you\nlike to know?", 0x7F63, 0x0000 },
    { 0x7F63, "What's that? Forest? Fire? Water?\nAh, now I remember!", 0x0000, 0x0000 },
    { 0x7F39, "Splendid question, my boy! Once you've\nrecovered all three fragments, bring\nthem to me and I'll reunite the Triforce\nof Courage!", 0x7F6A, 0x7F20 },
    { 0x7F6A, "Once restored, we can call upon the\nSages and seal that dreadful\nGanondorf away without ever setting\nfoot inside his castle!", 0x7F6B, 0x7F20 },
    { 0x7F6B, "Of course, I've never actually\nattempted anything of the sort. But I\nassure you, I'm reasonably certain the\ntheory is sound.", 0x7F6C, 0x7F20 },
    { 0x7F6C, "Now then, what else would you like to\nknow?", 0x0, 0x7F20 },
};

const GregDialoguePage* FindPage(u16 id) {
    for (const auto& page : kMenuPages) {
        if (page.id == id) return &page;
    }
    return nullptr;
}

int FragmentCount() {
    const u8 flags = gSaveContext.ship.gregFragmentFlags;
    return !!(flags & 1) + !!(flags & 2) + !!(flags & 4);
}

u8 FragmentMask() {
    return gSaveContext.ship.gregFragmentFlags & 7;
}

u8 PendingCollectionMask() {
    const u8 mask = sSummonedFragmentMask & FragmentMask();
    return (mask & ~gSaveContext.ship.gregAcknowledgedFragments) ? mask : 0;
}

u16 StartingTalkText() {
    if (!gSaveContext.ship.gregIntroductionCompleted) return kIntroFirst;
    const u8 mask = PendingCollectionMask();
    return mask ? kCollectionResponses[mask] : kGreeting;
}

u16 sAuthorizedMenuPage = 0;

void ClearTalk() {
    sAuthorizedMenuPage = 0;
    sTalkText = 0;
    sTalkAcknowledgment = 0;
    sOpeningTalk = sNormalClose = false;
}

bool OwnsTalk(PlayState* play) {
    Actor* actor = LiveNpc(play);
    if (!sTalkText || !Interactable(play, actor)) return false;
    Player* player = GET_PLAYER(play);
    // Player_Action_Talk releases TALKING and talkActor at countdown 1, before
    // Message_Update finishes it. Keep only the already-armed closing ownership.
    const bool releasedClose = sNormalClose && play->msgCtx.msgMode == MSGMODE_TEXT_CLOSING &&
        play->msgCtx.stateTimer <= 1 && !(player->actor.flags & ACTOR_FLAG_TALK) && !player->talkActor;
    return ((player->talkActor == actor && (player->stateFlags1 & PLAYER_STATE1_TALKING)) || releasedClose) &&
        (sOpeningTalk || play->msgCtx.talkActor == actor);
}

void EndRestoration(PlayState* play) {
    if (sRitual.camera == CAM_ID_NONE) return;
    Camera* camera = Play_GetCamera(play, sRitual.camera);
    if (!camera || camera->uid == sRitual.cameraUid) {
        if (Play_GetActiveCamId(play) == sRitual.camera) {
            Play_ChangeCameraStatus(play, CAM_ID_MAIN, CAM_STAT_ACTIVE);
        }
        if (camera) Play_ClearCamera(play, sRitual.camera);
    }
    const bool completed = sRitual.completed;
    sRitual = {};
    sRitual.completed = completed;
}

bool StartRestoration(PlayState* play) {
    if (!Gregforce_IsActive() || sRitual.camera != CAM_ID_NONE || sRitual.completed || sEndingFile >= 0 ||
        !OwnsTalk(play) || !gSaveContext.ship.gregFragmentsUnlocked || FragmentMask() != 7 ||
        sPendingReaction || sReactionText || Play_GetActiveCamId(play) != CAM_ID_MAIN) return false;

    for (const char* fragment : kRitualFragments) {
        if (!ResourceMgr_LoadGfxByName(fragment)) return false;
    }
    if (!ResourceMgr_LoadGfxByName(kCompletedRelic)) return false;

    const float dx = (sCenter.x - sTrigger.x) / 120.0f;
    const float dz = (sCenter.z - sTrigger.z) / 120.0f;
    Player* player = GET_PLAYER(play);
    Vec3f floorProbe = sTrigger;
    floorProbe.y += 60.0f;
    CollisionPoly* floorPoly;
    s32 bgId;
    const float floor = BgCheck_EntityRaycastFloor4(&play->colCtx, &floorPoly, &bgId, &player->actor, &floorProbe);
    if (std::fabs(floor - sTrigger.y) > 50.0f) return false;

    const s16 camera = Play_CreateSubCamera(play);
    if (camera < CAM_ID_SUB_FIRST) return false;
    sRitual = {};
    sRitual.camera = camera;
    sRitual.cameraUid = Play_GetCamera(play, camera)->uid;
    sRitual.file = gSaveContext.fileNum;
    Camera* main = Play_GetCamera(play, CAM_ID_MAIN);
    sRitual.at = main->at;
    sRitual.eye = main->eye;
    if (Play_CameraSetAtEye(play, camera, &sRitual.at, &sRitual.eye) != 3) {
        EndRestoration(play);
        return false;
    }
    Play_CameraSetFov(play, camera, main->fov);
    Play_ChangeCameraStatus(play, CAM_ID_MAIN, CAM_STAT_WAIT);
    Play_ChangeCameraStatus(play, camera, CAM_STAT_ACTIVE);

    // The existing Talk action already owns movement, attacks and ocarina input.
    player->actor.world.pos = { sTrigger.x, floor, sTrigger.z };
    player->actor.prevPos = player->actor.world.pos;
    player->actor.shape.rot.y = player->actor.world.rot.y = Math_Atan2S(dx, dz);
    player->actor.speedXZ = 0.0f;
    player->actor.velocity = {};
    sRitual.relic = { sCenter.x + dz * 44.0f - dx * 20.0f, sCenter.y + 75.0f,
                     sCenter.z - dx * 44.0f - dz * 20.0f };
    return true;
}

void UpdateRestoration(PlayState* play) {
    if (sRitual.camera == CAM_ID_NONE) return;
    Camera* camera = Play_GetCamera(play, sRitual.camera);
    if (!camera || camera->uid != sRitual.cameraUid || !OwnsTalk(play) || sRitual.file != gSaveContext.fileNum || FragmentMask() != 7 ||
        play->msgCtx.textId != sTalkText || play->msgCtx.msgMode == MSGMODE_NONE ||
        Play_GetActiveCamId(play) != sRitual.camera) {
        Actor* actor = LiveNpc(play);
        if (actor && play->msgCtx.talkActor == actor) Message_CloseTextbox(play);
        EndRestoration(play);
        return;
    }

    ++sRitual.pageFrames;
    if (sTalkText >= kFirstIncantation) ++sRitual.spinFrames;
    if (sTalkText == kSecondIncantation && sRitual.pageFrames == kJoinFrames) {
        sRitual.revealed = true;
        Sfx_PlaySfxCentered(NA_SE_EV_TRIFORCE_FLASH);
    }
    if (sRitual.revealed) ++sRitual.revealFrames;

    const float dx = (sCenter.x - sTrigger.x) / 120.0f;
    const float dz = (sCenter.z - sTrigger.z) / 120.0f;
    const bool presentation = sTalkText >= kRitualPreparation;
    const float distance = presentation ? 156.0f : 185.0f;
    const float side = presentation ? 30.0f : 79.0f;
    const float height = presentation ? 58.0f : 57.0f;
    const Vec3f at = { sCenter.x + dz * 15.0f - dx * 20.0f, sCenter.y + height,
                       sCenter.z - dx * 15.0f - dz * 20.0f };
    const Vec3f eye = { at.x - dx * distance - dz * side, sTrigger.y + 86.0f,
                        at.z - dz * distance + dx * side };
    auto approach = [](Vec3f& value, const Vec3f& target) {
        value.x += (target.x - value.x) * 0.065f;
        value.y += (target.y - value.y) * 0.065f;
        value.z += (target.z - value.z) * 0.065f;
    };
    approach(sRitual.at, at);
    approach(sRitual.eye, eye);
    Play_CameraSetAtEye(play, sRitual.camera, &sRitual.at, &sRitual.eye);
    const float fov = presentation ? 60.0f : 68.0f;
    Play_CameraSetFov(play, sRitual.camera, camera->fov + (fov - camera->fov) * 0.065f);
}

void CancelTalk(Actor* actor, PlayState* play) {
    EndRestoration(play);
    ClearTalk();
    // Compare live engine references; never retain an actor across frames/scenes.
    if (play->msgCtx.talkActor == actor) {
        Message_CloseTextbox(play);
        play->msgCtx.talkActor = nullptr;
    }
    Player* player = GET_PLAYER(play);
    if (player && player->talkActor == actor) {
        if ((player->stateFlags1 & PLAYER_STATE1_TALKING) && play->msgCtx.msgMode == MSGMODE_NONE &&
            play->msgCtx.msgLength == 0 && !(player->stateFlags1 & PLAYER_STATE1_DEAD)) {
            // Cancel the pending put-away callback before it can open a textbox for a dying actor.
            func_80853080(player, play);
            player->actor.flags &= ~ACTOR_FLAG_TALK;
            player->actor.textId = 0;
        }
        // Player_Action_Talk dereferences talkActor until its closing-frame exit.
        // Give it the live player actor while the forced close unwinds, never a dying Greg.
        player->talkActor = (player->stateFlags1 & PLAYER_STATE1_TALKING) ? &player->actor : nullptr;
    }
    actor->flags &= ~ACTOR_FLAG_TALK;
}

void CaptureCenter(PlayState* play) {
    if (sCenterValid) return;
    Player* player = GET_PLAYER(play);
    if (!player) return;
    for (Actor* a = play->actorCtx.actorLists[ACTORCAT_PROP].head; a; a = a->next) {
        if (a->id != ACTOR_EN_OKARINA_TAG || a->room != play->roomCtx.curRoom.num || ((a->params >> 10) & 0x3F) != 7 || (a->params & 0x3F) != 0x38)
            continue;
        sTrigger = a->world.pos;
        float dx = sTrigger.x - player->actor.world.pos.x;
        float dz = sTrigger.z - player->actor.world.pos.z;
        float distance = std::sqrt(dx * dx + dz * dz);
        sOffset.x = distance > 20.0f ? dx * 120.0f / distance : Math_SinS(player->actor.shape.rot.y) * 120.0f;
        sOffset.z = distance > 20.0f ? dz * 120.0f / distance : Math_CosS(player->actor.shape.rot.y) * 120.0f;
        sCenter = sTrigger;
        sCenter.x += sOffset.x;
        sCenter.z += sOffset.z;
        sCenterValid = true;
        return;
    }
}

void NpcUpdate(Actor* actor, PlayState* play) {
    if (!CanExist(play)) {
        CancelTalk(actor, play);
        Actor_Kill(actor);
        return;
    }
    Player* player = GET_PLAYER(play);
    if (!player) return;
    s16 target = Math_Atan2S(player->actor.world.pos.x - sCenter.x, player->actor.world.pos.z - sCenter.z);
    s16 difference = (s16)(target - actor->shape.rot.y);
    s16 step = difference / 8;
    if (step > 0x300) step = 0x300;
    if (step < -0x300) step = -0x300;
    if (!step && difference) step = difference > 0 ? 1 : -1;
    actor->shape.rot.y += step;
    actor->focus.pos = actor->world.pos;
    actor->focus.pos.y += 70.0f;
    if (sTalkText && (!OwnsTalk(play) || play->msgCtx.msgMode == MSGMODE_NONE ||
                     play->msgCtx.textId != sTalkText)) CancelTalk(actor, play);
    if (!sTalkText && player->talkActor == actor && (player->stateFlags1 & PLAYER_STATE1_TALKING) &&
        play->msgCtx.msgMode == MSGMODE_NONE && !Interactable(play, actor)) CancelTalk(actor, play);
    actor->textId = StartingTalkText();
    if (Actor_ProcessTalkRequest(actor, play)) return;
    if (!sRitual.completed && !sTalkText && !sPendingReaction && !sReactionText &&
        play->msgCtx.msgMode == MSGMODE_NONE && Interactable(play, actor) &&
        !Player_InCsMode(play)) Actor_OfferTalk(actor, play, 160.0f);
}

} // namespace

static void DrawRestoration(PlayState* play) {
    if (sRitual.camera == CAM_ID_NONE || sTalkText < kFirstIncantation) return;
    GraphicsContext* gfxCtx = play->state.gfxCtx;
    float spread = 1.0f;
    if (sTalkText >= kSecondIncantation) {
        const float t = static_cast<float>(sRitual.pageFrames) / kJoinFrames;
        spread = t < 1.0f ? 1.0f - t * t * (3.0f - 2.0f * t) : 0.0f;
    }
    const float yaw = sRitual.revealed ? sRitual.revealFrames * 0.025f : sRitual.spinFrames * 0.037f;
    const float sine = std::sin(yaw);
    const float cosine = std::cos(yaw);
    OPEN_DISPS(gfxCtx);
    Gfx_SetupDL_25Xlu(gfxCtx);
    Matrix_Push();
    const int count = sRitual.revealed ? 1 : 3;
    for (int i = 0; i < count; ++i) {
        const float phase = i * 2.0943951f + 1.5707963f;
        const float offset = sRitual.revealed ? 0.0f : spread * 22.0f;
        const float x = std::cos(phase) * offset;
        Matrix_Translate(sRitual.relic.x + x * cosine, sRitual.relic.y + std::sin(phase) * offset * 0.58f,
                         sRitual.relic.z - x * sine, MTXMODE_NEW);
        Matrix_RotateY(yaw + i * spread * 0.40f, MTXMODE_APPLY);
        Matrix_Scale(kRitualModelScale, kRitualModelScale, kRitualModelScale, MTXMODE_APPLY);
        gSPMatrix(POLY_XLU_DISP++, Matrix_NewMtx(gfxCtx, (char*)__FILE__, __LINE__), G_MTX_MODELVIEW | G_MTX_LOAD);
        const char* model = sRitual.revealed ? kCompletedRelic : kRitualFragments[i];
        gSPDisplayList(POLY_XLU_DISP++, reinterpret_cast<Gfx*>(const_cast<char*>(model)));
    }
    Matrix_Pop();
    CLOSE_DISPS(gfxCtx);
    if (sRitual.revealed && sRitual.revealFrames <= 14) {
        Environment_FillScreen(gfxCtx, 255, 221, 119, 255 * (14 - sRitual.revealFrames) / 14, FILL_SCREEN_XLU);
    }
}

void Gregforce_DrawSummoning(PlayState* play) {
    DrawRestoration(play);
    if (sSummonFrame < 0 || !CanAnimateSummon(play)) {
        return;
    }
    GraphicsContext* gfxCtx = play->state.gfxCtx;
    if (sSummonFrame >= kMergeFrame) {
        const int fade = sSummonFrame - kMergeFrame;
        Environment_FillScreen(gfxCtx, 255, 255, 255, 255 * (kFlashFrames - fade) / kFlashFrames, FILL_SCREEN_XLU);
        return;
    }

    const float t = static_cast<float>(sSummonFrame) / kMergeFrame;
    const float rise = t * t * (3.0f - 2.0f * t);
    const float converge = t < 0.55f ? 1.0f : (1.0f - t) / 0.45f;
    const float radius = 32.0f * converge;
    const float scale = 0.004f + 0.031f * rise;
    float surface = sCenter.y;
    WaterBox* pool;
    WaterBox_GetSurface1(play, &play->colCtx, sCenter.x, sCenter.z, &surface, &pool);
    const float startY = surface + 4.0f;
    const float height = startY + (sCenter.y + 70.0f - startY) * rise;
    OPEN_DISPS(gfxCtx);
    Gfx_SetupDL_25Xlu(gfxCtx);
    Matrix_Push();
    for (int i = 0; i < 3; i++) {
        const float phase = i * 2.0943951f;
        const float orbit = phase + rise * 12.566371f;
        Matrix_Translate(sCenter.x + radius * std::cos(orbit), height,
                         sCenter.z + radius * std::sin(orbit), MTXMODE_NEW);
        Matrix_RotateY(rise * 12.566371f + phase * converge, MTXMODE_APPLY);
        Matrix_Scale(scale, scale, scale, MTXMODE_APPLY);
        gSPMatrix(POLY_XLU_DISP++, Matrix_NewMtx(gfxCtx, (char*)__FILE__, __LINE__), G_MTX_MODELVIEW | G_MTX_LOAD);
        gSPDisplayList(POLY_XLU_DISP++, reinterpret_cast<Gfx*>(const_cast<char*>(kSummoningShards[i])));
    }
    Matrix_Pop();
    CLOSE_DISPS(gfxCtx);
}

// Render macros declare C engine functions at block scope; keep this callback
// at global namespace so those declarations inherit the correct C linkage.
static void NpcDraw(Actor* actor, PlayState* play) {
    if (!CanExist(play)) return;
    GraphicsContext* gfxCtx = play->state.gfxCtx;
    OPEN_DISPS(gfxCtx);
    Gfx_SetupDL_25Xlu(gfxCtx);
    Matrix_Push();
    Matrix_Translate(actor->world.pos.x, actor->world.pos.y + 70.0f +
                     Math_SinS((s16)(play->gameplayFrames * 650)) * 6.0f, actor->world.pos.z, MTXMODE_NEW);
    Matrix_RotateY(BINANG_TO_RAD((s16)-actor->shape.rot.y), MTXMODE_APPLY);
    Matrix_Scale(0.035f, 0.035f, 0.035f, MTXMODE_APPLY);
    gSPMatrix(POLY_XLU_DISP++, Matrix_NewMtx(gfxCtx, (char*)__FILE__, __LINE__), G_MTX_MODELVIEW | G_MTX_LOAD);
    gSPDisplayList(POLY_XLU_DISP++, (Gfx*)gGregforceNpcDL);
    Matrix_Pop();
    CLOSE_DISPS(gfxCtx);
}

namespace {
void NpcInit(Actor* actor, PlayState* play) {
    actor->flags |= ACTOR_FLAG_ATTENTION_ENABLED;
    actor->targetMode = 0;
    actor->focus.pos = actor->world.pos;
    actor->focus.pos.y += 70.0f;
    actor->textId = StartingTalkText();
    actor->shape.rot.y = Math_Atan2S(GET_PLAYER(play)->actor.world.pos.x - actor->world.pos.x,
                                   GET_PLAYER(play)->actor.world.pos.z - actor->world.pos.z);
}

void NpcDestroy(Actor* actor, PlayState* play) { CancelTalk(actor, play); }

void KillNpc(PlayState* play) {
    if (sActorId < 0) return;
    for (Actor* a = play->actorCtx.actorLists[ACTORCAT_NPC].head; a; a = a->next) {
        if (a->id == sActorId && a->update) {
            CancelTalk(a, play);
            Actor_Kill(a);
        }
    }
}

// Called only after Actor_Spawn (including its hooks), or after Actor_UpdateAll
// on a later pass for deferred initialization. Resolve afresh; never cache actors.
bool SummonSucceeded(PlayState* play) {
    if (play != gPlayState || !CanExist(play) ||
        !Flags_GetEventChkInf(EVENTCHKINF_PULLED_MASTER_SWORD_FROM_PEDESTAL) ||
        !play->state.running || play->state.destroy != Play_Destroy ||
        play->transitionTrigger != TRANS_TRIGGER_OFF || play->transitionMode != TRANS_MODE_OFF ||
        play->csCtx.state != 0) return false;
    Player* player = GET_PLAYER(play);
    if (!player || player->actor.init || !player->actor.update ||
        (player->stateFlags1 & PLAYER_STATE1_DEAD) || gSaveContext.health <= 0) return false;
    Actor* actor = LiveNpc(play); // Membership in this play's registered NPC list.
    return actor && actor->id == sActorId && actor->category == ACTORCAT_NPC &&
        actor->room == play->roomCtx.curRoom.num &&
        actor->home.pos.x == sCenter.x && actor->home.pos.y == sCenter.y && actor->home.pos.z == sCenter.z &&
        actor->init == nullptr && actor->update == NpcUpdate && actor->draw == NpcDraw &&
        actor->objBankIndex >= 0 && actor->objBankIndex < OBJECT_EXCHANGE_BANK_MAX &&
        Object_IsLoaded(&play->objectCtx, actor->objBankIndex);
}
} // namespace

extern "C" s32 Gregforce_IsSharedFountain(PlayState* play) {
    return play &&
           ((!LINK_IS_ADULT && play->sceneNum == SCENE_GREAT_FAIRYS_FOUNTAIN_SPELLS && play->curSpawn == 1) ||
            (LINK_IS_ADULT && play->sceneNum == SCENE_GREAT_FAIRYS_FOUNTAIN_MAGIC && play->curSpawn == 2));
}

extern "C" s32 Gregforce_BlocksFairy(PlayState* play) {
    if (!CorrectFountain(play) || FairyVisible(play)) return false;
    Actor* actor = LiveNpc(play);
    return actor && actor->init == nullptr && actor->room == play->roomCtx.curRoom.num;
}

extern "C" void Gregforce_ResetNotes(void) { sNoteCount = 0; }

extern "C" void Gregforce_BeginTalk(PlayState* play, u16 textId, Actor* actor) {
    ClearTalk(); // A new textbox start always invalidates previous ownership.
    Actor* live = LiveNpc(play);
    if (sRitual.completed || actor != live || !Interactable(play, live) || GET_PLAYER(play)->talkActor != live ||
        !(GET_PLAYER(play)->stateFlags1 & PLAYER_STATE1_TALKING) ||
        // The NPC may already have consumed its request while Link puts an item away.
        !(GET_PLAYER(play)->actor.flags & ACTOR_FLAG_TALK) || play->msgCtx.msgMode != MSGMODE_NONE) return;
    const u16 first = StartingTalkText();
    if (textId != first) return;
    sTalkText = first;
    if (first != kGreeting && first != kIntroFirst) sTalkAcknowledgment = PendingCollectionMask();
    // Message_StartTextbox assigns msgCtx.talkActor after Message_OpenText.
    sOpeningTalk = true;
}

extern "C" size_t Gregforce_WriteText(PlayState* play, u16 textId, char* buffer, size_t capacity) {
    if (textId >= kRitualFirst && textId <= kRitualLast &&
        (sRitual.camera == CAM_ID_NONE || (textId >= kRitualSuccess && !sRitual.revealed))) return 0;
    const auto* menuPage = FindPage(textId);
    const bool reaction = textId >= kFirstReaction && textId <= kLastReaction;
    if (reaction) {
        const auto* previous = FindPage(sReactionText);
        if (!sReactionText || !Interactable(play, LiveNpc(play)) ||
            (textId != sReactionText && (!previous || previous->nextId != textId ||
             play->msgCtx.msgMode != MSGMODE_TEXT_DONE || play->msgCtx.textId != sReactionText))) {
            return 0;
        }
    } else {
        if (!OwnsTalk(play)) { ClearTalk(); return 0; }
        if (textId != sTalkText && textId != sAuthorizedMenuPage &&
            !(play->msgCtx.msgMode == MSGMODE_TEXT_DONE && play->msgCtx.textboxEndType == TEXTBOX_ENDTYPE_HAS_NEXT &&
              ((sTalkText == kGreeting && textId == 0x7FEE) ||
               (FindPage(sTalkText) && FindPage(sTalkText)->nextId == textId)))) {
            ClearTalk();
            return 0;
        }
    }

    if (!menuPage && textId != kGreeting) { ClearTalk(); return 0; }
    const char* page = menuPage ? menuPage->text :
        "Ah, my courageous friend!\nWhat brings you to my humble\ncorner of eternity today?";
    const u16 next = menuPage ? menuPage->nextId : 0x7FEE;
    if (textId == 0x7FEE && FragmentMask() == 7) {
        page = "Restore the Triforce of Courage\nTell me a story\nNevermind";
    }
    const int choice = textId == 0x7FEE ? MESSAGE_THREE_CHOICE :
        (textId == 0x7F20 || textId == 0x7F21) ? MESSAGE_FOUR_CHOICE :
        textId == kRestoreMenu ? MESSAGE_TWO_CHOICE : 0;
    const size_t length = std::strlen(page);
    if (!buffer || length + (choice != 0) + (next ? 3 : 1) > capacity) { ClearTalk(); return 0; }
    for (size_t i = 0; i < length; ++i) buffer[i] = page[i] == '\n' ? MESSAGE_NEWLINE : page[i];
    size_t used = length;
    if (choice) buffer[used++] = static_cast<char>(choice);
    if (next) {
        buffer[used++] = MESSAGE_TEXTID;
        buffer[used++] = static_cast<char>(next >> 8);
        buffer[used++] = static_cast<char>(next & 0xFF);
    } else {
        buffer[used++] = MESSAGE_END;
    }
    if (reaction) {
        sReactionText = textId;
        return used;
    }
    sAuthorizedMenuPage = 0;
    sTalkText = textId;
    if (sRitual.camera != CAM_ID_NONE) {
        sRitual.pageFrames = 0;
        if (textId == kFirstIncantation)
            Sfx_PlaySfxCentered(NA_SE_EV_LIGHT_GATHER);
    }
    sOpeningTalk = false;
    sNormalClose = false;
    return used;
}

extern "C" s32 Gregforce_IsText(u16 id) {
    return (id >= kIntroFirst && id <= kIntroLast) || id == kGreeting || id == kSilenceText || FindPage(id);
}

// These END pages lead back to a menu or a dynamic hint under controller ownership.
extern "C" s32 Gregforce_HasReturn(PlayState* play, u16 id) {
    if (!id || id != sTalkText || !OwnsTalk(play)) return false;
    const auto* page = FindPage(id);
    return page && !page->nextId && (page->returnId || id == kHintIntroLast);
}

extern "C" s32 Gregforce_AdvanceMenu(PlayState* play) {
    if (!OwnsTalk(play) || play->msgCtx.textId != sTalkText || play->msgCtx.msgMode != MSGMODE_TEXT_DONE)
        return false;
    if (sRitual.camera != CAM_ID_NONE &&
        ((sTalkText == kFirstIncantation && sRitual.pageFrames < kPresentationFrames) ||
         (sTalkText == kSecondIncantation && sRitual.revealFrames < kRevealFrames))) return true;
    if (sTalkText == kRitualLast && !sRitual.completed && sRitual.camera != CAM_ID_NONE &&
        sRitual.file == gSaveContext.fileNum && gSaveContext.ship.gregFragmentsUnlocked &&
        FragmentMask() == 7 && sRitual.revealed && sRitual.revealFrames >= kRevealFrames) {
        if (sEndingFile < 0 && gSaveContext.gameMode == GAMEMODE_NORMAL &&
            gSaveContext.nextCutsceneIndex == 0xFFEF &&
            Play_GetActiveCamId(play) == sRitual.camera && ResourceMgr_LoadCSByName(kSealingResource)) {
            sEndingFile = gSaveContext.fileNum;
            sRitual.completed = true;
            // Enter at the stock post-battle handoff. The scene owns every subsequent destination.
            play->nextEntranceIndex = ENTR_CHAMBER_OF_THE_SAGES_0;
            gSaveContext.nextCutsceneIndex = kSealingCutscene;
            play->transitionType = TRANS_TYPE_FADE_WHITE;
            play->linkAgeOnLoad = LINK_AGE_CHILD;
            play->transitionTrigger = TRANS_TRIGGER_START;
        }
    }
    u16 destination = 0;
    const u8 index = play->msgCtx.choiceIndex;
    const bool choiceMenu = sTalkText == 0x7FEE || sTalkText == 0x7F20 ||
                            sTalkText == 0x7F21 || sTalkText == kRestoreMenu;
    const u16 pressed = play->state.input[0].press.button;
    if (choiceMenu && CHECK_BTN_ALL(pressed, BTN_B)) {
        if (sTalkText == 0x7FEE) {
            Sfx_PlaySfxCentered(NA_SE_SY_CANCEL);
            Message_CloseTextbox(play);
            return true;
        }
        destination = 0x7FEE;
    } else if (choiceMenu && !CHECK_BTN_ALL(pressed, BTN_A)) {
        // Held B and C-Up still advance ordinary text, but cannot choose an option.
        return true;
    } else switch (sTalkText) {
        case 0x7FEE: {
            const u16 choices[] = { FragmentMask() == 7 ? kRestoreMenu : u16{0x7F20}, 0x7F21, 0x7F54 };
            if (index < 3) destination = choices[index];
            break;
        }
        case 0x7F20: {
            const u8 mask = FragmentMask();
            if (mask == 7) {
                destination = 0x7FEE;
                break;
            }
            const u16 choices[] = {
                gSaveContext.ship.gregHintIntroSeen ? kHintResponses[mask] : u16{0x7F30},
                kCountResponses[FragmentCount()], 0x7F39, 0x7FEE,
            };
            if (index < 4) destination = choices[index];
            break;
        }
        case kHintIntroLast:
            destination = FragmentMask() == 7 ? u16{0x7FEE} : kHintResponses[FragmentMask()];
            break;
        case kRestoreMenu:
            if (FragmentMask() == 7 && index == 1) destination = kRestoreNo;
            else if (index == 0 && StartRestoration(play)) destination = kRitualFirst;
            else destination = 0x7FEE;
            break;
        case 0x7F21: {
            constexpr u16 storyStart[3][4] = {
                { 0x7C00, 0x7C05, 0x7C0B, 0x7C12 },
                { 0x7C18, 0x7C1F, 0x7C27, 0x7C30 },
                { 0x7C3B, 0x7C48, 0x7C54, 0x7C6B },
            };
            if (index < 3) destination = storyStart[index][FragmentCount()];
            else if (index == 3) destination = 0x7FEE;
            break;
        }
        default:
            if (const auto* page = FindPage(sTalkText); page && !page->nextId) {
                destination = page->returnId;
            }
            break;
    }
    if (!destination || !FindPage(destination)) return false;
    const bool finishedHintIntro = sTalkText == kHintIntroLast;
    const u8 acknowledgment = destination == 0x7FEE ? sTalkAcknowledgment : 0;
    if (choiceMenu)
        Sfx_PlaySfxCentered((pressed & BTN_B) ? NA_SE_SY_CANCEL : NA_SE_SY_DECIDE);
    else
        Message_ShouldAdvance(play);
    sAuthorizedMenuPage = destination;
    Message_ContinueTextbox(play, destination);
    if (sTalkText == destination) {
        if (finishedHintIntro) gSaveContext.ship.gregHintIntroSeen = 1;
        if (acknowledgment) {
            gSaveContext.ship.gregAcknowledgedFragments |= acknowledgment & FragmentMask();
            sTalkAcknowledgment = 0;
        }
    }
    return true;
}

// Forced closures, including a second close during the countdown, disarm completion.
extern "C" void Gregforce_ForcedClose(void) { sNormalClose = false; }

extern "C" void Gregforce_NormalClose(PlayState* play) {
    // Called only by the player's ordinary terminal-page advance, after CloseTextbox.
    sNormalClose = OwnsTalk(play) && sTalkText == kIntroLast &&
        play->msgCtx.textId == kIntroLast && play->msgCtx.msgMode == MSGMODE_TEXT_CLOSING &&
        play->msgCtx.stateTimer == 2;
}

extern "C" void Gregforce_FinishClose(PlayState* play) {
    // Commit once, at the end of that same close countdown, before the engine resets textId.
    if (sNormalClose && OwnsTalk(play) && sTalkText == kIntroLast &&
        play->msgCtx.textId == kIntroLast && play->msgCtx.msgMode == MSGMODE_TEXT_CLOSING &&
        play->msgCtx.stateTimer == 0) gSaveContext.ship.gregIntroductionCompleted = 1;
    EndRestoration(play);
    ClearTalk();
}

extern "C" s32 Gregforce_IsPromptMenu(u16 id) {
    return id == kRestoreMenu;
}

extern "C" s32 Gregforce_HasReactionTextbox(PlayState* play) {
    return Gregforce_IsActive() && sReactionText && play->msgCtx.textId == sReactionText &&
           play->msgCtx.msgMode != MSGMODE_NONE;
}

extern "C" s32 Gregforce_CanClaimSong(PlayState* play) {
    const s16 action = play->msgCtx.ocarinaAction;
    return (action == OCARINA_ACTION_FREE_PLAY || action == OCARINA_ACTION_CHECK_NOWARP ||
            action == OCARINA_ACTION_CHECK_LULLABY) &&
           Interactable(play, LiveNpc(play)) &&
           Flags_GetEventChkInf(EVENTCHKINF_PULLED_MASTER_SWORD_FROM_PEDESTAL) &&
           !sTalkText && !sPendingReaction && !sReactionText;
}

extern "C" s32 Gregforce_ClaimSongReaction(PlayState* play, u8 song) {
    if (song >= sizeof(kSongResponses) / sizeof(kSongResponses[0]) || !Gregforce_CanClaimSong(play))
        return false;
    sPendingReaction = kSongResponses[song];
    return true;
}

extern "C" s32 Gregforce_EndingOwnsSave(int fileNum) {
    return sEndingFile >= 0 && sEndingFile == fileNum;
}

extern "C" void Gregforce_ResetEnding(void) {
    sEndingFile = -1;
}

extern "C" void Gregforce_Reset(void) {
    sRitual = {};
    Audio_StopGregforceFanfare();
    ClearTalk();
    sPendingReaction = sReactionText = 0;
    sSummoned = sCenterValid = sSummonConfirmed = false;
    sSummonedFragmentMask = 0;
    sCenter = sTrigger = sOffset = {};
    sSilenceDelay = 0;
    sSummonFrame = -1;
    Gregforce_ResetNotes();
}

extern "C" void Gregforce_Update(PlayState* play) {
    UpdateRestoration(play);
    if (!CorrectFountain(play)) {
        KillNpc(play);
        Gregforce_Reset();
        return;
    }
    CaptureCenter(play);
    if (FairyVisible(play)) {
        Audio_StopGregforceFanfare();
        KillNpc(play);
        sSummoned = sSummonConfirmed = false;
        sSummonedFragmentMask = 0;
        if (sReactionText && play->msgCtx.textId == sReactionText && play->msgCtx.msgMode != MSGMODE_NONE) {
            Message_CloseTextbox(play);
        }
        sPendingReaction = sReactionText = 0;
        sSilenceDelay = 0;
        sSummonFrame = -1;
        Gregforce_ResetNotes();
        return;
    }
    const bool canReact = Interactable(play, LiveNpc(play));
    if (sReactionText) {
        if (!canReact && play->msgCtx.textId == sReactionText && play->msgCtx.msgMode != MSGMODE_NONE) {
            Message_CloseTextbox(play);
        }
        if (!canReact || play->msgCtx.msgMode == MSGMODE_NONE || sReactionText != play->msgCtx.textId) {
            sReactionText = 0;
        }
    }
    if (!canReact || play->msgCtx.ocarinaMode == OCARINA_MODE_02) sPendingReaction = 0;
    Player* player = GET_PLAYER(play);
    if (sPendingReaction && !sTalkText && !sReactionText && play->msgCtx.msgMode == MSGMODE_NONE &&
        !(player->stateFlags1 & PLAYER_STATE1_TALKING) &&
        !(player->stateFlags2 & PLAYER_STATE2_OCARINA_PLAYING) && !Player_InCsMode(play)) {
        sReactionText = sPendingReaction;
        sPendingReaction = 0;
        Message_StartTextbox(play, sReactionText, nullptr);
    }
    // An interrupted performance must not contribute notes to the next attempt.
    if (play->msgCtx.msgMode != MSGMODE_OCARINA_PLAYING || AudioOcarina_SongsDisabled()) Gregforce_ResetNotes();
    if (sSilenceDelay && play->msgCtx.msgMode != MSGMODE_NONE &&
        play->msgCtx.msgMode != MSGMODE_TEXT_CLOSING) sSilenceDelay = 0;
    if (sSilenceDelay && play->msgCtx.msgMode == MSGMODE_NONE && --sSilenceDelay == 0) {
        Sfx_PlaySfxCentered(NA_SE_SY_TRE_BOX_APPEAR);
        Message_StartTextbox(play, kSilenceText, nullptr);
    }
    if (sSummonFrame >= 0) {
        if (!CanAnimateSummon(play)) {
            Audio_StopGregforceFanfare();
            sSummonFrame = -1;
            sSummoned = false;
        } else {
            ++sSummonFrame;
            if (sSummonFrame == kFanfareFrame) {
                Audio_PlayGregforceFanfare();
            }
            if (sSummonFrame == kMergeFrame) {
                sSummoned = true;
                Sfx_PlaySfxCentered2(NA_SE_SY_WHITE_OUT_S);
            } else if (sSummonFrame >= kMergeFrame + kFlashFrames) {
                sSummonFrame = -1;
            }
        }
    }
    if (!CanExist(play)) {
        KillNpc(play);
        return;
    }
    if (sActorId < 0) {
        ActorDBInit entry{};
        entry.name = "Gregforce_Npc";
        entry.desc = "GREGFORCE Greg";
        entry.category = ACTORCAT_NPC;
        entry.flags = ACTOR_FLAG_UPDATE_CULLING_DISABLED | ACTOR_FLAG_DRAW_CULLING_DISABLED;
        entry.objectId = OBJECT_GAMEPLAY_KEEP;
        entry.init = NpcInit;
        entry.destroy = NpcDestroy;
        entry.update = NpcUpdate;
        entry.draw = NpcDraw;
        sActorId = ActorDB::Instance->AddEntry(entry).entry.id;
    }
    // Include a dying actor in this search; wait for removal before spawning again.
    if (!Actor_Find(&play->actorCtx, sActorId, ACTORCAT_NPC)) {
        if (!ResourceMgr_LoadGfxByName(gGregforceNpcDL)) {
            Audio_StopGregforceFanfare();
            sSummoned = false;
            return;
        }
        Actor_Spawn(&play->actorCtx, play, sActorId, sCenter.x, sCenter.y, sCenter.z, 0, 0, 0, 0);
    }
    // Only a completed summoning takes an ownership snapshot for this visit.
    if (sSummonFrame < 0 && !sSummonConfirmed && SummonSucceeded(play)) {
        sSummonConfirmed = true;
        sSummonedFragmentMask = FragmentMask();
        gSaveContext.ship.gregFragmentsUnlocked = 1;
    }
}

extern "C" s32 Gregforce_ConsumeNote(PlayState* play, u8 button) {
    if (!CorrectFountain(play) || sSummonFrame >= 0 || AudioOcarina_SongsDisabled() || FairyVisible(play) ||
        Flags_GetSwitch(play, 0x38) ||
        play->csCtx.state != CS_STATE_IDLE || play->transitionTrigger != TRANS_TRIGGER_OFF) {
        Gregforce_ResetNotes();
        return false;
    }
    s16 action = play->msgCtx.ocarinaAction;
    if (action != OCARINA_ACTION_FREE_PLAY && action != OCARINA_ACTION_CHECK_NOWARP &&
        action != OCARINA_ACTION_CHECK_LULLABY) {
        Gregforce_ResetNotes();
        return false;
    }
    CaptureCenter(play);
    Player* player = GET_PLAYER(play);
    if (!sCenterValid || !player) return false;
    float dx = player->actor.world.pos.x - sTrigger.x;
    float dz = player->actor.world.pos.z - sTrigger.z;
    float dy = player->actor.world.pos.y - sTrigger.y;
    // Use the captured trigger, not the offset model center, after tag removal.
    if (dx * dx + dz * dz >= 130.0f * 130.0f || std::fabs(dy) >= 80.0f) {
        Gregforce_ResetNotes();
        return false;
    }
    static const u8 expected[] = { OCARINA_BTN_C_DOWN, OCARINA_BTN_A, OCARINA_BTN_C_RIGHT,
                                  OCARINA_BTN_C_DOWN, OCARINA_BTN_A, OCARINA_BTN_C_RIGHT };
    if (sNoteCount == 6) {
        for (int i = 0; i < 5; ++i) sNotes[i] = sNotes[i + 1];
        sNoteCount = 5;
    }
    sNotes[sNoteCount++] = button;
    if (sNoteCount != 6) return false;
    for (int i = 0; i < 6; ++i) if (sNotes[i] != expected[i]) return false;
    Gregforce_ResetNotes();
    if (Flags_GetEventChkInf(EVENTCHKINF_PULLED_MASTER_SWORD_FROM_PEDESTAL)) {
        if (!sSummoned) StartSummoning();
        else if (Interactable(play, LiveNpc(play)) && !sTalkText && !sReactionText) {
            sPendingReaction = kInvertedTimeReaction;
        }
    } else {
        sSilenceDelay = 20;
    }
    AudioOcarina_SetInstrument(OCARINA_INSTRUMENT_OFF);
    // A newly started summon draws shard frame zero in this same gameplay update.
    if (Flags_GetEventChkInf(EVENTCHKINF_PULLED_MASTER_SWORD_FROM_PEDESTAL)) {
        Sfx_PlaySfxCentered(NA_SE_SY_CORRECT_CHIME);
    }
    play->msgCtx.ocarinaMode = OCARINA_MODE_04;
    Message_CloseTextbox(play);
    return true;
}
