// Included inside Lake. Only the one eligible Field Goldie uses this transient state.
namespace GoldPatrol {
constexpr float CruiseStep = 2.f;
constexpr int TankTicks = 90*60, RestTicks = 8*60, BurstTicks = 2*60;
constexpr float Tau = 6.283185307f;

// Ordered from behind the grille to the closest reachable end of that channel.
// The two facing east grilles are separated by stone. Never cross that divider.
const LH2::Water::Path westMoat({{-1628,225},{-1595,258},{-1450,403},{-905,948},{-840,971},
    {-640,906},{0,875},{675,864},{795,807},{1080,594},{1191,585}},false);
const LH2::Water::Path eastMoat({{1230,279},{1197,312},{1080,429},{1035,565},{795,807},{675,864},
    {0,875},{-640,906},{-840,971},{-905,948},{-1450,403},{-1583,331}},false);
const LH2::Water::Path inlet({{1499,387},{1532,420},{1650,538},{1970,905},{3030,1600},
    {4120,1960},{4530,2380},{4640,3000},{5423,3780},{5580,3810},{5780,3913},{5720,3940}},false);
const LH2::Water::Path stream({{-5935,834},{-5889,834},{-5500,790},{-5200,744},{-4800,689},
    {-4500,637},{-4300,570},{-4000,384},{-3700,194},{-3400,6},{-3200,-174},
    {-3060,-300},{-2950,-350}},false);
const LH2::Water::Path* const routes[] = {&westMoat,&eastMoat,&inlet,&stream};

enum class Phase { Tank, Outbound, Rest, Homeward };
struct Motion {
    int home, timer, flee, burst;
    float arc;
    Phase phase;
    bool touching;
    float tankOffset;
    const LH2::Water::Path& Route() const { return *routes[home]; }
    float SurfaceY() const { return home==3 ? -315.f : -60.f; }
    float Depth(bool child) const {
        if (phase==Phase::Tank) return 30.f;
        const float lift=child ? (home<2 ? 14.f : 6.f) : 0.f;
        return 18.f + 12.f*fmaxf(0,1-arc/140) - lift*fmaxf(0,1-(Route().Length()-arc)/90);
    }
    void Enter() {
        phase=Phase::Tank;
        arc=0;
        timer=TankTicks;
        tankOffset=0;
        flee=0;
        touching=false;
    }
    // Keep the current orbit on a scare. Spread the correction over the
    // quiet interval so the fish reaches the opening exactly at departure.
    float Orbit(float elapsed) const {
        return elapsed+tankOffset*(1.f-elapsed/TankTicks);
    }
    Point Tank(float tick) const {
        const auto& path=Route();
        Point origin=path.nodes[0], n=path.nodes[1];
        float dx=(n.x-origin.x)/path.arc[1], dz=(n.z-origin.z)/path.arc[1];
        float t=Tau*(Orbit(tick)/600.f);
        float across=36.f*sinf(t), back=17.f*(1-cosf(t));
        return {origin.x-dx*back-dz*across,origin.z-dz*back+dx*across};
    }
    Point Position() const { return phase==Phase::Tank ? Tank(float(TankTicks-timer)) : Route().At(arc); }
    Point Ahead() const {
        if (phase==Phase::Tank) return Tank(float(TankTicks-timer+6));
        if (phase==Phase::Rest) return Route().At(arc-8);
        return Route().At(arc+(phase==Phase::Outbound ? 8.f : -8.f));
    }
    // Use VI ticks so the first/last substep of a glide cannot depend on render FPS.
    void Advance(int ticks,bool child,bool alarm,bool contact,bool ahead) {
        if (phase==Phase::Tank && alarm) {
            tankOffset=remainderf(Orbit(float(TankTicks-timer+ticks)),600.f);
            timer=TankTicks;
            return;
        }
        if (phase!=Phase::Tank) {
            if (contact && !touching && !burst) burst=BurstTicks;
            touching=contact;
            if (alarm || contact) {
                flee=BurstTicks;
                if (phase==Phase::Rest || (phase==Phase::Outbound && ahead && !burst && arc>100))
                    phase=Phase::Homeward;
            }
        }
        for (int i=0;i<ticks;++i) {
            if (phase==Phase::Tank) {
                if (!--timer) phase=Phase::Outbound;
            } else if (phase==Phase::Rest) {
                if (!--timer) phase=Phase::Homeward;
            } else {
                float speed=burst ? 10*CruiseStep : flee ? (child?LH2::Water::Escape:5*CruiseStep) : CruiseStep;
                if (phase==Phase::Outbound) {
                    arc+=speed/3;
                    if (arc>=Route().Length()) {
                        arc=Route().Length();
                        phase=(flee || burst) ? Phase::Homeward : Phase::Rest;
                        timer=RestTicks;
                    }
                } else {
                    arc-=speed/3;
                    // Preserve the entire contact glide even at the home end.
                    if (burst && arc<Route().arc[1]) {
                        arc=2*Route().arc[1]-arc;
                        phase=Phase::Outbound;
                    } else if (arc<=0) Enter();
                }
            }
            if (burst) --burst;
            if (flee) --flee;
        }
    }
};
Motion trip{};
} // namespace GoldPatrol

