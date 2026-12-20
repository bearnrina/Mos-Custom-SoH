#pragma once
#include "FishSession.h"
#include "LoachCodec.h"
#include "ExceptionalFish.h"

namespace OrdinaryFish {
using Json = nlohmann::json;
inline Contents Classify(const uint8_t* bottles, const LoachQuest::State& hunt, int fish) {
    Contents items{};
    for (int i=0; i<4; ++i) {
        if (bottles[i]==fish) items[i]=hunt.bottles[i] ? Content::Named : Content::Ordinary;
    }
    if (hunt.bonusItem==fish) items[4]=Content::Ordinary;
    return items;
}
inline bool Wrapped(const Json& sections) {
    return sections.contains("newGameConfig") && sections.at("newGameConfig").contains("version") &&
           (sections.at("newGameConfig").at("version")==11 || sections.at("newGameConfig").at("version")==12);
}
inline bool CurrentEnvelope(const Json& sections) {
    return Wrapped(sections) && sections.at("newGameConfig").at("version")==12;
}
inline Json EncodeRare(const Session& s) {
    return {{"version",1},{"data",{{"bottles",s.rare},{"soldMask",s.sold},{"names",s.names}}}};
}
inline Session Decode(const Json& sections, int first, int fish) {
    using LoachQuest::Number;
    Session out{};
    const auto& base=sections.at("base");
    const auto& items=base.at("data").at("inventory").at("items");
    uint8_t slots[4];
    for (int i=0;i<4;++i) slots[i]=static_cast<uint8_t>(Number(items.at(first+i),255));
    auto hunt=sections.contains("loachHunt") ? LoachQuest::Read(sections,first,fish) : LoachQuest::State{};
    auto types=Classify(slots,hunt,fish);
    if (CurrentEnvelope(sections)!=sections.contains("exceptionalFish"))
        throw std::runtime_error("Missing or orphaned exceptional fish section.");
    if (CurrentEnvelope(sections)) {
        const auto& section=sections.at("exceptionalFish");
        const auto& data=section.at("data");
        const auto& names=data.at("names");
        if (section.size()!=2 || Number(section.at("version"),1)!=1 || data.size()!=3 ||
            !names.is_array() || names.size()!=4) throw std::runtime_error("Unsupported exceptional fish data.");
        LoachQuest::ReadArray(data.at("bottles"),out.rare,4);
        out.sold=static_cast<uint8_t>(Number(data.at("soldMask"),15));
        if (!ExceptionalFish::Unique(out.rare,out.sold) || (out.sold && !hunt.Owned()))
            throw std::runtime_error("Invalid exceptional fish custody.");
        for (unsigned i=0;i<4;++i) {
            out.names[i]=names.at(i).get<std::string>();
            if ((out.sold & (1u<<i)) ? !ExceptionalFish::ValidName(out.names[i]) : !out.names[i].empty())
                throw std::runtime_error("Invalid exceptional fish name.");
        }
    }
    if (!Wrapped(sections)) {
        if (sections.contains("ordinaryFish")) throw std::runtime_error("Orphaned fish data.");
        out.held=Historical(types);
        return out;
    }
    const auto& cfg=sections.at("newGameConfig");
    const auto& section=sections.at("ordinaryFish");
    const auto& data=section.at("data");
    const auto& remaining=data.at("remaining");
    if (Number(base.at("version"),5)!=5 || Number(cfg.at("version"),12)<11 || cfg.size()!=2 ||
        !cfg.contains("priorConfig") || section.size()!=2 || Number(section.at("version"),1)!=1 ||
        data.size()!=2 || !remaining.is_array() || remaining.size()>Last)
        throw std::runtime_error("Unsupported fish data.");
    LoachQuest::ReadArray(data.at("weights"),out.held,20);
    for (unsigned i=0;i<types.size();++i)
        if ((out.rare[i] && out.held[i]) || (types[i]==Content::Ordinary)!=bool(out.held[i] || out.rare[i]))
            throw std::runtime_error("Fish weight conflicts with bottle contents.");
    unsigned previous=0;
    for (const auto& row:remaining) {
        if (!row.is_array() || row.size()!=2) throw std::runtime_error("Invalid fish timer.");
        unsigned id=Number(row.at(0),Last), ticks=Number(row.at(1),Interval);
        if (id<=previous || !ticks) throw std::runtime_error("Invalid or repeated fish source.");
        out.population.due[id]=ticks;
        previous=id;
    }
    return out;
}
inline Json Encode(const Session& s) {
    Json timers=Json::array();
    for (unsigned i=1;i<=Last;++i) {
        auto due=s.population.due[i];
        if (due>s.population.elapsed) timers.push_back({i,due-s.population.elapsed});
    }
    return {{"version",1},{"data",{{"weights",s.held},{"remaining",timers}}}};
}
}
