// The fallen log and Great Fairy entrance are in the southern basin.
// The sill at its eastern end is only 20 units deep.
namespace PearlPatrol {
enum class Phase { Patrol, Escape, Dive, Rest, Rise };
constexpr Vec3f ring[]={
    {-120,-34,1940},{-320,-30,1900},{-570,-42,1920},{-860,-54,1880},
    {-1110,-48,1800},{-1300,-40,1740},{-1460,-27,1770},{-1590,-14,1820},
    {-1660,0,1888},{-1700,7,1920},{-1724,8,1942},{-1720,7,1972},
    {-1670,-8,2050},{-1490,-44,2150},{-1280,-75,2090},{-955,-80,2220},
    {-720,-85,2450},{-505,-62,2600},{-295,-54,2630},{-155,-40,2540},
    {-100,-48,2350},{-120,-55,2110}
};
constexpr Vec3f dive[]={
    {-32,5,1860},{5,19,1810},{96,20,1755},{125,20,1570},{163,20,1460},
    {160,20,1410},{78,-15,1300},{0,-48,1120},{-120,-86,970},
    {-195,-410,835},{-156,-690,660},{-90,-1000,445},{-40,-1280,217},
    {0,-1425,0}
};
constexpr int Count=ARRAY_COUNT(ring), Bottom=ARRAY_COUNT(dive)-1;
struct Motion {
    Phase phase=Phase::Patrol;
    int target=1, timer=0, step=1;
    Vec3f pos=ring[0];
    bool Catchable(Vec3f link) const {
        // Limit the offer to the walkable low end of the log.
        return phase==Phase::Patrol && target>=9 && target<=12 &&
               link.x>=-1822 && link.x<=-1700 && link.z>=1870 && link.z<=1965 &&
               link.y>=-7 && link.y<=38;
    }
    Vec3f Aim() const {
        if (phase==Phase::Patrol || phase==Phase::Escape) return ring[target];
        return target<0 ? ring[0] : dive[target];
    }
    void Advance(int ticks,bool alarm) {
        if (phase==Phase::Rest) {
            timer-=ticks;
            if (timer<=0) { phase=Phase::Rise; timer=0; target=Bottom-1; }
            return;
        }
        if (alarm && phase==Phase::Patrol) {
            phase=Phase::Escape;
            step=target>0 && target<=Count/2 ? -1 : 1;
            if (step<0) --target;
        } else if (alarm && phase==Phase::Rise) {
            phase=Phase::Dive;
            ++target;
        }
        float speed=phase==Phase::Patrol ? 1.8f : phase==Phase::Rise ? 5.f : 18.f;
        float remaining=speed*ticks/3.f;
        while (remaining>0) {
            Vec3f q=Aim();
            float dx=q.x-pos.x,dy=q.y-pos.y,dz=q.z-pos.z;
            float distance=sqrtf(dx*dx+dy*dy+dz*dz);
            if (remaining<distance) {
                float t=remaining/distance;
                pos.x+=dx*t; pos.y+=dy*t; pos.z+=dz*t;
                break;
            }
            pos=q;
            remaining-=distance;
            if (phase==Phase::Patrol) target=(target+1)%Count;
            else if (phase==Phase::Escape) {
                if (target==0) phase=Phase::Dive;
                else target=(target+step)%Count;
            } else if (phase==Phase::Dive) {
                if (target==Bottom) { phase=Phase::Rest; timer=90*60; break; }
                ++target;
            } else if (target<0) {
                phase=Phase::Patrol;
                target=step=1;
            } else --target;
        }
    }
};
Motion trip{};
} // namespace PearlPatrol


