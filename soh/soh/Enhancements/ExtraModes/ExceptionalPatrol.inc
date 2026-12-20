// One deep route per regional specimen. Move along the same swept branch in
// both directions, including a failed approach. Distance is measured in world units.
struct FeedingSite { float gate; Point end; float depth; };
constexpr FeedingSite banks[] = {
    {0,{-1528,1431},14}, {0,{1996,-587},12}, {0,{-239,-980},3}
};
bool NearBody(Actor* a,Player* l) {
    if (!LINK_IS_CHILD || !l || !OrdinaryFish::Active()) return false;
    float gap=Math_Vec3f_DistXZ(&a->world.pos,&l->actor.world.pos);
    // Reach the outer body, not the pivot inside a large fish.
    gap=fmaxf(0,gap-a->scale.x*2150.f);
    float dy=a->world.pos.y-l->actor.world.pos.y;
    // Land releases bounce with their belly above ground. Measure the
    // accessible lower body for those offers, preserving native swing reach.
    if (dy>0 && l->actor.yDistToWater<=0) dy=fmaxf(0,dy-1030.f*a->scale.x);
    return Reach(gap,dy,l->actor.bgCheckFlags & BGCHECKFLAG_GROUND,
                 l->stateFlags1 & PLAYER_STATE1_IN_WATER,l->actor.yDistToWater,l->ageProperties->unk_2C);
}
void Feed(Fish* f,PlayState* p,Player* l,bool alarm) {
    auto a=&f->actor;
    int i=a->params;
    auto& m=f->swim;
    const auto& route=Course(i);
    float length=route.water.ring.Length();
    auto at=[&](float s){return route.water.ring.At(s);};
    int ticks=R_UPDATE_RATE;
    m.quiet=QuietTicks(m.quiet,alarm,ticks);
    if (alarm && m.OnBranch()) m.mode=Mode::Return;
    if (alarm && !m.commitment) m.commitment=120;
    m.commitment=std::max(0,m.commitment-ticks);
    float step=(m.commitment?LH2::Water::Escape:Cruise)*ticks/3.f;
    if (!m.OnBranch()) {
        m.due=std::max(0,m.due-ticks);
        for (int k=f->rare-1;k<=f->rare-1;++k) {
            float gap=banks[k].gate-m.s;
            if (gap<0) gap+=length;
            if (!m.quiet && !m.due && gap<=step) {
                m.s=banks[k].gate;
                m.bank=k;
                m.mode=Mode::ApproachBank;
                m.branch=0;
                break;
            }
        }
        if (!m.OnBranch()) m.s=fmodf(m.s+step,length);
    }
    Point q=at(m.s);
    float depth=route.depth;
    if (m.OnBranch()) {
        const auto& b=banks[m.bank];
        float span=Distance(q,b.end);
        if (m.mode==Mode::ApproachBank) {
            m.branch=fminf(span,m.branch+Approach*ticks/3.f);
            if (m.branch>=span) { m.mode=Mode::Feed; m.hold=f->rare==3?240:480; }
        } else if (m.mode==Mode::Feed) {
            if ((m.hold-=ticks)<=0) m.mode=Mode::Return;
        } else {
            m.branch=fmaxf(0,m.branch-(m.quiet?LH2::Water::Escape:Cruise)*ticks/3.f);
            if (!m.branch) { m.mode=Mode::Patrol; m.due=Visit; }
        }
        float t=m.branch/span;
        q=Mix(q,b.end,t);
        depth+=(b.depth-depth)*t;
    }
    Vec3f next={q.x,Surface(i)-depth,q.z};
    if (Math_Vec3f_DistXZ(&a->world.pos,&next)>.01f)
        Math_SmoothStepToS(&a->shape.rot.y,Math_Vec3f_Yaw(&a->world.pos,&next),3,0xc00,1);
    a->world.pos=next;
    Animate(f,m.commitment!=0,m.commitment?1.4f:.55f);
    if (Offer(a,p,l)) Actor_OfferGetItem(a,p,GI_MAX,100,20);
    else ClearOffer(a,p);
}

