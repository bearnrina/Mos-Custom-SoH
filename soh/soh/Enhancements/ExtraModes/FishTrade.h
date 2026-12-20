#pragma once
#include "LoachQuest.h"
#include "OrdinaryFish.h"
#include "ExceptionalFish.h"

namespace FishTrade {
enum class Kind { Sale, Delivery, Buyer };
constexpr int Huge = 200;
constexpr int Awards(int before, int after) {
    return std::min(after, 4) - std::min(before, 4);
}
constexpr int Price(int item) {
    switch (item) {
        case 0x18: return 25; // fairy
        case 0x19: case 0x1c: case 0x1d: return 20; // fish, Blue Fire, bugs
        default: return 0;
    }
}
struct Quote {
    Kind kind{};
    std::array<uint8_t,5> items{}, weights{};
    std::array<uint8_t,4> named{};
    uint64_t lifetime{}, revision{}, huntRevision{};
    ExceptionalFish::Slots rare{};
    unsigned sold{}, rareMask{}, mask{};
    int rareCount{}, ordinaryPounds{};
    int button{}, count{}, pounds{}, awards{}, full{}, credit{}, balance{}, capacity{}, delivered{};
    bool Same(const Quote& other) const {
        return rare==other.rare && sold==other.sold && rareMask==other.rareMask &&
               rareCount==other.rareCount && ordinaryPounds==other.ordinaryPounds &&
               count==other.count && pounds==other.pounds && awards==other.awards && kind==other.kind && items==other.items && weights==other.weights && named==other.named &&
               lifetime==other.lifetime && revision==other.revision && huntRevision==other.huntRevision &&
               mask==other.mask && button==other.button && balance==other.balance && capacity==other.capacity &&
               delivered==other.delivered && full==other.full && credit==other.credit;
    }
    // Build once on a fresh snapshot. A missing weight on a known fish is never a price.
    bool Calculate(int selected) {
        if (!ExceptionalFish::Unique(rare,sold) || mask || count) return false;
        if (balance<0 || capacity<0 || selected>=5 || (kind==Kind::Buyer && selected<0)) return false;
        for (int i=0;i<5;++i) {
            bool tagged=i<4 && named[i];
            if (tagged && items[i]!=0x19) return false;
            if (rare[i]) {
                if (tagged || weights[i] || items[i]!=0x19 || (kind==Kind::Buyer && selected==i)) return false;
                if (kind==Kind::Sale) {
                    if (delivered!=5 || items[4]==0xff) return false;
                    rareMask|=ExceptionalFish::Bit(rare[i]);
                    mask|=1u<<i;
                    ++rareCount;
                    ++count;
                    pounds+=ExceptionalFish::Pounds;
                }
                continue;
            }
            bool ordinary=items[i]==0x19 && !tagged;
            if (weights[i]>20 || ordinary!=(weights[i]!=0)) return false;
            if (kind==Kind::Buyer ? i!=selected : kind==Kind::Delivery ? !tagged : !ordinary) continue;
            if (kind==Kind::Buyer && (tagged || !Price(items[i]))) return false;
            mask|=1u<<i;
            ++count;
            pounds+=weights[i];
            ordinaryPounds+=weights[i];
        }
        if (kind==Kind::Delivery) {
            if (delivered+count>5) return false;
            awards=Awards(delivered,delivered+count);
            full=awards*Huge;
        } else full=kind==Kind::Sale ? ordinaryPounds*5 + rareCount*ExceptionalFish::Price : Price(items[selected]);
        credit=std::min(full,std::max(0,capacity-balance));
        return true;
    }
};
}
