#pragma once

#include <algorithm>
#include <libultraship/bridge/consolevariablebridge.h>
#include "soh/cvar_prefixes.h"

#define CVAR_CRAWL_SPEED_BONUS CVAR_ENHANCEMENT("CrawlSpeedBonus")
#define CVAR_CRAWL_SPEED_LEGACY CVAR_ENHANCEMENT("CrawlSpeed")

inline constexpr int CrawlSpeedMaxBonus = 8;

inline int CrawlSpeedLegacyBonus() {
    const int multiplier = std::clamp(CVarGetInteger(CVAR_CRAWL_SPEED_LEGACY, 1), 1, 5);
    return 2 * (multiplier - 1);
}

inline int CrawlSpeedBonus() {
    return std::clamp(CVarGetInteger(CVAR_CRAWL_SPEED_BONUS, CrawlSpeedLegacyBonus()), 0, CrawlSpeedMaxBonus);
}
