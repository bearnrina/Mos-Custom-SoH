#pragma once
#include "LoachQuest.h"
#include <nlohmann/json.hpp>
#include <stdexcept>

namespace LoachQuest {
using Json = nlohmann::json;
inline uint32_t Number(const Json& v, uint32_t limit) {
    if (!v.is_number_integer() || (!v.is_number_unsigned() && v.get<int64_t>() < 0) ||
        v.get<uint64_t>() > limit) throw std::runtime_error("Invalid Hunt number.");
    return v.get<uint32_t>();
}
template<size_t N>
inline void ReadArray(const Json& a, std::array<Byte,N>& out, Byte limit) {
    if (!a.is_array() || a.size()!=N) throw std::runtime_error("Invalid Hunt array.");
    for (size_t i=0; i<N; ++i) out[i] = static_cast<Byte>(Number(a.at(i),limit));
}
inline State Read(const Json& sections, int first, Byte fish) {
    const auto& section = sections.at("loachHunt");
    const auto& d = section.at("data");
    const auto version = Number(section.at("version"),2);
#ifndef MO_LH5
    if (version == 2) throw std::runtime_error("This build cannot use the fifth bottle.");
#endif
    if (section.size()!=2 || !version || d.size()!=(version==2 ? 9 : 6))
        throw std::runtime_error("Unsupported Hunt section.");
    State s{};
    s.rule = static_cast<Byte>(Number(d.at("rule"),1));
    s.seed = Number(d.at("seed"), UINT32_MAX);
    s.active = static_cast<Byte>(Number(d.at("active"),1));
    s.delivered = static_cast<Byte>(Number(d.at("delivered"),31));
    ReadArray(d.at("windows"),s.windows,2);
    ReadArray(d.at("bottles"),s.bottles,5);
    if (version == 2) {
        s.bonusItem = static_cast<Byte>(Number(d.at("bonusItem"), 0x20));
        s.showBonus = static_cast<Byte>(Number(d.at("showBonus"), 1));
        ReadArray(d.at("bonusButtons"), s.bonusButtons, 127);
        int n = 0;
        for (auto key : {"equips","childEquips","adultEquips"}) {
            const auto& eq = sections.at("base").at("data").at(key);
            auto mask = s.bonusButtons[n++];
            for (int i=0; i<7; ++i) {
                auto slot = Number(eq.at("cButtonSlots").at(i),255);
                if ((slot >= 24 && slot != 255) || ((mask & (1<<i)) &&
                    (slot != 255 || Number(eq.at("buttonItems").at(i+1),255) != 255)))
                    throw std::runtime_error("Invalid or conflicting fifth bottle assignment.");
            }
        }
    }
    auto& items = sections.at("base").at("data").at("inventory").at("items");
    Byte slots[4];
    for (int i=0;i<4;++i) slots[i]=static_cast<Byte>(Number(items.at(first+i),255));
    if (!s.Valid(slots,fish)) throw std::runtime_error("Inconsistent Hunt state or bottle contents.");
    return s;
}
inline Json Write(const State& s) {
    Json result = {{"version",s.Owned() ? 2 : 1},{"data",{{"rule",s.rule},{"seed",s.seed},{"windows",s.windows},
            {"active",s.active},{"delivered",s.delivered},{"bottles",s.bottles}}}};
    if (s.Owned()) {
        auto& d = result["data"];
        d["bonusItem"] = s.bonusItem;
        d["showBonus"] = s.showBonus;
        d["bonusButtons"] = s.bonusButtons;
    }
    return result;
}
}
