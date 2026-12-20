// Onyx's journey is transient and belongs to one loaded file.
namespace OnyxPatrol {
enum class Home { Valley, Lake, Domain };
enum class Phase { Patrol, Flee, Recover, Leave };
constexpr int RecoveryTicks=90*60;
// Point zero is the refuge nearest the exit. In the valley the other
// refuge is at the upstream end of the same deep reach.
constexpr Vec3f valley[]={
    {0,-2270,-820},{120,-2285,-940},{170,-2340,-1240},{185,-2350,-1660},
    {155,-2340,-2080},{90,-2320,-2370},{-25,-2330,-2490},{-160,-2360,-2340},
    {-210,-2340,-1990},{-192,-2310,-1610},{-150,-2330,-1220},{-120,-2285,-940}
};
constexpr Vec3f valleyExit[]={
    {0,-2240,-515},{0,-2215,-370},{0,-2240,-332},{0,-2810,-306},
    {0,-2860,50},{-42,-2890,610},{-95,-2850,1120},{-85,-2830,1560},
    {-55,-2820,1805},{-55,-2860,1836},{-55,-3240,1888},{30,-3290,2230},
    {205,-3300,2580},{395,-3300,2980},{570,-3300,3400},{830,-3290,3760},
    {1150,-3280,3960},{1470,-3290,4050},{1750,-3280,4090}
};
// West inlet, laboratory bridge, shortcut shelf, then the fishing pond.
// Only the eastbound line visits the shelf.
constexpr Vec3f lake[]={
    {-932,-1430,3810},{-707,-1370,3770},{-701,-1355,3600},{-450,-1350,3490},
    {-90,-1350,3390},{310,-1350,3240},{725,-1375,3070},{965,-1370,3010},
    {1110,-1360,3160},{995,-1380,3410},{905,-1400,3680},{889,-1405,3850},
    {0,-1415,3910},{-510,-1400,4000},{-1030,-1400,4100},{-1600,-1400,4220},
    {-2150,-1390,4330},{-2700,-1390,4400},{-3220,-1395,4480},{-3440,-1370,4310},
    {-3470,-1355,3970},{-3400,-1345,3770},{-3330,-1355,3900},{-3240,-1360,4140},
    {-2970,-1360,4220},{-2590,-1365,4220},{-2310,-1354,4130},{-1880,-1360,3930},
    {-1530,-1345,3770},{-1320,-1332,3650},{-1220,-1326,3540},{-1170,-1325,3535},
    {-1120,-1326,3540},{-1100,-1350,3660},{-1050,-1380,3770}
};
constexpr Vec3f lakeExit[]={
    {-916,-1508,3740},{-916,-1516,3680},{-916,-1525,3620},{-916,-1525,3580}
};
constexpr Vec3f domain[]={
    {-310,-110,-340},{-510,-85,-270},{-780,-90,-285},{-960,-95,-365},
    {-1020,-120,-510},{-973,-110,-694},{-825,-95,-770},{-646,-60,-815},
    {-400,-60,-807},{-205,-50,-790},{-95,-48,-780},{60,-32,-790},
    {163,-27,-738},{230,-29,-648},{285,-22,-575},{348,-12,-533},
    {368,-12,-470},{340,-13,-415},{256,-30,-376},{112,-50,-350},
    {-63,-60,-282},{-242,-54,-171},{-374,-53,-26},{-430,-48,49},
    {-495,-60,-20},{-524,-72,-124},{-450,-90,-220}
};
constexpr Vec3f domainExit[]={
    {-240,-156,-294},{-203,-182,-263},{-174,-191,-222},{-165,-194,-201},{-158,-194,-154}
};

struct Route {
    const Vec3f* ring;
    int count;
    const Vec3f* exit;
    int length;
    int catchStart, catchEnd;
};
constexpr Route paths[]={
    {valley,ARRAY_COUNT(valley),valleyExit,ARRAY_COUNT(valleyExit),-1,-1},
    {lake,ARRAY_COUNT(lake),lakeExit,ARRAY_COUNT(lakeExit),30,33},
    {domain,ARRAY_COUNT(domain),domainExit,ARRAY_COUNT(domainExit),15,17}
};
inline float Distance3(Vec3f a,Vec3f b) {
    float x=a.x-b.x,y=a.y-b.y,z=a.z-b.z;
    return sqrtf(x*x+y*y+z*z);
}
struct Motion {
    Home home=Home::Valley;
    Phase phase=Phase::Patrol;
    int target=1, refuge=0, timer=0, direction=1;
    Vec3f pos=valley[0];
    bool alarmed=false, touching=false;
    const Route& Path() const { return paths[static_cast<int>(home)]; }
    bool Catchable() const {
        return phase==Phase::Patrol && home!=Home::Valley &&
               target>=Path().catchStart && target<=Path().catchEnd;
    }
    Vec3f Aim() const { return phase==Phase::Leave ? Path().exit[target] : Path().ring[target]; }
    void Migrate() {
        bool fromValley=home==Home::Valley;
        home=home==Home::Lake ? Home::Domain : Home::Lake;
        phase=Phase::Patrol;
        int start=fromValley ? 21 : 0;
        pos=Path().ring[start];
        target=start+1;
        timer=refuge=0;
        direction=1;
        alarmed=touching=departing=false;
    }
    void Flee(Vec3f link) {
        const auto& path=Path();
        refuge=home==Home::Valley && Distance3(link,valley[6])>Distance3(link,valley[0]) ? 6 : 0;
        // Compare both lengths along the channel, never cut through a bank.
        float delta=0;
        for (int sign : {1,-1}) {
            int i=sign==1 ? target : (target+path.count-1)%path.count;
            delta+=sign*Distance3(pos,path.ring[i]);
            while (i!=refuge) {
                int j=(i+sign+path.count)%path.count;
                delta+=sign*Distance3(path.ring[i],path.ring[j]);
                i=j;
            }
        }
        if (delta>0) {
            direction=-1;
            target=(target+path.count-1)%path.count;
        }
        phase=Phase::Flee;
    }
    // Return true when this actor has left the scene.
    bool Advance(int ticks,bool wet,bool alarm,bool contact,Vec3f link) {
        bool pressure=wet && (alarm || contact);
        bool again=pressure && (!alarmed || (contact && !touching));
        alarmed=pressure;
        touching=wet && contact;
        if (phase==Phase::Patrol && pressure) Flee(link);
        else if (phase==Phase::Recover) {
            if (again) {
                timer=0;
                if (refuge) { // Follow the upstream half back to the lip.
                    phase=Phase::Flee;
                    direction=1;
                    target=refuge+1;
                    departing=true;
                    refuge=0;
                } else {
                    phase=Phase::Leave;
                    target=0;
                }
            } else {
                timer=pressure ? RecoveryTicks : timer-ticks;
                if (timer<=0) {
                    phase=Phase::Patrol;
                    timer=0;
                    direction=1;
                    target=(refuge+1)%Path().count;
                }
                return false;
            }
        }
        float remaining=(phase==Phase::Patrol ? 2.6f : 20.f)*ticks/3.f;
        while (remaining>0) {
            Vec3f q=Aim();
            float distance=Distance3(pos,q);
            if (remaining<distance) {
                float t=remaining/distance;
                pos.x+=(q.x-pos.x)*t;
                pos.y+=(q.y-pos.y)*t;
                pos.z+=(q.z-pos.z)*t;
                break;
            }
            pos=q;
            remaining-=distance;
            if (phase==Phase::Leave) {
                if (++target==Path().length) { Migrate(); return true; }
            } else if (phase==Phase::Flee && target==refuge) {
                if (departing) {
                    phase=Phase::Leave;
                    departing=false;
                    target=0;
                } else {
                    phase=Phase::Recover;
                    timer=RecoveryTicks;
                    break;
                }
            } else target=(target+direction+Path().count)%Path().count;
        }
        return false;
    }
    bool departing=false;
};
struct Journey {
    Motion young;
    uint64_t binding=0;
    void Bind(uint64_t fileLifetime) {
        if (binding!=fileLifetime) {
            young={};
            binding=fileLifetime;
        }
    }
    void Unload() {
        // Link can take the same exit before the departure animation ends.
        if (young.phase==Phase::Leave || young.departing) young.Migrate();
    }
};
Journey journey{};
} // namespace OnyxPatrol

