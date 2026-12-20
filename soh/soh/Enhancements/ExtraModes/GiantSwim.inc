// Child Lake only. The walkable gate, the resting fish and all motion remain scene-local.
namespace GiantSwim {
#include "GiantCircuit.inc"
constexpr float Length = (ARRAY_COUNT(circuit) - 1) * Interval;
constexpr float BurstSpeed = LH2::Water::Escape * 5;
constexpr float Rad = 3.14159265f / 32768;
constexpr int RestTicks = 90 * 60;
constexpr float Approach = 600.f;
constexpr float AlarmDistance = 80.f;
constexpr float TunnelDepth = 145.f;
// Turn in deep open water, then move tail-first through the narrow entrance.
enum class Phase { Rest, Swim, FaceOut, Dock };
struct Diver { Point p; float bottom, top, radius; };
struct Body { Vec3f joint[6]; };
struct Motion {
    Phase phase;
    Diver last;
    float turn, clock, effort;
    bool touching, startled, hidden;
};
Motion motion{};

Vec3f At(float distance) {
    if (distance <= 0) return circuit[0];
    if (distance >= Length) return circuit[ARRAY_COUNT(circuit)-1];
    const float t = distance / Interval;
    const int i = static_cast<int>(t);
    if (i >= static_cast<int>(ARRAY_COUNT(circuit))-1) return circuit[ARRAY_COUNT(circuit)-1];
    const auto& a = circuit[i];
    const auto& b = circuit[i+1];
    return {a.x+(b.x-a.x)*(t-i), a.y+(b.y-a.y)*(t-i), a.z+(b.z-a.z)*(t-i)};
}
void Locate(Fish* f) {
    auto& a = f->actor;
    const float s = f->swim.s;
    auto front = At(s+Interval), back = At(s-Interval);
    float dx=front.x-back.x, dz=front.z-back.z, dy=front.y-back.y;
    float yaw=atan2f(dx,dz), pitch=-atan2f(dy,sqrtf(dx*dx+dz*dz));
    if (motion.phase==Phase::FaceOut) {
        float t=motion.turn;
        float angle=32768*Rad*t*t*(3-2*t);
        yaw+=angle;
        pitch*=cosf(angle);
    }
    a.world.pos=At(s);
    if (s<0) {
        // Back down the center of the narrow passage until the nose clears the exit.
        a.world.pos.z-=s;
        a.world.pos.y-=22.f*fminf(1.f,-s/65.f);
        yaw=32768*Rad;
        pitch=0;
    }
    if (motion.phase==Phase::Rest) a.world.pos.y+=2.8f*sinf(motion.clock*1.12f);
    a.shape.rot.y=static_cast<s16>(static_cast<int>(yaw/Rad));
    a.shape.rot.x=static_cast<s16>(pitch/Rad);
}
void Rest(Fish* f) {
    auto& m=f->swim;
    m.mode=Mode::Shelter;
    m.hold=RestTicks;
    m.s=m.speed=0;
    m.dir=1;
    motion.phase=Phase::Rest;
    motion.startled=false;
    motion.turn=motion.clock=motion.effort=0;
}
void Begin(Fish* f) {
    motion={};
    Rest(f);
    Locate(f);
}

// Project the articulated spine through the same pivot, pitch and yaw as the rendered skeleton.
Body Spine(Fish* f) {
    Body result;
    float yaw=f->actor.shape.rot.y*Rad, pitch=f->actor.shape.rot.x*Rad, sway=f->sway*Rad;
    float c=cosf(yaw), s=sinf(yaw), cs=cosf(sway), sn=sinf(sway);
    float forward=5538, side=0, bend=0;
    constexpr float links[]={2010,1727,2873,3375,3046};
    for (int i=0;i<6;++i) {
        float x=(side*cs+(forward-3000)*sn)*f->actor.scale.x;
        float z=(3000+(forward-3000)*cs-side*sn)*f->actor.scale.z;
        auto& p=f->actor.world.pos;
        result.joint[i]={p.x+x*c+z*cosf(pitch)*s,p.y-z*sinf(pitch),p.z+z*cosf(pitch)*c-x*s};
        if (i==5) break;
        if (i>=2) bend+=f->bend[i-2]*Rad;
        forward-=links[i]*cosf(bend);
        side+=links[i]*sinf(bend);
    }
    return result;
}
float Square(float x) { return x*x; }
bool Overlap(const Body& body,const Diver& link) {
    constexpr float width[]={4,17,18,13,6,2};
    constexpr float height[]={6,17,21,19,12,9};
    constexpr float center[]={-5,-3,1,1,-3,-5};
    for (int i=0;i<5;++i) {
        auto a=body.joint[i], b=body.joint[i+1];
        float dx=b.x-a.x,dz=b.z-a.z;
        float t=fminf(1,fmaxf(0,((link.p.x-a.x)*dx+(link.p.z-a.z)*dz)/(dx*dx+dz*dz)));
        float cy=a.y+center[i]+t*(b.y-a.y+center[i+1]-center[i]);
        float h=height[i]+t*(height[i+1]-height[i]);
        float dy=fmaxf(0,fmaxf(link.bottom-cy,cy-link.top));
        if (dy>h) continue;
        float r=link.radius+(width[i]+t*(width[i+1]-width[i]))*sqrtf(1-Square(dy/h));
        if (Square(link.p.x-a.x-t*dx)+Square(link.p.z-a.z-t*dz)<=r*r) return true;
    }
    return false;
}
void Retreat(Fish* f) {
    auto& m=f->swim;
    if (motion.startled) return;
    motion.startled=true;
    m.mode=Mode::EscapeRing;
    // Already facing out at the entrance. Continue tail-first into the temple.
    if (motion.phase==Phase::Rest || (motion.phase==Phase::Swim && m.s<Approach)) {
        motion.phase=Phase::Dock;
        m.hold=0;
    }
    // On the open circuit keep the authored route, turn and tail-first approach.
    if (motion.phase==Phase::Swim) m.speed=BurstSpeed;
}
void Sweep(Fish* f,const Body& from,const Body& to,Diver a,Diver b) {
    float span=fmaxf(fabsf(b.top-a.top),fabsf(b.bottom-a.bottom));
    for (int i=0;i<6;++i) {
        auto p=from.joint[i],q=to.joint[i];
        span=fmaxf(span,fabsf(q.x-p.x+a.p.x-b.p.x)+fabsf(q.z-p.z+a.p.z-b.p.z)+fabsf(q.y-p.y));
    }
    int steps=1+static_cast<int>(span/2);
    for (int j=1;j<=steps && !motion.hidden;++j) {
        float t=float(j)/steps;
        Body pose;
        for (int i=0;i<6;++i) {
            auto p=from.joint[i],q=to.joint[i];
            pose.joint[i]={p.x+t*(q.x-p.x),p.y+t*(q.y-p.y),p.z+t*(q.z-p.z)};
        }
        Diver d{LH2::Water::Mix(a.p,b.p,t),a.bottom+t*(b.bottom-a.bottom),a.top+t*(b.top-a.top),
                a.radius+t*(b.radius-a.radius)};
        d.bottom-=AlarmDistance;
        d.top+=AlarmDistance;
        d.radius+=AlarmDistance;
        bool hit=Overlap(pose,d);
        if (hit && !motion.touching) Retreat(f);
        motion.touching=hit;
    }
}
void Travel(Fish* f,int ticks) {
    auto& m=f->swim;
    if (motion.phase==Phase::Rest) {
        int used=ticks<m.hold?ticks:m.hold;
        m.hold-=used;
        ticks-=used;
        if (m.hold>0) return;
        motion.phase=Phase::Swim;
        m.mode=Mode::Patrol;
    }
    if (motion.phase==Phase::FaceOut) {
        motion.turn+=ticks/(motion.startled?30.f:105.f);
        if (motion.turn>=1) {
            motion.phase=Phase::Dock;
            m.s=Approach;
            motion.turn=0;
        }
        return;
    }
    const bool dock=motion.phase==Phase::Dock;
    const float goal=dock?(motion.startled?-TunnelDepth:0.f):Length-Approach;
    const float left=fabsf(goal-m.s);
    const float cruise=motion.startled?(dock && m.s<150.f?12.f:BurstSpeed):(dock?2.35f:3.0f);
    const float accel=motion.startled?7.f:.095f;
    m.speed=fminf(cruise,fminf(m.speed+accel*ticks/3.f,sqrtf(2.f*accel*left)));
    float step=m.speed*ticks/3.f;
    if (step<left) { m.s+=dock?-step:step; return; }
    m.s=goal;
    m.speed=0;
    if (dock) {
        if (motion.startled) motion.hidden=true;
        else Rest(f);
        return;
    }
    motion.phase=Phase::FaceOut;
}
void Gait(Fish* f,int ticks) {
    const bool rest=motion.phase==Phase::Rest;
    const bool turn=motion.phase==Phase::FaceOut;
    const float drive=rest?0.f:turn?.48f:fminf(1.f,f->swim.speed/3.f);
    motion.effort+=(drive-motion.effort)*fminf(1.f,ticks*.055f);
    float power=motion.effort;
    f->wave+=(1.36f+power*(motion.startled?12.f:3.8f))*ticks/60.f;
    if (f->wave>6.2831853f) f->wave-=6.2831853f;
    f->amplitude=250.f+power*(motion.startled?1570.f:900.f);
    f->sway=cosf(f->wave+.4f)*f->amplitude*(.45f+.65f*power);
    for (int i=0;i<3;++i)
        f->bend[i]=static_cast<s16>(cosf(f->wave+2.1f*i)*f->amplitude*(1.2f+.4f*i));
    SkelAnime_Update(&f->skel);
}
bool Update(Fish* f,Player* l,int ticks) {
    if (motion.hidden) return false;
    if (ticks<=0) return true;
    if (ticks>6) ticks=3;
    const auto& dim=l->cylinder.dim;
    auto& p=l->actor.world.pos;
    float bottom=p.y+dim.yShift;
    Diver now{{p.x,p.z},bottom,bottom+dim.height,float(dim.radius)};
    auto& pos=f->actor.world.pos;
    bool nearby=fabsf(p.x-pos.x)<400 && fabsf(p.z-pos.z)<400 &&
                bottom<pos.y+300 && now.top>pos.y-300 && dim.radius>0;
    Body old{};
    if (nearby) {
        old=Spine(f);
        auto prev=motion.last;
        if (!prev.radius || fabsf(prev.p.x-p.x)+fabsf(prev.p.z-p.z)+fabsf(prev.bottom-bottom)>160) prev=now;
        Sweep(f,old,old,prev,now);
        if (motion.hidden) return false;
    } else motion.touching=false;
    motion.last=now;
    motion.clock+=ticks/60.f;
    Travel(f,ticks);
    Locate(f);
    Gait(f,ticks);
    if (nearby) Sweep(f,old,Spine(f),now,now);
    return !motion.hidden;
}
} // namespace GiantSwim
