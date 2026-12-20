#pragma once
#ifdef __cplusplus
#include <array>
#include <cstdint>
namespace LoachQuest {
using Byte = uint8_t;
struct State {
    uint32_t seed{};
    std::array<Byte,5> windows{};
    std::array<Byte,4> bottles{};
    Byte rule{}, active{}, delivered{};
    // v1 has no bonus. In v2 the item itself is the durable receipt.
    Byte bonusItem = 0xff, showBonus{};
    std::array<Byte,3> bonusButtons{}; // active, child, adult
    bool Owned() const { return bonusItem != 0xff; }
    bool ValidBonus() const {
        if (showBonus > 1) return false;
        for (auto mask : bonusButtons)
            if (mask > 127 || (mask & (mask-1)) || (!Owned() && mask)) return false;
        // Native bottle contents 0x14..0x20. Ruto's Letter always grants its own original slot.
        return Owned() ? active && Complete() && bonusItem >= 0x14 && bonusItem <= 0x20 && bonusItem != 0x1b
                       : !showBonus;
    }
    static constexpr int Bit(int id) { return id >= 1 && id <= 5 ? 1 << (id-1) : 0; }
    int Held() const {
        int mask = 0;
        for (auto id : bottles) mask |= Bit(id);
        return mask;
    }
    int Missing() const { return 31 & ~delivered; }
    int Count() const {
        int n = 0;
        for (int i = delivered; i; i &= i-1) ++n;
        return n;
    }
    bool Complete() const { return delivered == 31; }
    bool Pending() const { return active && Complete() && !Owned(); }
    bool Available(int id) const { return active && (Bit(id) & Missing() & ~Held()); }
    bool Valid(const Byte* slots, Byte fish) const {
        if (!ValidBonus() || rule != 1 || active > 1 || delivered > 31 || (!active && (delivered || Held()))) return false;
        int counts[3]{};
        for (Byte w : windows) {
            if (w > 2) return false;
            ++counts[w];
        }
        int seen = delivered;
        for (int i = 0; i < 4; ++i) {
            if (!bottles[i]) continue;
            int bit = Bit(bottles[i]);
            if (!bit || (seen & bit) || slots[i] != fish) return false;
            seen |= bit;
        }
        return counts[0]==2 && counts[1]==2 && counts[2]==1;
    }
    bool Capture(int slot, int id, const Byte* slots, Byte fish) {
        if (slot < 0 || slot >= 4 || bottles[slot] || slots[slot] != fish ||
            !Available(id) || !Valid(slots,fish)) return false;
        bottles[slot] = static_cast<Byte>(id);
        return true;
    }
    // Game thread only. Validate the entire slot selection before the first write.
    bool Deliver(unsigned selection, Byte* slots, Byte fish, Byte empty) {
        if (!selection || selection > 15 || !active || !Valid(slots,fish)) return false;
        for (int i=0; i<4; ++i)
            if ((selection & (1u<<i)) && !bottles[i]) return false;
        for (int i=0; i<4; ++i) {
            if (!(selection & (1u<<i))) continue;
            delivered |= Bit(bottles[i]);
            bottles[i] = 0;
            slots[i] = empty;
        }
        return true;
    }
    bool SuccessorOf(const State& old) const {
        return (!old.Owned() || Owned()) && seed == old.seed && rule == old.rule && windows == old.windows &&
               active >= old.active && (delivered & old.delivered) == old.delivered;
    }
};
struct Request {
    int file;
    uint64_t revision;
    std::array<Byte,4> expected;
};
struct Session {
    State state{};
    int file = -1;
    uint64_t revision{};
    bool writing{};
    Request Begin() const { return {file,revision,state.bottles}; }
    bool Owns(const Request& request) const {
        return file>=0 && file<3 && !writing && request.file==file && revision==request.revision &&
               request.expected==state.bottles && state.rule==1;
    }
    bool Activate(const Request& request) {
        if (!Owns(request)) return false;
        if (!state.active) { state.active=1; ++revision; }
        return true;
    }
    bool Deliver(const Request& request, unsigned selection, Byte* slots, Byte fish, Byte empty) {
        if (!Owns(request) || !state.Deliver(selection,slots,fish,empty)) return false;
        ++revision;
        return true;
    }
    void Bind(int slot, State next) {
        state = next;
        file = slot;
        writing = false;
        ++revision;
    }
};
inline Session live;
}
extern "C" {
#endif
// Runtime-only equipment identity, never an index into the native inventory.
#define LOACH_BONUS_SLOT 24
#define LOACH_REWARD_TEXT 0x7B95
#ifdef MO_LH5
int Loach_BonusItem(void);
int Loach_ShowBonus(void);
void Loach_SelectBonus(int visible);
int Loach_SetBonus(int item);
#else
#define Loach_BonusItem() 255
#define Loach_ShowBonus() 0
#define Loach_SelectBonus(visible) ((void)0)
#define Loach_SetBonus(item) 0
#endif
#ifdef MO_LH4
void Loach_BottleWrite(int slot);
#else
#define Loach_BottleWrite(slot) ((void)0)
#endif
#ifdef __cplusplus
}
#endif
