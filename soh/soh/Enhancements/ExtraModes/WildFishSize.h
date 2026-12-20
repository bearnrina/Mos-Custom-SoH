#pragma once
#include <cstdint>

namespace WildFishSize {
// Truncated geometric distribution. Select once per individual, never per offer or release.
constexpr unsigned Draw(bool child, uint32_t sample) {
    const unsigned limit = child ? 10 : 20;
    double mass = 1.0;
    for (unsigned i = 0; i < limit; ++i) mass *= .75;
    double u = (sample / 4294967296.0) * (1.0 - mass);
    double bin = .25;
    for (unsigned lb = 1; lb < limit; ++lb, bin *= .75) {
        if (u < bin) return lb;
        u -= bin;
    }
    return limit;
}
// Exact inverse of OrdinaryFish::Pounds for every attainable shore weight.
// A heavier Adult catch can also be carried through time and released by Child.
constexpr float Scale(bool child, unsigned lb) {
    const float length = 33.f + 7.f * (lb - 1.f) / (child ? 9.f : 19.f);
    return length * .00015f * (child ? .73f : 1.f);
}
} // namespace WildFishSize
