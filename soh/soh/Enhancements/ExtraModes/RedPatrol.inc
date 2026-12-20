// The river spans two rooms. Keep one journey for the entire scene visit.
namespace RedPatrol {
constexpr int RestTicks=90*60;
constexpr float Cruise=GoldPatrol::CruiseStep;
enum class Phase { Upper, Escape, Waterfall, Circuit, ToBackup, Backup, ToFalls, Stop };
// Two lanes in the 500-surface reach. Each return point mirrors a
// downstream point so a scare never sends Red back around the bend.
constexpr Vec3f pool[]={
    {3500,480,-1520},{3310,480,-1515},{3080,480,-1522},{2960,480,-1515},
    {2870,480,-1470},{2810,480,-1390},{2800,480,-1290},{2830,480,-1160},
    {2940,480,-980},{2960,480,-860},{2950,480,-750},{2900,480,-635},
    {2810,480,-565},{2600,480,-545},{2410,480,-565},{2340,480,-550},
    {2340,480,-505},{2410,480,-484},{2600,480,-475},{2840,480,-510},
    {2940,480,-595},{3000,480,-740},{3000,480,-860},{2970,480,-980},
    {2850,480,-1160},{2820,480,-1300},{2820,480,-1380},{2860,480,-1450},
    {2920,480,-1498},{3080,480,-1480},{3310,480,-1485},{3500,480,-1480}
};
constexpr int Half=ARRAY_COUNT(pool)/2;
constexpr Vec3f descent[]={
    {2277,483,-530},
    {2255,462,-530},{2220,384,-530},{2190,280,-530},{1940,280,-540},
    {1750,280,-490},{1490,280,-410},{1376,283,-390},{1354,255,-390},
    {1320,160,-390},{1240,160,-375},{1110,160,-294},{965,160,-182},
    {810,160,-84},{700,160,-8},{652,164,8},{623,139,8},{600,100,8},
    {210,106,9},{-24,108,9},{-46,82,9},{-84,47,6},{-157,47,-28},
    {-261,50,-83},{-450,53,-102},{-618,42,-84},{-800,31,-49},
    {-1030,28,-18},{-1140,28,4},{-1220,28,55},{-1282,30,130},
    {-1298,37,260},{-1290,44,410},{-1290,20,438},{-1290,-45,480},{-1290,-91,522}
};
// The first point is the arrival point on the descent. Keep the next
// downstream target while circling so a new scare resumes this same leg.
struct StopRoute { int arrival; Vec3f ring[8]; };
constexpr StopRoute stops[]={
    {4,{{1940,280,-540},{1880,280,-560},{1810,280,-535},{1800,280,-499},
         {1850,280,-472},{1940,280,-465},{2010,280,-490},{2015,280,-523}}},
    {11,{{1110,160,-294},{1050,160,-276},{1010,160,-232},{1025,160,-205},
         {1080,160,-232},{1150,160,-285},{1180,160,-338},{1150,160,-343}}},
    {26,{{-800,31,-49},{-866,29,-72},{-939,30,-55},{-960,30,-19},
         {-900,30,8},{-815,32,5},{-748,35,-19},{-750,34,-44}}},
};
// Ordered downstream. Return along the same channel with a different lateral
// line, keeping the brief shallow pass on the outbound side only.
constexpr Vec3f lower[]={
    {-1290,-91,545},{-1318,-92,690},{-1318,-96,989},{-1287,-90,1190},
    {-1305,-87,1430},{-1380,-72,1650},{-1401,-84,1765},{-1480,-84,1820},
    {-1570,-80,1880},{-1620,-73,1915},{-1650,-72,1930},{-1680,-73,1940},
    {-1740,-82,1940},{-1830,-89,1954},{-1910,-92,1973}
};
constexpr Vec3f upstream[]={
    {-1290,-91,545},{-1262,-92,690},{-1260,-96,989},{-1269,-95,1190},
    {-1284,-93,1430},{-1340,-92,1630},{-1388,-89,1765},{-1470,-90,1835},
    {-1560,-92,1860},{-1620,-92,1880},{-1660,-92,1892},{-1700,-92,1900},
    {-1760,-92,1920},{-1840,-92,1950},{-1910,-92,1973}
};
constexpr int Last=ARRAY_COUNT(lower)-1;
static_assert(ARRAY_COUNT(lower)==ARRAY_COUNT(upstream));
struct Motion {
    Phase phase=Phase::Upper;
    int target=1, timer=0, burst=0;
    Vec3f pos=pool[0], anchor{};
    bool returning=false, touching=false;
    int stop=0, corner=0;
    bool Resting() const { return phase==Phase::Waterfall || phase==Phase::Backup; }
    bool Rushing() const { return phase==Phase::ToBackup || phase==Phase::ToFalls; }
    bool Catchable() const {
        return phase==Phase::Circuit && !returning && target>=5 && target<=6 && pos.z>=1590 && pos.z<=1710 && !burst;
    }
    Vec3f Aim() const {
        if (phase==Phase::Upper) return pool[target];
        if (phase==Phase::Escape) return target<Half ? pool[target] : descent[target-Half];
        if (phase==Phase::Stop) return stops[stop].ring[corner];
        if (Resting()) return anchor;
        return returning ? upstream[target] : lower[target];
    }
    void Rest(bool backup) {
        phase=backup?Phase::Backup:Phase::Waterfall;
        timer=RestTicks;
        anchor=pos;
        burst=0;
    }
    void Leave(bool rush) {
        returning=phase==Phase::Backup;
        target=returning?Last-1:1;
        phase=rush?Phase::ToBackup:Phase::Circuit;
        timer=0;
    }
    void Arrived() {
        if (phase==Phase::Upper) {
            target=(target+1)%ARRAY_COUNT(pool);
        } else if (phase==Phase::Escape) {
            int reached=target++-Half;
            if (stop<ARRAY_COUNT(stops) && reached==stops[stop].arrival) {
                phase=Phase::Stop;
                corner=1;
                burst=0;
            } else if (target==Half+ARRAY_COUNT(descent)) Rest(false);
        } else if (phase==Phase::Stop) {
            corner=(corner+1)%ARRAY_COUNT(stops[stop].ring);
        } else if (target==0 || target==Last) {
            if (Rushing()) Rest(target==Last);
            else {
                returning=target==Last;
                target=returning?Last-1:1;
            }
        } else target+=returning?-1:1;
    }
    void Advance(int ticks,bool child,bool alarm,bool contact,bool inWater) {
        if ((phase==Phase::Upper || phase==Phase::Stop) && !inWater) alarm=contact=false;
        bool hit=contact && !touching;
        touching=contact;
        if (phase==Phase::Upper && (alarm || contact)) {
            phase=Phase::Escape;
            if (target>=Half) target=ARRAY_COUNT(pool)-target;
            if (!target) target=1;
        } else if (phase==Phase::Stop && (alarm || contact)) {
            ++stop;
            phase=Phase::Escape;
        } else if (phase==Phase::Waterfall && contact) {
            Leave(true);
        } else if (phase==Phase::Circuit && (alarm || contact)) {
            // Ordinary scares always go to the falls. Only a touch there
            // can unlock the emergency run toward Hyrule Field.
            phase=Phase::ToFalls;
            if (!returning) --target;
            returning=true;
        }
        if (hit && phase==Phase::Escape && !burst) burst=GoldPatrol::BurstTicks;
        for (int i=0;i<ticks;++i) {
            if (Resting()) {
                if (alarm || contact) timer=RestTicks;
                else if (!--timer) Leave(false);
                continue;
            }
            float speed=(Rushing() || burst)?10*Cruise:
                        phase==Phase::Escape?(child?LH2::Water::Escape:5*Cruise):Cruise;
            float remaining=speed/3;
            while (remaining>0 && !Resting()) {
                auto q=Aim();
                float x=q.x-pos.x,y=q.y-pos.y,z=q.z-pos.z;
                float dist=sqrtf(x*x+y*y+z*z);
                if (remaining>=dist) {
                    pos=q;
                    remaining-=dist;
                    bool descending=phase==Phase::Escape;
                    Arrived();
                    if (descending && phase==Phase::Stop) break;
                } else {
                    float t=remaining/dist;
                    pos.x+=x*t; pos.y+=y*t; pos.z+=z*t;
                    break;
                }
            }
            if (burst) --burst;
        }
    }
};
Motion trip{};
} // namespace RedPatrol
