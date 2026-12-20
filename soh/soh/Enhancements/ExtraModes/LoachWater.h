#pragma once
#include <cmath>
#include <cstdint>
#include "LoachRules.h"

namespace LH2::Water {
struct Point { float x, z; };
inline float Distance(Point a, Point b) { return std::hypot(a.x-b.x, a.z-b.z); }
inline Point Mix(Point a, Point b, float t) { return {a.x+(b.x-a.x)*t, a.z+(b.z-a.z)*t}; }

// Arc lengths are horizontal world units. Closed patrols have two gates to shore.
// A branch is traversed in reverse on retreat, never by cutting across a bank.
struct Path {
    Point nodes[24]{};
    float arc[24]{};
    int count = 0;
    bool loop = false;
    template<int N> Path(const Point (&points)[N], bool closed) : count(N), loop(closed) {
        static_assert(N >= 2 && N <= 23);
        for (int i=0; i<N; ++i) nodes[i]=points[i];
        if (loop) nodes[count++]=nodes[0];
        for (int i=1;i<count;i++) arc[i]=arc[i-1]+Distance(nodes[i-1],nodes[i]);
    }
    float Length() const { return arc[count-1]; }
    float Wrap(float s) const {
        if (!loop) return fmaxf(0, fminf(Length(),s));
        s=fmodf(s,Length());
        return s<0 ? s+Length() : s;
    }
    Point Linear(float s) const {
        s=Wrap(s);
        int i=1;
        while(i<count-1 && arc[i]<s) ++i;
        return Mix(nodes[i-1],nodes[i],(s-arc[i-1])/(arc[i]-arc[i-1]));
    }
    Point At(float s) const {
        // Round the polyline locally. Shore paths taper the kernel to zero at both ends.
        float r=loop ? 14.f : fmaxf(0,fminf(12.f,fminf(s,Length()-s)));
        return Mix(Linear(s),Mix(Linear(s-r),Linear(s+r),.5f),.5f);
    }
};
struct Habitat {
    Path ring;
    int gate[2];
    Path shore[2];
    float feedingDepth = 8.f;
    float speedScale = 1.f;
    float Gate(int i) const { return ring.arc[gate[i]]; }
};

// The stone at x=308..428, z=-238..-118 reaches all the way to the bed.
// Both refuge arcs stay upstream. The stream feeding branch skirts its east face.
inline constexpr Point West[] = {
    {395,-409},{419,-398},{435,-363},{442,-313},{453,-265},{452,-236},
    {449,-214},{448,-242},{435,-266},{393,-258},{357,-265},{345,-281},
    {363,-313},{372,-362},{377,-393}
};
inline const Path WestRing(West,true);
inline const Habitat Waterfall{
    WestRing, {0,5},
    {Path({WestRing.At(0),{391,-435},{378,-455},{359,-461}},false),
     Path({WestRing.At(WestRing.arc[5]),{451,-171},{452,-124},{451,-95},{442,-65},{417,-43}},false)}
};

// Opposite bank. The narrow west lane passes outside both raised platforms.
inline constexpr Point East[] = {
    {1208,303},{1140,311},{1020,309},{975,307},{960,278},{965,209},{971,174},
    {1004,138},{1021,107},{1022,58},{1022,18},{1090,-19},{1150,-78},{1221,-146},
    {1280,-171},{1300,-134},{1260,-72},{1210,-20},{1201,42},{1202,117},{1189,202},{1238,260}
};
inline const Path EastRing(East,true);
inline const Habitat Ordinary{
    EastRing, {0,10},
    {Path({EastRing.At(0),{1212,345},{1211,371},{1208,387}},false),
     Path({EastRing.At(EastRing.arc[10]),{987,19},{954,18},{938,18}},false)}
};

// Each route joins the rounded patrol at its exact refuge, including on reversal.
inline const Path WoodsRing({{2060,-912},{2110,-936},{2180,-929},{2210,-890},{2205,-827},
                             {2150,-790},{2080,-795},{2034,-833},{2036,-875}},true);
inline const Habitat Woods{WoodsRing,{0,5},{
    Path({WoodsRing.At(0),{2064,-940},{2070,-958}},false),
    Path({WoodsRing.At(WoodsRing.arc[5]),{2130,-766},{2118,-738}},false)},8,.9f};
inline const Path DomainRing({{257,-531},{294,-453},{310,-370},{272,-311},{155,-306},
                              {44,-338},{-57,-414},{-38,-502},{70,-540},{160,-553}},true);
inline const Habitat Domain{DomainRing,{0,2},{
    Path({DomainRing.At(0),{326,-521},{388,-500}},false),
    Path({DomainRing.At(DomainRing.arc[2]),{364,-365},{411,-350}},false)}};
inline const Path FountainRing({{-825,2685},{-697,2704},{-555,2693},{-448,2640},
                                {-409,2530},{-495,2450},{-676,2445},{-803,2500},{-875,2600}},true);
inline const Habitat Fountain{FountainRing,{0,2},{
    Path({FountainRing.At(0),{-855,2740},{-850,2791}},false),
    Path({FountainRing.At(FountainRing.arc[2]),{-542,2760},{-550,2816}},false)}};
// Deck is 12 above the surface. Six below it gives a native 18-unit vertical reach.
inline const Path TankRing({{-100,-90},{-45,-74},{42,-72},{78,-89},{95,-127},
                            {70,-162},{0,-172},{-89,-161},{-126,-128}},true);
inline const Habitat Tank{TankRing,{0,3},{
    Path({TankRing.At(0),{-78,-53},{-72,-19}},false),
    Path({TankRing.At(TankRing.arc[3]),{72,-54},{70,-19}},false)},6,.85f};
inline const Habitat* const Territories[]={&Waterfall,&Woods,&Domain,&Fountain,&Tank};

constexpr float Cruise=2.6f, Approach=Cruise*.75f, Escape=Cruise*3.f;
enum class Mode { Patrol, ToGate, ApproachBank, Feed, Return, EscapeRing, Shelter };
struct Swim {
    uint32_t random;
    float s, branch, speed, pace;
    int dir, bank, refuge, due, hold, commitment, quiet;
    Mode mode;

    float Sample() {
        random=random*1664525u+1013904223u;
        return (random>>8)/16777216.f;
    }
    int Select() { return Sample()<.5f ? 0 : 1; }
    void Schedule(bool first) {
        bank=Select();
        due=static_cast<int>(Visit*((first?.55f:1.f)+.20f*(Sample()-.5f)));
        pace=Cruise*(.81f+Sample()*.29f);
        dir=Select()?1:-1;
        mode=Mode::Patrol;
    }
    bool OnBranch() const { return mode==Mode::ApproachBank || mode==Mode::Feed || mode==Mode::Return; }
    Point Position(const Habitat& h) const {
        return OnBranch() ? h.shore[bank].At(branch) : h.ring.At(s);
    }
    float Depth(const Habitat& h) const {
        if(!OnBranch()) return 20.f;
        float t=branch/h.shore[bank].Length();
        return 20.f-(20.f-h.feedingDepth)*fminf(1,t*1.35f);
    }
    float Travel(const Habitat& h, int target, int sign) const {
        return h.ring.Wrap((h.Gate(target)-s)*sign);
    }
    bool Pursued(const Habitat& h, Point link) const {
        // The western gates are only ~178 units apart. Overlapping trigger circles
        // alone would send a fish back into a swimmer waiting at the other end.
        float here=Distance(link,h.ring.At(h.Gate(refuge)));
        float other=Distance(link,h.ring.At(h.Gate(1-refuge)));
        return here<125 && other>here+20;
    }
    void Flee(const Habitat& h, Point link) {
        float a=Distance(link,h.ring.At(h.Gate(0))), b=Distance(link,h.ring.At(h.Gate(1)));
        refuge=a>b?0:1;
        // From a threatened gate always leave for the other refuge.
        for(int i=0;i<2;++i) if(Distance(h.ring.At(s),h.ring.At(h.Gate(i)))<45) refuge=1-i;
        float plus=Travel(h,refuge,1), minus=Travel(h,refuge,-1);
        float ahead=Distance(link,h.ring.At(s+50)), behind=Distance(link,h.ring.At(s-50));
        dir=fabsf(ahead-behind)>22 ? (ahead>behind?1:-1) : (plus<minus?1:-1);
        mode=Mode::EscapeRing;
        commitment=60;
    }
    // Keep the last validated position. Never jump to the other side of a failed sweep.
    void Obstructed(const Swim& attempted) {
        quiet=attempted.quiet;
        speed=0;
        if(OnBranch()) {
            mode=Mode::Return;
            return;
        }
        dir=-attempted.dir;
        if(quiet) {
            mode=Mode::EscapeRing;
            refuge=attempted.refuge;
            commitment=60;
        } else {
            mode=Mode::Patrol;
            due=due<1800?1800:due;
        }
    }
    void Advance(const Habitat& h, Point link, bool alarm, int ticks, bool allowFeeding=true) {
        bool wasQuiet=quiet==0;
        quiet=QuietTicks(quiet,alarm,ticks);
        commitment=commitment>ticks?commitment-ticks:0;
        if(alarm && wasQuiet) {
            if(OnBranch()) mode=Mode::Return;
            else Flee(h,link);
        }
        if(!quiet && !wasQuiet && !OnBranch()) Schedule(true);
        if(!quiet && allowFeeding) due-=ticks;
        if(mode==Mode::Patrol && allowFeeding) {
            float plus=Travel(h,bank,1), minus=Travel(h,bank,-1);
            float eta=(fminf(plus,minus)/Cruise+h.shore[bank].Length()/Approach)/h.speedScale;
            if(due<=eta*3.f) {
                mode=Mode::ToGate;
                dir=plus<minus?1:-1;
            }
        }
        if(mode==Mode::Shelter && alarm && Pursued(h,link) && !commitment) Flee(h,link);
        if(mode==Mode::EscapeRing && alarm && !commitment && Distance(link,Position(h))<95 &&
           Distance(link,h.ring.At(s+dir*45)) + 25 < Distance(link,h.ring.At(s-dir*45))) {
            Flee(h,link);
        }
        if(mode==Mode::Feed) {
            hold-=ticks;
            if(hold<=0) mode=Mode::Return;
            else {
                // Slow feeding pass over the final 16 units, followed by the inward turn.
                branch=h.shore[bank].Length()-8.f+8.f*cosf((300-hold)*.020944f);
                return;
            }
        }
        bool fast=quiet && (mode==Mode::Return || mode==Mode::EscapeRing);
        float want=fast?Escape:OnBranch()?Approach:mode==Mode::Shelter?.68f:mode==Mode::Patrol?pace:Cruise;
        if(!fast) want*=h.speedScale;
        if(mode==Mode::EscapeRing && !Pursued(h,link))
            want=fminf(want,sqrtf(1.f+1.5f*Travel(h,refuge,dir)));
        speed+=fmaxf(-.45f,fminf(fast?1.25f:.24f,want-speed));
        float step=speed*ticks/3.f;
        if(OnBranch()) {
            const float length=h.shore[bank].Length();
            if(mode==Mode::ApproachBank) {
                branch=fminf(length,branch+step);
                if(branch>=length) {
                    mode=Mode::Feed;
                    hold=300;
                    due=static_cast<int>(Visit*(.9f+Sample()*.2f));
                    speed=0;
                }
            } else {
                branch=fmaxf(0,branch-step);
                if(branch==0) {
                    if(quiet) Flee(h,link);
                    else {
                        // Count time from feeding arrival, including both commutes.
                        int remaining=due;
                        Schedule(false);
                        due=remaining;
                    }
                }
            }
            return;
        }
        if(mode==Mode::Shelter) {
            // Stay mobile in a short arc until Link closes on this refuge.
            float offset=h.ring.Wrap(s-h.Gate(refuge)+h.ring.Length()*.5f)-h.ring.Length()*.5f;
            if(offset*dir>=26) dir=-dir;
        }
        int target=mode==Mode::ToGate?bank:refuge;
        if((mode==Mode::ToGate || mode==Mode::EscapeRing) && Travel(h,target,dir)<=step+.001f) {
            s=h.Gate(target);
            if(mode==Mode::ToGate) { branch=0; mode=Mode::ApproachBank; }
            else if(alarm && !commitment && Pursued(h,link)) Flee(h,link);
            else { mode=Mode::Shelter; speed=.68f; }
        } else s=h.ring.Wrap(s+step*dir);
    }
};
}


