#pragma once

#include <string>

namespace ShopDialogue {

inline std::string Description(const std::string& heading, const std::string& body = {}) {
    return "\x08%r" + heading + "%w" + body + "\x09\x0B";
}

inline std::string Purchase(const std::string& heading, const std::string& secondLine = {}) {
    // OoT positions the two-choice cursor at the third and fourth lines.
    return "\x08%r" + heading + "%w\x09&" + secondLine + "&\x1B%gBuy&Don't buy%w";
}

} // namespace ShopDialogue
