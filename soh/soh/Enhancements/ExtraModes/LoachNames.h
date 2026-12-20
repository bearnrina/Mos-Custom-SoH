#pragma once
#include "LoachQuest.h"
namespace LoachQuest {
inline constexpr const char* Names[] = { "Bessi", "Maki", "Tetra", "Kappa", "Chapun" };
// Index by display order. Values are stable one-based habitat IDs.
inline std::array<Byte, 5> NamedIds(const State& state) {
    std::array<Byte, 5> ids{};
    int next[] = { 0, 2, 4 };
    for (int site = 0; site < 5; ++site) {
        Byte window = state.windows[site];
        if (window > 2 || next[window] >= 5) return {};
        ids[next[window]++] = static_cast<Byte>(site + 1);
    }
    return ids;
}
}
