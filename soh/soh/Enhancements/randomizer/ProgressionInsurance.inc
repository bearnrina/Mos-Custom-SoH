// Included in SeedContext.cpp after LocalWorldShuffle.inc.
#include "ProgressionInsurance.h"
#include "ShopDialogue.inc"
#include "ForestSwordQuest.h"
#include <string_view>

namespace {
struct InsuranceStep {
    u16 item;
    u16 price;
    u16 fixedCheck;
    const char* description;
};

constexpr InsuranceStep insuranceSteps[] = {
    {RG_KOKIRI_SWORD, 99, RC_UNKNOWN_CHECK,
     "&A sword made for children.&Equip it to attack enemies."},
    {RG_FAIRY_SLINGSHOT, 50, RC_UNKNOWN_CHECK,
     "&Shoot Deku Seeds at distant&targets. Usable by Child Link."},
    {RG_GORONS_BRACELET, 99, RC_GC_DARUNIAS_JOY,
     "&Gives Child Link the strength&to lift Bomb Flowers."},
    {RG_BOMB_BAG, 200, RC_UNKNOWN_CHECK,
     "&Carry and use Bombs&to blast obstacles."},
    {RG_MEGATON_HAMMER, 200, RC_UNKNOWN_CHECK,
     "&A powerful hammer that can&smash heavy obstacles."},
    {RG_SILVER_SCALE, 99, RC_ZD_DIVING_MINIGAME,
     "&Dive deeper underwater&to reach hidden places."},
    {RG_IRON_BOOTS, 200, RC_UNKNOWN_CHECK,
     "&Heavy boots that let Link&sink underwater."},
    {RG_LONGSHOT, 500, RC_UNKNOWN_CHECK,
     "&An upgraded Hookshot&with extended reach."},
    {RG_GOLDEN_SCALE, 999, RC_UNKNOWN_CHECK,
     "&Dive even deeper than&with the Silver Scale."},
    {RG_HOOKSHOT, 200, RC_UNKNOWN_CHECK,
     "&Pull Link toward distant&targets or retrieve objects."},
    {RG_FAIRY_BOW, 200, RC_UNKNOWN_CHECK,
     "&Shoot arrows at enemies&and distant targets."},
    {RG_SILVER_GAUNTLETS, 500, RC_UNKNOWN_CHECK,
     "&Grants the strength&to lift large objects."},
    {RG_GOLDEN_GAUNTLETS, 999, RC_UNKNOWN_CHECK,
     "&Grants the strength&to lift enormous objects."},
    {RG_BOOMERANG, 200, RC_UNKNOWN_CHECK,
     "&Stun enemies and&retrieve distant objects."},
    {RG_MIRROR_SHIELD, 500, RC_UNKNOWN_CHECK,
     "&Reflect light and certain&magical attacks."},
    {RG_LENS_OF_TRUTH, 200, RC_UNKNOWN_CHECK,
     "&Reveals hidden objects and&illusions while using magic."},
    {RG_HOVER_BOOTS, 500, RC_UNKNOWN_CHECK,
     "&Briefly walk over gaps&before falling."},
};
static_assert(std::size(insuranceSteps) == PROGRESSION_INSURANCE_STEP_COUNT);
constexpr std::array<u8, 8> insuranceShopBounds = {0, 2, 5, 9, 13, 15, 16, 17};
constexpr u8 kokiriSwordStep = 0;
static_assert(insuranceSteps[kokiriSwordStep].item == RG_KOKIRI_SWORD && insuranceShopBounds[0] == kokiriSwordStep);

const LocalWorldShufflePlacement* InsuranceFindPlacement(const LocalWorldShuffleSaveData& world, u16 check) {
    for (size_t i = 0; i < world.placementCount; ++i) {
        if (world.placements[i].check == check) return &world.placements[i];
    }
    return nullptr;
}

bool InsuranceWorldItemCanGrant(u16 raw, u16 item) {
    if (raw == item) return true;
    switch (item) {
        case RG_FAIRY_SLINGSHOT: return raw == RG_BIG_BULLET_BAG || raw == RG_BIGGEST_BULLET_BAG;
        case RG_BOMB_BAG: return raw == RG_BIG_BOMB_BAG || raw == RG_BIGGEST_BOMB_BAG;
        case RG_FAIRY_BOW: return raw == RG_BIG_QUIVER || raw == RG_BIGGEST_QUIVER;
        case RG_HOOKSHOT: return raw == RG_LONGSHOT;
        case RG_LONGSHOT: return raw == RG_HOOKSHOT;
        case RG_GORONS_BRACELET:
            return raw == RG_SILVER_GAUNTLETS || raw == RG_GOLDEN_GAUNTLETS;
        case RG_SILVER_GAUNTLETS:
            return raw == RG_GORONS_BRACELET || raw == RG_GOLDEN_GAUNTLETS;
        case RG_GOLDEN_GAUNTLETS:
            return raw == RG_GORONS_BRACELET || raw == RG_SILVER_GAUNTLETS;
        case RG_SILVER_SCALE: return raw == RG_GOLDEN_SCALE;
        case RG_GOLDEN_SCALE: return raw == RG_SILVER_SCALE;
        default: return false;
    }
}

// Historical saves have no diving placement. Use the frozen pool during replay,
// including when validating a different slot from the currently loaded game.
u16 InsuranceFixedCheck(const LocalWorldShuffleSaveData& world, u16 fixed) {
    if (fixed == RC_ZD_DIVING_MINIGAME && InsuranceFindPlacement(world, fixed)) return RC_UNKNOWN_CHECK;
    return fixed;
}

bool InsuranceSupportsReplacement(const LocalWorldShuffleSaveData& world, const ProgressionInsuranceEvent& purchase) {
    const auto& step = insuranceSteps[purchase.stepId];
    if (InsuranceFixedCheck(world, step.fixedCheck) != RC_UNKNOWN_CHECK) return purchase.checkId == step.fixedCheck;
    if (purchase.checkId >= RC_MAX) return false;
    const auto check = static_cast<RandomizerCheck>(purchase.checkId);
    const auto actor = Rando::StaticData::GetLocation(check)->GetActorID();
    return actor == ACTOR_EN_BOX || actor == ACTOR_EN_ITEM00 || actor == ACTOR_ITEM_B_HEART ||
           check == RC_LH_SUN || LocalWorldNpcMinigame(check);
}

bool InsuranceSourceMatches(const LocalWorldShuffleSaveData& world, const ProgressionInsuranceSaveData& history,
                            const ProgressionInsuranceEvent& event, bool divingRewardClaimed) {
    const auto& step = insuranceSteps[event.stepId];
    const bool purchase = event.kind == PROGRESSION_INSURANCE_SHOP;
    if (purchase && !InsuranceSupportsReplacement(world, event)) return false;
    if (purchase && InsuranceFixedCheck(world, step.fixedCheck) != RC_UNKNOWN_CHECK) return event.checkId == step.fixedCheck;
    u16 raw;
    if (event.checkId == RC_GC_DARUNIAS_JOY) {
        if (purchase || !history.daruniaRewardClaimed) return false;
        raw = RG_GORONS_BRACELET;
    } else if (event.checkId == RC_ZD_DIVING_MINIGAME && !InsuranceFindPlacement(world, event.checkId)) {
        if (purchase || !divingRewardClaimed) return false;
        raw = RG_SILVER_SCALE;
    } else {
        const auto* placement = InsuranceFindPlacement(world, event.checkId);
        if (!placement || (!purchase && !placement->collected)) return false;
        raw = placement->item;
    }
    if (!purchase) return InsuranceWorldItemCanGrant(raw, step.item);
    if (raw != step.item) return false;
    size_t matches = 0;
    for (size_t i = 0; i < world.placementCount; ++i) {
        matches += world.placements[i].item == step.item;
    }
    return matches == 1;
}

struct InsuranceRotation {
    u8 cursor;
    bool waiting;
};

bool InsuranceLegacySwordCompleted(const LocalWorldShuffleSaveData& world,
                                   const ProgressionInsuranceSaveData& history) {
    if (std::any_of(history.events, history.events + history.eventCount,
                    [](const auto& event) { return event.stepId == kokiriSwordStep; })) return false;
    const LocalWorldShufflePlacement* sword = nullptr;
    for (size_t i = 0; i < world.placementCount; ++i) {
        const auto& placement = world.placements[i];
        if (placement.item != RG_KOKIRI_SWORD) continue;
        if (sword != nullptr) return false;
        sword = &placement;
    }
    return sword != nullptr && sword->collected == 1;
}

bool InsuranceReplay(const LocalWorldShuffleSaveData& world, const ProgressionInsuranceSaveData& history,
                     bool divingRewardClaimed, bool ownsLegacyTheaterSword,
                     std::array<InsuranceRotation, 7>& rotations) {
    if (history.eventCount > std::size(history.events) || history.daruniaRewardClaimed > 1 ||
        world.placementCount > LOCAL_WORLD_SHUFFLE_MAX_CHECKS) return false;
    std::array<bool, PROGRESSION_INSURANCE_STEP_COUNT> received{};
    for (size_t shop = 0; shop < rotations.size(); ++shop) {
        rotations[shop] = {insuranceShopBounds[shop], false};
    }
    // The old Theater grant supplied the capability without a World event.
    // The saved sword check's actual receipt can clear the shelf prerequisite.
    // Preserve any explicit sword event and replay every recorded sale in order.
    if (ownsLegacyTheaterSword && InsuranceLegacySwordCompleted(world, history)) {
        received[kokiriSwordStep] = true;
        ++rotations[0].cursor;
    }
    for (size_t i = 0; i < history.eventCount; ++i) {
        const auto& event = history.events[i];
        if (event.stepId >= received.size() || event.kind > PROGRESSION_INSURANCE_SHOP ||
            received[event.stepId] || !InsuranceSourceMatches(world, history, event, divingRewardClaimed)) return false;
        for (size_t earlier = 0; earlier < i; ++earlier) {
            if (history.events[earlier].checkId == event.checkId) return false;
        }
        const auto bound = std::upper_bound(insuranceShopBounds.begin(), insuranceShopBounds.end(), event.stepId);
        const size_t shop = static_cast<size_t>(bound - insuranceShopBounds.begin() - 1);
        auto& rotation = rotations[shop];
        const auto end = *bound;
        received[event.stepId] = true;
        if (event.kind == PROGRESSION_INSURANCE_SHOP) {
            if (rotation.waiting || rotation.cursor != event.stepId ||
                (event.stepId + 1 < end && received[event.stepId + 1])) return false;
            ++rotation.cursor;
            rotation.waiting = rotation.cursor < end;
        } else if (rotation.cursor == event.stepId) {
            rotation.waiting = false;
            do {
                ++rotation.cursor;
            } while (rotation.cursor < end && received[rotation.cursor]);
        }
    }
    return true;
}

u16 InsuranceReplacementV1(const SaveContext& snapshot, const ProgressionInsuranceEvent& purchase) {
    constexpr std::array<u16, 3> candidates = {RG_GREEN_RUPEE, RG_BLUE_RUPEE, RG_RED_RUPEE};
    const auto& world = snapshot.ship.localWorldShuffle;
    const auto& config = snapshot.ship.newGameConfig;
    const auto& step = insuranceSteps[purchase.stepId];
    const bool fixed = InsuranceFixedCheck(world, step.fixedCheck) != RC_UNKNOWN_CHECK;
    if (!InsuranceSupportsReplacement(world, purchase)) return RG_NONE;
    if (!fixed) {
        const auto* placement = InsuranceFindPlacement(world, purchase.checkId);
        if (!placement || placement->item != step.item) return RG_NONE;
    }
    u32 hash = 2166136261u;
    auto emit = [&](u32 value, size_t bytes) {
        for (size_t i = 0; i < bytes; ++i) {
            hash = (hash ^ (value & 0xffu)) * 16777619u;
            value >>= 8;
        }
    };
    for (char ch : std::string_view("MoInsuranceRewardV1")) emit(static_cast<u8>(ch), 1);
    emit(world.seed, 4);
    emit(config.itemRulesVersion, 2);
    emit(world.masterQuest, 1);
    emit(world.forestSwordQuest, 1);
    emit(world.startingHearts, 1);
    emit(world.npcPrizesEnabled, 1);
    emit(config.itemShuffle, 1);
    emit(config.enemyShuffle, 1);
    emit(config.bankHylia, 1);
    emit(config.mapMania, 1);
    emit(config.customShopItems, 1);
    emit(config.itemBackend, 1);
    emit(config.enemyBackend, 1);
    emit(config.enemyRulesVersion, 2);
    emit(purchase.stepId, 1);
    emit(fixed ? 2 : 1, 1);
    emit(purchase.checkId, 2);
    emit(step.item, 2);
    return candidates[hash % candidates.size()];
}
} // namespace

extern "C" s32 ProgressionInsurance_ConfigEnabled(const NewGameConfigSaveData* config) {
    return config && config->sectionVersion >= NEW_GAME_CONFIG_VERSION_V2 &&
           config->sectionVersion <= NEW_GAME_CONFIG_VERSION_V9 &&
           config->policy == NEW_GAME_CONFIG_LOCKED && config->itemRulesVersion >= NEW_GAME_LOCAL_WORLD_RULES_V3 &&
           config->customShopItems == NEW_GAME_CONFIG_ON;
}

extern "C" s32 ProgressionInsurance_Validate(const LocalWorldShuffleSaveData* world,
                                               const ProgressionInsuranceSaveData* history,
                                               s32 divingRewardClaimed, s32 ownsLegacyTheaterSword) {
    std::array<InsuranceRotation, 7> rotations{};
    return world && history && InsuranceReplay(*world, *history, divingRewardClaimed != 0,
                                               ownsLegacyTheaterSword != 0, rotations);
}

extern "C" s32 ProgressionInsurance_OwnsLegacyTheaterSword(const SaveContext* snapshot) {
    constexpr auto flag = RAND_INF_OBTAINED_LOST_WOODS_SWORD_CHEST;
    return snapshot &&
           (snapshot->ship.randomizerInf[flag >> 4] & (1u << (flag & 15))) &&
           (snapshot->inventory.equipment & OWNED_EQUIP_FLAG(EQUIP_TYPE_SWORD, EQUIP_INV_SWORD_KOKIRI));
}

extern "C" u16 ProgressionInsurance_ReplacementForCheck(const SaveContext* snapshot, u16 checkId) {
    if (!snapshot || snapshot->ship.quest.id != QUEST_LOCAL_WORLD_SHUFFLE ||
        !ProgressionInsurance_ConfigEnabled(&snapshot->ship.newGameConfig)) return RG_NONE;
    const auto& history = snapshot->ship.progressionInsurance;
    if (history.eventCount > std::size(history.events)) return RG_NONE;
    for (size_t i = 0; i < history.eventCount; ++i) {
        const auto& event = history.events[i];
        if (event.checkId == checkId && event.kind == PROGRESSION_INSURANCE_SHOP &&
            event.stepId < std::size(insuranceSteps)) return InsuranceReplacementV1(*snapshot, event);
    }
    return RG_NONE;
}

namespace {
bool InsuranceActive(const SaveContext& save) {
    return save.fileNum < 3 && save.ship.quest.id == QUEST_LOCAL_WORLD_SHUFFLE &&
           ProgressionInsurance_ConfigEnabled(&save.ship.newGameConfig);
}

u32 InsuranceCapabilities();

s32 InsuranceOffer(const SaveContext& save, u8 shop) {
    if (shop >= 7 || !InsuranceActive(save)) return -1;
    std::array<InsuranceRotation, 7> rotations{};
    if (!InsuranceReplay(save.ship.localWorldShuffle, save.ship.progressionInsurance,
                         Flags_GetEventChkInf(EVENTCHKINF_OBTAINED_SILVER_SCALE),
                         ProgressionInsurance_OwnsLegacyTheaterSword(&save), rotations)) return -2;
    const auto& rotation = rotations[shop];
    if (rotation.cursor == insuranceShopBounds[shop + 1]) return -1;
    return rotation.waiting ? -2 : rotation.cursor;
}

bool InsuranceGrant(Inventory& inv, u16 item) {
    const auto install = [&](u8 slotItem, u8 value, u8 predecessor) {
        auto& slot = inv.items[SLOT(slotItem)];
        if (slot != predecessor) return false;
        slot = value;
        return true;
    };
    const auto equipment = [&](u8 type, u8 value) {
        const auto mask = OWNED_EQUIP_FLAG(type, value);
        if (inv.equipment & mask) return false;
        inv.equipment |= mask;
        return true;
    };
    const auto upgrade = [&](u8 type, u8 tier) {
        const u32 level = (inv.upgrades & gUpgradeMasks[type]) >> gUpgradeShifts[type];
        if (level + 1 != tier) return false;
        inv.upgrades = (inv.upgrades & ~gUpgradeMasks[type]) | (static_cast<u32>(tier) << gUpgradeShifts[type]);
        return true;
    };
    const auto ammunition = [&](u8 slotItem, u8 type) {
        // A shuffled capacity reward can precede its weapon.
        const u32 level = std::max<u32>(1, (inv.upgrades & gUpgradeMasks[type]) >> gUpgradeShifts[type]);
        if (level >= std::size(gUpgradeCapacities[0]) || !install(slotItem, slotItem, ITEM_NONE)) return false;
        inv.upgrades = (inv.upgrades & ~gUpgradeMasks[type]) | (level << gUpgradeShifts[type]);
        inv.ammo[SLOT(slotItem)] = static_cast<s8>(CAPACITY(type, level));
        return true;
    };
    switch (item) {
        case RG_KOKIRI_SWORD: return equipment(EQUIP_TYPE_SWORD, EQUIP_INV_SWORD_KOKIRI);
        case RG_MIRROR_SHIELD: return equipment(EQUIP_TYPE_SHIELD, ITEM_SHIELD_MIRROR - ITEM_SHIELD_DEKU);
        case RG_IRON_BOOTS: return equipment(EQUIP_TYPE_BOOTS, ITEM_BOOTS_IRON - ITEM_BOOTS_KOKIRI);
        case RG_HOVER_BOOTS: return equipment(EQUIP_TYPE_BOOTS, ITEM_BOOTS_HOVER - ITEM_BOOTS_KOKIRI);
        case RG_FAIRY_SLINGSHOT: return ammunition(ITEM_SLINGSHOT, UPG_BULLET_BAG);
        case RG_BOMB_BAG: return ammunition(ITEM_BOMB, UPG_BOMB_BAG);
        case RG_FAIRY_BOW: return ammunition(ITEM_BOW, UPG_QUIVER);
        case RG_GORONS_BRACELET: return upgrade(UPG_STRENGTH, 1);
        case RG_SILVER_GAUNTLETS: return upgrade(UPG_STRENGTH, 2);
        case RG_GOLDEN_GAUNTLETS: return upgrade(UPG_STRENGTH, 3);
        case RG_SILVER_SCALE: return upgrade(UPG_SCALE, 1);
        case RG_GOLDEN_SCALE: return upgrade(UPG_SCALE, 2);
        case RG_MEGATON_HAMMER: return install(ITEM_HAMMER, ITEM_HAMMER, ITEM_NONE);
        case RG_BOOMERANG: return install(ITEM_BOOMERANG, ITEM_BOOMERANG, ITEM_NONE);
        case RG_LENS_OF_TRUTH: return install(ITEM_LENS, ITEM_LENS, ITEM_NONE);
        case RG_HOOKSHOT: return install(ITEM_HOOKSHOT, ITEM_HOOKSHOT, ITEM_NONE);
        case RG_LONGSHOT:
            return install(ITEM_HOOKSHOT, ITEM_LONGSHOT, ITEM_HOOKSHOT);
        default: return false;
    }
}
bool InsurancePrepareSale(const SaveContext& save, u8 step, ProgressionInsuranceEvent& purchase, Inventory& inventory) {
    const auto& rule = insuranceSteps[step];
    const auto& world = save.ship.localWorldShuffle;
    const auto& history = save.ship.progressionInsurance;
    if (history.eventCount >= std::size(history.events)) return false;

    u16 check = InsuranceFixedCheck(world, rule.fixedCheck);
    const bool diving = Flags_GetEventChkInf(EVENTCHKINF_OBTAINED_SILVER_SCALE);
    if (check == RC_GC_DARUNIAS_JOY) {
        if (history.daruniaRewardClaimed) return false;
    } else if (check == RC_ZD_DIVING_MINIGAME) {
        if (diving) return false;
    } else {
        for (size_t i = 0; i < world.placementCount; ++i) {
            const auto& placement = world.placements[i];
            if (placement.item != rule.item) continue;
            if (check != RC_UNKNOWN_CHECK || placement.collected) return false;
            check = placement.check;
        }
        if (check == RC_UNKNOWN_CHECK) return false;
    }
    purchase = {check, step, PROGRESSION_INSURANCE_SHOP};
    if (InsuranceReplacementV1(save, purchase) == RG_NONE || !InsuranceGrant(inventory, rule.item)) return false;

    auto next = history;
    next.events[next.eventCount++] = purchase;
    return ProgressionInsurance_Validate(&world, &next, diving, ProgressionInsurance_OwnsLegacyTheaterSword(&save));
}

} // namespace

extern "C" s32 ProgressionInsurance_GetOffer(u8 shop, u16* price) {
    s32 step = InsuranceOffer(gSaveContext, shop);
    ProgressionInsuranceEvent purchase{};
    auto inventory = gSaveContext.inventory;
    if (step >= 0 && !InsurancePrepareSale(gSaveContext, step, purchase, inventory)) {
        step = -2;
    }
    if (price) *price = step >= 0 ? insuranceSteps[step].price : 0;
    return step;
}

extern "C" GetItemEntry ProgressionInsurance_GetShopEntry(u8 step) {
    if (step >= std::size(insuranceSteps)) return GET_ITEM_NONE;
    return Rando::StaticData::RetrieveItem(static_cast<RandomizerGet>(insuranceSteps[step].item)).GetGIEntry_Copy();
}

extern "C" u16 ProgressionInsurance_GetPrice(u8 step) {
    return step < std::size(insuranceSteps) ? insuranceSteps[step].price : 0;
}

static void RegisterInsuranceShopMessages() {
    COND_HOOK(OnOpenText, true, [](uint16_t* textId, bool* loadFromMessageTable) {
        if (!InsuranceActive(gSaveContext)) return;
        int step = *textId - INSURANCE_SHELF_DESC_BASE;
        const bool prompt = step >= PROGRESSION_INSURANCE_STEP_COUNT;
        if (prompt) step = *textId - INSURANCE_SHELF_PROMPT_BASE;
        if (step < 0 || step >= PROGRESSION_INSURANCE_STEP_COUNT) return;
        const auto& item = Rando::StaticData::RetrieveItem(static_cast<RandomizerGet>(insuranceSteps[step].item));
        const std::string title = item.GetName().GetEnglish() + " - " + std::to_string(insuranceSteps[step].price) + " Rupees";
        const std::string text = prompt ? ShopDialogue::Purchase(title)
                                        : ShopDialogue::Description(title, insuranceSteps[step].description);
        CustomMessage message(text, text, text);
        message.Format();
        message.LoadIntoFont();
        *loadFromMessageTable = false;
    });
}

static RegisterShipInitFunc insuranceShopMessages(RegisterInsuranceShopMessages);

extern "C" u64 ProgressionInsurance_GetSlotLifetime(void) {
    return SaveManager::Instance->GetSlotLifetime(gSaveContext.fileNum);
}

extern "C" s32 ProgressionInsurance_CommitSale(u8 shop, u8 step, u16 price, u8 slot, u64 lifetime) {
    const s32 spendable = gSaveContext.rupees + std::min<s32>(0, gSaveContext.rupeeAccumulator);
    if (slot != gSaveContext.fileNum || lifetime != ProgressionInsurance_GetSlotLifetime() ||
        step >= std::size(insuranceSteps) || InsuranceOffer(gSaveContext, shop) != step ||
        price != insuranceSteps[step].price || spendable < price || CUR_CAPACITY(UPG_WALLET) < price) return false;

    auto candidate = std::make_unique<SaveContext>(gSaveContext);
    ProgressionInsuranceEvent purchase{};
    if (!InsurancePrepareSale(gSaveContext, step, purchase, candidate->inventory)) return false;
    auto& history = candidate->ship.progressionInsurance;
    history.events[history.eventCount++] = purchase;
    if (insuranceSteps[step].item == RG_LONGSHOT) {
        for (auto* equip : {&candidate->equips, &candidate->adultEquips, &candidate->childEquips}) {
            for (auto& button : equip->buttonItems) {
                if (button == ITEM_HOOKSHOT) button = ITEM_LONGSHOT;
            }
        }
    }
    candidate->rupees -= price;
    // Gameplay-thread publication without callbacks or yield points. Save workers use prior copies.
    gSaveContext = *candidate;
    return true;
}

namespace {
bool insuranceWorldGrantInProgress = false;

u32 InsuranceCapabilities() {
    const auto strength = CUR_UPG_VALUE(UPG_STRENGTH);
    const auto scale = CUR_UPG_VALUE(UPG_SCALE);
    const auto hook = INV_CONTENT(ITEM_HOOKSHOT);
    const bool owned[] = {
        CHECK_OWNED_EQUIP(EQUIP_TYPE_SWORD, EQUIP_INV_SWORD_KOKIRI) != 0,
        INV_CONTENT(ITEM_SLINGSHOT) == ITEM_SLINGSHOT && CUR_UPG_VALUE(UPG_BULLET_BAG) > 0,
        strength >= 1,
        INV_CONTENT(ITEM_BOMB) == ITEM_BOMB && CUR_UPG_VALUE(UPG_BOMB_BAG) > 0,
        INV_CONTENT(ITEM_HAMMER) == ITEM_HAMMER,
        scale >= 1,
        CHECK_OWNED_EQUIP(EQUIP_TYPE_BOOTS, ITEM_BOOTS_IRON - ITEM_BOOTS_KOKIRI) != 0,
        hook == ITEM_LONGSHOT,
        scale >= 2,
        hook == ITEM_HOOKSHOT || hook == ITEM_LONGSHOT,
        INV_CONTENT(ITEM_BOW) == ITEM_BOW && CUR_UPG_VALUE(UPG_QUIVER) > 0,
        strength >= 2,
        strength >= 3,
        INV_CONTENT(ITEM_BOOMERANG) == ITEM_BOOMERANG,
        CHECK_OWNED_EQUIP(EQUIP_TYPE_SHIELD, ITEM_SHIELD_MIRROR - ITEM_SHIELD_DEKU) != 0,
        INV_CONTENT(ITEM_LENS) == ITEM_LENS,
        CHECK_OWNED_EQUIP(EQUIP_TYPE_BOOTS, ITEM_BOOTS_HOVER - ITEM_BOOTS_KOKIRI) != 0,
    };
    static_assert(std::size(owned) == std::size(insuranceSteps));
    u32 result = 0;
    for (size_t i = 0; i < std::size(owned); ++i) {
        if (owned[i]) result |= 1u << i;
    }
    return result;
}
} // namespace

extern "C" s32 ProgressionInsurance_DefersWorldReceipt(u16 check, u16 rawItem) {
    if (!InsuranceActive(gSaveContext)) return false;
    if (check == RC_GC_DARUNIAS_JOY || check == RC_ZD_DIVING_MINIGAME) return true;
    for (const auto& step : insuranceSteps) {
        if (InsuranceWorldItemCanGrant(rawItem, step.item)) return true;
    }
    return false;
}

extern "C" GetItemEntry ProgressionInsurance_TagWorldEntry(GetItemEntry entry, u16 check, u16 rawItem) {
    if (ProgressionInsurance_DefersWorldReceipt(check, rawItem)) {
        entry.insuranceCheck = check + 1;
        entry.field |= 0x80; // The fast get-item path must give the item directly.
    }
    return entry;
}

extern "C" GetItemEntry ProgressionInsurance_FixedEntry(u16 check, u16 nativeGetItem) {
    const auto replacement = ProgressionInsurance_ReplacementForCheck(&gSaveContext, check);
    auto entry = replacement == RG_NONE ? ItemTableManager::Instance->RetrieveItemEntry(MOD_NONE, nativeGetItem)
        : Rando::StaticData::RetrieveItem(static_cast<RandomizerGet>(replacement)).GetGIEntry_Copy();
    const u16 raw = check == RC_GC_DARUNIAS_JOY ? RG_GORONS_BRACELET : RG_SILVER_SCALE;
    return ProgressionInsurance_TagWorldEntry(entry, check, raw);
}

extern "C" u32 ProgressionInsurance_BeginWorldGrant(GetItemEntry entry) {
    if (!entry.insuranceCheck || !InsuranceActive(gSaveContext)) return 0;
    insuranceWorldGrantInProgress = true;
    return InsuranceCapabilities();
}

extern "C" s32 ProgressionInsurance_SkipOwnedSwordGrant(GetItemEntry entry, u32 priorCapabilities) {
    return insuranceWorldGrantInProgress && entry.insuranceCheck && entry.modIndex == MOD_NONE &&
           entry.itemId == ITEM_SWORD_KOKIRI && (priorCapabilities & (1u << kokiriSwordStep)) &&
           ProgressionInsurance_OwnsLegacyTheaterSword(&gSaveContext);
}

extern "C" s32 ProgressionInsurance_WorldGrantInProgress(void) {
    return insuranceWorldGrantInProgress;
}

extern "C" s32 ProgressionInsurance_GrantReplacementRupee(GetItemEntry entry) {
    if (!insuranceWorldGrantInProgress || !entry.insuranceCheck || entry.modIndex != MOD_NONE) return false;
    s32 value;
    switch (entry.itemId) {
        case ITEM_RUPEE_GREEN: value = 1; break;
        case ITEM_RUPEE_BLUE: value = 5; break;
        case ITEM_RUPEE_RED: value = 20; break;
        default: return false;
    }
    if (!ForestSwordQuest_RequiresWallet() || Flags_GetRandomizerInf(RAND_INF_HAS_WALLET)) {
        // SaveBase persists carried rupees, not the HUD's pending accumulator.
        gSaveContext.rupees = std::min<s32>(CUR_CAPACITY(UPG_WALLET), gSaveContext.rupees + value);
    }
    return true;
}

extern "C" void ProgressionInsurance_FinishWorldGrant(PlayState* play, GetItemEntry entry, u32 priorCapabilities) {
    if (!insuranceWorldGrantInProgress || !entry.insuranceCheck) return;
    const u16 check = entry.insuranceCheck - 1;
    auto& history = gSaveContext.ship.progressionInsurance;
    auto& world = gSaveContext.ship.localWorldShuffle;
    u16 raw = RG_NONE;
    if (check == RC_GC_DARUNIAS_JOY) {
        history.daruniaRewardClaimed = true;
        raw = RG_GORONS_BRACELET;
    } else if (check == RC_ZD_DIVING_MINIGAME && !InsuranceFindPlacement(world, check)) {
        Flags_SetEventChkInf(EVENTCHKINF_OBTAINED_SILVER_SCALE);
        raw = RG_SILVER_SCALE;
    } else {
        for (u16 i = 0; i < world.placementCount; ++i) {
            auto& placement = world.placements[i];
            if (placement.check != check) continue;
            placement.collected = true;
            if (check == RC_ZD_DIVING_MINIGAME) Flags_SetEventChkInf(EVENTCHKINF_OBTAINED_SILVER_SCALE);
            raw = placement.item;
            const auto flags = Rando::StaticData::GetLocation(static_cast<RandomizerCheck>(check))->GetCollectionCheck();
            if (flags.scene == play->sceneNum) {
                if (flags.type == SPOILER_CHK_COLLECTABLE) Flags_SetCollectible(play, flags.flag);
                if (flags.type == SPOILER_CHK_CHEST && play->sceneNum != SCENE_GROTTOS) {
                    Flags_SetTreasure(play, flags.flag);
                }
            }
            break;
        }
    }
    u32 added = InsuranceCapabilities() & ~priorCapabilities;
    // Longshot satisfies the base capability too, but a single grant only records its actual tier.
    if (added & (1u << 7)) added &= ~(1u << 9);
    if (ProgressionInsurance_ReplacementForCheck(&gSaveContext, check) == RG_NONE &&
        history.eventCount < std::size(history.events)) {
        for (size_t i = std::size(insuranceSteps); i-- > 0;) {
            if (!(added & (1u << i)) || !InsuranceWorldItemCanGrant(raw, insuranceSteps[i].item)) continue;
            auto next = history;
            next.events[next.eventCount++] = {check, static_cast<u8>(i), PROGRESSION_INSURANCE_WORLD};
            if (ProgressionInsurance_Validate(&world, &next, Flags_GetEventChkInf(EVENTCHKINF_OBTAINED_SILVER_SCALE),
                                              ProgressionInsurance_OwnsLegacyTheaterSword(&gSaveContext))) {
                history = next;
            }
            break;
        }
    }
    insuranceWorldGrantInProgress = false;
}
