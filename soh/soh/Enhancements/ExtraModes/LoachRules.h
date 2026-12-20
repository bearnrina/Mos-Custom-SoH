#pragma once
#include <cstdint>
// CLOCK_TIME is supplied by the game, or extracted from macros.h by the standalone fixture.
namespace LH2 {
enum class Window { Dawn, Dusk, Witching };
struct Encounter {
    int id, scene, room;
    float surface;
    bool companion;
    int layers = 3; // normal Child day and night
};
inline constexpr Encounter Sites[] = {
    {1,0x55,0,-12,true}, {2,0x5b,3,-20,false}, {3,0x58,1,0,false},
    {4,0x59,0,20,false}, {5,0x38,0,-12,false}
};
constexpr int Location(int scene, int room, int layer) {
    if (layer < 0 || layer > 1) return -1;
    for (int i=0;i<5;++i)
        if (Sites[i].scene==scene && Sites[i].room==room && (Sites[i].layers & (1<<layer))) return i;
    return -1;
}
constexpr int Param(int site,int species) { return Sites[site].id*2-1+species; }
struct Hunt { Window bySite[5]; };
constexpr uint32_t AssignmentVersion = 1;
constexpr Hunt Assign(uint32_t seed, uint32_t version=AssignmentVersion) {
    // Domain-separated SplitMix64. Rejection keeps each Fisher-Yates draw uniform.
    uint64_t stream = 0x4c4f414348000000ULL ^ (uint64_t(version)<<32) ^ seed;
    Hunt h{{Window::Dawn,Window::Dawn,Window::Dusk,Window::Dusk,Window::Witching}};
    for (uint32_t count=5;count>1;--count) {
        uint32_t draw;
        do {
            uint64_t x=(stream+=0x9e3779b97f4a7c15ULL);
            x=(x^(x>>30))*0xbf58476d1ce4e5b9ULL;
            x=(x^(x>>27))*0x94d049bb133111ebULL;
            draw=uint32_t(x^(x>>31));
        } while(draw < (0u-count)%count);
        auto tmp=h.bySite[count-1];
        h.bySite[count-1]=h.bySite[draw%count];
        h.bySite[draw%count]=tmp;
    }
    return h;
}
constexpr bool Wildlife(int site,int species,bool open,bool caught,bool delivered,bool complete) {
    bool available=open && !caught && !delivered && !complete;
    return species ? Sites[site].companion || !available : available;
}
constexpr float Radius = 20.0f * 0.3048f * 60.0f / 1.10f; // child height proxy, 60 units at 1.10 m
constexpr float SafeFraction = .35f;
constexpr int Recovery = 60 * 60; // native VI ticks
constexpr int Visit = 30 * 60;
constexpr bool Open(Window w, int t) {
    switch (w) {
        case Window::Dawn: return t >= CLOCK_TIME(5, 0) && t < CLOCK_TIME(7, 0);
        case Window::Dusk: return t >= CLOCK_TIME(17, 0) && t < CLOCK_TIME(19, 0);
        case Window::Witching: return t >= CLOCK_TIME(23, 0) || t < CLOCK_TIME(1, 0);
    }
    return false;
}
constexpr bool Site(bool enabled, int scene, int room, int layer, bool child, bool normal, int file) {
    return enabled && Location(scene,room,layer)>=0 && child && normal &&
           file >= 0 && file < 3;
}
constexpr bool Disturbed(float distance, float move, float run, bool wet, bool swimming, bool roll, bool scoop) {
    if (distance > Radius) return false;
    if (swimming || roll) return true;
    if (move <= .035f || (scoop && move <= .10f)) return false;
    return wet || move > run * SafeFraction;
}
constexpr int QuietTicks(int remaining, bool alarm, int ticks) {
    return alarm ? Recovery : (remaining > ticks ? remaining - ticks : 0);
}
constexpr bool Reach(float xz, float dy, bool grounded, bool swimming, float depth, float swimDepth) {
    return grounded && !swimming && depth < swimDepth && xz < 32 && dy > -20 && dy < 20;
}
constexpr bool Empty(int button, int slot, int equipped, int contents, int empty) {
    return button >= 1 && button <= 7 && slot >= 0x12 && slot <= 0x15 && equipped == empty && contents == empty;
}
}
