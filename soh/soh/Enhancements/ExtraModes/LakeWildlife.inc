// Included inside LoachDiagnostic's private namespace. The pond contributes poses only.
namespace Lake {
struct Route {
    Habitat water;
    float depth;
};
template<int N>
#ifdef _MSC_VER
__declspec(noinline)
#endif
Route MakeRoute(const Point (&points)[N], Point left, Point right, int depth) {
    LH2::Water::Path ring(points,true);
    return {{ring,{0,N/2},{LH2::Water::Path({ring.At(0),left},false),LH2::Water::Path({ring.At(ring.arc[N/2]),right},false)},9,1.36f},
            static_cast<float>(depth)};
}
const Route routes[] = {
#include "LakeRoutes.inc"
};
static_assert(ARRAY_COUNT(routes)==63+15);
struct RegionalRoute {
    Route course;
    s16 surface;
};
#include "RegionalRoutes.inc"
#include "ExpansionRoutes.inc"

enum Level { Dry, Child, Restored, Lowered, FountainYoung, FountainGrown, RiverYoung, RiverGrown, ValleyYoung, ValleyGrown, FieldYoung, FieldGrown, Castle, Waterfall, Domain };
struct Region {
    const RegionalRoute *shore, *special, *deep;
    int banks, added;
    Color_RGB8 ordinary, specimen;
};
// The Child layouts already supply 15 Fountain and five Valley fish in native groups.
// Keep the Hunt encounter separate so taking it never changes the ambient slots.
const Region regions[] = {
    {fountainShore, pearlSpecial, fountainDeep, 6, 7, {184,220,247}, {255,253,244}},
    {fountainShore, pearlSpecial+1, fountainDeep, 10, 22, {184,220,247}, {255,253,244}},
    {riverShore, copperSpecial, riverDeep, 2, 5, {193,173,101}, {248,115,54}},
    {riverShore, copperSpecial+1, riverDeep, 2, 5, {193,173,101}, {248,115,54}},
    {valleyShore, onyxSpecial, valleyDeep, 2, 6, {174,143,120}, {34,37,44}},
    {valleyShore, onyxSpecial+1, valleyDeep, 4, 11, {174,143,120}, {34,37,44}},
    {fieldShore, goldSpecial, fieldDeep, 3, 6, {182,180,127}, {210,176,112}},
    {fieldShore, goldSpecial+1, fieldDeep, 3, 6, {182,180,127}, {210,176,112}},
    {castleShore, nullptr, castleDeep, 1, 4, {142,151,99}, {}},
    {fallsShore, copperSpecial, nullptr, 1, 2, {193,173,101}, {248,115,54}},
};
struct VisitState {
    Level level;
    PlayState* play;
    int file, count, wait, retry;
    Population slots[64];
};
VisitState visit{};
int type=-1;
bool Is(Actor* a) { return a && type>=0 && a->id==type && a->params>=0 && a->params<64; }
bool Giant(int i) { return i==57 && visit.level==Child; }
const Region* Regional() {
    return visit.level>=FountainYoung && visit.level<=Waterfall ? &regions[visit.level-FountainYoung] : nullptr;
}
#include "OnyxPatrol.inc"
#include "PearlPatrol.inc"
bool Migrant(int i) {
    return (visit.level==Child && i==63) || (visit.level==Domain && i==0);
}
bool Exceptional(int i) {
    return Migrant(i) || (Regional() && Regional()->special && i==Regional()->banks);
}
bool Onyx(int i) {
    return Migrant(i) || ((visit.level==ValleyYoung || visit.level==ValleyGrown) && Exceptional(i));
}
bool HomeHere() {
    using H=OnyxPatrol::Home;
    H here=visit.level==Child ? H::Lake : visit.level==Domain ? H::Domain : H::Valley;
    return OnyxPatrol::journey.young.home==here;
}
bool Shore(int i) { return i<(Regional()?Regional()->banks:visit.level==Lowered?7:30); }
const RegionalRoute& Territory(int i) {
    const auto& r=*Regional();
    // The upper falls fish takes copper's original entrance circuit in each era.
    if (i==4 && (visit.level==RiverYoung || visit.level==RiverGrown))
        return riverSpecial[visit.level==RiverGrown?1:0];
    if (Exceptional(i) && (visit.level==RiverYoung || visit.level==RiverGrown || visit.level==Waterfall)) {
        static const RegionalRoute upper={MakeRoute({{3500,-1520},{3310,-1515},{3310,-1485},{3500,-1480}},
            {3500,-1520},{3310,-1485},20),500};
        return upper;
    }
    if (i<r.banks) return r.shore[i];
    if (r.special && i==r.banks) return *r.special;
    return r.deep[i-r.banks-(r.special?1:0)];
}
const Route& Course(int i) {
    return Regional()?Territory(i).course:routes[(visit.level==Lowered?63:0)+i];
}
float Surface(int i=0) {
    return Regional()?Territory(i).surface:visit.level==Lowered?-1993.f:-1313.f;
}
Level State(PlayState* p) {
    if (!p || !IS_LOCAL_WORLD_SHUFFLE ||
        gSaveContext.gameMode!=0 || gSaveContext.fileNum>=3 || gSaveContext.sceneLayer>3 ||
        !p->colCtx.colHeader || !p->colCtx.colHeader->waterBoxes) return Dry;
    auto boxes=p->colCtx.colHeader->waterBoxes;
    int count=p->colCtx.colHeader->numWaterBoxes;
    int room=p->roomCtx.curRoom.num;
    // The submerged shortcut and main pool belong to Domain room 1.
    if (p->sceneNum==SCENE_ZORAS_DOMAIN) {
        return room==1 && LINK_IS_CHILD && count==4 && boxes[3].ySurface==0 &&
               OnyxPatrol::journey.young.home==OnyxPatrol::Home::Domain ? Domain : Dry;
    }
    if (room!=0 && !(p->sceneNum==SCENE_ZORAS_RIVER && room==1)) return Dry;
    switch (p->sceneNum) {
        case SCENE_HYRULE_FIELD:
            if (count!=6 || boxes[5].ySurface!=-315) return Dry;
            for (int i=0;i<5;i++) if (boxes[i].ySurface!=-60) return Dry;
            return LINK_IS_CHILD?FieldYoung:FieldGrown;
        case SCENE_HYRULE_CASTLE:
            return LINK_IS_CHILD && count==1 && boxes[0].ySurface==1510 ? Castle : Dry;
        case SCENE_ZORAS_FOUNTAIN:
            if (count!=3 || boxes[0].ySurface!=20 || boxes[1].ySurface!=20 || boxes[2].ySurface!=20) return Dry;
            return LINK_IS_CHILD?FountainYoung:FountainGrown;
        case SCENE_ZORAS_RIVER:
            if (count!=22 || boxes[0].ySurface!=500 || boxes[1].ySurface!=300 ||
                boxes[7].ySurface!=60 || boxes[8].ySurface!=60 || boxes[9].ySurface!=-60) return Dry;
            if (room==1) return boxes[19].ySurface==655 && boxes[20].ySurface==655 ? Waterfall : Dry;
            return LINK_IS_CHILD?RiverYoung:RiverGrown;
        case SCENE_GERUDO_VALLEY:
            if (count!=4 || boxes[0].ySurface!=-2200 || boxes[1].ySurface!=-2800 ||
                boxes[2].ySurface!=-3200 || boxes[3].ySurface!=-166) return Dry;
            return LINK_IS_CHILD?ValleyYoung:ValleyGrown;
        case SCENE_LAKE_HYLIA: break;
        default: return Dry;
    }
    if (count<4 || boxes[2].ySurface!=boxes[3].ySurface) return Dry;
    if (boxes[2].ySurface==-1313) return LINK_IS_CHILD?Child:Restored;
    return LINK_IS_ADULT && boxes[2].ySurface==-1993 ? Lowered : Dry;
}
unsigned Source(int i) {
    if (Migrant(i)) return 0;
    using H=OrdinaryFish::Habitat;
    H habitat;
    switch (visit.level) {
        case Child: case Restored: habitat=H::Full; break;
        case Lowered: habitat=H::Lowered; break;
        case FountainYoung: case FountainGrown: habitat=H::Fountain; break;
        case ValleyYoung: case ValleyGrown: habitat=H::Valley; break;
        case FieldYoung: case FieldGrown: habitat=H::Field; break;
        case RiverYoung: case RiverGrown: habitat=H::River; break;
        case Waterfall: habitat=H::Falls; break;
        case Castle: habitat=H::Castle; break;
        default: return 0;
    }
    return OrdinaryFish::Shore(habitat,i,LINK_IS_CHILD);
}
bool Current(Actor* a,PlayState* p) {
    return Is(a) && visit.play==p && visit.level!=Dry && visit.level==State(p) &&
           visit.file==gSaveContext.fileNum && visit.slots[a->params].live==reinterpret_cast<Fish*>(a) && a->update;
}
void Remove(Actor* a,PlayState* p) {
    auto f=reinterpret_cast<Fish*>(a);
    if (f->registered) ResourceMgr_UnregisterSkeleton(&f->skel);
    if (Is(a) && visit.slots[a->params].live==f) visit.slots[a->params].live=nullptr;
    ClearOffer(a,p);
}
#include "GiantSwim.inc"
#include "GoldPatrol.inc"
#include "RedPatrol.inc"
bool Gold(int i) {
    return (visit.level==FieldYoung || visit.level==FieldGrown) && Exceptional(i);
}
bool Offer(Actor* a,PlayState* p,Player* l);
#include "ExceptionalPatrol.inc"
void Start(Actor* a,PlayState* p) {
    int i=a->params;
    if (!Is(a) || (Exceptional(i) && !LINK_IS_CHILD) || (i>=visit.count && !Migrant(i)) || visit.slots[i].live || visit.slots[i].captured || State(p)!=visit.level) {
        Actor_Kill(a);
        return;
    }
    auto f=reinterpret_cast<Fish*>(a);
    visit.slots[i].live=f;
    f->rare=Onyx(i) ? ExceptionalFish::Onyx : ExceptionalFish::Source(p->sceneNum,Exceptional(i));
    f->binding=OrdinaryFish::live.lifetime;
    f->file=visit.file;
    f->previous=GET_PLAYER(p)->actor.world.pos;
    auto& swim=f->swim;
    swim.random=(i+1)*0x9e3779b9u ^ p->gameplayFrames;
    swim.Schedule(true);
    if (f->rare==ExceptionalFish::Pearl) {
        auto& trip=PearlPatrol::trip;
        auto aim=trip.Aim();
        a->world.pos=trip.pos;
        a->shape.rot.y=Math_Vec3f_Yaw(&a->world.pos,&aim);
        f->wave=swim.Sample()*6.28f;
    } else if (Onyx(i)) {
        auto& trip=OnyxPatrol::journey.young;
        auto aim=trip.Aim();
        a->world.pos=trip.pos;
        a->shape.rot.y=Math_Vec3f_Yaw(&a->world.pos,&aim);
        f->wave=swim.Sample()*6.28f;
    } else {
        swim.s=Course(i).water.ring.Length()*swim.Sample();
        swim.due=240+static_cast<int>(swim.Sample()*840);
        if (f->rare && LINK_IS_CHILD && !Gold(i) && f->rare!=ExceptionalFish::Red) {
            swim.s=fmodf(banks[f->rare-1].gate+Course(i).water.ring.Length()-420.f,Course(i).water.ring.Length());
            if (swim.s<0) swim.s+=Course(i).water.ring.Length();
            swim.due=0;
        }
        f->wave=swim.Sample()*6.28f;
        auto q=swim.Position(Course(i).water);
        a->world.pos={q.x,Surface(i)-Course(i).depth,q.z};
        if (f->rare==ExceptionalFish::Red) {
            auto& trip=RedPatrol::trip;
            auto aim=trip.Aim();
            a->world.pos=trip.pos;
            a->shape.rot.y=Math_Vec3f_Yaw(&a->world.pos,&aim);
        } else if (Gold(i)) {
            // Private visit entropy. No changes to the seed, wildlife or Pond streams.
            static uint32_t choice=static_cast<uint32_t>(std::chrono::steady_clock::now().time_since_epoch().count());
            choice=choice*1664525u+1013904223u;
            auto& trip=GoldPatrol::trip;
            trip={};
            trip.home=static_cast<int>(choice>>30);
            trip.Enter();
            swim.commitment=swim.quiet=0;
            auto start=trip.Position(),ahead=trip.Ahead();
            a->world.pos={start.x,trip.SurfaceY()-trip.Depth(LINK_IS_CHILD),start.z};
            Vec3f target={ahead.x,a->world.pos.y,ahead.z};
            a->shape.rot.y=Math_Vec3f_Yaw(&a->world.pos,&target);
        }
    }
    a->uncullZoneForward=(Giant(i) || Exceptional(i))?6500.f:2600.f;
    a->uncullZoneScale=Giant(i)?450.f:Exceptional(i)?300.f:70.f;
    a->uncullZoneDownward=a->uncullZoneScale;
    if (Giant(i)) {
        InitPose(f,p); // established 34-unit overworld loach, native 65e-6 and 1.1 aspect
        a->scale.x*=10; a->scale.y*=10; a->scale.z*=10;
        GiantSwim::Begin(f);
    } else {
        Actor_SetScale(a, f->rare ? ExceptionalFish::Roster[f->rare-1].Scale(false)
                                 : WildFishSize::Scale(LINK_IS_CHILD, Fish_NewWildWeight()));
        auto anim=(AnimationHeader*)gFishingFishAnim;
        SkelAnime_InitFlex(p,&f->skel,(FlexSkeletonHeader*)gFishingFishSkel,anim,f->joints,f->morph,16);
        f->registered=true;
        Animation_MorphToLoop(&f->skel,anim,0);
        SkelAnime_Update(&f->skel);
    }
}
// Lift the darkest texels before applying vertex lighting. Keep the original texture resources,
// including replacement textures. A custom display list with a different layout keeps its own material.
Gfx* PearlLimb(int limb) {
    static const char* const names[]={
        nullptr,dgFishingFishDL_0010A0,nullptr,nullptr,nullptr,dgFishingFishDL_000940,dgFishingFishDL_0009E8,
        dgFishingFishDL_000C40,dgFishingFishDL_000B00,dgFishingFishDL_000BA0,dgFishingFishDL_000F70,
        dgFishingFishDL_000E30,dgFishingFishDL_000ED0,dgFishingFishDL_0013A0,dgFishingFishDL_001300,dgFishingFishDL_001260
    };
    static std::vector<Gfx> pearl[ARRAY_COUNT(names)];
    if (limb<=0 || limb>=ARRAY_COUNT(names) || !names[limb]) return nullptr;
    auto& copy=pearl[limb];
    if (copy.empty()) {
        auto list=std::dynamic_pointer_cast<Fast::DisplayList>(ResourceMgr_GetResourceByNameHandlingMQ(names[limb]));
        if (!list || list->GetInitData()->IsCustom) return nullptr;
        copy.assign(list->Instructions.begin(),list->Instructions.end());
        for (auto& cmd:copy) {
            if (cmd.words.w0==0xfc127e60 && cmd.words.w1==0xfffff3f8) {
                gDPSetCombineLERP(&cmd, TEXEL0, PRIMITIVE, PRIMITIVE_ALPHA, PRIMITIVE,
                                  0, 0, 0, TEXEL0, COMBINED, 0, SHADE, 0, 0, 0, 0, COMBINED);
            } else if (cmd.words.w0==0xfa000080) cmd.words.w1=0xfffffb88u;
        }
    }
    return copy.empty()?nullptr:copy.data();
}
s32 Fin(PlayState*,s32 limb,Gfx** display,Vec3f*,Vec3s* rot,void* data) {
    auto f=static_cast<Fish*>(data);
    if (display && *display && f->rare==ExceptionalFish::Pearl) {
        if (auto pearl=PearlLimb(limb)) *display=pearl;
    }
    if (!f->rare && Giant(f->actor.params)) {
        if (limb>=3 && limb<=5) rot->y+=f->bend[limb-3];
    } else if (limb==2 || limb==3) rot->y+=static_cast<s16>(f->sway);
    else if (limb==4) rot->y+=f->bend[1];
    else if (limb==13) rot->z+=11000;
    return 0;
}
void Render(Actor* a,PlayState* p) {
    if (!Current(a,p)) return;
    auto f=reinterpret_cast<Fish*>(a);
    Gfx_SetupDL_25Opa(p->state.gfxCtx);
    if (Giant(a->params)) {
        Matrix_Translate(0,0,3000,MTXMODE_APPLY);
        Matrix_RotateY(f->sway*(3.14159265f/32768),MTXMODE_APPLY);
        Matrix_Translate(0,0,-3000,MTXMODE_APPLY);
    } else {
        Matrix_RotateY(f->sway*(3.14159265f/32768),MTXMODE_APPLY);
    }
    Matrix_RotateY(-3.14159265f/2,MTXMODE_APPLY);
    const auto* region=Migrant(a->params) ? &regions[ValleyYoung-FountainYoung] : Regional();
    if (region) {
        const auto& c=Exceptional(a->params)?region->specimen:region->ordinary;
        gDPSetGrayscaleColor(p->state.gfxCtx->polyOpa.p++, c.r, c.g, c.b, Exceptional(a->params)?255:152);
        gSPGrayscale(p->state.gfxCtx->polyOpa.p++, true);
    }
    SkelAnime_DrawSkeletonOpa(p,&f->skel,Fin,nullptr,f);
    if (region) {
        gSPGrayscale(p->state.gfxCtx->polyOpa.p++, false);
    }
}
bool NearBody(Actor* a,Player* l);
bool Offer(Actor* a,PlayState* p,Player* l) {
    if (!Current(a,p) || !l || GET_PLAYER(p)!=l || Suspended(p)) return false;
    if (Exceptional(a->params)) {
        auto fish=visit.slots[a->params].live;
        if (fish->rare==ExceptionalFish::Pearl && !PearlPatrol::trip.Catchable(l->actor.world.pos)) return false;
        return fish->binding==OrdinaryFish::live.lifetime && fish->swim.mode==Mode::Feed &&
               !fish->swim.quiet && NearBody(a,l) &&
               rareVisit.SourceAllowed(OrdinaryFish::live.rare,OrdinaryFish::live.sold,fish->rare);
    }
    if (!Shore(a->params)) return false;
    auto f=visit.slots[a->params].live;
    return !f->pending && f->swim.OnBranch() && !f->swim.quiet && Access(a,l);
}
// Body contact is independent of the much wider disturbance radius. The actual
// player cylinder is tested against the horizontal body axis, including depth.
bool BodyContact(Fish* f,Player* l) {
    const auto& a=f->actor;
    auto& link=l->actor.world.pos;
    const auto& dim=l->cylinder.dim;
    if (dim.radius<=0 || dim.height<=0) return false;
    float bottom=link.y+dim.yShift;
    float dy=fmaxf(0,fmaxf(bottom-a.world.pos.y,a.world.pos.y-bottom-dim.height));
    float height=a.scale.x*875.f;
    if (dy>=height) return false;
    float x=link.x-a.world.pos.x,z=link.z-a.world.pos.z;
    float sn=Math_SinS(a.shape.rot.y),cs=Math_CosS(a.shape.rot.y);
    float along=fmaxf(0,fabsf(x*sn+z*cs)-a.scale.x*1510.f);
    float side=x*cs-z*sn;
    float radius=dim.radius+a.scale.x*590.f*sqrtf(1-dy*dy/(height*height));
    return along*along+side*side<=radius*radius;
}
void BurstStroke(Fish* f,int burst) {
    // One quick lateral stroke, then a straight glide. Blend the swimming
    // oscillator back in over the last quarter second without restarting it.
    float t=fminf(1,(GoldPatrol::BurstTicks-burst)/18.f);
    float wave=sinf(GoldPatrol::Tau*t)*sinf(GoldPatrol::Tau*.5f*t);
    float blend=fminf(1,burst/15.f);
    f->sway=f->sway*(1-blend)+wave*3000;
    f->bend[1]=static_cast<s16>(f->bend[1]*(1-blend)-wave*10200);
}
void MoveGold(Fish* f,PlayState* p,Player* l,bool alarm) {
    auto& trip=GoldPatrol::trip;
    auto& m=f->swim;
    auto a=&f->actor;
    auto& pos=a->world.pos;
    auto& link=l->actor.world.pos;
    int ticks=R_UPDATE_RATE;
    if (ticks<=0 || ticks>6) return;
    bool exposed=trip.phase!=GoldPatrol::Phase::Tank && trip.arc>46;
    bool contact=exposed && BodyContact(f,l);
    auto forward=trip.Ahead();
    bool ahead=(link.x-pos.x)*(forward.x-pos.x)+(link.z-pos.z)*(forward.z-pos.z)>0;
    // Front-side harassment sends her back. A pursuer behind her keeps her moving.
    bool spooked=alarm && (exposed || trip.phase==GoldPatrol::Phase::Tank);
    trip.Advance(ticks,LINK_IS_CHILD,spooked,contact,ahead);
    auto q=trip.Position(),target=trip.Ahead();
    pos={q.x,trip.SurfaceY()-trip.Depth(LINK_IS_CHILD),q.z};
    Vec3f look={target.x,pos.y,target.z};
    if (Distance(q,target)>.01f)
        Math_SmoothStepToS(&a->shape.rot.y,Math_Vec3f_Yaw(&pos,&look),2,0x1800,1);
    bool rest=trip.phase==GoldPatrol::Phase::Rest;
    m.mode=rest ? Mode::Feed : Mode::Patrol;
    m.quiet=QuietTicks(m.quiet,exposed && (alarm || contact),ticks);
    Animate(f,trip.flee && !trip.burst,rest ? .18f : trip.flee ? 1.4f : .55f);
    if (trip.burst) BurstStroke(f,trip.burst);
    if (rest && Offer(a,p,l)) Actor_OfferGetItem(a,p,GI_MAX,100,20);
    else ClearOffer(a,p);
}
void MovePearl(Fish* f,PlayState* p,Player* l,bool alarm) {
    auto a=&f->actor;
    auto& trip=PearlPatrol::trip;
    int ticks=R_UPDATE_RATE;
    if (ticks<=0 || ticks>6) return;
    Vec3f prev=trip.pos;
    trip.Advance(ticks,alarm);
    a->world.pos=trip.pos;
    if (Math_Vec3f_DistXZ(&prev,&trip.pos)>.01f)
        Math_SmoothStepToS(&a->shape.rot.y,Math_Vec3f_Yaw(&prev,&trip.pos),2,0x1800,1);
    bool rest=trip.phase==PearlPatrol::Phase::Rest;
    bool fast=trip.phase==PearlPatrol::Phase::Escape || trip.phase==PearlPatrol::Phase::Dive;
    Math_SmoothStepToS(&a->shape.rot.x,rest?0:Math_Vec3f_Pitch(&prev,&trip.pos),2,0x1000,1);
    Animate(f,fast,rest?.15f:fast?1.4f:.48f);
    bool pass=trip.Catchable(l->actor.world.pos);
    f->swim.mode=pass?Mode::Feed:Mode::Patrol;
    if (pass && Offer(a,p,l)) Actor_OfferGetItem(a,p,GI_MAX,100,20);
    else ClearOffer(a,p);
}
void MoveOnyx(Fish* f,PlayState* p,Player* l,bool alarm) {
    auto a=&f->actor;
    auto& trip=OnyxPatrol::journey.young;
    int ticks=R_UPDATE_RATE;
    if (ticks<=0 || ticks>6) return;
    bool wet=l->actor.yDistToWater>0 || (l->stateFlags1&PLAYER_STATE1_IN_WATER);
    auto prev=trip.pos;
    if (trip.Advance(ticks,wet,alarm,BodyContact(f,l),l->actor.world.pos)) {
        ClearOffer(a,p);
        Actor_Kill(a);
        return;
    }
    a->world.pos=trip.pos;
    if (Math_Vec3f_DistXZ(&prev,&trip.pos)>.01f)
        Math_SmoothStepToS(&a->shape.rot.y,Math_Vec3f_Yaw(&prev,&trip.pos),2,0x1800,1);
    bool rest=trip.phase==OnyxPatrol::Phase::Recover;
    bool fast=trip.phase==OnyxPatrol::Phase::Flee || trip.phase==OnyxPatrol::Phase::Leave;
    Math_SmoothStepToS(&a->shape.rot.x,rest?0:Math_Vec3f_Pitch(&prev,&trip.pos),2,0x1000,1);
    Animate(f,fast,rest?.15f:fast?1.4f:.55f);
    f->swim.mode=trip.Catchable()?Mode::Feed:Mode::Patrol;
    if (trip.Catchable() && Offer(a,p,l)) Actor_OfferGetItem(a,p,GI_MAX,100,20);
    else ClearOffer(a,p);
}
void MoveRed(Fish* f,PlayState* p,Player* l,bool alarm) {
    auto& trip=RedPatrol::trip;
    int ticks=R_UPDATE_RATE;
    if (ticks<=0 || ticks>6) return;
    auto a=&f->actor;
    Vec3f prev=trip.pos;
    bool inRange=fabsf(prev.y-l->actor.world.pos.y)<105;
    bool inWater=l->actor.yDistToWater>0 || (l->stateFlags1&PLAYER_STATE1_IN_WATER);
    trip.Advance(ticks,LINK_IS_CHILD,inRange && alarm,inRange && BodyContact(f,l),inWater);
    a->world.pos=trip.pos;
    if (Math_Vec3f_DistXZ(&prev,&trip.pos)>.01f)
        Math_SmoothStepToS(&a->shape.rot.y,Math_Vec3f_Yaw(&prev,&trip.pos),2,0x1800,1);
    s16 pitch=trip.Resting()?0:Math_Vec3f_Pitch(&prev,&trip.pos);
    Math_SmoothStepToS(&a->shape.rot.x,pitch,2,0x1000,1);
    bool fast=trip.Rushing() || trip.phase==RedPatrol::Phase::Escape;
    Animate(f,fast,trip.Resting()?.15f:fast?1.4f:.55f);
    if (trip.burst) BurstStroke(f,trip.burst);
    f->swim.mode=trip.Catchable()?Mode::Feed:Mode::Patrol;
    if (trip.Catchable() && Offer(a,p,l)) Actor_OfferGetItem(a,p,GI_MAX,100,20);
    else ClearOffer(a,p);
}

void Move(Actor* a,PlayState* p) {
    if (!Current(a,p)) { ClearOffer(a,p); Actor_Kill(a); return; }
    auto l=GET_PLAYER(p);
    if (!l || Suspended(p)) return;
    int i=a->params;
    auto f=visit.slots[i].live;
    auto& pos=a->world.pos;
    auto& link=l->actor.world.pos;
    auto& m=f->swim;
    if (Giant(i)) {
        if (!GiantSwim::Update(f,l,R_UPDATE_RATE)) {
            // Suppress retries only for this visit. No catch, item, or persistent flag.
            visit.slots[i].captured=true;
            Actor_Kill(a);
        }
        return;
    }
    // A submerged pursuer can be vertically separated from Goldie's shallow circuit.
    bool wetChase=(Gold(i) || f->rare==ExceptionalFish::Red || Onyx(i)) && (l->actor.yDistToWater>0 || (l->stateFlags1&PLAYER_STATE1_IN_WATER));
    float distance=wetChase?Math_Vec3f_DistXZ(&pos,&link):Math_Vec3f_DistXYZ(&pos,&link);
    bool alarm=false;
    if (distance<Radius) {
        float run=R_RUN_SPEED_LIMIT*.01f*R_UPDATE_RATE*.5f*GameInteractor_MovementSpeedMultiplier();
        alarm=Disturbed(distance,Math_Vec3f_DistXZ(&link,&f->previous),run,l->actor.yDistToWater>0,
                                 l->stateFlags1&PLAYER_STATE1_IN_WATER,l->actionFunc==Player_Action_Roll,
                                 l->actionFunc==Player_Action_SwingBottle);
    }
    f->previous=link;
    if (f->rare==ExceptionalFish::Pearl) { MovePearl(f,p,l,alarm); return; }
    if (Onyx(i)) { MoveOnyx(f,p,l,alarm); return; }
    if (f->rare==ExceptionalFish::Red) { MoveRed(f,p,l,alarm); return; }
    if (Gold(i)) { MoveGold(f,p,l,alarm); return; }
    if (f->rare && LINK_IS_CHILD) { Feed(f,p,l,alarm); return; }
    const auto& route=Course(i);
    const auto& h=route.water;
    // Deep circuits have no feeding phase. All recovery uses the same swept ring.
    Mode before=m.mode;
    m.Advance(h,{link.x,link.z},alarm,R_UPDATE_RATE,Shore(i));
    if (before!=Mode::Feed && m.mode==Mode::Feed) m.due=720+static_cast<int>(m.Sample()*300);
    Point q=m.Position(h);
    Vec3f next{q.x,Surface(i)-(Shore(i)?m.Depth(h):route.depth),q.z};
    if (Math_Vec3f_DistXZ(&pos,&next)>.01f)
        Math_SmoothStepToS(&a->shape.rot.y,Math_Vec3f_Yaw(&pos,&next),3,0xc00,1);
    pos=next;
    Animate(f,m.quiet && m.mode!=Mode::Shelter,fminf(1.4f,m.speed*.45f));
    if (distance<40 && Offer(a,p,l)) Actor_OfferGetItem(a,p,GI_MAX,80,20);
    else ClearOffer(a,p);
}
void Tick(PlayState* p) {
    OnyxPatrol::journey.Bind(OrdinaryFish::live.lifetime);
    Level level=State(p);
    if (level==Dry && visit.level==Dry) return;
    if (level!=visit.level || visit.play!=p || visit.file!=gSaveContext.fileNum) {
        if (visit.play==p) for (auto& slot:visit.slots) if (slot.live) {
            ClearOffer(&slot.live->actor,p);
            Actor_Kill(&slot.live->actor);
        }
        visit={};
        visit.level=level; visit.play=p; visit.file=gSaveContext.fileNum; visit.wait=15;
    }
    if (level==Dry || !GET_PLAYER(p) || Suspended(p)) return;
    if (visit.wait>0) { visit.wait-=R_UPDATE_RATE; return; }
    if (!visit.count) {
        // Count authored group sizes once. Native distance culling and catches must not cause replacements.
        int native=0;
        for (Actor* a=p->actorCtx.actorLists[ACTORCAT_ITEMACTION].head;a;a=a->next)
            if (a->id==ACTOR_OBJ_MURE && (a->params&31)==2) native+=(static_cast<u16>(a->params)>>12);
        auto skel=reinterpret_cast<FlexSkeletonHeader*>(ResourceMgr_LoadSkeletonByName(gFishingFishSkel,nullptr));
        if (!skel || skel->sh.limbCount!=15 || !skel->sh.segment || skel->dListCount!=12 ||
            !ResourceMgr_GetResourceDataByNameHandlingMQ(gFishingFishAnim) || (level==Child && !Resources())) {
            visit.wait=180;
            return;
        }
        if (type<0) {
            ActorDBInit db;
            db.name="En_LakeWildlife"; db.desc="Lake Hylia wildlife"; db.category=ACTORCAT_PROP;
            db.flags=ACTOR_FLAG_UPDATE_CULLING_DISABLED; db.objectId=OBJECT_GAMEPLAY_KEEP;
            db.instanceSize=sizeof(Fish); db.init=Start; db.destroy=Remove; db.update=Move; db.draw=Render;
            type=ActorDB::Instance->AddEntry(db).entry.id;
        }
        visit.count=level==Domain?1:Regional()?Regional()->added:(level==Lowered?15:63)-native;
    }
    if (visit.retry>0) { visit.retry-=R_UPDATE_RATE; return; }
    visit.retry=120;
    // Reserve one extra slot without changing any native or ambient Lake index.
    for (int n=0;n<visit.count+(level==Child?1:0);++n) {
        int i=n==visit.count ? 63 : n;
        // Lake spawn 2 is the Water Temple exit in every age/time setup.
        // A fresh visit through any other entrance can restore the giant.
        if (Giant(i) && p->curSpawn==2) continue;
        // Sold Pond visitors use their own selection. Only wild sources
        // disappear in the adult era, preserving all ordinary slot indices.
        if (Exceptional(i) && !LINK_IS_CHILD) continue;
        if (Onyx(i) && !HomeHere()) continue;
        auto& slot=visit.slots[i];
        if (slot.live || slot.captured || !Fish_SourceReady(Source(i))) continue;
        // Red's patrol spans both river rooms. The scene owns his position.
        if (Exceptional(i) && (!OrdinaryFish::Active() ||
            !rareVisit.SourceAllowed(OrdinaryFish::live.rare,OrdinaryFish::live.sold,
                                     Onyx(i) ? ExceptionalFish::Onyx : ExceptionalFish::Source(p->sceneNum,true)))) continue;
        if (p->actorCtx.total>=ACTOR_NUMBER_MAX-32) break;
        if (Onyx(i) || (level==FountainYoung && Exceptional(i))) {
            auto q=Onyx(i) ? OnyxPatrol::journey.young.pos : PearlPatrol::trip.pos;
            if (!Actor_Spawn(&p->actorCtx,p,type,q.x,q.y,q.z,0,0,0,i)) break;
            continue;
        }
        auto q=Course(i).water.ring.At(0);
        if (!Actor_Spawn(&p->actorCtx,p,type,q.x,Surface(i)-Course(i).depth,q.z,0,0,0,i)) break;
    }
}
} // namespace Lake
