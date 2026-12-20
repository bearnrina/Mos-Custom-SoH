#include <chrono>
#include "Enhancements/ExtraModes/FishCodec.h"
#include "soh/Enhancements/SkulltulaShuffleRules.h"
#include "Enhancements/ExtraModes/LoachCodec.h"
#include <ship/Context.h>
#include <fstream>
#include <filesystem>
#include <array>
#include <algorithm>
#include <mutex>
#ifdef _WIN32
#include <io.h>
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#elif !defined(__SWITCH__) && !defined(__WIIU__)
#include <unistd.h>
#endif
#include <spdlog/spdlog.h>
#include <libultraship/bridge/consolevariablebridge.h>

#include "SaveManager.h"
#include "Enhancements/ExtraModes/Gregforce.h"
#include "Enhancements/NewGameConfig.h"
#include "Enhancements/randomizer/GoronKeyRingsShop.h"
#include "Enhancements/randomizer/ProgressionInsurance.h"
#include "Enhancements/randomizer/LocalWorldShuffle.h"
#include <stdexcept>
#include <cerrno>
#include <random>
#include "OTRGlobals.h"
#include "Enhancements/game-interactor/GameInteractor.h"
#include "Enhancements/randomizer/SeedContext.h"
#include "Enhancements/randomizer/entrance.h"
#include "Enhancements/randomizer/dungeon.h"
#include "Enhancements/randomizer/trial.h"
#include "soh/util.h"
#include "Enhancements/randomizer/hint.h"
#include "soh/Enhancements/randomizer/settings.h"
#include "ResourceManagerHelpers.h"
#include "soh/SohGui/SohGui.hpp"

extern "C" {
#include "z64.h"
#include "functions.h"
#include "macros.h"
#include <variables.h>
}
#include "Enhancements/ExtraModes/LoachRules.h"
#ifdef MO_LH5
#include "Enhancements/ExtraModes/LoachPondState.h"
#endif

extern "C" SaveContext gSaveContext;
using namespace std::string_literals;

#if defined(__WIIU__) || defined(__SWITCH__)
// std::filesystem::copy_file doesn't work properly with the Wii U's toolchain atm
int copy_file(const char* src, const char* dst) {
    alignas(0x40) uint8_t buf[4096];
    FILE* r = fopen(src, "r");
    if (!r) {
        return -1;
    }
    FILE* w = fopen(dst, "w");
    if (!w) {
        return -2;
    }

    size_t res;
    while ((res = fread(buf, 1, sizeof(buf), r)) > 0) {
        if (fwrite(buf, 1, res, w) != res) {
            break;
        }
    }

    fclose(r);
    fclose(w);
    return res >= 0 ? 0 : res;
}
#endif

// Write to temp file and only swap once fully on disk
static bool WriteFileSafely(const std::filesystem::path& fileName, const std::filesystem::path& tempBase,
                            const std::string& contents, bool createOnly = false) {
    auto tempFile = tempBase;
    if (createOnly) {
        // Keep simultaneous creation attempts from truncating each other's temp.
        // PID separates live processes; the counter separates attempts in this process.
        static std::atomic<uint64_t> serial{0};
#ifdef _WIN32
        const auto pid = GetCurrentProcessId();
#elif !defined(__SWITCH__) && !defined(__WIIU__)
        const auto pid = getpid();
#else
        const int pid = 0; // Create-only publication below is unsupported on these platforms.
#endif
        tempFile += ".create-" + std::to_string(pid) + "-" + std::to_string(++serial);
    }
#ifdef _WIN32
    FILE* w = _wfopen(tempFile.c_str(), L"wb");
#else
    FILE* w = fopen(tempFile.c_str(), "wb");
#endif
    bool written =
        w != nullptr && fwrite(contents.c_str(), 1, contents.length(), w) == contents.length() && fflush(w) == 0;
    // Push data from OS cache to disk. Without this system crash after rename can leave file at full size but zeroed
#ifdef _WIN32
    written = written && _commit(_fileno(w)) == 0;
#elif !defined(__SWITCH__) && !defined(__WIIU__)
    written = written && fsync(fileno(w)) == 0;
#endif
    if (w != nullptr) {
        written = fclose(w) == 0 && written;
    }

    std::error_code ec;
    if (!written) {
        SPDLOG_ERROR("Failed to write {}, keeping previous {}", tempFile.string(), fileName.string());
        std::filesystem::remove(tempFile, ec);
        return false;
    }
    if (createOnly) {
#ifdef _WIN32
        // No MOVEFILE_REPLACE_EXISTING: a raced occupied slot is never overwritten.
        if (!MoveFileExW(tempFile.c_str(), fileName.c_str(), MOVEFILE_WRITE_THROUGH))
            ec = std::error_code(GetLastError(), std::system_category());
#elif !defined(__SWITCH__) && !defined(__WIIU__)
        // Same-directory hard-link publication is atomic and fails on EEXIST.
        if (link(tempFile.c_str(), fileName.c_str()) != 0)
            ec = std::error_code(errno, std::generic_category());
#else
        ec = std::make_error_code(std::errc::operation_not_supported);
#endif
        if (ec) {
            SPDLOG_ERROR("Create-only publication refused: {}", ec.message());
            std::error_code cleanup;
            std::filesystem::remove(tempFile, cleanup);
            return false;
        }
        std::filesystem::remove(tempFile, ec); // POSIX unlink; Windows already moved it.
        return true;
    }
#if defined(__SWITCH__) || defined(__WIIU__)
    std::filesystem::remove(fileName, ec);
    copy_file(tempFile.c_str(), fileName.c_str());
    std::filesystem::remove(tempFile, ec);
#else
    std::filesystem::rename(tempFile, fileName, ec);
    if (ec) {
        SPDLOG_ERROR("Failed to replace {}: {}", fileName.string(), ec.message());
        std::filesystem::remove(tempFile, ec);
        return false;
    }
#endif
    return true;
}

void SaveManager::WriteSaveFile(const std::filesystem::path& savePath, const uintptr_t addr, void* dramAddr,
                                const size_t size) {
    std::ofstream saveFile = std::ofstream(savePath, std::fstream::in | std::fstream::out | std::fstream::binary);
    saveFile.seekp(addr);
    saveFile.write((char*)dramAddr, size);
    saveFile.close();
}

void SaveManager::ReadSaveFile(std::filesystem::path savePath, uintptr_t addr, void* dramAddr, size_t size) {
    std::ifstream saveFile = std::ifstream(savePath, std::fstream::in | std::fstream::out | std::fstream::binary);

    // If the file doesn't exist, initialize DRAM
    if (saveFile.good()) {
        saveFile.seekg(addr);
        saveFile.read((char*)dramAddr, size);
    } else {
        memset(dramAddr, 0, size);
    }

    saveFile.close();
}

std::filesystem::path SaveManager::GetFileName(int fileNum) {
    const std::filesystem::path sSavePath(Ship::Context::GetPathRelativeToAppDirectory("Save"));
    return sSavePath / ("file" + std::to_string(fileNum + 1) + ".sav");
}

std::filesystem::path SaveManager::GetFileTempName(int fileNum) {
    const std::filesystem::path sSavePath(Ship::Context::GetPathRelativeToAppDirectory("Save"));
    return sSavePath / ("file" + std::to_string(fileNum + 1) + ".temp");
}

std::vector<RandomizerHint> Rando::StaticData::oldVerHintOrder{
    RH_COLOSSUS_GOSSIP_STONE,
    RH_DMC_GOSSIP_STONE,
    RH_DMC_UPPER_GROTTO_GOSSIP_STONE,
    RH_DMT_GOSSIP_STONE,
    RH_DMT_STORMS_GROTTO_GOSSIP_STONE,
    RH_DODONGOS_CAVERN_GOSSIP_STONE,
    RH_ZF_FAIRY_GOSSIP_STONE,
    RH_GC_MAZE_GOSSIP_STONE,
    RH_GC_MEDIGORON_GOSSIP_STONE,
    RH_GV_GOSSIP_STONE,
    RH_GRAVEYARD_GOSSIP_STONE,
    RH_HC_MALON_GOSSIP_STONE,
    RH_HC_ROCK_WALL_GOSSIP_STONE,
    RH_HC_STORMS_GROTTO_GOSSIP_STONE,
    RH_HF_COW_GROTTO_GOSSIP_STONE,
    RH_HF_NEAR_MARKET_GROTTO_GOSSIP_STONE,
    RH_HF_OPEN_GROTTO_GOSSIP_STONE,
    RH_HF_SOUTHEAST_GROTTO_GOSSIP_STONE,
    RH_ZF_JABU_GOSSIP_STONE,
    RH_KF_DEKU_TREE_LEFT_GOSSIP_STONE,
    RH_KF_DEKU_TREE_RIGHT_GOSSIP_STONE,
    RH_KF_GOSSIP_STONE,
    RH_KF_STORMS_GROTTO_GOSSIP_STONE,
    RH_KAK_OPEN_GROTTO_GOSSIP_STONE,
    RH_LH_LAB_GOSSIP_STONE,
    RH_LH_SOUTHEAST_GOSSIP_STONE,
    RH_LH_SOUTHWEST_GOSSIP_STONE,
    RH_LW_GOSSIP_STONE,
    RH_LW_NEAR_SHORTCUTS_GROTTO_GOSSIP_STONE,
    RH_SFM_MAZE_NEAR_LW_GOSSIP_STONE,
    RH_SFM_MAZE_CENTER_GOSSIP_STONE,
    RH_SFM_SARIA_GOSSIP_STONE,
    RH_TOT_LEFT_CENTER_GOSSIP_STONE,
    RH_TOT_LEFTMOST_GOSSIP_STONE,
    RH_TOT_RIGHT_CENTER_GOSSIP_STONE,
    RH_TOT_RIGHTMOST_GOSSIP_STONE,
    RH_ZD_GOSSIP_STONE,
    RH_ZR_NEAR_DOMAIN_GOSSIP_STONE,
    RH_ZR_NEAR_GROTTOS_GOSSIP_STONE,
    RH_ZR_OPEN_GROTTO_GOSSIP_STONE,
};

uint16_t Rando::StaticData::oldVerGossipStoneStart = 706;


namespace {
struct ConfigRefusal : std::runtime_error { using std::runtime_error::runtime_error; };

bool ConfigsEqual(const NewGameConfigSaveData& a, const NewGameConfigSaveData& b) {
    const u8 aVersion = a.sectionVersion ? a.sectionVersion : NEW_GAME_CONFIG_VERSION;
    const u8 bVersion = b.sectionVersion ? b.sectionVersion : NEW_GAME_CONFIG_VERSION;
    if (aVersion != bVersion) return false;
    return a.policy == b.policy && a.itemShuffle == b.itemShuffle && a.enemyShuffle == b.enemyShuffle &&
           a.bankHylia == b.bankHylia && a.mapMania == b.mapMania && a.itemBackend == b.itemBackend &&
           a.itemRulesVersion == b.itemRulesVersion && a.enemyBackend == b.enemyBackend &&
           a.customShopItems == b.customShopItems && a.requireChildWallet == b.requireChildWallet &&
           a.enemyRulesVersion == b.enemyRulesVersion && a.enemySeed == b.enemySeed &&
           a.skulltulaRulesVersion == b.skulltulaRulesVersion && a.skulltulaSeed == b.skulltulaSeed &&
           a.skulltulaMasterQuest == b.skulltulaMasterQuest &&
           a.worldShuffle == b.worldShuffle && a.worldRulesVersion == b.worldRulesVersion &&
           a.worldPermutation == b.worldPermutation && a.worldSeed == b.worldSeed &&
           memcmp(a.worldAssignments, b.worldAssignments, sizeof(a.worldAssignments)) == 0 &&
           a.worldMasterQuest == b.worldMasterQuest && a.dungeonMqMask == b.dungeonMqMask &&
           a.gregforceEnabled == b.gregforceEnabled && a.dungeonLayout == b.dungeonLayout &&
           a.gregforceSeed == b.gregforceSeed && a.loachEnabled == b.loachEnabled;
}

// Read wide integers before narrowing: JSON booleans/floats/strings are not enums.
uint64_t ConfigInteger(const nlohmann::json& object, const char* key, uint64_t maximum) {
    if (!object.is_object() || !object.contains(key)) throw ConfigRefusal("Missing configuration field.");
    const auto& v = object.at(key);
    if (!v.is_number_integer() || (!v.is_number_unsigned() && v.get<int64_t>() < 0))
        throw ConfigRefusal("Configuration fields must be nonnegative integers.");
    const auto value = v.get<uint64_t>();
    if (value > maximum) throw ConfigRefusal("Configuration field is outside its supported range.");
    return value;
}

NewGameConfigSaveData ParseNewGameConfig(const nlohmann::json& section) {
    const auto wireVersion = ConfigInteger(section, "version", UINT32_MAX);
    // The old reader must refuse a Hunt file, even if it ignores unknown optional sections.
    const auto sectionVersion = wireVersion == 10 ? ConfigInteger(section,"shuffleVersion",9) : wireVersion;
    if (wireVersion != 10 && section.contains("shuffleVersion")) throw ConfigRefusal("Invalid Hunt envelope.");
    if (sectionVersion < NEW_GAME_CONFIG_VERSION || sectionVersion > NEW_GAME_CONFIG_VERSION_V9)
        throw ConfigRefusal("This save uses an unsupported new-game configuration version.");
    if (!section.contains("data") || !section.at("data").is_object())
        throw ConfigRefusal("New-game configuration data must be an object.");
    const auto& d = section.at("data");
    NewGameConfigSaveData c{};
    c.policy = static_cast<u8>(ConfigInteger(d, "policy", NEW_GAME_CONFIG_LOCKED));
    c.itemShuffle = static_cast<u8>(ConfigInteger(d, "itemShuffle", NEW_GAME_CONFIG_GLOBAL));
    c.enemyShuffle = static_cast<u8>(ConfigInteger(d, "enemyShuffle", NEW_GAME_CONFIG_GLOBAL));
    c.bankHylia = static_cast<u8>(ConfigInteger(d, "bankHylia", NEW_GAME_CONFIG_ON));
    c.mapMania = static_cast<u8>(ConfigInteger(d, "mapMania", NEW_GAME_CONFIG_ON));
    c.itemBackend = static_cast<u16>(ConfigInteger(d, "itemBackend", UINT16_MAX));
    c.itemRulesVersion = static_cast<u16>(ConfigInteger(d, "itemRulesVersion", UINT16_MAX));
    c.enemyBackend = static_cast<u16>(ConfigInteger(d, "enemyBackend", UINT16_MAX));
    c.enemyRulesVersion = static_cast<u16>(ConfigInteger(d, "enemyRulesVersion", UINT16_MAX));
    c.sectionVersion = static_cast<u8>(sectionVersion);
    c.loachEnabled = wireVersion == 10;
    if (sectionVersion == NEW_GAME_CONFIG_VERSION_V9) {
        if (!d.contains("gregforceEnabled") || !d.at("gregforceEnabled").is_boolean() ||
            !d.at("gregforceEnabled").get<bool>())
            throw ConfigRefusal("Version 9 requires Gregforce enabled.");
        c.gregforceEnabled = NEW_GAME_CONFIG_ON;
        c.dungeonLayout = static_cast<u8>(ConfigInteger(d, "dungeonLayout", NEW_GAME_DUNGEON_MIXED));
    } else if (d.contains("gregforceEnabled") || d.contains("dungeonLayout") || d.contains("gregforceSeed")) {
        throw ConfigRefusal("Gregforce settings require configuration version 9.");
    }
    if (NewGameConfig_HasMixedLayout(&c))
        c.dungeonMqMask = static_cast<u16>(ConfigInteger(d, "dungeonMqMask", NEW_GAME_DUNGEON_MQ_MASK));
    else if (d.contains("dungeonMqMask"))
        throw ConfigRefusal("Dungeon layout mask requires a Mixed configuration.");
    const bool hybrid = sectionVersion == NEW_GAME_CONFIG_VERSION_V4;
    if (sectionVersion >= NEW_GAME_CONFIG_VERSION_V5) {
        c.skulltulaRulesVersion = static_cast<u8>(ConfigInteger(d, "skulltulaRulesVersion", NEW_GAME_SKULLTULA_RULES_V2));
        // World fields are parsed below. Determine Skulltula ownership from
        // the component selections already loaded from this section.
        if (!c.itemShuffle && !c.enemyShuffle &&
            (sectionVersion == NEW_GAME_CONFIG_VERSION_V5 || c.skulltulaRulesVersion != 0)) {
            c.skulltulaSeed = static_cast<u32>(ConfigInteger(d, "skulltulaSeed", UINT32_MAX));
            c.skulltulaMasterQuest = static_cast<u8>(ConfigInteger(d, "skulltulaMasterQuest", 1));
        } else if (d.contains("skulltulaSeed") || d.contains("skulltulaMasterQuest")) {
            throw ConfigRefusal("Unexpected independent Skulltula seed or layout.");
        }
    }
    if (sectionVersion >= NEW_GAME_CONFIG_VERSION_V6) {
        c.worldShuffle = static_cast<u8>(ConfigInteger(d, "worldShuffle",
            sectionVersion >= NEW_GAME_CONFIG_VERSION_V7 ? NEW_GAME_CONFIG_GLOBAL : NEW_GAME_CONFIG_LOCAL));
        const bool global = sectionVersion == NEW_GAME_CONFIG_VERSION_V7 ||
                            (NewGameConfig_HasMixedLayout(&c) && c.worldShuffle == NEW_GAME_CONFIG_GLOBAL);
        c.worldRulesVersion = static_cast<u8>(ConfigInteger(d, "worldRulesVersion", NEW_GAME_WORLD_RULES_V3));
        if (global || NewGameConfig_HasConsolidatedWorld(&c)) {
            if (d.contains("worldPermutation") || !d.contains("worldAssignments") ||
                !d.at("worldAssignments").is_array() || d.at("worldAssignments").size() != NEW_GAME_GLOBAL_WORLD_PAIR_COUNT)
                throw ConfigRefusal("Invalid World Shuffle assignment array.");
            const auto& assignments = d.at("worldAssignments");
            for (size_t i = 0; i < assignments.size(); ++i) {
                const auto& id = assignments[i];
                if (!id.is_number_integer() || (!id.is_number_unsigned() && id.get<int64_t>() < 0) ||
                    id.get<uint64_t>() >= NEW_GAME_GLOBAL_WORLD_PAIR_COUNT)
                    throw ConfigRefusal("Invalid World Shuffle destination ID.");
                c.worldAssignments[i] = id.get<u8>();
            }
        } else {
            if (d.contains("worldAssignments")) throw ConfigRefusal("Global World Shuffle data requires configuration version 7.");
            c.worldPermutation = static_cast<u8>(ConfigInteger(d, "worldPermutation", NEW_GAME_WORLD_PERMUTATION_COUNT - 1));
        }
        if (NewGameConfig_IsWorldOnly(&c)) {
            c.worldSeed = static_cast<u32>(ConfigInteger(d, "worldSeed", UINT32_MAX));
            c.worldMasterQuest = static_cast<u8>(ConfigInteger(d, "worldMasterQuest", 1));
        } else if (d.contains("worldSeed") || d.contains("worldMasterQuest")) {
            throw ConfigRefusal("Unexpected independent World seed or layout.");
        }
    } else if (d.contains("worldShuffle") || d.contains("worldRulesVersion") || d.contains("worldPermutation") ||
               d.contains("worldSeed") || d.contains("worldMasterQuest") || d.contains("worldAssignments")) {
        throw ConfigRefusal("World Shuffle data requires configuration version 6.");
    }
    const bool enemyOnly = !c.itemShuffle && (hybrid || (sectionVersion >= NEW_GAME_CONFIG_VERSION_V5 && c.enemyShuffle));
    const bool payloadFree = enemyOnly || NewGameConfig_IsSkulltulaOnly(&c) || NewGameConfig_IsWorldOnly(&c);
    if (sectionVersion >= NEW_GAME_CONFIG_VERSION_V2 && !payloadFree) {
        c.customShopItems = static_cast<u8>(ConfigInteger(d, "customShopItems", NEW_GAME_CONFIG_ON));
    }
    if (sectionVersion >= NEW_GAME_CONFIG_VERSION_V3 && (!payloadFree || d.contains("requireChildWallet"))) {
        c.requireChildWallet = static_cast<u8>(ConfigInteger(d, "requireChildWallet", NEW_GAME_CONFIG_ON));
    }
    if (enemyOnly) {
        c.enemySeed = static_cast<u32>(ConfigInteger(d, "enemySeed", UINT32_MAX));
    } else if (d.contains("enemySeed")) {
        throw ConfigRefusal("Unexpected independent enemy seed.");
    }
    if (NewGameConfig_GregforceOwnsSeed(&c))
        c.gregforceSeed = static_cast<u32>(ConfigInteger(d, "gregforceSeed", UINT32_MAX));
    else if (d.contains("gregforceSeed"))
        throw ConfigRefusal("Unexpected independent Gregforce seed.");
    return c;
}

std::unique_ptr<LocalWorldShuffleSaveData> ParseLockedLocalWorld(const nlohmann::json& section, const NewGameConfigSaveData& config) {
    const u16 rules = NewGameConfig_LocalWorldRules(&config);
    static_assert(LOCAL_WORLD_SHUFFLE_VERSION == 4, "Review rules-1 compatibility before changing the Local World schema.");
    if (ConfigInteger(section, "version", UINT32_MAX) != LOCAL_WORLD_SHUFFLE_VERSION)
        throw ConfigRefusal("Locked Local requires Local World payload schema v4.");
    if (!section.contains("data") || !section.at("data").is_object())
        throw ConfigRefusal("Missing Local World payload.");
    const auto& d = section.at("data");
    auto data = std::make_unique<LocalWorldShuffleSaveData>();
    data->state = static_cast<u8>(ConfigInteger(d, "state", LOCAL_WORLD_SHUFFLE_FAILED));
    data->masterQuest = static_cast<u8>(ConfigInteger(d, "masterQuest", 1));
    data->forestSwordQuest = static_cast<u8>(ConfigInteger(d, "forestSwordQuest", 1));
    data->startingHearts = static_cast<u8>(ConfigInteger(d, "startingHearts", 5));
    data->seed = static_cast<u32>(ConfigInteger(d, "seed", UINT32_MAX));
    data->seedRating = static_cast<u8>(ConfigInteger(d, "seedRating", LOCAL_WORLD_RATING_UNVERIFIED));
    data->npcPrizesEnabled = static_cast<u8>(ConfigInteger(d, "npcPrizesEnabled", 1));
    data->placementCount = static_cast<u16>(ConfigInteger(d, "placementCount", LOCAL_WORLD_SHUFFLE_MAX_CHECKS));
    if (!d.contains("placements") || !d.at("placements").is_array() ||
        d.at("placements").size() != data->placementCount ||
        !d.contains("npcRepeatPrizes") || !d.at("npcRepeatPrizes").is_array() ||
        d.at("npcRepeatPrizes").size() != LOCAL_WORLD_NPC_REPEAT_PRIZE_COUNT)
        throw ConfigRefusal("Local World array lengths do not match the schema.");
    for (size_t i = 0; i < data->placementCount; ++i) {
        const auto& p = d.at("placements").at(i);
        auto& v = data->placements[i];
        v.check = static_cast<u16>(ConfigInteger(p, "check", UINT16_MAX));
        v.item = static_cast<u16>(ConfigInteger(p, "item", UINT16_MAX));
        v.collected = static_cast<u8>(ConfigInteger(p, "collected", 1));
        v.childAccessible = static_cast<u8>(ConfigInteger(p, "childAccessible", 1));
        v.adultAccessible = static_cast<u8>(ConfigInteger(p, "adultAccessible", 1));
    }
    for (size_t i = 0; i < LOCAL_WORLD_NPC_REPEAT_PRIZE_COUNT; ++i) {
        const nlohmann::json value = {{"item", d.at("npcRepeatPrizes").at(i)}};
        data->npcRepeatPrizes[i] = static_cast<u16>(ConfigInteger(value, "item", UINT16_MAX));
    }
    if (data->npcPrizesEnabled != 1 || !LocalWorldShuffle_ValidateData(data.get(), rules, &config))
        throw ConfigRefusal("Locked Local requires a valid READY rules-1 Local World table.");
    return data;
}

ProgressionInsuranceSaveData ParseProgressionInsurance(const nlohmann::json& section) {
    if (ConfigInteger(section, "version", UINT32_MAX) != PROGRESSION_INSURANCE_VERSION ||
        !section.contains("data") || !section.at("data").is_object())
        throw ConfigRefusal("Unsupported Progression Insurance section.");
    const auto& data = section.at("data");
    ProgressionInsuranceSaveData history{};
    history.daruniaRewardClaimed = static_cast<u8>(ConfigInteger(data, "daruniaRewardClaimed", 1));
    if (!data.contains("events") || !data.at("events").is_array() ||
        data.at("events").size() > PROGRESSION_INSURANCE_STEP_COUNT)
        throw ConfigRefusal("Invalid Progression Insurance event count.");
    const auto& events = data.at("events");
    history.eventCount = static_cast<u8>(events.size());
    for (size_t i = 0; i < events.size(); ++i) {
        const auto& event = events.at(i);
        auto& receipt = history.events[i];
        receipt.stepId = static_cast<u8>(ConfigInteger(event, "stepId", PROGRESSION_INSURANCE_STEP_COUNT - 1));
        receipt.kind = static_cast<u8>(ConfigInteger(event, "kind", PROGRESSION_INSURANCE_SHOP));
        receipt.checkId = static_cast<u16>(ConfigInteger(event, "checkId", UINT16_MAX));
    }
    return history;
}

constexpr size_t divingEventWord = EVENTCHKINF_OBTAINED_SILVER_SCALE >> 4;
constexpr u16 divingEventMask = 1u << (EVENTCHKINF_OBTAINED_SILVER_SCALE & 0xf);

bool EquipmentCountsMatch(u16 mask, const EquipmentCountsSaveData& counts) {
    return ((mask & Inventory_EquipmentStackMask(ITEM_SHIELD_DEKU)) != 0) == (counts.dekuShield != 0) &&
           ((mask & Inventory_EquipmentStackMask(ITEM_SHIELD_HYLIAN)) != 0) == (counts.hylianShield != 0) &&
           ((mask & Inventory_EquipmentStackMask(ITEM_TUNIC_GORON)) != 0) == (counts.goronTunic != 0) &&
           ((mask & Inventory_EquipmentStackMask(ITEM_TUNIC_ZORA)) != 0) == (counts.zoraTunic != 0);
}

EquipmentCountsSaveData ParseEquipmentCounts(const nlohmann::json& base) {
    if (!base.contains("data") || !base.at("data").is_object() ||
        !base.at("data").contains("inventory") || !base.at("data").at("inventory").is_object()) {
        throw ConfigRefusal("Base v5 inventory is missing.");
    }
    const auto& inventory = base.at("data").at("inventory");
    if (!inventory.contains("equipmentCounts") || !inventory.at("equipmentCounts").is_object() ||
        inventory.at("equipmentCounts").size() != 4) {
        throw ConfigRefusal("Base v5 requires four equipment counts.");
    }
    const auto& fields = inventory.at("equipmentCounts");
    const EquipmentCountsSaveData counts = {
        static_cast<u16>(ConfigInteger(fields, "dekuShield", UINT16_MAX)),
        static_cast<u16>(ConfigInteger(fields, "hylianShield", UINT16_MAX)),
        static_cast<u16>(ConfigInteger(fields, "goronTunic", UINT16_MAX)),
        static_cast<u16>(ConfigInteger(fields, "zoraTunic", UINT16_MAX)),
    };
    if (!EquipmentCountsMatch(static_cast<u16>(ConfigInteger(inventory, "equipment", UINT16_MAX)), counts)) {
        throw ConfigRefusal("Equipment quantities conflict with ownership.");
    }
    return counts;
}

constexpr char equipmentShopRestockSection[] = "equipmentShopRestock";
constexpr std::array<const char*, EQUIPMENT_SHELF_COUNT> equipmentShopShelfKeys = {
    "kokiriDekuShield", "kakarikoHylianShield", "marketHylianShield", "goronTunic", "zoraTunic",
};

std::array<u32, EQUIPMENT_SHELF_COUNT> ParseEquipmentShopRestock(const nlohmann::json& section) {
    if (ConfigInteger(section, "version", UINT32_MAX) != 1 ||
        !section.contains("data") || !section.at("data").is_object() ||
        section.at("data").size() != equipmentShopShelfKeys.size()) {
        throw ConfigRefusal("Invalid equipment shop restock section.");
    }
    const auto& data = section.at("data");
    std::array<u32, EQUIPMENT_SHELF_COUNT> remaining{};
    for (size_t shelf = 0; shelf < remaining.size(); ++shelf) {
        remaining[shelf] = static_cast<u32>(ConfigInteger(data, equipmentShopShelfKeys[shelf],
                                                         EQUIPMENT_SHOP_RESTOCK_TICKS));
    }
    return remaining;
}

static int GregforceReadNumber(const nlohmann::json& data, const char* key, int fallback, int maximum) {
    if (!data.contains(key)) return fallback;
    const auto& value = data.at(key);
    if (!value.is_number_integer() || value < 0 || value > maximum) {
        throw ConfigRefusal(std::string("Invalid GREGFORCE field: ") + key);
    }
    return value.get<int>();
}

static bool ReadGregforceIdentity(const nlohmann::json& save, const NewGameConfigSaveData& config) {
    try {
        const int questId = save.value("questId", -1);
        const auto& sections = save.at("sections");
        const auto& base = sections.at("base").at("data");
        const bool legacyGreg = base.value("isGregforce", false);
        const bool hasGregSections = sections.contains("gregIntroduction") || sections.contains("gregQuest");
        const bool combined = questId == QUEST_LOCAL_WORLD_SHUFFLE && NewGameConfig_GregforceEnabled(&config);
        if (combined && (legacyGreg || !sections.contains("gregIntroduction") || !sections.contains("gregQuest")))
            throw ConfigRefusal("Missing or conflicting Shuffle Mode Gregforce progress.");
        if (!combined && questId != QUEST_GREGFORCE && !legacyGreg && !hasGregSections) return false;
        if (!combined && questId != QUEST_GREGFORCE && !legacyGreg)
            throw ConfigRefusal("Gregforce progress has no unambiguous Gregforce identity.");
        if (!save.at("version").is_number_integer() || save.at("version") != 1) {
            throw ConfigRefusal("Unsupported GREGFORCE save format");
        }
        if (!combined && ((questId != -1 && questId != QUEST_GREGFORCE) ||
            (base.contains("isGregforce") && !legacyGreg) || base.value("isMasterQuest", false) ||
            save.value("fileType", static_cast<int>(FILE_TYPE_SAVE_VANILLA)) != FILE_TYPE_SAVE_VANILLA ||
            sections.contains("localWorldShuffle") || sections.contains("newGameConfig") ||
            (sections.contains("randomizer") && !sections.at("randomizer").at("data").empty()))) {
            throw ConfigRefusal("Conflicting GREGFORCE quest markers");
        }
        if (sections.contains("localDungeonShuffle") &&
            sections.at("localDungeonShuffle").at("data").value("state", 0) != LOCAL_DUNGEON_SHUFFLE_OFF) {
            throw ConfigRefusal("GREGFORCE save contains active dungeon shuffle data");
        }
        if (sections.contains("gregIntroduction")) {
            const auto& section = sections.at("gregIntroduction");
            if (section.at("version") != 1 || !section.at("data").is_object()) {
                throw ConfigRefusal("Unsupported GREGFORCE introduction section");
            }
            GregforceReadNumber(section.at("data"), "completed", 0, 1);
        }
        if (sections.contains("gregQuest")) {
            const auto& section = sections.at("gregQuest");
            const int version = GregforceReadNumber(section, "version", 0, 3);
            const auto& data = section.at("data");
            if ((version != 1 && version != 2 && version != 3) || (combined && version != 3) || !data.is_object()) {
                throw ConfigRefusal("Unsupported GREGFORCE progress section");
            }
            const int fragments = GregforceReadNumber(data, "fragmentFlags", 0, 7);
            GregforceReadNumber(data, "hintIntroSeen", 0, 1);
            if (version == 3) {
                GregforceReadNumber(data, "fragmentsUnlocked", 0, 1);
                const int acknowledged = GregforceReadNumber(data, "acknowledgedFragments", 0, 7);
                if (acknowledged & ~fragments) {
                    throw ConfigRefusal("GREGFORCE acknowledgment includes an unowned fragment");
                }
            }
            if (version >= 2) {
                const int initialized = GregforceReadNumber(data, "locationsInitialized", 0, 1);
                if (combined && initialized != 1)
                    throw ConfigRefusal("Shuffle Mode Gregforce assignments must be initialized.");
                for (const char* key : { "forestLocation", "fireLocation", "waterLocation" }) {
                    const int location = GregforceReadNumber(data, key, 255, 255);
                    if (location > 3 && (initialized || location != 255)) {
                        throw ConfigRefusal("Invalid GREGFORCE location assignment");
                    }
                }
            }
        }
    } catch (const ConfigRefusal&) {
        throw;
    } catch (const std::exception& e) {
        throw ConfigRefusal(std::string("Unreadable quest identity or GREGFORCE data: ") + e.what());
    }
    return save.value("questId", -1) != QUEST_LOCAL_WORLD_SHUFFLE;
}

static void InitializeGregforceLocations() {
    auto& data = gSaveContext.ship;
    if (data.gregLocationsInitialized) return;
    std::random_device entropy;
    std::uniform_int_distribution<int> location(0, 3);
    // Retain valid partial assignments in older saves; assign only missing values.
    if (data.gregForestLocation == 0xFF) data.gregForestLocation = static_cast<u8>(location(entropy));
    if (data.gregFireLocation == 0xFF) data.gregFireLocation = static_cast<u8>(location(entropy));
    if (data.gregWaterLocation == 0xFF) data.gregWaterLocation = static_cast<u8>(location(entropy));
    data.gregLocationsInitialized = 1;
}

static void LoadGregforceProgress(bool hasLocations) {
    if (!Gregforce_IsActive()) return;
    auto& data = gSaveContext.ship;
    SaveManager::Instance->LoadData("fragmentFlags", data.gregFragmentFlags, static_cast<u8>(0));
    SaveManager::Instance->LoadData("hintIntroSeen", data.gregHintIntroSeen, static_cast<u8>(0));
    data.gregAcknowledgedFragments = 0;
    if (hasLocations) {
        SaveManager::Instance->LoadData("forestLocation", data.gregForestLocation, static_cast<u8>(0xFF));
        SaveManager::Instance->LoadData("fireLocation", data.gregFireLocation, static_cast<u8>(0xFF));
        SaveManager::Instance->LoadData("waterLocation", data.gregWaterLocation, static_cast<u8>(0xFF));
        SaveManager::Instance->LoadData("locationsInitialized", data.gregLocationsInitialized, static_cast<u8>(0));
    }
}

NewGameConfigSaveData PreflightOriginalConfig(const nlohmann::json& file) {
    if (!file.is_object()) throw ConfigRefusal("Save root must be an object.");
    if (!file.contains("sections") || !file.at("sections").is_object())
        throw ConfigRefusal("Save sections must be an object.");
    const auto& sections = file.at("sections");

    if (sections.contains("base") && ConfigInteger(sections.at("base"), "version", UINT32_MAX) == 5) {
        ParseEquipmentCounts(sections.at("base"));
    }
    if (sections.contains(equipmentShopRestockSection)) {
        ParseEquipmentShopRestock(sections.at(equipmentShopRestockSection));
    }
    if (!sections.contains("newGameConfig")) {
        if (sections.contains("loachHunt")) throw ConfigRefusal("Orphaned Hunt data.");
        ReadGregforceIdentity(file, {});
        if (sections.contains("progressionInsurance"))
            throw ConfigRefusal("Progression Insurance requires an owning new-game configuration.");
        return {}; // Legacy: never infer selections from CVars/payloads.
    }
    auto c = ParseNewGameConfig(sections.at("newGameConfig"));
    if (!!c.loachEnabled != sections.contains("loachHunt")) throw ConfigRefusal("Hunt configuration mismatch.");
    if (c.loachEnabled) LoachQuest::Read(sections,SLOT_BOTTLE_1,ITEM_FISH);
    ReadGregforceIdentity(file, c);
    const bool insuranceEnabled = ProgressionInsurance_ConfigEnabled(&c);
    if (insuranceEnabled != sections.contains("progressionInsurance"))
        throw ConfigRefusal("Progression Insurance data conflicts with the locked shop setting.");
    u8 quest = QUEST_NORMAL;
    if (file.contains("questId") && ConfigInteger(file, "questId", QUEST_LOCAL_WORLD_SHUFFLE) == QUEST_LOCAL_WORLD_SHUFFLE)
        quest = QUEST_LOCAL_WORLD_SHUFFLE;
    else if (file.contains("fileType") && ConfigInteger(file, "fileType", UINT32_MAX) == FILE_TYPE_SAVE_RANDO)
        quest = QUEST_RANDOMIZER;
    if (const char* reason = NewGameConfig_Validate(&c, quest)) throw ConfigRefusal(reason);
    // The existing dungeon prototype cannot coexist with an explicitly Off item selection.
    if (c.policy == NEW_GAME_CONFIG_LOCKED && quest == QUEST_LOCAL_WORLD_SHUFFLE) {
        const bool hasItems = c.itemShuffle == NEW_GAME_CONFIG_LOCAL;
        if (!file.contains("fileType") || ConfigInteger(file, "fileType", UINT32_MAX) != FILE_TYPE_SAVE_VANILLA ||
            sections.contains("randomizer") || sections.contains("localWorldShuffle") != hasItems)
            throw ConfigRefusal("Locked Local has contradictory or missing identity/payload data.");
        const auto data = hasItems
            ? ParseLockedLocalWorld(sections.at("localWorldShuffle"), c)
            : nullptr;
        const auto baseVersion = sections.contains("base") ? ConfigInteger(sections.at("base"), "version", UINT32_MAX) : 0;
        if ((baseVersion != 4 && baseVersion != 5) ||
            !sections.at("base").contains("data") || !sections.at("base").at("data").is_object())
            throw ConfigRefusal("Locked Local requires supported base data.");
        const auto& base = sections.at("base").at("data");
        if (!base.contains("isMasterQuest") || !base.at("isMasterQuest").is_boolean() ||
            (NewGameConfig_GregforceEnabled(&c) &&
             base.at("isMasterQuest").get<bool>() != (c.dungeonLayout == NEW_GAME_DUNGEON_MASTER_QUEST)) ||
            (NewGameConfig_HasMixedLayout(&c) && base.at("isMasterQuest").get<bool>()) ||
            (NewGameConfig_IsSkulltulaOnly(&c) && base.at("isMasterQuest").get<bool>() != (c.skulltulaMasterQuest != 0)) ||
            (NewGameConfig_IsWorldOnly(&c) && base.at("isMasterQuest").get<bool>() != (c.worldMasterQuest != 0)) ||
            (!NewGameConfig_UsesEnemyOnlyBaseLayout(&c) &&
             base.at("isMasterQuest").get<bool>() != (data && data->masterQuest != 0)))
            throw ConfigRefusal("Local World layout conflicts with base quest data.");
        if (insuranceEnabled) {
            const auto history = ParseProgressionInsurance(sections.at("progressionInsurance"));
            if (!base.contains("eventChkInf") || !base.at("eventChkInf").is_array() ||
                base.at("eventChkInf").size() <= divingEventWord)
                throw ConfigRefusal("Missing native Progression Insurance completion data.");
            const nlohmann::json flags = {{"word", base.at("eventChkInf").at(divingEventWord)}};
            constexpr auto legacySwordFlag = RAND_INF_OBTAINED_LOST_WOODS_SWORD_CHEST;
            const bool ownsLegacySword =
                base.contains("randomizerInf") && base.at("randomizerInf").is_array() &&
                base.at("randomizerInf").size() > (legacySwordFlag >> 4) &&
                base.contains("inventory") && base.at("inventory").is_object() &&
                base.at("inventory").contains("equipment") &&
                (ConfigInteger({{"word", base.at("randomizerInf").at(legacySwordFlag >> 4)}}, "word", UINT16_MAX) &
                 (1u << (legacySwordFlag & 15))) &&
                (ConfigInteger(base.at("inventory"), "equipment", UINT16_MAX) &
                 OWNED_EQUIP_FLAG(EQUIP_TYPE_SWORD, EQUIP_INV_SWORD_KOKIRI));
            if (!ProgressionInsurance_Validate(data.get(), &history,
                                               ConfigInteger(flags, "word", UINT16_MAX) & divingEventMask,
                                               ownsLegacySword))
                throw ConfigRefusal("Invalid Progression Insurance history.");
        }
    } else if (c.policy == NEW_GAME_CONFIG_LOCKED && sections.contains("localWorldShuffle"))
        throw ConfigRefusal("Locked Off configuration conflicts with a Local World payload.");
    if (c.policy == NEW_GAME_CONFIG_LOCKED && sections.contains("localDungeonShuffle")) {
        const auto& s = sections.at("localDungeonShuffle");
        if (!s.is_object() || !s.contains("data") || !s.at("data").is_object())
            throw ConfigRefusal("Invalid dependent dungeon shuffle data.");
        if (quest == QUEST_LOCAL_WORLD_SHUFFLE &&
            (ConfigInteger(s, "version", UINT32_MAX) != 1 ||
             ConfigInteger(s.at("data"), "chestCount", LOCAL_DUNGEON_SHUFFLE_MAX_CHESTS) != 0 ||
             !s.at("data").contains("chests") || !s.at("data").at("chests").is_array() ||
             !s.at("data").at("chests").empty()))
            throw ConfigRefusal("Locked Local conflicts with a dungeon shuffle payload.");
        if (ConfigInteger(s.at("data"), "state", LOCAL_DUNGEON_SHUFFLE_FAILED) != LOCAL_DUNGEON_SHUFFLE_OFF)
            throw ConfigRefusal("Locked Off configuration conflicts with dungeon shuffle data.");
    }
    return c;
}

NewGameConfigSaveData PreflightNewGameConfig(const nlohmann::json& file) {
    const auto& sections=file.at("sections");
    if (!OrdinaryFish::Wrapped(sections)) {
        if (sections.contains("ordinaryFish") || sections.contains("exceptionalFish")) throw ConfigRefusal("Fish data requires its matching envelope.");
        return PreflightOriginalConfig(file);
    }
    if (ConfigInteger(file,"questId",255)!=QUEST_LOCAL_WORLD_SHUFFLE || ConfigInteger(file,"version",1)!=1 ||
        ConfigInteger(file,"fileType",UINT32_MAX)!=FILE_TYPE_SAVE_VANILLA || sections.contains("randomizer"))
        throw ConfigRefusal("Fish data requires a Shuffle file.");
    OrdinaryFish::Decode(sections,SLOT_BOTTLE_1,ITEM_FISH);
    // Validate the original contract without changing the saved configuration or its rule versions.
    auto original=file;
    auto& blocks=original.at("sections");
    const auto& prior=sections.at("newGameConfig").at("priorConfig");
    if (prior.is_null()) {
        if (!sections.contains("localWorldShuffle")) throw ConfigRefusal("Missing legacy Shuffle payload.");
        blocks.erase("newGameConfig");
    } else {
        blocks["newGameConfig"]=prior;
    }
    return PreflightOriginalConfig(original);
}

void ConfigRefusalPopup(int fileNum, const std::string& reason) {
    SohGui::RegisterPopup("Save load refused", "Slot " + std::to_string(fileNum + 1) + ": " + reason +
        "\nThe save was left untouched. Writes to this slot are blocked until a successful reload.");
}
}

static void LoadLocalWorldShuffleSection(bool hasNpcPrizes) {
    if (!IS_LOCAL_WORLD_SHUFFLE) return;
    auto& data = gSaveContext.ship.localWorldShuffle;
    SaveManager::Instance->LoadData("state", data.state);
    SaveManager::Instance->LoadData("masterQuest", data.masterQuest);
    SaveManager::Instance->LoadData("forestSwordQuest", data.forestSwordQuest);
    SaveManager::Instance->LoadData("startingHearts", data.startingHearts);
    SaveManager::Instance->LoadData("seed", data.seed);
    SaveManager::Instance->LoadData("seedRating", data.seedRating);
    SaveManager::Instance->LoadData("placementCount", data.placementCount);
    if (data.placementCount > LOCAL_WORLD_SHUFFLE_MAX_CHECKS) {
        throw std::runtime_error("Invalid local world shuffle placement count");
    }
    SaveManager::Instance->LoadArray("placements", data.placementCount, [&](size_t i) {
        SaveManager::Instance->LoadStruct("", [&]() {
            auto& placement = data.placements[i];
            SaveManager::Instance->LoadData("check", placement.check);
            SaveManager::Instance->LoadData("item", placement.item);
            SaveManager::Instance->LoadData("collected", placement.collected);
            SaveManager::Instance->LoadData("childAccessible", placement.childAccessible);
            SaveManager::Instance->LoadData("adultAccessible", placement.adultAccessible);
        });
    });
    data.npcPrizesEnabled = 0;
    std::fill(std::begin(data.npcRepeatPrizes), std::end(data.npcRepeatPrizes), 0);
    if (hasNpcPrizes) {
        SaveManager::Instance->LoadData("npcPrizesEnabled", data.npcPrizesEnabled);
        SaveManager::Instance->LoadArray("npcRepeatPrizes", LOCAL_WORLD_NPC_REPEAT_PRIZE_COUNT, [&](size_t i) {
            SaveManager::Instance->LoadData("", data.npcRepeatPrizes[i]);
        });
    }
    if (!LocalWorldShuffle_ValidateData(&data, NewGameConfig_LocalWorldRules(&gSaveContext.ship.newGameConfig), &gSaveContext.ship.newGameConfig)) {
        throw std::runtime_error("Invalid local world shuffle placement data");
    }
}

SaveManager::SaveManager() {
    coreSectionIDsByName["base"] = SECTION_ID_BASE;
    coreSectionIDsByName["randomizer"] = SECTION_ID_RANDOMIZER;
    coreSectionIDsByName["sohStats"] = SECTION_ID_STATS;
    coreSectionIDsByName["entrances"] = SECTION_ID_ENTRANCES;
    coreSectionIDsByName["scenes"] = SECTION_ID_SCENES;
    coreSectionIDsByName["trackerData"] = SECTION_ID_TRACKER_DATA;
    AddLoadFunction("base", 1, LoadBaseVersion1);
    AddLoadFunction("base", 2, LoadBaseVersion2);
    AddLoadFunction("base", 3, LoadBaseVersion3);
    AddLoadFunction("base", 4, LoadBaseVersion4);
    AddLoadFunction("base", 5, LoadBaseVersion5);
    AddSaveFunction("base", 5, SaveBase, true, SECTION_PARENT_NONE);

    AddLoadFunction("randomizer", 1, LoadRandomizer);
    AddSaveFunction("randomizer", 1, SaveRandomizer, true, SECTION_PARENT_NONE);

    // Independent section: missing bank data in an older save starts empty.
    // Save from the immutable snapshot supplied to the save worker.
    AddLoadFunction("bankHylia", 1, []() {
        auto& bank = gSaveContext.ship.bankHylia;
        SaveManager::Instance->LoadData("childhoodAdultValue", bank.childhoodAdultValue);
        SaveManager::Instance->LoadData("adultDeposits", bank.adultDeposits);
        SaveManager::Instance->LoadData("flags", bank.flags);
        bank.flags &= BANK_HYLIA_CHILD_MET | BANK_HYLIA_ADULT_VISITED | BANK_HYLIA_CLOSURE_EXPLAINED;
        bank.childhoodAdultValue = std::min<uint16_t>(bank.childhoodAdultValue, BANK_HYLIA_MAX_BALANCE);
        bank.adultDeposits = std::min<uint16_t>(bank.adultDeposits,
                                               BANK_HYLIA_MAX_BALANCE - bank.childhoodAdultValue);
        // Existing accounts had no enrollment choice: preserve their customer status.
        if (bank.flags & BANK_HYLIA_CHILD_MET) {
            bank.flags |= BANK_HYLIA_CHILD_ENROLLED;
        }
        if (bank.flags & BANK_HYLIA_ADULT_VISITED) {
            bank.flags |= BANK_HYLIA_ADULT_ENROLLED;
        }
    });
    AddLoadFunction("bankHylia", 2, []() {
        auto& bank = gSaveContext.ship.bankHylia;
        SaveManager::Instance->LoadData("childhoodAdultValue", bank.childhoodAdultValue);
        SaveManager::Instance->LoadData("adultDeposits", bank.adultDeposits);
        SaveManager::Instance->LoadData("flags", bank.flags);
        bank.flags &= BANK_HYLIA_CHILD_MET | BANK_HYLIA_ADULT_VISITED | BANK_HYLIA_CLOSURE_EXPLAINED |
                      BANK_HYLIA_CHILD_ENROLLED | BANK_HYLIA_ADULT_ENROLLED;
        bank.childhoodAdultValue = std::min<uint16_t>(bank.childhoodAdultValue, BANK_HYLIA_MAX_BALANCE);
        bank.adultDeposits = std::min<uint16_t>(bank.adultDeposits,
                                               BANK_HYLIA_MAX_BALANCE - bank.childhoodAdultValue);
    });
    AddSaveFunction("bankHylia", 2, [](const SaveContext& saveContext, int, bool) {
        const auto& bank = saveContext.ship.bankHylia;
        SaveManager::Instance->SaveData("childhoodAdultValue", bank.childhoodAdultValue);
        SaveManager::Instance->SaveData("adultDeposits", bank.adultDeposits);
        SaveManager::Instance->SaveData("flags", bank.flags);
    }, true, SECTION_PARENT_NONE);

    AddLoadFunction(equipmentShopRestockSection, 1, []() {
        const auto remaining = ParseEquipmentShopRestock(
            SaveManager::Instance->saveBlock.at("sections").at(equipmentShopRestockSection));
        std::copy(remaining.begin(), remaining.end(), gSaveContext.ship.equipmentShopRestock);
    });
    AddSaveFunction(equipmentShopRestockSection, 1, [](const SaveContext& snapshot, int, bool) {
        for (size_t shelf = 0; shelf < equipmentShopShelfKeys.size(); ++shelf) {
            const u32 remaining = snapshot.ship.equipmentShopRestock[shelf];
            if (remaining > EQUIPMENT_SHOP_RESTOCK_TICKS) {
                throw ConfigRefusal("Equipment shop restock time exceeds three days.");
            }
            SaveManager::Instance->SaveData(equipmentShopShelfKeys[shelf], remaining);
        }
    }, true, SECTION_PARENT_NONE);

    // Independent per-save state for the optional Expanded Navi Quest Hints enhancement.
    AddLoadFunction("expandedNaviHints", 1, []() {
        SaveManager::Instance->LoadData("nextHint", gSaveContext.ship.expandedNaviNextHint, static_cast<u8>(0));
        gSaveContext.ship.expandedNaviNextHint = gSaveContext.ship.expandedNaviNextHint ? 1 : 0;
    });
    AddSaveFunction("expandedNaviHints", 1, [](const SaveContext& saveContext, int, bool) {
        SaveManager::Instance->SaveData("nextHint", saveContext.ship.expandedNaviNextHint);
    }, true, SECTION_PARENT_NONE);

    // Independent, versioned section. Older saves remain unshuffled regardless of the menu toggle.
    AddLoadFunction("localDungeonShuffle", 1, []() {
        auto& data = gSaveContext.ship.localDungeonShuffle;
        SaveManager::Instance->LoadData("state", data.state);
        SaveManager::Instance->LoadData("seed", data.seed);
        SaveManager::Instance->LoadData("startingHearts", data.startingHearts, static_cast<u8>(3));
        data.startingHearts = std::clamp<u8>(data.startingHearts, 1, 5);
        SaveManager::Instance->LoadData("chestCount", data.chestCount);
        if (data.state > LOCAL_DUNGEON_SHUFFLE_FAILED ||
            data.chestCount > LOCAL_DUNGEON_SHUFFLE_MAX_CHESTS) {
            data.state = LOCAL_DUNGEON_SHUFFLE_FAILED;
            data.chestCount = 0;
            return;
        }
        SaveManager::Instance->LoadArray("chests", data.chestCount, [&](size_t i) {
            SaveManager::Instance->LoadStruct("", [&]() {
                SaveManager::Instance->LoadData("scene", data.chests[i].scene);
                SaveManager::Instance->LoadData("treasureFlag", data.chests[i].treasureFlag);
                SaveManager::Instance->LoadData("getItemId", data.chests[i].getItemId);
                if (data.chests[i].treasureFlag > 31 || data.chests[i].getItemId == GI_NONE ||
                    data.chests[i].getItemId >= GI_MAX) {
                    data.state = LOCAL_DUNGEON_SHUFFLE_FAILED;
                }
            });
        });
    });
    AddSaveFunction("localDungeonShuffle", 1, [](const SaveContext& saveContext, int, bool) {
        const auto& data = saveContext.ship.localDungeonShuffle;
        SaveManager::Instance->SaveData("state", data.state);
        SaveManager::Instance->SaveData("seed", data.seed);
        SaveManager::Instance->SaveData("startingHearts", data.startingHearts);
        SaveManager::Instance->SaveData("chestCount", data.chestCount);
        SaveManager::Instance->SaveArray("chests", data.chestCount, [&](size_t i) {
            SaveManager::Instance->SaveStruct("", [&]() {
                SaveManager::Instance->SaveData("scene", data.chests[i].scene);
                SaveManager::Instance->SaveData("treasureFlag", data.chests[i].treasureFlag);
                SaveManager::Instance->SaveData("getItemId", data.chests[i].getItemId);
            });
        });
    }, true, SECTION_PARENT_NONE);

    AddLoadFunction("localWorldShuffle", 3, []() { LoadLocalWorldShuffleSection(false); });
    AddLoadFunction("localWorldShuffle", LOCAL_WORLD_SHUFFLE_VERSION,
                    []() { LoadLocalWorldShuffleSection(true); });

    AddSaveFunction("localWorldShuffle", LOCAL_WORLD_SHUFFLE_VERSION, [](const SaveContext& saveContext, int, bool) {
        if (saveContext.ship.quest.id != QUEST_LOCAL_WORLD_SHUFFLE) return;
        const auto& data = saveContext.ship.localWorldShuffle;
        SaveManager::Instance->SaveData("state", data.state);
        SaveManager::Instance->SaveData("masterQuest", data.masterQuest);
        SaveManager::Instance->SaveData("forestSwordQuest", data.forestSwordQuest);
        SaveManager::Instance->SaveData("startingHearts", data.startingHearts);
        SaveManager::Instance->SaveData("seed", data.seed);
        SaveManager::Instance->SaveData("placementCount", data.placementCount);
        SaveManager::Instance->SaveData("npcPrizesEnabled", data.npcPrizesEnabled);
        SaveManager::Instance->SaveData("seedRating", data.seedRating);
        SaveManager::Instance->SaveArray("npcRepeatPrizes", LOCAL_WORLD_NPC_REPEAT_PRIZE_COUNT, [&](size_t i) {
            SaveManager::Instance->SaveData("", data.npcRepeatPrizes[i]);
        });
        SaveManager::Instance->SaveArray("placements", data.placementCount, [&](size_t i) {
            SaveManager::Instance->SaveStruct("", [&]() {
                const auto& placement = data.placements[i];
                SaveManager::Instance->SaveData("check", placement.check);
                SaveManager::Instance->SaveData("item", placement.item);
                SaveManager::Instance->SaveData("collected", placement.collected);
                SaveManager::Instance->SaveData("childAccessible", placement.childAccessible);
                SaveManager::Instance->SaveData("adultAccessible", placement.adultAccessible);
            });
        });
    }, true, SECTION_PARENT_NONE);

    // Preflight assigns the validated sections before section-specific loading.
    AddLoadFunction("newGameConfig", NEW_GAME_CONFIG_VERSION, []() {});
    AddLoadFunction("newGameConfig", NEW_GAME_CONFIG_VERSION_V2, []() {});
    AddLoadFunction("newGameConfig", NEW_GAME_CONFIG_VERSION_V3, []() {});
    AddLoadFunction("newGameConfig", NEW_GAME_CONFIG_VERSION_V4, []() {});
    AddLoadFunction("newGameConfig", NEW_GAME_CONFIG_VERSION_V5, []() {});
    AddLoadFunction("newGameConfig", NEW_GAME_CONFIG_VERSION_V6, []() {});
    AddLoadFunction("newGameConfig", NEW_GAME_CONFIG_VERSION_V7, []() {});
    AddLoadFunction("newGameConfig", NEW_GAME_CONFIG_VERSION_V8, []() {});
    AddLoadFunction("newGameConfig", NEW_GAME_CONFIG_VERSION_V9, []() {});
    AddLoadFunction("newGameConfig", 10, []() {});
    AddLoadFunction("newGameConfig", 11, []() {});
    AddLoadFunction("newGameConfig", 12, []() {});
    AddLoadFunction("exceptionalFish", 1, []() {});
    AddLoadFunction("ordinaryFish", 1, []() {});
#ifdef MO_LH5
    AddLoadFunction("loachHunt", 2, []() {});
#endif
    AddLoadFunction("loachHunt", 1, []() {}); // Preflight validates before any inventory callback.
    AddLoadFunction("progressionInsurance", PROGRESSION_INSURANCE_VERSION, []() {});
    AddLoadFunction("gregIntroduction", 1, []() {
        if (!Gregforce_IsActive()) return;
        SaveManager::Instance->LoadData("completed", gSaveContext.ship.gregIntroductionCompleted, static_cast<u8>(0));
    });
    AddSaveFunction("gregIntroduction", 1, [](const SaveContext& saveContext, int, bool) {
        SaveManager::Instance->SaveData("completed", saveContext.ship.gregIntroductionCompleted);
    }, true, SECTION_PARENT_NONE);
    AddLoadFunction("gregQuest", 1, []() { LoadGregforceProgress(false); });
    AddLoadFunction("gregQuest", 2, []() { LoadGregforceProgress(true); });
    AddLoadFunction("gregQuest", 3, []() {
        LoadGregforceProgress(true);
        if (Gregforce_IsActive()) {
            SaveManager::Instance->LoadData("fragmentsUnlocked", gSaveContext.ship.gregFragmentsUnlocked, static_cast<u8>(0));
            SaveManager::Instance->LoadData("acknowledgedFragments", gSaveContext.ship.gregAcknowledgedFragments,
                                             static_cast<u8>(0));
        }
    });
    AddSaveFunction("gregQuest", 3, [](const SaveContext& saveContext, int, bool) {
        const auto& data = saveContext.ship;
        SaveManager::Instance->SaveData("fragmentFlags", data.gregFragmentFlags);
        SaveManager::Instance->SaveData("hintIntroSeen", data.gregHintIntroSeen);
        SaveManager::Instance->SaveData("forestLocation", data.gregForestLocation);
        SaveManager::Instance->SaveData("fireLocation", data.gregFireLocation);
        SaveManager::Instance->SaveData("waterLocation", data.gregWaterLocation);
        SaveManager::Instance->SaveData("locationsInitialized", data.gregLocationsInitialized);
        SaveManager::Instance->SaveData("fragmentsUnlocked", data.gregFragmentsUnlocked);
        SaveManager::Instance->SaveData("acknowledgedFragments", data.gregAcknowledgedFragments);
    }, true, SECTION_PARENT_NONE);
    AddSaveFunction("newGameConfig", NEW_GAME_CONFIG_VERSION, [](const SaveContext& snapshot, int, bool) {
        const auto& c = snapshot.ship.newGameConfig;
        auto* sm = SaveManager::Instance;
        if (NewGameConfig_GregforceEnabled(&c)) {
            sm->SaveData("gregforceEnabled", true);
            sm->SaveData("dungeonLayout", c.dungeonLayout);
            if (NewGameConfig_GregforceOwnsSeed(&c)) sm->SaveData("gregforceSeed", c.gregforceSeed);
        }
        if (NewGameConfig_HasMixedLayout(&c)) sm->SaveData("dungeonMqMask", c.dungeonMqMask);
        sm->SaveData("policy", c.policy);
        sm->SaveData("itemShuffle", c.itemShuffle);
        sm->SaveData("enemyShuffle", c.enemyShuffle);
        sm->SaveData("bankHylia", c.bankHylia);
        sm->SaveData("mapMania", c.mapMania);
        sm->SaveData("itemBackend", c.itemBackend);
        sm->SaveData("itemRulesVersion", c.itemRulesVersion);
        sm->SaveData("enemyBackend", c.enemyBackend);
        sm->SaveData("enemyRulesVersion", c.enemyRulesVersion);
        const bool enemyOnly = c.sectionVersion >= NEW_GAME_CONFIG_VERSION_V4 &&
                               !c.itemShuffle && c.enemyShuffle;
        const bool payloadFree = enemyOnly || NewGameConfig_IsSkulltulaOnly(&c) || NewGameConfig_IsWorldOnly(&c);
        if (c.sectionVersion >= NEW_GAME_CONFIG_VERSION_V5) {
            sm->SaveData("skulltulaRulesVersion", c.skulltulaRulesVersion);
            if (NewGameConfig_IsSkulltulaOnly(&c)) {
                sm->SaveData("skulltulaSeed", c.skulltulaSeed);
                sm->SaveData("skulltulaMasterQuest", c.skulltulaMasterQuest);
            }
        }
        if (c.sectionVersion >= NEW_GAME_CONFIG_VERSION_V2 && !payloadFree)
            sm->SaveData("customShopItems", c.customShopItems);
        if (c.sectionVersion >= NEW_GAME_CONFIG_VERSION_V3 && (!payloadFree || c.requireChildWallet))
            sm->SaveData("requireChildWallet", c.requireChildWallet);
        if (enemyOnly) sm->SaveData("enemySeed", c.enemySeed);
        if (c.sectionVersion >= NEW_GAME_CONFIG_VERSION_V6) {
            sm->SaveData("worldShuffle", c.worldShuffle);
            sm->SaveData("worldRulesVersion", c.worldRulesVersion);
            if (NewGameConfig_HasWorldAssignments(&c)) {
                sm->SaveArray("worldAssignments", NEW_GAME_GLOBAL_WORLD_PAIR_COUNT, [&](size_t i) {
                    sm->SaveData("", c.worldAssignments[i]);
                });
            } else {
                sm->SaveData("worldPermutation", c.worldPermutation);
            }
            if (NewGameConfig_IsWorldOnly(&c)) {
                sm->SaveData("worldSeed", c.worldSeed);
                sm->SaveData("worldMasterQuest", c.worldMasterQuest);
            }
        }
    }, true, SECTION_PARENT_NONE);
    AddSaveFunction("progressionInsurance", PROGRESSION_INSURANCE_VERSION, [](const SaveContext& snapshot, int, bool) {
        const auto& history = snapshot.ship.progressionInsurance;
        auto* sm = SaveManager::Instance;
        sm->SaveData("daruniaRewardClaimed", history.daruniaRewardClaimed);
        sm->SaveArray("events", history.eventCount, [&](size_t i) {
            sm->SaveStruct("", [&]() {
                const auto& event = history.events[i];
                sm->SaveData("checkId", event.checkId);
                sm->SaveData("stepId", event.stepId);
                sm->SaveData("kind", event.kind);
            });
        });
    }, true, SECTION_PARENT_NONE);

    AddInitFunction(InitFileImpl);

    GameInteractor::Instance->RegisterGameHook<GameInteractor::OnExitGame>(
        [this](uint32_t fileNum) { ThreadPoolWait(); });

    smThreadPool = std::make_shared<BS::thread_pool>(1);

    for (SaveFileMetaInfo& info : fileMetaInfo) {
        info.valid = false;
        info.configBlocked = false;
        info.deaths = 0;
        for (int i = 0; i < ARRAY_COUNT(info.playerName); i++) {
            info.playerName[i] = '\0';
        }
        info.healthCapacity = 0;
        info.questItems = 0;
        info.defense = 0;
        info.health = 0;

        for (int i = 0; i < ARRAY_COUNT(info.seedHash); i++) {
            info.seedHash[i] = 0;
        }

        info.randoSave = 0;
        info.gregforceSave = false;
        info.localWorldShuffle = 0;
        info.localWorldSeedRating = LOCAL_WORLD_RATING_UNKNOWN;
        info.requiresMasterQuest = 0;
        info.requiresOriginal = 0;

        info.buildVersionMajor = 0;
        info.buildVersionMinor = 0;
        info.buildVersionPatch = 0;
        memset(&info.buildVersion, 0, sizeof(info.buildVersion));
    }
}

void SaveManager::LoadRandomizer() {
    if (gSaveContext.ship.quest.id != QUEST_RANDOMIZER) {
        return;
    }

    auto randoContext = Rando::Context::GetInstance();
    SaveManager::Instance->LoadArray("itemLocations", RC_MAX, [&](size_t i) {
        SaveManager::Instance->LoadStruct("", [&]() {
            SaveManager::Instance->LoadData("rgID", randoContext->GetItemLocation(i)->RefPlacedItem());
            RandomizerGet rg = RG_NONE;
            SaveManager::Instance->LoadData("fakeRgID", rg, RG_NONE);
            if (rg != RG_NONE) {
                randoContext->overrides.emplace(static_cast<RandomizerCheck>(i),
                                                Rando::ItemOverride(static_cast<RandomizerCheck>(i), rg));
                SaveManager::Instance->LoadStruct("trickName", [&]() {
                    SaveManager::Instance->LoadData("english", randoContext->GetItemOverride(i).GetTrickName().english);
                    SaveManager::Instance->LoadData("german", randoContext->GetItemOverride(i).GetTrickName().german);
                    SaveManager::Instance->LoadData("french", randoContext->GetItemOverride(i).GetTrickName().french);
                });
                SaveManager::Instance->LoadStruct("trickArticle", [&]() {
                    Text& article = randoContext->GetItemOverride(i).GetTrickArticle();
                    SaveManager::Instance->LoadData("english", article.english);
                    SaveManager::Instance->LoadData("german", article.german);
                    SaveManager::Instance->LoadData("french", article.french);
                });
            }
            uint16_t price = 0;
            SaveManager::Instance->LoadData("price", price, (uint16_t)0);
            if (price > 0) {
                // Technically an item with a custom price (scrub/shopsanity) could have
                // a 0 rupee price, meaning it would not be loaded after the first save and
                // disappear from the save file. However, this is fine, as the default price on
                // all ItemLocations is 0 anyway.
                randoContext->GetItemLocation(i)->SetCustomPrice(price);
            }
            bool excluded = false;
            SaveManager::Instance->LoadData("excluded", excluded, false);
            randoContext->GetItemLocation(i)->SetExcludedOption(excluded);
        });
    });

    auto entranceCtx = randoContext->GetEntranceShuffler();
    SaveManager::Instance->LoadArray("entrances", ARRAY_COUNT(entranceCtx->entranceOverrides), [&](size_t i) {
        SaveManager::Instance->LoadStruct("", [&]() {
            SaveManager::Instance->LoadData("type", entranceCtx->entranceOverrides[i].type);
            SaveManager::Instance->LoadData("index", entranceCtx->entranceOverrides[i].index);
            SaveManager::Instance->LoadData("destination", entranceCtx->entranceOverrides[i].destination);
            SaveManager::Instance->LoadData("override", entranceCtx->entranceOverrides[i].override);
            SaveManager::Instance->LoadData("overrideDestination",
                                            entranceCtx->entranceOverrides[i].overrideDestination);
        });
    });

    SaveManager::Instance->LoadArray("seed", randoContext->hashIconIndexes.size(), [&](size_t i) {
        SaveManager::Instance->LoadData("", randoContext->hashIconIndexes[i]);
    });

    std::string inputSeed;
    SaveManager::Instance->LoadData("inputSeed", inputSeed);
    randoContext->SetSeedString(inputSeed);

    uint32_t finalSeed;
    SaveManager::Instance->LoadData("finalSeed", finalSeed);
    randoContext->SetSeed(finalSeed);

    SaveManager::Instance->LoadArray("randoSettings", RSK_MAX, [&](size_t i) {
        int value = 0;
        SaveManager::Instance->LoadData("", value);
        randoContext->GetOption(RandomizerSettingKey(i)).Set(value);
    });

    SaveManager::Instance->LoadArray("hintLocations", RH_MAX, [&](size_t i) {
        auto hint = RandomizerHint(i);
        nlohmann::json json;
        SaveManager::Instance->LoadData("", json);
        randoContext->AddHint(hint, Rando::Hint(hint, json));
    });

    SaveManager::Instance->LoadData("triforcePiecesCollected",
                                    gSaveContext.ship.quest.data.randomizer.triforcePiecesCollected);
    SaveManager::Instance->LoadData("bombchuUpgradeLevel", gSaveContext.ship.quest.data.randomizer.bombchuUpgradeLevel);
    SaveManager::Instance->LoadData("silverShadowBlades", gSaveContext.ship.quest.data.randomizer.silverShadowBlades);
    SaveManager::Instance->LoadData("silverShadowPit", gSaveContext.ship.quest.data.randomizer.silverShadowPit);
    SaveManager::Instance->LoadData("silverShadowSpikes", gSaveContext.ship.quest.data.randomizer.silverShadowSpikes);
    SaveManager::Instance->LoadData("silverSpiritChild", gSaveContext.ship.quest.data.randomizer.silverSpiritChild);
    SaveManager::Instance->LoadData("silverSpiritSun", gSaveContext.ship.quest.data.randomizer.silverSpiritSun);
    SaveManager::Instance->LoadData("silverSpiritBoulders",
                                    gSaveContext.ship.quest.data.randomizer.silverSpiritBoulders);
    SaveManager::Instance->LoadData("silverBotw", gSaveContext.ship.quest.data.randomizer.silverBotw);
    SaveManager::Instance->LoadData("silverIceCavernBlades",
                                    gSaveContext.ship.quest.data.randomizer.silverIceCavernBlades);
    SaveManager::Instance->LoadData("silverIceCavernBlock",
                                    gSaveContext.ship.quest.data.randomizer.silverIceCavernBlock);
    SaveManager::Instance->LoadData("silverGtgSlope", gSaveContext.ship.quest.data.randomizer.silverGtgSlope);
    SaveManager::Instance->LoadData("silverGtgLava", gSaveContext.ship.quest.data.randomizer.silverGtgLava);
    SaveManager::Instance->LoadData("silverGtgWater", gSaveContext.ship.quest.data.randomizer.silverGtgWater);
    SaveManager::Instance->LoadData("silverGanonLight", gSaveContext.ship.quest.data.randomizer.silverGanonLight);
    SaveManager::Instance->LoadData("silverGanonForest", gSaveContext.ship.quest.data.randomizer.silverGanonForest);
    SaveManager::Instance->LoadData("silverGanonFire", gSaveContext.ship.quest.data.randomizer.silverGanonFire);
    SaveManager::Instance->LoadData("silverGanonSpirit", gSaveContext.ship.quest.data.randomizer.silverGanonSpirit);
    SaveManager::Instance->LoadData("silverMqDodongosCavern",
                                    gSaveContext.ship.quest.data.randomizer.silverMqDodongosCavern);
    SaveManager::Instance->LoadData("silverMqShadowInvisibleBlades",
                                    gSaveContext.ship.quest.data.randomizer.silverMqShadowInvisibleBlades);
    SaveManager::Instance->LoadData("silverMqSpiritLobby", gSaveContext.ship.quest.data.randomizer.silverMqSpiritLobby);
    SaveManager::Instance->LoadData("silverMqSpiritBigWall",
                                    gSaveContext.ship.quest.data.randomizer.silverMqSpiritBigWall);
    SaveManager::Instance->LoadData("silverMqGanonWater", gSaveContext.ship.quest.data.randomizer.silverMqGanonWater);
    SaveManager::Instance->LoadData("silverMqGanonShadow", gSaveContext.ship.quest.data.randomizer.silverMqGanonShadow);

    SaveManager::Instance->LoadData("pendingIceTrapCount", gSaveContext.ship.pendingIceTrapCount);

    std::shared_ptr<Randomizer> randomizer = OTRGlobals::Instance->gRandomizer;

    size_t mqDungeonCount;
    SaveManager::Instance->LoadData("masterQuestDungeonCount", mqDungeonCount, (size_t)0);

    randoContext->GetDungeons()->ClearAllMQ();
    SaveManager::Instance->LoadArray("masterQuestDungeons", mqDungeonCount, [&](size_t i) {
        size_t dungeonId;
        SaveManager::Instance->LoadData("", dungeonId);
        randoContext->GetDungeon(dungeonId)->SetMQ();
    });

    randoContext->GetTrials()->SkipAll();
    SaveManager::Instance->LoadArray("requiredTrials", randoContext->GetOption(RSK_TRIAL_COUNT).Get(), [&](size_t i) {
        size_t trialId;
        SaveManager::Instance->LoadData("", trialId);
        randoContext->GetTrial(trialId)->SetAsRequired();
    });

    SaveManager::Instance->LoadArray("trickOptions", RT_MAX, [&](size_t i) {
        uint8_t value = 0;
        SaveManager::Instance->LoadData("", value);
        randoContext->GetTrickOption(RandomizerTrick(i)).Set(value);
    });
}

void SaveManager::SaveRandomizer(const SaveContext& saveContext, int sectionID, bool fullSave) {
    if (saveContext.ship.quest.id != QUEST_RANDOMIZER) {
        return;
    }

    auto randoContext = Rando::Context::GetInstance();

    SaveManager::Instance->SaveArray("itemLocations", RC_MAX, [&](size_t i) {
        SaveManager::Instance->SaveStruct("", [&]() {
            SaveManager::Instance->SaveData("rgID", randoContext->GetItemLocation(i)->GetPlacedRandomizerGet());
            if (randoContext->GetItemLocation(i)->GetPlacedRandomizerGet() == RG_ICE_TRAP) {
                SaveManager::Instance->SaveData("fakeRgID", randoContext->GetItemOverride(i).LooksLike());
                SaveManager::Instance->SaveStruct("trickName", [&]() {
                    SaveManager::Instance->SaveData("english",
                                                    randoContext->GetItemOverride(i).GetTrickName().GetEnglish());
                    SaveManager::Instance->SaveData("german",
                                                    randoContext->GetItemOverride(i).GetTrickName().GetGerman());
                    SaveManager::Instance->SaveData("french",
                                                    randoContext->GetItemOverride(i).GetTrickName().GetFrench());
                });
                SaveManager::Instance->SaveStruct("trickArticle", [&]() {
                    SaveManager::Instance->SaveData("english",
                                                    randoContext->GetItemOverride(i).GetTrickArticle().GetEnglish());
                    SaveManager::Instance->SaveData("german",
                                                    randoContext->GetItemOverride(i).GetTrickArticle().GetGerman());
                    SaveManager::Instance->SaveData("french",
                                                    randoContext->GetItemOverride(i).GetTrickArticle().GetFrench());
                });
            }
            if (randoContext->GetItemLocation(i)->IsExcluded()) {
                SaveManager::Instance->SaveData("excluded", true);
            }
            if (randoContext->GetItemLocation(i)->HasCustomPrice()) {
                SaveManager::Instance->SaveData("price", randoContext->GetItemLocation(i)->GetPrice());
            }
        });
    });

    auto entranceCtx = randoContext->GetEntranceShuffler();
    SaveManager::Instance->SaveArray("entrances", ARRAY_COUNT(entranceCtx->entranceOverrides), [&](size_t i) {
        SaveManager::Instance->SaveStruct("", [&]() {
            SaveManager::Instance->SaveData("type", entranceCtx->entranceOverrides[i].type);
            SaveManager::Instance->SaveData("index", entranceCtx->entranceOverrides[i].index);
            SaveManager::Instance->SaveData("destination", entranceCtx->entranceOverrides[i].destination);
            SaveManager::Instance->SaveData("override", entranceCtx->entranceOverrides[i].override);
            SaveManager::Instance->SaveData("overrideDestination",
                                            entranceCtx->entranceOverrides[i].overrideDestination);
        });
    });

    SaveManager::Instance->SaveArray("seed", randoContext->hashIconIndexes.size(), [&](size_t i) {
        SaveManager::Instance->SaveData("", randoContext->hashIconIndexes[i]);
    });

    SaveManager::Instance->SaveData("inputSeed", randoContext->GetSeedString());

    SaveManager::Instance->SaveData("finalSeed", randoContext->GetSeed());

    SaveManager::Instance->SaveArray("randoSettings", RSK_MAX, [&](size_t i) {
        SaveManager::Instance->SaveData("", randoContext->GetOption((RandomizerSettingKey(i))).Get());
    });

    SaveManager::Instance->SaveArray("hintLocations", RH_MAX, [&](size_t i) {
        auto hint = randoContext->GetHint(RandomizerHint(i));
        // RANDOTODO a way for saveData to accept a raw JSON would make maintaining hint code nicer.
        // save manager forces code rewrites between the spoiler log and internal saves, when the code needs to do the
        // exact same thing in cases where data needs to be loaded in from the spoiler log for plando mode. fails as
        // push_back is ambiguous
        // SaveManager::Instance->SaveData(Rando::StaticData::hintNames[(uint32_t)hint].GetEnglish(), hint->toJSON());
        SaveManager::Instance->SaveStruct("", [&]() {
            bool enabled = hint->IsEnabled();
            SaveManager::Instance->SaveData("enabled", enabled);
            if (enabled) {
                std::vector<std::string> messages = hint->GetAllMessageStrings(MF_RAW);
                SaveManager::Instance->SaveArray("messages", messages.size(),
                                                 [&](size_t i) { SaveManager::Instance->SaveData("", messages[i]); });

                SaveManager::Instance->SaveData("distribution", hint->GetDistribution());
                SaveManager::Instance->SaveData(
                    "type", Rando::StaticData::hintTypeNames[hint->GetHintType()].GetEnglish(MF_CLEAN));

                std::vector<RandomizerHintTextKey> hintKeys = hint->GetHintTextKeys();
                SaveManager::Instance->SaveArray("hintKeys", hintKeys.size(),
                                                 [&](size_t i) { SaveManager::Instance->SaveData("", hintKeys[i]); });

                std::vector<RandomizerCheck> locations = hint->GetHintedLocations();
                SaveManager::Instance->SaveArray("locations", locations.size(), [&](size_t i) {
                    SaveManager::Instance->SaveData("", Rando::StaticData::GetLocation(locations[i])->GetName());
                });

                std::vector<RandomizerGet> items = hint->GetHintedItems();
                SaveManager::Instance->SaveArray("items", items.size(), [&](size_t i) {
                    SaveManager::Instance->SaveData("",
                                                    Rando::StaticData::GetItemTable()[items[i]].GetName().GetEnglish());
                });

                std::vector<uint8_t> itemNamesChosen = hint->GetItemNamesChosen();
                SaveManager::Instance->SaveArray("itemNamesChosen", itemNamesChosen.size(), [&](size_t i) {
                    SaveManager::Instance->SaveData("", itemNamesChosen[i]);
                });

                std::vector<uint8_t> hintTextsChosen = hint->GetHintTextsChosen();
                SaveManager::Instance->SaveArray("hintTextsChosen", hintTextsChosen.size(), [&](size_t i) {
                    SaveManager::Instance->SaveData("", hintTextsChosen[i]);
                });

                std::vector<uint8_t> areaTextsChosen = hint->GetAreaTextsChosen();
                SaveManager::Instance->SaveArray("areaTextsChosen", areaTextsChosen.size(), [&](size_t i) {
                    SaveManager::Instance->SaveData("", areaTextsChosen[i]);
                });

                std::vector<RandomizerArea> areas = hint->GetHintedAreas();
                SaveManager::Instance->SaveArray("areas", areas.size(), [&](size_t i) {
                    SaveManager::Instance->SaveData(
                        "", Rando::StaticData::hintTextTable[Rando::StaticData::areaNames[areas[i]]]
                                .GetClear()
                                .GetForCurrentLanguage(MF_CLEAN));
                });

                std::vector<TrialKey> trials = hint->GetHintedTrials();
                SaveManager::Instance->SaveArray("trials", trials.size(), [&](size_t i) {
                    SaveManager::Instance->SaveData(
                        "", randoContext->GetTrial(trials[i])->GetName().GetForCurrentLanguage(MF_CLEAN));
                });

                SaveManager::Instance->SaveData("num", hint->GetNum());
            }
        });
    });

    SaveManager::Instance->SaveData("triforcePiecesCollected",
                                    saveContext.ship.quest.data.randomizer.triforcePiecesCollected);
    SaveManager::Instance->SaveData("bombchuUpgradeLevel", saveContext.ship.quest.data.randomizer.bombchuUpgradeLevel);
    SaveManager::Instance->SaveData("silverShadowBlades", gSaveContext.ship.quest.data.randomizer.silverShadowBlades);
    SaveManager::Instance->SaveData("silverShadowPit", gSaveContext.ship.quest.data.randomizer.silverShadowPit);
    SaveManager::Instance->SaveData("silverShadowSpikes", gSaveContext.ship.quest.data.randomizer.silverShadowSpikes);
    SaveManager::Instance->SaveData("silverSpiritChild", gSaveContext.ship.quest.data.randomizer.silverSpiritChild);
    SaveManager::Instance->SaveData("silverSpiritSun", gSaveContext.ship.quest.data.randomizer.silverSpiritSun);
    SaveManager::Instance->SaveData("silverSpiritBoulders",
                                    gSaveContext.ship.quest.data.randomizer.silverSpiritBoulders);
    SaveManager::Instance->SaveData("silverBotw", gSaveContext.ship.quest.data.randomizer.silverBotw);
    SaveManager::Instance->SaveData("silverIceCavernBlades",
                                    gSaveContext.ship.quest.data.randomizer.silverIceCavernBlades);
    SaveManager::Instance->SaveData("silverIceCavernBlock",
                                    gSaveContext.ship.quest.data.randomizer.silverIceCavernBlock);
    SaveManager::Instance->SaveData("silverGtgSlope", gSaveContext.ship.quest.data.randomizer.silverGtgSlope);
    SaveManager::Instance->SaveData("silverGtgLava", gSaveContext.ship.quest.data.randomizer.silverGtgLava);
    SaveManager::Instance->SaveData("silverGtgWater", gSaveContext.ship.quest.data.randomizer.silverGtgWater);
    SaveManager::Instance->SaveData("silverGanonLight", gSaveContext.ship.quest.data.randomizer.silverGanonLight);
    SaveManager::Instance->SaveData("silverGanonForest", gSaveContext.ship.quest.data.randomizer.silverGanonForest);
    SaveManager::Instance->SaveData("silverGanonFire", gSaveContext.ship.quest.data.randomizer.silverGanonFire);
    SaveManager::Instance->SaveData("silverGanonSpirit", gSaveContext.ship.quest.data.randomizer.silverGanonSpirit);
    SaveManager::Instance->SaveData("silverMqDodongosCavern",
                                    gSaveContext.ship.quest.data.randomizer.silverMqDodongosCavern);
    SaveManager::Instance->SaveData("silverMqShadowInvisibleBlades",
                                    gSaveContext.ship.quest.data.randomizer.silverMqShadowInvisibleBlades);
    SaveManager::Instance->SaveData("silverMqSpiritLobby", gSaveContext.ship.quest.data.randomizer.silverMqSpiritLobby);
    SaveManager::Instance->SaveData("silverMqSpiritBigWall",
                                    gSaveContext.ship.quest.data.randomizer.silverMqSpiritBigWall);
    SaveManager::Instance->SaveData("silverMqGanonWater", gSaveContext.ship.quest.data.randomizer.silverMqGanonWater);
    SaveManager::Instance->SaveData("silverMqGanonShadow", gSaveContext.ship.quest.data.randomizer.silverMqGanonShadow);

    SaveManager::Instance->SaveData("pendingIceTrapCount", saveContext.ship.pendingIceTrapCount);

    std::shared_ptr<Randomizer> randomizer = OTRGlobals::Instance->gRandomizer;

    SaveManager::Instance->SaveData("masterQuestDungeonCount", randoContext->GetDungeons()->CountMQ());

    SaveManager::Instance->SaveArray("masterQuestDungeons", randoContext->GetDungeons()->GetDungeonListSize(),
                                     [&](size_t i) {
                                         if (randoContext->GetDungeon(i)->IsMQ()) {
                                             SaveManager::Instance->SaveData("", i);
                                         }
                                     });

    SaveManager::Instance->SaveArray("requiredTrials", randoContext->GetTrials()->GetTrialListSize(), [&](size_t i) {
        if (randoContext->GetTrial(i)->IsRequired()) {
            SaveManager::Instance->SaveData("", i);
        }
    });

    SaveManager::Instance->SaveArray("trickOptions", RT_MAX, [&](size_t i) {
        SaveManager::Instance->SaveData("", randoContext->GetTrickOption(RandomizerTrick(i)).Get());
    });
}

// Init() here is an extension of InitSram, and thus not truly an initializer for SaveManager itself. don't put any
// class initialization stuff here
void SaveManager::Init() {
    // Wait on saves that snuck through the Wait in OnExitGame
    ThreadPoolWait();
    const std::filesystem::path sSavePath(Ship::Context::GetPathRelativeToAppDirectory("Save"));
    const std::filesystem::path sGlobalPath = sSavePath / std::string("global.sav");
    auto sOldSavePath = Ship::Context::GetPathRelativeToAppDirectory("oot_save.sav");
    auto sOldBackupSavePath = Ship::Context::GetPathRelativeToAppDirectory("oot_save.bak");

    // If the save directory does not exist, create it
    if (!std::filesystem::exists(sSavePath)) {
        std::filesystem::create_directory(sSavePath);
    }

    // If there is a lingering unversioned save, convert it
    if (std::filesystem::exists(sOldSavePath)) {
        ConvertFromUnversioned();
        std::filesystem::rename(sOldSavePath, sOldBackupSavePath);
    }

    // If the global save file exist, load it. Otherwise, create it.
    if (std::filesystem::exists(sGlobalPath)) {
        std::ifstream input(sGlobalPath);

        nlohmann::json globalBlock;
        input >> globalBlock;

        if (!globalBlock.contains("version")) {
            SPDLOG_WARN("Global save does not contain a version. We are reconstructing it.");
            CreateDefaultGlobal();
            return;
        }

        switch (globalBlock["version"].get<int>()) {
            case 1:
                currentJsonContext = &globalBlock;
                LoadData("audioSetting", gSaveContext.audioSetting);
                LoadData("zTargetSetting", gSaveContext.zTargetSetting);
                LoadData("language", gSaveContext.language);
                break;
            default:
                SPDLOG_WARN("Global save has a unrecognized version. We are reconstructing it.");
                CreateDefaultGlobal();
                break;
        }
    } else {
        CreateDefaultGlobal();
    }

    // Load files to initialize metadata
    for (int fileNum = 0; fileNum < MaxFiles; fileNum++) {
        if (std::filesystem::exists(GetFileName(fileNum))) {
            StartupCheckAndInitMeta(fileNum);
        }
    }
    saveBlock = nlohmann::json::object();
    OTRGlobals::Instance->gRandoContext->ClearItemLocations();
}

static void RegisterUnreadableSavePopup(int fileNum) {
    SohGui::RegisterPopup("Unreadable Save", "The file in slot " + std::to_string(fileNum + 1) +
                                                 " could not be read, so the slot is shown as empty.\n" +
                                                 "The file has been left on disk untouched.");
}

void SaveManager::StartupCheckAndInitMeta(int fileNum) {
    SPDLOG_INFO("Init Meta - fileNum: {}", fileNum);
    std::filesystem::path fileName = GetFileName(fileNum);

    nlohmann::json metaSaveBlock = nlohmann::json::object();
    {
        std::lock_guard<std::mutex> guard(saveMtx);
        std::ifstream input(fileName);
        try {
            input >> metaSaveBlock;
        } catch (const std::exception& e) {
            SPDLOG_ERROR("Save at {} could not be parsed: {}", fileName.string(), e.what());
            RegisterUnreadableSavePopup(fileNum);
            return;
        }
    }
    NewGameConfigSaveData config{};
    try {
        config = PreflightNewGameConfig(metaSaveBlock);
    } catch (const std::exception& e) {
        configWriteBlocked[fileNum] = true;
        fileMetaInfo[fileNum] = {}; // A refused occupied slot still needs safe display metadata.
        fileMetaInfo[fileNum].valid = true; // Never advertise this file as an empty creation slot.
        fileMetaInfo[fileNum].configBlocked = true;
        ConfigRefusalPopup(fileNum, e.what());
        return;
    }
    if (!metaSaveBlock.contains("version")) {
        SPDLOG_ERROR("Save at {} contains no version", fileName.string());
        assert(false);
        return;
    }

    nlohmann::json& sections = metaSaveBlock["sections"];
    if (sections.contains("randomizer")) {
        // Old vanilla saves had a randomizer section from shared save block, so having section doesn't make a file
        // rando. Newer saves say so with fileType; older ones we infer by inspecting randomizer section.
        bool isRandoFile;
        if (metaSaveBlock.contains("fileType")) {
            isRandoFile = metaSaveBlock["fileType"] != FILE_TYPE_SAVE_VANILLA;
        } else {
            nlohmann::json& randoData = sections["randomizer"]["data"];
            isRandoFile = !randoData.empty() && !randoData.contains("aat0") && !randoData["entrances"].empty() &&
                          sections.contains("sohStats") &&
                          !SohUtils::IsStringEmpty(sections["sohStats"]["data"].value("buildVersion", ""s));
        }
        if (!isRandoFile) {
            SohGui::RegisterPopup(
                "Loading old file",
                "The file in slot " + std::to_string(fileNum + 1) +
                    " appears to contain randomizer data, but is a very old format or is empty.\n" +
                    "The randomizer data has been removed, and this file will be treated as a vanilla "
                    "file.\nIf this was a vanilla file, it still is, and you shouldn't see this "
                    "message again.\n" +
                    "If this was a randomizer file, the file will not work, and should be deleted.");
            sections.erase("randomizer");
            metaSaveBlock["fileType"] = FILE_TYPE_SAVE_VANILLA;
            std::lock_guard<std::mutex> guard(saveMtx);
            WriteFileSafely(fileName, GetFileTempName(fileNum), metaSaveBlock.dump(1));
        } else {
            nlohmann::json& statsBlock = sections["sohStats"]["data"];
            s16 major = statsBlock.value("buildVersionMajor", 0);
            s16 minor = statsBlock.value("buildVersionMinor", 0);
            s16 patch = statsBlock.value("buildVersionPatch", 0);
            // block loading outdated rando save
            if (!(major == gBuildVersionMajor && minor == gBuildVersionMinor && patch == gBuildVersionPatch)) {
                std::string newFileName =
                    Ship::Context::GetPathRelativeToAppDirectory("Save") +
                    ("/file" + std::to_string(fileNum + 1) + "-" + std::to_string(GetUnixTimestamp()) + ".bak");
#if defined(__SWITCH__) || defined(__WIIU__)
                copy_file(fileName.c_str(), newFileName.c_str());
                std::filesystem::remove(fileName);
#else
                std::filesystem::rename(fileName, newFileName);
#endif
                SohGui::RegisterPopup(
                    "Outdated Randomizer Save",
                    "The SoH version in the file in slot " + std::to_string(fileNum + 1) +
                        " does not match the currently running version.\n" +
                        "Non-matching rando saves are unsupported, and the file has been renamed to\n    " +
                        newFileName + "\nIf this was not in error, the file should be deleted.");
                return;
            }
        }
    }
    bool isRando = metaSaveBlock.value("fileType", (int)FILE_TYPE_SAVE_VANILLA) == FILE_TYPE_SAVE_RANDO;

    // Keys that came and went between base section versions are read with defaults, the rest are covered by the
    // catch: a file we can't make sense of is left on disk and hidden rather than taking the game down.
    try {
        fileMetaInfo[fileNum].valid = true;
        nlohmann::json& baseBlock = sections["base"]["data"];
        fileMetaInfo[fileNum].deaths = baseBlock["deaths"];
        for (int i = 0; i < ARRAY_COUNT(fileMetaInfo[fileNum].playerName); i++) {
            fileMetaInfo[fileNum].playerName[i] = baseBlock["playerName"][i];
        }
        fileMetaInfo[fileNum].healthCapacity = baseBlock["healthCapacity"];
        fileMetaInfo[fileNum].questItems = baseBlock["inventory"]["questItems"];
        for (int i = 0; i < ARRAY_COUNT(fileMetaInfo[fileNum].inventoryItems); i++) {
            fileMetaInfo[fileNum].inventoryItems[i] = baseBlock["inventory"]["items"][i];
        }
        fileMetaInfo[fileNum].equipment = baseBlock["inventory"]["equipment"];
        fileMetaInfo[fileNum].upgrades = baseBlock["inventory"]["upgrades"];
        fileMetaInfo[fileNum].isMagicAcquired = baseBlock["isMagicAcquired"];
        fileMetaInfo[fileNum].isDoubleMagicAcquired = baseBlock["isDoubleMagicAcquired"];
        fileMetaInfo[fileNum].rupees = baseBlock["rupees"];
        fileMetaInfo[fileNum].gsTokens = baseBlock["inventory"]["gsTokens"];
        // base version 1 and 2 called this doubleDefense
        fileMetaInfo[fileNum].isDoubleDefenseAcquired =
            baseBlock.value("isDoubleDefenseAcquired", baseBlock.value("doubleDefense", 0));
        fileMetaInfo[fileNum].gregFound = false;
        fileMetaInfo[fileNum].filenameLanguage = baseBlock.value("filenameLanguage", 0);
        fileMetaInfo[fileNum].hasWallet = !isRando;
        fileMetaInfo[fileNum].triforcePieces = 0;
        fileMetaInfo[fileNum].maxTriforcePieces = 0;
        fileMetaInfo[fileNum].hasFishingRod = !isRando;
        fileMetaInfo[fileNum].fishingPoleShuffled = false;
        fileMetaInfo[fileNum].defense = baseBlock["inventory"]["defenseHearts"];
        fileMetaInfo[fileNum].health = baseBlock["health"];

        // isMasterQuest arrived in base version 2
        bool isMasterQuest = baseBlock.value("isMasterQuest", false);
        fileMetaInfo[fileNum].requiresOriginal = !isMasterQuest;
        fileMetaInfo[fileNum].requiresMasterQuest = isMasterQuest;

        fileMetaInfo[fileNum].randoSave = isRando;
        fileMetaInfo[fileNum].gregforceSave = ReadGregforceIdentity(metaSaveBlock, config);
        fileMetaInfo[fileNum].localWorldShuffle = metaSaveBlock.value("questId", -1) == QUEST_LOCAL_WORLD_SHUFFLE;
        fileMetaInfo[fileNum].localWorldSeedRating = LOCAL_WORLD_RATING_UNKNOWN;
        fileMetaInfo[fileNum].shuffleConfig = config;
        const bool enemyOnly = (!config.itemShuffle && config.sectionVersion >= NEW_GAME_CONFIG_VERSION_V4) ||
                               NewGameConfig_IsLayoutOrBankOnly(&config);
        if (fileMetaInfo[fileNum].localWorldShuffle && enemyOnly &&
            (config.enemyRulesVersion >= NEW_GAME_HYBRID_ENEMY_RULES_V35 || NewGameConfig_IsSkulltulaOnly(&config) ||
             NewGameConfig_IsWorldOnly(&config) || NewGameConfig_GregforceOwnsSeed(&config) ||
             NewGameConfig_IsLayoutOrBankOnly(&config))) {
            fileMetaInfo[fileNum].localWorldSeedRating = LOCAL_WORLD_RATING_STANDARD;
        }
        if (fileMetaInfo[fileNum].localWorldShuffle && !enemyOnly) {
            const auto& section = sections.at("localWorldShuffle");
            const int localVersion = section.at("version").get<int>();
            if (isRando || (localVersion != 3 && localVersion != LOCAL_WORLD_SHUFFLE_VERSION)) {
                throw std::runtime_error("Unsupported local world shuffle format");
            }
            const auto& block = section.at("data");
            auto data = std::make_unique<LocalWorldShuffleSaveData>();
            block.at("state").get_to(data->state);
            block.at("masterQuest").get_to(data->masterQuest);
            block.at("forestSwordQuest").get_to(data->forestSwordQuest);
            block.at("startingHearts").get_to(data->startingHearts);
            block.at("seed").get_to(data->seed);
            data->seedRating = block.value("seedRating", static_cast<u8>(LOCAL_WORLD_RATING_UNKNOWN));
            block.at("placementCount").get_to(data->placementCount);
            if (localVersion >= 4) {
                block.at("npcPrizesEnabled").get_to(data->npcPrizesEnabled);
                const auto& repeats = block.at("npcRepeatPrizes");
                if (!repeats.is_array() || repeats.size() != LOCAL_WORLD_NPC_REPEAT_PRIZE_COUNT) {
                    throw std::runtime_error("Invalid local world NPC repeat table size");
                }
                for (size_t i = 0; i < repeats.size(); ++i) repeats[i].get_to(data->npcRepeatPrizes[i]);
            }
            const auto& placements = block.at("placements");
            if (!placements.is_array() || data->placementCount > LOCAL_WORLD_SHUFFLE_MAX_CHECKS ||
                placements.size() != data->placementCount) {
                throw std::runtime_error("Invalid local world shuffle table size");
            }
            for (size_t i = 0; i < placements.size(); ++i) {
                placements[i].at("check").get_to(data->placements[i].check);
                placements[i].at("item").get_to(data->placements[i].item);
                placements[i].at("collected").get_to(data->placements[i].collected);
                placements[i].at("childAccessible").get_to(data->placements[i].childAccessible);
                placements[i].at("adultAccessible").get_to(data->placements[i].adultAccessible);
            }
            if (!LocalWorldShuffle_ValidateData(data.get(), NewGameConfig_LocalWorldRules(&config), &config)) {
                throw std::runtime_error("Invalid local world shuffle table");
            }
            fileMetaInfo[fileNum].requiresMasterQuest = data->masterQuest;
            fileMetaInfo[fileNum].requiresOriginal = !data->masterQuest;
            fileMetaInfo[fileNum].localWorldSeedRating = data->seedRating;
        }
        if (NewGameConfig_HasMixedLayout(&config)) {
            fileMetaInfo[fileNum].requiresOriginal = true;
            fileMetaInfo[fileNum].requiresMasterQuest = true;
        }
        fileMetaInfo[fileNum].shuffleDungeonLayout = NewGameConfig_HasMixedLayout(&config) ?
            NEW_GAME_DUNGEON_MIXED : fileMetaInfo[fileNum].requiresMasterQuest ?
            NEW_GAME_DUNGEON_MASTER_QUEST : NEW_GAME_DUNGEON_ORIGINAL;
        if (isRando) {
            nlohmann::json& randoBlock = sections["randomizer"]["data"];

            for (int i = 0; i < ARRAY_COUNT(fileMetaInfo[fileNum].seedHash); i++) {
                fileMetaInfo[fileNum].seedHash[i] = randoBlock["seed"][i];
            }
            fileMetaInfo[fileNum].gregFound =
                (int16_t)baseBlock["randomizerInf"][RAND_INF_GREG_FOUND >> 4] & (1 << (RAND_INF_GREG_FOUND & 0xF));
            fileMetaInfo[fileNum].hasWallet =
                (int16_t)baseBlock["randomizerInf"][RAND_INF_HAS_WALLET >> 4] & (1 << (RAND_INF_HAS_WALLET & 0xF));
            fileMetaInfo[fileNum].triforcePieces = randoBlock.value("triforcePiecesCollected", 0);
            nlohmann::json& randoSettings = randoBlock["randoSettings"];
            fileMetaInfo[fileNum].maxTriforcePieces = randoSettings[RSK_TRIFORCE_HUNT_PIECES_TOTAL].get<uint8_t>();
            fileMetaInfo[fileNum].hasFishingRod =
                (int16_t)baseBlock["randomizerInf"][RAND_INF_FISHING_POLE_FOUND >> 4] &
                (1 << (RAND_INF_FISHING_POLE_FOUND & 0xF));
            fileMetaInfo[fileNum].fishingPoleShuffled = randoSettings[RSK_SHUFFLE_FISHING_POLE].get<uint8_t>() != 0;
            fileMetaInfo[fileNum].requiresMasterQuest = randoBlock["masterQuestDungeonCount"] > 0;
            // If the file is not marked as Master Quest, it could still theoretically be a rando save with all 12 MQ
            // dungeons, in which case we don't actually require a vanilla OTR.
            fileMetaInfo[fileNum].requiresOriginal = randoBlock["masterQuestDungeonCount"] < 12;
        }

        nlohmann::json& statsBlock = sections["sohStats"]["data"];
        fileMetaInfo[fileNum].buildVersionMajor = statsBlock.value("buildVersionMajor", 0);
        fileMetaInfo[fileNum].buildVersionMinor = statsBlock.value("buildVersionMinor", 0);
        fileMetaInfo[fileNum].buildVersionPatch = statsBlock.value("buildVersionPatch", 0);
        SohUtils::CopyStringToCharArray(fileMetaInfo[fileNum].buildVersion, statsBlock.value("buildVersion", ""s),
                                        ARRAY_COUNT(fileMetaInfo[fileNum].buildVersion));
    } catch (const std::exception& e) {
        SPDLOG_ERROR("Save at {} could not be read: {}", fileName.string(), e.what());
        fileMetaInfo[fileNum].valid = false;
        RegisterUnreadableSavePopup(fileNum);
    }
}

void SaveManager::InitMeta(int fileNum) {
    fileMetaInfo[fileNum].configBlocked = configWriteBlocked[fileNum];
    fileMetaInfo[fileNum].valid = true;
    fileMetaInfo[fileNum].deaths = gSaveContext.deaths;
    for (int i = 0; i < ARRAY_COUNT(fileMetaInfo[fileNum].playerName); i++) {
        fileMetaInfo[fileNum].playerName[i] = gSaveContext.playerName[i];
    }
    fileMetaInfo[fileNum].healthCapacity = gSaveContext.healthCapacity;
    fileMetaInfo[fileNum].questItems = gSaveContext.inventory.questItems;
    for (int i = 0; i < ARRAY_COUNT(fileMetaInfo[fileNum].inventoryItems); i++) {
        fileMetaInfo[fileNum].inventoryItems[i] = gSaveContext.inventory.items[i];
    }
    fileMetaInfo[fileNum].equipment = gSaveContext.inventory.equipment;
    fileMetaInfo[fileNum].upgrades = gSaveContext.inventory.upgrades;
    fileMetaInfo[fileNum].isMagicAcquired = gSaveContext.isMagicAcquired;
    fileMetaInfo[fileNum].isDoubleMagicAcquired = gSaveContext.isDoubleMagicAcquired;
    fileMetaInfo[fileNum].rupees = gSaveContext.rupees;
    fileMetaInfo[fileNum].gsTokens = gSaveContext.inventory.gsTokens;
    fileMetaInfo[fileNum].isDoubleDefenseAcquired = gSaveContext.isDoubleDefenseAcquired;
    fileMetaInfo[fileNum].gregFound = Flags_GetRandomizerInf(RAND_INF_GREG_FOUND);
    fileMetaInfo[fileNum].filenameLanguage = gSaveContext.ship.filenameLanguage;
    fileMetaInfo[fileNum].hasWallet = Flags_GetRandomizerInf(RAND_INF_HAS_WALLET) || !IS_RANDO;
    fileMetaInfo[fileNum].triforcePieces =
        IS_RANDO ? gSaveContext.ship.quest.data.randomizer.triforcePiecesCollected : 0;
    fileMetaInfo[fileNum].hasFishingRod = Flags_GetRandomizerInf(RAND_INF_FISHING_POLE_FOUND) || !IS_RANDO;
    fileMetaInfo[fileNum].defense = gSaveContext.inventory.defenseHearts;
    fileMetaInfo[fileNum].health = gSaveContext.health;
    auto randoContext = Rando::Context::GetInstance();

    fileMetaInfo[fileNum].maxTriforcePieces =
        IS_RANDO ? randoContext->GetOption(RSK_TRIFORCE_HUNT_PIECES_TOTAL).Get() : 0;
    fileMetaInfo[fileNum].fishingPoleShuffled =
        IS_RANDO ? (bool)randoContext->GetOption(RSK_SHUFFLE_FISHING_POLE) : false;

    for (int i = 0; i < ARRAY_COUNT(fileMetaInfo[fileNum].seedHash); i++) {
        fileMetaInfo[fileNum].seedHash[i] = randoContext->hashIconIndexes[i];
    }

    fileMetaInfo[fileNum].randoSave = IS_RANDO;
    fileMetaInfo[fileNum].gregforceSave = IS_GREGFORCE;
    fileMetaInfo[fileNum].localWorldShuffle = IS_LOCAL_WORLD_SHUFFLE;
    fileMetaInfo[fileNum].shuffleConfig = gSaveContext.ship.newGameConfig;
    fileMetaInfo[fileNum].shuffleDungeonLayout = NewGameConfig_HasMixedLayout(&gSaveContext.ship.newGameConfig) ?
        NEW_GAME_DUNGEON_MIXED : gSaveContext.ship.localWorldShuffle.masterQuest ?
        NEW_GAME_DUNGEON_MASTER_QUEST : NEW_GAME_DUNGEON_ORIGINAL;
    fileMetaInfo[fileNum].localWorldSeedRating = IS_LOCAL_WORLD_SHUFFLE
        ? (NewGameConfig_GregforceOwnsSeed(&gSaveContext.ship.newGameConfig) ||
           NewGameConfig_IsLayoutOrBankOnly(&gSaveContext.ship.newGameConfig) ||
           NewGameConfig_IsWorldOnly(&gSaveContext.ship.newGameConfig) ||
           (gSaveContext.ship.newGameConfig.sectionVersion >= NEW_GAME_CONFIG_VERSION_V6 &&
            NewGameConfig_IsSkulltulaOnly(&gSaveContext.ship.newGameConfig)) ||
           (gSaveContext.ship.newGameConfig.enemyRulesVersion >= NEW_GAME_HYBRID_ENEMY_RULES_V35 &&
            NewGameConfig_UsesEnemyOnlyBaseLayout(&gSaveContext.ship.newGameConfig))
               ? LOCAL_WORLD_RATING_STANDARD : gSaveContext.ship.localWorldShuffle.seedRating)
        : LOCAL_WORLD_RATING_UNKNOWN;
    // If the file is marked as a Master Quest file or if we're randomized and have at least one master quest dungeon,
    // we need the mq otr.
    fileMetaInfo[fileNum].requiresMasterQuest =
        IS_MASTER_QUEST || (IS_LOCAL_WORLD_SHUFFLE && gSaveContext.ship.localWorldShuffle.masterQuest) ||
        (IS_RANDO && randoContext->GetDungeons()->CountMQ() > 0);
    // If the file is not marked as Master Quest, it could still theoretically be a rando save with all 12 MQ dungeons,
    // in which case we don't actually require a vanilla OTR.
    fileMetaInfo[fileNum].requiresOriginal =
        !IS_MASTER_QUEST && !(IS_LOCAL_WORLD_SHUFFLE && gSaveContext.ship.localWorldShuffle.masterQuest) &&
        (!IS_RANDO || randoContext->GetDungeons()->CountMQ() < 12);

    if (IS_LOCAL_WORLD_SHUFFLE && NewGameConfig_HasMixedLayout(&gSaveContext.ship.newGameConfig)) {
        fileMetaInfo[fileNum].requiresOriginal = true;
        fileMetaInfo[fileNum].requiresMasterQuest = true;
    }
    fileMetaInfo[fileNum].buildVersionMajor = gSaveContext.ship.stats.buildVersionMajor;
    fileMetaInfo[fileNum].buildVersionMinor = gSaveContext.ship.stats.buildVersionMinor;
    fileMetaInfo[fileNum].buildVersionPatch = gSaveContext.ship.stats.buildVersionPatch;
    SohUtils::CopyStringToCharArray(fileMetaInfo[fileNum].buildVersion, gSaveContext.ship.stats.buildVersion,
                                    ARRAY_COUNT(fileMetaInfo[fileNum].buildVersion));
}

void SaveManager::InitFile(bool isDebug) {
    for (InitFunc& func : initFuncs) {
        func(isDebug);
    }
}

void SaveManager::InitFileImpl(bool isDebug) {
    if (isDebug) {
        InitFileDebug();
    } else {
        InitFileNormal();
    }
    Inventory_InitEquipmentCounts(&gSaveContext);
    std::fill_n(gSaveContext.ship.equipmentShopRestock, EQUIPMENT_SHELF_COUNT, 0);
}

void SaveManager::InitFileNormal() {
    gSaveContext.ship.goronSecondaryStages = 0;
    std::fill(std::begin(gSaveContext.ship.collectedSmallKeys), std::end(gSaveContext.ship.collectedSmallKeys), 0);
    gSaveContext.ship.gregIntroductionCompleted = 0;
    gSaveContext.ship.gregAcknowledgedFragments = 0;
    gSaveContext.ship.gregFragmentFlags = 0;
    gSaveContext.ship.gregHintIntroSeen = 0;
    gSaveContext.ship.gregFragmentsUnlocked = 0;
    gSaveContext.ship.gregForestLocation = 0xff;
    gSaveContext.ship.gregFireLocation = 0xff;
    gSaveContext.ship.gregWaterLocation = 0xff;
    gSaveContext.ship.gregLocationsInitialized = 0;
    gSaveContext.ship.newGameConfig = {};
    gSaveContext.ship.progressionInsurance = {};
    gSaveContext.ship.bankHylia = {};
    gSaveContext.ship.localDungeonShuffle = {};
    gSaveContext.ship.localWorldShuffle = {};
    gSaveContext.ship.expandedNaviNextHint = 0;
    gSaveContext.totalDays = 0;
    gSaveContext.bgsDayCount = 0;

    gSaveContext.deaths = 0;
    if (ResourceMgr_GetGameRegion(0) == GAME_REGION_PAL && gSaveContext.language != LANGUAGE_JPN) {
        for (int i = 0; i < ARRAY_COUNT(gSaveContext.playerName); i++) {
            gSaveContext.playerName[i] = 0x3E;
        }
        gSaveContext.ship.filenameLanguage = NAME_LANGUAGE_PAL;
    } else { // GAME_REGION_NTSC
        for (int i = 0; i < ARRAY_COUNT(gSaveContext.playerName); i++) {
            gSaveContext.playerName[i] = 0xDF;
        }
        gSaveContext.ship.filenameLanguage =
            (gSaveContext.language == LANGUAGE_JPN) ? NAME_LANGUAGE_NTSC_JPN : NAME_LANGUAGE_NTSC_ENG;
    }
    gSaveContext.healthCapacity = STARTING_HEALTH;
    gSaveContext.health = STARTING_HEALTH;
    gSaveContext.magicLevel = 0;
    gSaveContext.magic = MAGIC_NORMAL_METER;
    gSaveContext.rupees = 0;
    gSaveContext.swordHealth = 0;
    gSaveContext.naviTimer = 0;
    gSaveContext.isMagicAcquired = 0;
    gSaveContext.isDoubleMagicAcquired = 0;
    gSaveContext.isDoubleDefenseAcquired = 0;
    gSaveContext.bgsFlag = 0;
    gSaveContext.ocarinaGameRoundNum = 0;
    for (int button = 0; button < ARRAY_COUNT(gSaveContext.childEquips.buttonItems); button++) {
        gSaveContext.childEquips.buttonItems[button] = ITEM_NONE;
    }
    for (int button = 0; button < ARRAY_COUNT(gSaveContext.childEquips.cButtonSlots); button++) {
        gSaveContext.childEquips.cButtonSlots[button] = SLOT_NONE;
    }
    gSaveContext.childEquips.equipment = 0;
    for (int button = 0; button < ARRAY_COUNT(gSaveContext.adultEquips.buttonItems); button++) {
        gSaveContext.adultEquips.buttonItems[button] = ITEM_NONE;
    }
    for (int button = 0; button < ARRAY_COUNT(gSaveContext.adultEquips.cButtonSlots); button++) {
        gSaveContext.adultEquips.cButtonSlots[button] = SLOT_NONE;
    }
    gSaveContext.adultEquips.equipment = 0;
    gSaveContext.unk_54 = 0;
    gSaveContext.savedSceneNum = SCENE_LINKS_HOUSE;

    // Equipment
    for (int button = 0; button < ARRAY_COUNT(gSaveContext.equips.buttonItems); button++) {
        gSaveContext.equips.buttonItems[button] = ITEM_NONE;
    }
    for (int button = 0; button < ARRAY_COUNT(gSaveContext.equips.cButtonSlots); button++) {
        gSaveContext.equips.cButtonSlots[button] = SLOT_NONE;
    }
    gSaveContext.equips.equipment = 0x1100;

    // Inventory
    for (int item = 0; item < ARRAY_COUNT(gSaveContext.inventory.items); item++) {
        gSaveContext.inventory.items[item] = ITEM_NONE;
    }
    for (int ammo = 0; ammo < ARRAY_COUNT(gSaveContext.inventory.ammo); ammo++) {
        gSaveContext.inventory.ammo[ammo] = 0;
    }
    gSaveContext.inventory.equipment = 0x1100;
    gSaveContext.inventory.upgrades = 0;
    gSaveContext.inventory.questItems = 0;
    for (int dungeon = 0; dungeon < ARRAY_COUNT(gSaveContext.inventory.dungeonItems); dungeon++) {
        gSaveContext.inventory.dungeonItems[dungeon] = 0;
    }
    for (int dungeon = 0; dungeon < ARRAY_COUNT(gSaveContext.inventory.dungeonKeys); dungeon++) {
        gSaveContext.inventory.dungeonKeys[dungeon] = static_cast<u8>(0xFF);
    }
    gSaveContext.inventory.defenseHearts = 0;
    gSaveContext.inventory.gsTokens = 0;
    for (int scene = 0; scene < ARRAY_COUNT(gSaveContext.sceneFlags); scene++) {
        gSaveContext.sceneFlags[scene].chest = 0;
        gSaveContext.sceneFlags[scene].swch = 0;
        gSaveContext.sceneFlags[scene].clear = 0;
        gSaveContext.sceneFlags[scene].collect = 0;
        gSaveContext.sceneFlags[scene].unk = 0;
        gSaveContext.sceneFlags[scene].rooms = 0;
        gSaveContext.sceneFlags[scene].floors = 0;
    }
    gSaveContext.fw.pos.x = 0;
    gSaveContext.fw.pos.y = 0;
    gSaveContext.fw.pos.z = 0;
    gSaveContext.fw.yaw = 0;
    gSaveContext.fw.playerParams = 0;
    gSaveContext.fw.entranceIndex = 0;
    gSaveContext.fw.roomIndex = 0;
    gSaveContext.fw.set = 0;
    gSaveContext.fw.tempSwchFlags = 0;
    gSaveContext.fw.tempCollectFlags = 0;
    for (int flag = 0; flag < ARRAY_COUNT(gSaveContext.gsFlags); flag++) {
        gSaveContext.gsFlags[flag] = 0;
    }
    for (int highscore = 0; highscore < ARRAY_COUNT(gSaveContext.highScores); highscore++) {
        gSaveContext.highScores[highscore] = 0;
    }
    for (int flag = 0; flag < ARRAY_COUNT(gSaveContext.eventChkInf); flag++) {
        gSaveContext.eventChkInf[flag] = 0;
    }
    for (int flag = 0; flag < ARRAY_COUNT(gSaveContext.itemGetInf); flag++) {
        gSaveContext.itemGetInf[flag] = 0;
    }
    for (int flag = 0; flag < ARRAY_COUNT(gSaveContext.infTable); flag++) {
        gSaveContext.infTable[flag] = 0;
    }
    // Currently randomizer flags are accessible from all quests
    for (int flag = 0; flag < ARRAY_COUNT(gSaveContext.ship.randomizerInf); flag++) {
        gSaveContext.ship.randomizerInf[flag] = 0;
    }
    gSaveContext.worldMapAreaData = 0;
    gSaveContext.scarecrowLongSongSet = 0;
    for (int i = 0; i < ARRAY_COUNT(gSaveContext.scarecrowLongSong); i++) {
        gSaveContext.scarecrowLongSong[i].pitch = 0;
        gSaveContext.scarecrowLongSong[i].length = 0;
        gSaveContext.scarecrowLongSong[i].volume = 0;
        gSaveContext.scarecrowLongSong[i].vibrato = 0;
        gSaveContext.scarecrowLongSong[i].bend = 0;
        gSaveContext.scarecrowLongSong[i].bFlat4Flag = 0;
    }
    gSaveContext.scarecrowSpawnSongSet = 0;
    for (int i = 0; i < ARRAY_COUNT(gSaveContext.scarecrowSpawnSong); i++) {
        gSaveContext.scarecrowSpawnSong[i].pitch = 0;
        gSaveContext.scarecrowSpawnSong[i].length = 0;
        gSaveContext.scarecrowSpawnSong[i].volume = 0;
        gSaveContext.scarecrowSpawnSong[i].vibrato = 0;
        gSaveContext.scarecrowSpawnSong[i].bend = 0;
        gSaveContext.scarecrowSpawnSong[i].bFlat4Flag = 0;
    }

    gSaveContext.horseData.scene = SCENE_HYRULE_FIELD;
    gSaveContext.horseData.pos.x = -1840;
    gSaveContext.horseData.pos.y = 72;
    gSaveContext.horseData.pos.z = 5497;
    gSaveContext.horseData.angle = -0x6AD9;
    gSaveContext.magicLevel = 0;
    gSaveContext.infTable[29] = 1;
    gSaveContext.sceneFlags[5].swch = 0x40000000;

    // SoH specific
    gSaveContext.ship.backupFW = gSaveContext.fw;
    gSaveContext.ship.pendingSale = ITEM_NONE;
    gSaveContext.ship.pendingSaleMod = MOD_NONE;
    gSaveContext.ship.pendingIceTrapCount = 0;
    gSaveContext.ship.maskMemory = PLAYER_MASK_NONE;

    // Init with normal quest unless only an MQ rom is provided
    gSaveContext.ship.quest.id = OTRGlobals::Instance->HasOriginal() ? QUEST_NORMAL : QUEST_MASTER;
}

// Debug saves start with shuffled abilities
static void SetDebugRandoAbilities() {
    static const std::array<RandomizerInf, 22> sFlags = {
        RAND_INF_CAN_SWIM,
        RAND_INF_CAN_CLIMB,
        RAND_INF_CAN_CRAWL,
        RAND_INF_CAN_GRAB,
        RAND_INF_CAN_OPEN_CHEST,
        RAND_INF_CAN_OPEN_LARGE_CHEST,
        RAND_INF_CAN_SPEAK_DEKU,
        RAND_INF_CAN_SPEAK_GERUDO,
        RAND_INF_CAN_SPEAK_GORON,
        RAND_INF_CAN_SPEAK_HYLIAN,
        RAND_INF_CAN_SPEAK_KOKIRI,
        RAND_INF_CAN_SPEAK_ZORA,
        RAND_INF_HAS_WALLET,
        RAND_INF_HAS_OCARINA_A,
        RAND_INF_HAS_OCARINA_C_UP,
        RAND_INF_HAS_OCARINA_C_DOWN,
        RAND_INF_HAS_OCARINA_C_LEFT,
        RAND_INF_HAS_OCARINA_C_RIGHT,
        RAND_INF_FISHING_POLE_FOUND,
        RAND_INF_HAS_SCARECROWS_SONG,
        RAND_INF_OBTAINED_NAYRUS_LOVE,
        RAND_INF_OBTAINED_ROCS_FEATHER,
    };
    for (RandomizerInf flag : sFlags) {
        Flags_SetRandomizerInf(flag);
    }
    for (int flag = RAND_INF_DEATH_MOUNTAIN_CRATER_BEAN_SOUL; flag <= RAND_INF_ZORAS_RIVER_BEAN_SOUL; flag++) {
        Flags_SetRandomizerInf(static_cast<RandomizerInf>(flag));
    }
}

// Mirrors decomp Sram_InitDebugSave
static void InitDebugSave() {
    gSaveContext.totalDays = 0;
    gSaveContext.bgsDayCount = 0;

    gSaveContext.deaths = 0;
    if (ResourceMgr_GetGameRegion(0) == GAME_REGION_PAL && gSaveContext.language != LANGUAGE_JPN) {
        const static std::array<u8, 8> sPlayerName = { 0x15, 0x12, 0x17, 0x14, 0x3E, 0x3E, 0x3E, 0x3E };

        for (int i = 0; i < ARRAY_COUNT(gSaveContext.playerName); i++) {
            gSaveContext.playerName[i] = sPlayerName[i];
        }
        gSaveContext.ship.filenameLanguage = NAME_LANGUAGE_PAL;
    } else if (gSaveContext.language == LANGUAGE_JPN) { // Japanese
        const static std::array<u8, 8> sPlayerName = { 0x81, 0x87, 0x61, 0xDF, 0xDF, 0xDF, 0xDF, 0xDF };

        for (int i = 0; i < ARRAY_COUNT(gSaveContext.playerName); i++) {
            gSaveContext.playerName[i] = sPlayerName[i];
        }
        gSaveContext.ship.filenameLanguage = NAME_LANGUAGE_NTSC_JPN;
    } else { // GAME_REGION_NTSC
        const static std::array<u8, 8> sPlayerName = { 0xB6, 0xB3, 0xB8, 0xB5, 0xDF, 0xDF, 0xDF, 0xDF };

        for (int i = 0; i < ARRAY_COUNT(gSaveContext.playerName); i++) {
            gSaveContext.playerName[i] = sPlayerName[i];
        }
        gSaveContext.ship.filenameLanguage =
            (gSaveContext.language == LANGUAGE_JPN) ? NAME_LANGUAGE_NTSC_JPN : NAME_LANGUAGE_NTSC_ENG;
    }
    gSaveContext.healthCapacity = 0xE0;
    gSaveContext.health = 0xE0;
    gSaveContext.magicLevel = 0;
    gSaveContext.magic = 0x30;
    gSaveContext.rupees = 150;
    gSaveContext.swordHealth = 8;
    gSaveContext.naviTimer = 0;
    gSaveContext.isMagicAcquired = 1;
    gSaveContext.isDoubleMagicAcquired = 0;
    gSaveContext.isDoubleDefenseAcquired = 0;
    gSaveContext.bgsFlag = 0;
    gSaveContext.ocarinaGameRoundNum = 0;
    for (int button = 0; button < ARRAY_COUNT(gSaveContext.childEquips.buttonItems); button++) {
        gSaveContext.childEquips.buttonItems[button] = ITEM_NONE;
    }
    for (int button = 0; button < ARRAY_COUNT(gSaveContext.childEquips.cButtonSlots); button++) {
        gSaveContext.childEquips.cButtonSlots[button] = SLOT_NONE;
    }
    gSaveContext.childEquips.equipment = 0;
    for (int button = 0; button < ARRAY_COUNT(gSaveContext.adultEquips.buttonItems); button++) {
        gSaveContext.adultEquips.buttonItems[button] = ITEM_NONE;
    }
    for (int button = 0; button < ARRAY_COUNT(gSaveContext.adultEquips.cButtonSlots); button++) {
        gSaveContext.adultEquips.cButtonSlots[button] = SLOT_NONE;
    }
    gSaveContext.adultEquips.equipment = 0;
    gSaveContext.unk_54 = 0;
    gSaveContext.savedSceneNum = 0x51;

    // Equipment
    static std::array<u8, 8> sButtonItems = { ITEM_SWORD_MASTER, ITEM_BOW,  ITEM_BOMB, ITEM_OCARINA_FAIRY,
                                              ITEM_NONE,         ITEM_NONE, ITEM_NONE, ITEM_NONE };
    for (int button = 0; button < ARRAY_COUNT(gSaveContext.equips.buttonItems); button++) {
        gSaveContext.equips.buttonItems[button] = sButtonItems[button];
    }
    static std::array<u8, 7> sCButtonSlots = { SLOT_BOW,  SLOT_BOMB, SLOT_OCARINA, SLOT_NONE,
                                               SLOT_NONE, SLOT_NONE, SLOT_NONE };
    for (int button = 0; button < ARRAY_COUNT(gSaveContext.equips.cButtonSlots); button++) {
        gSaveContext.equips.cButtonSlots[button] = sCButtonSlots[button];
    }
    gSaveContext.equips.equipment = 0x1122;

    // Inventory
    static std::array<u8, 24> sItems = {
        ITEM_STICK,     ITEM_NUT,           ITEM_BOMB,         ITEM_BOW,         ITEM_ARROW_FIRE,  ITEM_DINS_FIRE,
        ITEM_SLINGSHOT, ITEM_OCARINA_FAIRY, ITEM_BOMBCHU,      ITEM_HOOKSHOT,    ITEM_ARROW_ICE,   ITEM_FARORES_WIND,
        ITEM_BOOMERANG, ITEM_LENS,          ITEM_BEAN,         ITEM_HAMMER,      ITEM_ARROW_LIGHT, ITEM_NAYRUS_LOVE,
        ITEM_BOTTLE,    ITEM_POTION_RED,    ITEM_POTION_GREEN, ITEM_POTION_BLUE, ITEM_POCKET_EGG,  ITEM_WEIRD_EGG,
    };
    for (int item = 0; item < ARRAY_COUNT(gSaveContext.inventory.items); item++) {
        gSaveContext.inventory.items[item] = sItems[item];
    }
    static std::array<s8, 16> sAmmo = { 50, 50, 10, 30, 1, 1, 30, 1, 50, 1, 1, 1, 1, 1, 1, 1 };
    for (int ammo = 0; ammo < ARRAY_COUNT(gSaveContext.inventory.ammo); ammo++) {
        gSaveContext.inventory.ammo[ammo] = sAmmo[ammo];
    }
    gSaveContext.inventory.equipment = 0x7777;
    gSaveContext.inventory.upgrades = 0x125249;
    gSaveContext.inventory.questItems = 0x1E3FFFF;
    static std::array<u8, 20> sDungeonItems = { 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 };
    for (int dungeon = 0; dungeon < ARRAY_COUNT(gSaveContext.inventory.dungeonItems); dungeon++) {
        gSaveContext.inventory.dungeonItems[dungeon] = sDungeonItems[dungeon];
    }
    for (int dungeon = 0; dungeon < ARRAY_COUNT(gSaveContext.inventory.dungeonKeys); dungeon++) {
        gSaveContext.inventory.dungeonKeys[dungeon] = 8;
    }
    gSaveContext.inventory.defenseHearts = 0;
    gSaveContext.inventory.gsTokens = 0;

    gSaveContext.horseData.scene = SCENE_HYRULE_FIELD;
    gSaveContext.horseData.pos.x = -1840;
    gSaveContext.horseData.pos.y = 72;
    gSaveContext.horseData.pos.z = 5497;
    gSaveContext.horseData.angle = -0x6AD9;
    gSaveContext.infTable[0] |= 0x5009;
    gSaveContext.infTable[29] = 0; // unset flag from normal file setup
    gSaveContext.eventChkInf[0] |= 0x123F;
    gSaveContext.eventChkInf[8] |= 1;
    gSaveContext.eventChkInf[12] |= 0x10;

    if (LINK_AGE_IN_YEARS == YEARS_CHILD) {
        gSaveContext.equips.buttonItems[0] = ITEM_SWORD_KOKIRI;
        Inventory_ChangeEquipment(EQUIP_TYPE_SWORD, EQUIP_VALUE_SWORD_KOKIRI);
        if (gSaveContext.fileNum == 0xFF) {
            gSaveContext.equips.buttonItems[1] = ITEM_SLINGSHOT;
            gSaveContext.equips.cButtonSlots[0] = SLOT_SLINGSHOT;
            Inventory_ChangeEquipment(EQUIP_TYPE_SHIELD, EQUIP_VALUE_SHIELD_DEKU);
        }
    }

    gSaveContext.entranceIndex = ENTR_HYRULE_FIELD_PAST_BRIDGE_SPAWN;
    gSaveContext.magicLevel = 0;
    gSaveContext.sceneFlags[5].swch = 0x40000000;

    SetDebugRandoAbilities();
}

void SaveManager::InitFileDebug() {
    InitFileNormal();

    // don't apply gDebugSaveFileMode on the title screen
    if (gSaveContext.fileNum != 0xFF) {
        if (CVarGetInteger(CVAR_DEVELOPER_TOOLS("DebugSaveFileMode"), 1) == 2) {
            InitFileMaxed();
            return;
        } else if (CVarGetInteger(CVAR_DEVELOPER_TOOLS("DebugSaveFileMode"), 1) == 0) {
            return;
        }
    }

    InitDebugSave();
}

// Debug save with everything maxed out
void SaveManager::InitFileMaxed() {
    InitDebugSave();

    gSaveContext.healthCapacity = MAX_HEALTH;
    gSaveContext.health = MAX_HEALTH;
    gSaveContext.magicLevel = 2;
    gSaveContext.magic = MAGIC_DOUBLE_METER;
    gSaveContext.rupees = 500;
    gSaveContext.isDoubleMagicAcquired = 1;
    gSaveContext.isDoubleDefenseAcquired = 1;
    gSaveContext.bgsFlag = 1;

    // only set the ocarina button, child age already changed the sword button
    gSaveContext.equips.buttonItems[3] = ITEM_OCARINA_TIME;

    // Inventory
    static std::array<u8, 24> sItems = {
        ITEM_STICK,     ITEM_NUT,          ITEM_BOMB,    ITEM_BOW,      ITEM_ARROW_FIRE,  ITEM_DINS_FIRE,
        ITEM_SLINGSHOT, ITEM_OCARINA_TIME, ITEM_BOMBCHU, ITEM_LONGSHOT, ITEM_ARROW_ICE,   ITEM_FARORES_WIND,
        ITEM_BOOMERANG, ITEM_LENS,         ITEM_BEAN,    ITEM_HAMMER,   ITEM_ARROW_LIGHT, ITEM_NAYRUS_LOVE,
        ITEM_FAIRY,     ITEM_FAIRY,        ITEM_BUG,     ITEM_FISH,     ITEM_CLAIM_CHECK, ITEM_MASK_BUNNY,
    };
    for (int item = 0; item < ARRAY_COUNT(gSaveContext.inventory.items); item++) {
        gSaveContext.inventory.items[item] = sItems[item];
    }
    static std::array<s8, 16> sAmmo = { 30, 40, 40, 50, 0, 0, 50, 0, 50, 0, 0, 0, 0, 0, 15, 0 };
    for (int ammo = 0; ammo < ARRAY_COUNT(gSaveContext.inventory.ammo); ammo++) {
        gSaveContext.inventory.ammo[ammo] = sAmmo[ammo];
    }
    gSaveContext.inventory.upgrades = 3597531;
    gSaveContext.inventory.questItems = 33554431;
    for (int dungeon = 0; dungeon < ARRAY_COUNT(gSaveContext.inventory.dungeonItems); dungeon++) {
        gSaveContext.inventory.dungeonItems[dungeon] = 7;
    }
    for (int dungeon = 0; dungeon < ARRAY_COUNT(gSaveContext.inventory.dungeonKeys); dungeon++) {
        gSaveContext.inventory.dungeonKeys[dungeon] = 9;
    }
    gSaveContext.inventory.defenseHearts = 20;
    gSaveContext.inventory.gsTokens = 100;

    // set all the "Entered *" flags for dungeons
    for (int i = 0; i < 0xF; i += 1) {
        Flags_SetInfTable(0x1A0 + i);
    }
    Flags_SetInfTable(INFTABLE_ENTERED_HYRULE_CASTLE);

    Flags_SetEventChkInf(EVENTCHKINF_OPENED_THE_DOOR_OF_TIME);
    Flags_SetEventChkInf(EVENTCHKINF_EPONA_OBTAINED);
    Flags_SetEventChkInf(EVENTCHKINF_KING_ZORA_MOVED);
    Flags_SetEventChkInf(EVENTCHKINF_BEGAN_NABOORU_BATTLE);
    Flags_SetEventChkInf(EVENTCHKINF_BEGAN_GOHMA_BATTLE);
    Flags_SetEventChkInf(EVENTCHKINF_BEGAN_KING_DODONGO_BATTLE);
    Flags_SetEventChkInf(EVENTCHKINF_BEGAN_PHANTOM_GANON_BATTLE);
    Flags_SetEventChkInf(EVENTCHKINF_BEGAN_VOLVAGIA_BATTLE);
    Flags_SetEventChkInf(EVENTCHKINF_BEGAN_MORPHA_BATTLE);
    Flags_SetEventChkInf(EVENTCHKINF_BEGAN_TWINROVA_BATTLE);
    Flags_SetEventChkInf(EVENTCHKINF_BEGAN_BARINA_BATTLE);
    Flags_SetEventChkInf(EVENTCHKINF_BEGAN_BONGO_BONGO_BATTLE);
    Flags_SetEventChkInf(EVENTCHKINF_BEGAN_GANONDORF_BATTLE);
    Flags_SetEventChkInf(EVENTCHKINF_ENTERED_MASTER_SWORD_CHAMBER);
    Flags_SetEventChkInf(EVENTCHKINF_ENTERED_HYRULE_FIELD);
    Flags_SetEventChkInf(EVENTCHKINF_ENTERED_DEATH_MOUNTAIN_TRAIL);
    Flags_SetEventChkInf(EVENTCHKINF_ENTERED_KAKARIKO_VILLAGE);
    Flags_SetEventChkInf(EVENTCHKINF_ENTERED_ZORAS_DOMAIN);
    Flags_SetEventChkInf(EVENTCHKINF_ENTERED_HYRULE_CASTLE);
    Flags_SetEventChkInf(EVENTCHKINF_ENTERED_GORON_CITY);
    Flags_SetEventChkInf(EVENTCHKINF_ENTERED_TEMPLE_OF_TIME);
    Flags_SetEventChkInf(EVENTCHKINF_ENTERED_DEKU_TREE);
    Flags_SetEventChkInf(EVENTCHKINF_ENTERED_DODONGOS_CAVERN);
    Flags_SetEventChkInf(EVENTCHKINF_ENTERED_LAKE_HYLIA);
    Flags_SetEventChkInf(EVENTCHKINF_ENTERED_GERUDO_VALLEY);
    Flags_SetEventChkInf(EVENTCHKINF_ENTERED_GERUDOS_FORTRESS);
    Flags_SetEventChkInf(EVENTCHKINF_ENTERED_LON_LON_RANCH);
    Flags_SetEventChkInf(EVENTCHKINF_ENTERED_JABU_JABUS_BELLY);
    Flags_SetEventChkInf(EVENTCHKINF_ENTERED_GRAVEYARD);
    Flags_SetEventChkInf(EVENTCHKINF_ENTERED_ZORAS_FOUNTAIN);
    Flags_SetEventChkInf(EVENTCHKINF_ENTERED_DESERT_COLOSSUS);
    Flags_SetEventChkInf(EVENTCHKINF_ENTERED_DEATH_MOUNTAIN_CRATER);
    Flags_SetEventChkInf(EVENTCHKINF_ENTERED_GANONS_CASTLE_EXTERIOR);
}

// Threaded SaveFile takes copy of gSaveContext for local unmodified storage

bool SaveManager::SaveFileThreaded(int fileNum, const SaveContext& saveContext, int sectionID, uint64_t generation,
                                   LoachQuest::State hunt, const OrdinaryFish::Snapshot& fish, bool createOnly, std::string* error) {
    std::lock_guard<std::mutex> guard(saveMtx);
    auto fail = [&](const std::string& reason) { if (error) *error = reason; return false; };
    if (fileNum < 0 || fileNum >= MaxFiles || configWriteBlocked[fileNum] ||
        generation != loadGeneration[fileNum].load()) return fail("Slot is protected or the snapshot is stale.");
    if (createOnly && (sectionID != SECTION_ID_BASE || saveContext.fileNum != fileNum ||
                       std::filesystem::exists(GetFileName(fileNum))))
        return fail("Create-only save requires the matching empty slot and a full snapshot.");
    const bool shuffle=saveContext.ship.quest.id==QUEST_LOCAL_WORLD_SHUFFLE;
    const bool full=sectionID==SECTION_ID_BASE;
    if (shuffle && (saveContext.fileNum!=fileNum || (!createOnly && (!fish.order ||
        fish.order<=OrdinaryFish::published.at(fileNum))))) return fail("Stale fish snapshot.");
    std::string migration;
    nlohmann::json prior;
    // Recheck the actual destination before any mutation, including partial saves.
    try {
        if (std::filesystem::exists(GetFileName(fileNum))) {
            std::ifstream existing(GetFileName(fileNum),std::ios::binary);
            const std::string bytes((std::istreambuf_iterator<char>(existing)),{});
            const auto disk=nlohmann::json::parse(bytes);
            const auto persisted = PreflightNewGameConfig(disk);
            const auto& blocks=disk.at("sections");
            if (shuffle != (disk.value("questId",-1)==QUEST_LOCAL_WORLD_SHUFFLE))
                throw ConfigRefusal("Shuffle file identity changed.");
            if (shuffle) {
                if (OrdinaryFish::Wrapped(blocks)) {
                    prior=blocks.at("newGameConfig").at("priorConfig");
                    const auto& loaded=saveBlock.at("sections");
                    if (!OrdinaryFish::Wrapped(loaded) ||
                        OrdinaryFish::CurrentEnvelope(blocks)!=OrdinaryFish::CurrentEnvelope(loaded))
                        return fail("Reload upgraded file.");
                    if (!OrdinaryFish::CurrentEnvelope(blocks)) {
                        if (full) migration=bytes;
                    } else {
                        if (loaded.at("exceptionalFish")!=blocks.at("exceptionalFish"))
                            return fail("Exceptional fish state changed on disk.");
                        const auto old=OrdinaryFish::Decode(blocks,SLOT_BOTTLE_1,ITEM_FISH);
                        if ((old.sold & fish.state.sold)!=old.sold) return fail("Stale exceptional sale.");
                    }
                } else {
                    if (OrdinaryFish::Wrapped(saveBlock.at("sections"))) return fail("Refusing stale downgrade.");
                    if (blocks.contains("newGameConfig")) prior=blocks.at("newGameConfig");
                    if (full) migration=bytes;
                }
            }
            if (persisted.policy == NEW_GAME_CONFIG_LOCKED &&
                !ConfigsEqual(persisted, saveContext.ship.newGameConfig))
                throw ConfigRefusal("A locked save configuration cannot be changed.");
            if (persisted.loachEnabled != saveContext.ship.newGameConfig.loachEnabled ||
                (persisted.loachEnabled && !hunt.SuccessorOf(LoachQuest::Read(disk.at("sections"),SLOT_BOTTLE_1,ITEM_FISH))))
                throw ConfigRefusal("Stale or mismatched Hunt snapshot.");
            if (hunt.Owned() && disk.at("sections").at("loachHunt").at("version") == 1) {
                const auto old = LoachQuest::Read(disk.at("sections"), SLOT_BOTTLE_1, ITEM_FISH);
                if (!old.Pending() || sectionID != SECTION_ID_BASE || hunt.bonusItem != ITEM_BOTTLE)
                    return fail("Claim requires a durable completed Hunt.");
                // Keep each previous slot lifetime recoverable without overwriting older backups.
                auto backup = GetFileName(fileNum);
                backup += ".pre-LH6-" + std::to_string(std::chrono::system_clock::now().time_since_epoch().count()) + ".bak";
                if (!WriteFileSafely(backup, GetFileTempName(fileNum), disk.dump(1), true))
                    return fail("Could not preserve the pending Hunt.");
            }
            if (NewGameConfig_GregforceEnabled(&persisted)) {
                const auto& progress = disk.at("sections").at("gregQuest").at("data");
                const auto& ship = saveContext.ship;
                if (ship.quest.id != QUEST_LOCAL_WORLD_SHUFFLE ||
                    progress.at("forestLocation") != ship.gregForestLocation ||
                    progress.at("fireLocation") != ship.gregFireLocation ||
                    progress.at("waterLocation") != ship.gregWaterLocation)
                    throw ConfigRefusal("Frozen Gregforce assignments cannot be changed.");
            }
            if (NewGameConfig_UsesEnemyOnlyBaseLayout(&persisted) &&
                disk.at("sections").at("base").at("data").at("isMasterQuest").get<bool>() !=
                    (saveContext.ship.localWorldShuffle.masterQuest != 0))
                throw ConfigRefusal("A locked enemy-only layout cannot be changed.");
        }
        if (shuffle && !createOnly && !std::filesystem::exists(GetFileName(fileNum)))
            return fail("Missing Shuffle destination.");
        if (saveContext.ship.newGameConfig.loachEnabled &&
            (saveContext.fileNum != fileNum || !hunt.Valid(&saveContext.inventory.items[SLOT_BOTTLE_1],ITEM_FISH) ||
             (!createOnly && !std::filesystem::exists(GetFileName(fileNum)))))
            throw ConfigRefusal("Invalid Hunt save ownership or inventory.");
        if (const char* reason = NewGameConfig_ValidateForSave(&saveContext))
            throw ConfigRefusal(reason);
        if (createOnly && saveContext.ship.quest.id == QUEST_LOCAL_WORLD_SHUFFLE &&
            (saveContext.ship.newGameConfig.policy == NEW_GAME_CONFIG_LEGACY ||
             saveContext.ship.newGameConfig.itemShuffle == NEW_GAME_CONFIG_LOCAL) &&
            !LocalWorldShuffle_ValidateData(&saveContext.ship.localWorldShuffle,
                                           NewGameConfig_LocalWorldRules(&saveContext.ship.newGameConfig), &saveContext.ship.newGameConfig))
            throw ConfigRefusal("The creation snapshot has invalid Local World data.");
        if (saveContext.ship.newGameConfig.policy == NEW_GAME_CONFIG_LOCKED &&
            saveContext.ship.localDungeonShuffle.state != LOCAL_DUNGEON_SHUFFLE_OFF)
            throw ConfigRefusal("Locked configuration conflicts with a dungeon shuffle payload.");
    } catch (const std::exception& e) {
        if (!createOnly) configWriteBlocked[fileNum] = true;
        SPDLOG_ERROR("Save blocked for slot {}: {}", fileNum, e.what());
        return fail(e.what());
    }
    SPDLOG_INFO("Save File - fileNum: {}", fileNum);
    auto previousBlock = saveBlock;
    try {
        if (createOnly) saveBlock = nlohmann::json::object();
        // Needed for first time save, hasn't changed in forever anyway
        saveBlock["version"] = 1;
        auto& sections = saveBlock["sections"];
        // A fresh file has no sections yet. Key-based erase() requires an object,
        // so initialize the container before removing stale quest-specific sections.
        if (sections.is_null()) {
            sections = nlohmann::json::object();
        }
        if (saveContext.ship.quest.id == QUEST_LOCAL_WORLD_SHUFFLE) {
            saveBlock["questId"] = QUEST_LOCAL_WORLD_SHUFFLE;
            sections.erase("randomizer");
            if (saveContext.ship.newGameConfig.policy == NEW_GAME_CONFIG_LOCKED &&
                saveContext.ship.newGameConfig.itemShuffle == NEW_GAME_CONFIG_OFF)
                sections.erase("localWorldShuffle");
        } else {
            saveBlock.erase("questId");
            sections.erase("localWorldShuffle");
        }
        if (saveContext.ship.quest.id == QUEST_GREGFORCE) {
            saveBlock["questId"] = QUEST_GREGFORCE;
            sections.erase("randomizer");
        }
        if (!Gregforce_IsActiveForSave(&saveContext)) {
            sections.erase("gregIntroduction");
            sections.erase("gregQuest");
        }
        if (saveContext.ship.quest.id == QUEST_RANDOMIZER) {
            saveBlock["fileType"] = FILE_TYPE_SAVE_RANDO;
        } else {
            saveBlock["fileType"] = FILE_TYPE_SAVE_VANILLA;
        }
        const bool insuranceEnabled = ProgressionInsurance_ConfigEnabled(&saveContext.ship.newGameConfig);
        if (insuranceEnabled &&
            !ProgressionInsurance_Validate(&saveContext.ship.localWorldShuffle, &saveContext.ship.progressionInsurance,
                                           saveContext.eventChkInf[divingEventWord] & divingEventMask,
                                           ProgressionInsurance_OwnsLegacyTheaterSword(&saveContext)))
            throw ConfigRefusal("Invalid Progression Insurance snapshot.");
        if (!insuranceEnabled) sections.erase("progressionInsurance");
        if (shuffle && full) {
            sections.erase("newGameConfig");
            sections.erase("ordinaryFish");
            sections.erase("exceptionalFish");
        }
        if (shuffle && !full && sectionSaveHandlers.at(sectionID).name=="newGameConfig") return true;
        if ((!shuffle || full) && saveContext.ship.newGameConfig.policy == NEW_GAME_CONFIG_LEGACY)
            sections.erase("newGameConfig");
        if (sectionID != SECTION_ID_BASE && sectionSaveHandlers.at(sectionID).name == "progressionInsurance")
            return false; // Receipt history is only meaningful in the same snapshot as the inventory and native flags.
        if (sectionID != SECTION_ID_BASE && sectionSaveHandlers.at(sectionID).name == "newGameConfig" &&
            saveContext.ship.newGameConfig.policy == NEW_GAME_CONFIG_LEGACY) return true;
        if (sectionID == SECTION_ID_BASE) {
            const auto& timers = saveContext.ship.equipmentShopRestock;
            const bool hasEquipmentCooldown = std::any_of(std::begin(timers), std::end(timers),
                                                          [](u32 remaining) { return remaining != 0; });
            if (!hasEquipmentCooldown) sections.erase(equipmentShopRestockSection);
            for (auto& sectionHandlerPair : sectionSaveHandlers) {
                auto& saveFuncInfo = sectionHandlerPair.second;
                // Don't call SaveFuncs for sections that aren't tied to game save
                if (!saveFuncInfo.saveWithBase ||
                    ((saveFuncInfo.name == "gregIntroduction" || saveFuncInfo.name == "gregQuest") &&
                     !Gregforce_IsActiveForSave(&saveContext)) ||
                    (saveFuncInfo.name == "progressionInsurance" && !insuranceEnabled) ||
                    (saveFuncInfo.name == equipmentShopRestockSection && !hasEquipmentCooldown) ||
                    (saveFuncInfo.name == "newGameConfig" && saveContext.ship.newGameConfig.policy == NEW_GAME_CONFIG_LEGACY) ||
                    (saveFuncInfo.name == "randomizer" && saveContext.ship.quest.id != QUEST_RANDOMIZER) ||
                    (saveFuncInfo.name == "localWorldShuffle" &&
                     (saveContext.ship.quest.id != QUEST_LOCAL_WORLD_SHUFFLE ||
                      (saveContext.ship.newGameConfig.policy == NEW_GAME_CONFIG_LOCKED &&
                       saveContext.ship.newGameConfig.itemShuffle == NEW_GAME_CONFIG_OFF)))) {
                    continue;
                }
                nlohmann::json& sectionBlock = saveBlock["sections"][saveFuncInfo.name];
                sectionBlock["version"] = sectionHandlerPair.second.version;
                if (saveFuncInfo.name == "newGameConfig") {
                    const u8 version = saveContext.ship.newGameConfig.sectionVersion;
                    sectionBlock["version"] = version ? version : NEW_GAME_CONFIG_VERSION;
                    sectionBlock["data"] = nlohmann::json::object();
                }
                // If any save file is loaded for medatata, or a spoiler log is loaded (not sure which at this point), there
                // is still data in the "randomizer" section This clears the randomizer data block if and only if the
                // section being called is "randomizer" and the current save file is not a randomizer save file.

                currentJsonContext = &sectionBlock["data"];
                sectionHandlerPair.second.func(saveContext, sectionID, true);
            }
        } else {
            SaveFuncInfo svi = sectionSaveHandlers.find(sectionID)->second;
            auto& sectionName = svi.name;
            if (sectionName == equipmentShopRestockSection || sectionName == "gregIntroduction" ||
                sectionName == "gregQuest") return false;
            auto sectionVersion = svi.version;
            // If section has a parentSection, it is a subsection. Load parentSection version and set sectionBlock to parent
            // string
            if (svi.parentSection != -1 && svi.parentSection < sectionIndex) {
                auto parentSvi = sectionSaveHandlers.find(svi.parentSection)->second;
                sectionName = parentSvi.name;
                sectionVersion = parentSvi.version;
            }
            nlohmann::json& sectionBlock = saveBlock["sections"][sectionName];
            sectionBlock["version"] = sectionVersion;
            currentJsonContext = &sectionBlock["data"];
            svi.func(saveContext, sectionID, false);
        }

        if (saveContext.ship.newGameConfig.loachEnabled) {
            if (sectionID == SECTION_ID_BASE) {
                auto& cfg = sections.at("newGameConfig");
                cfg["shuffleVersion"] = saveContext.ship.newGameConfig.sectionVersion;
                cfg["version"] = 10;
                sections["loachHunt"] = LoachQuest::Write(hunt);
            }
        } else sections.erase("loachHunt");
        if (shuffle && full) {
            if (createOnly && sections.contains("newGameConfig")) prior=sections.at("newGameConfig");
            sections["newGameConfig"]={{"version",12},{"priorConfig",prior}};
            sections["exceptionalFish"]=OrdinaryFish::EncodeRare(fish.state);
            sections["ordinaryFish"]=OrdinaryFish::Encode(fish.state);
        }
        if (shuffle && !ConfigsEqual(PreflightNewGameConfig(saveBlock),saveContext.ship.newGameConfig))
            throw ConfigRefusal("Inconsistent Shuffle publication.");
        if (!migration.empty()) {
            auto backup=GetFileName(fileNum);
            backup += ".pre-FT3-"+std::to_string(std::chrono::system_clock::now().time_since_epoch().count())+".bak";
            if (!WriteFileSafely(backup,GetFileTempName(fileNum),migration,true))
                throw ConfigRefusal("Could not preserve the pre-FT3 save.");
            std::ifstream check(backup,std::ios::binary);
            if (std::string((std::istreambuf_iterator<char>(check)),{})!=migration)
                throw ConfigRefusal("FT3 backup verification failed.");
        }
        if (!WriteFileSafely(GetFileName(fileNum), GetFileTempName(fileNum), saveBlock.dump(1), createOnly)) {
            saveBlock = std::move(previousBlock);
            currentJsonContext = nullptr;
            return fail("The complete save could not be published. The previous file was not replaced.");
        }
    } catch (const std::exception& e) {
        saveBlock = std::move(previousBlock);
        currentJsonContext = nullptr;
        return fail(e.what());
    }
#ifdef MO_LH5
    if (sectionID == SECTION_ID_BASE && hunt.rule) LoachQuest::PublishPond(fileNum, hunt.delivered);
#endif
    if (shuffle && !createOnly) OrdinaryFish::published.at(fileNum)=fish.order;
    // Publication is irreversible success. A notification error must not invite an overwrite retry.
    if (createOnly) {
        gSaveContext = saveContext;
        LoachQuest::live.Bind(hunt.rule ? fileNum : -1,hunt);
        OrdinaryFish::Bind(shuffle ? fileNum : -1,fish.state);
    }
    try {
        InitMeta(fileNum);
        GameInteractor::Instance->ExecuteHooks<GameInteractor::OnSaveFile>(fileNum, sectionID);
    } catch (const std::exception& e) {
        SPDLOG_ERROR("Save committed, but notification failed: {}", e.what());
    }
    SPDLOG_INFO("Save File Finish - fileNum: {}", fileNum);
    return true;
}

bool SaveManager::CreateFileFromSnapshot(int fileNum, const SaveContext& snapshot, std::string& error) {
    error.clear();
    if (fileNum < 0 || fileNum >= MaxFiles) { error = "Invalid creation slot."; return false; }
    auto immutable = std::make_unique<SaveContext>(snapshot);
    ThreadPoolWait(); // Never wait while holding saveMtx.
    try {
        LoachQuest::State hunt{};
        if (snapshot.ship.newGameConfig.loachEnabled) {
            hunt.rule = LH2::AssignmentVersion;
            hunt.seed = LocalWorldShuffle_ReviewedSeedNumber();
            const auto assigned = LH2::Assign(hunt.seed);
            for (int i=0;i<5;++i) hunt.windows[i] = static_cast<u8>(assigned.bySite[i]);
        }
        OrdinaryFish::Snapshot fish{};
        fish.state.held=OrdinaryFish::Historical(OrdinaryFish::Classify(&snapshot.inventory.items[SLOT_BOTTLE_1],hunt,ITEM_FISH));
        return SaveFileThreaded(fileNum, *immutable, SECTION_ID_BASE, loadGeneration[fileNum].load(), hunt, fish, true, &error);
    } catch (const std::exception& e) {
        error = e.what();
        return false;
    }
}

// SaveSection creates a copy of gSaveContext to prevent mid-save data modification, and passes its reference to
// SaveFileThreaded This should never be called with threaded == false except during file creation
void SaveManager::SaveSection(int fileNum, int sectionID, bool threaded) {
    RequestSection(fileNum, sectionID, threaded);
}

bool SaveManager::SaveHuntProgress(int fileNum) {
    // Drain older snapshots before synchronously publishing the accepted conversation.
    ThreadPoolWait();
    return RequestSection(fileNum, SECTION_ID_BASE, false);
}

bool SaveManager::RequestSection(int fileNum, int sectionID, bool threaded) {
    if (Gregforce_EndingOwnsSave(fileNum)) return false;
    if (ProgressionInsurance_WorldGrantInProgress() || LocalWorldShuffle_EquipmentGrantInProgress() ||
        Inventory_EquipmentPurchaseInProgress()) return false;
    if (fileNum < 0 || fileNum >= MaxFiles || configWriteBlocked[fileNum]) return false;
    const uint64_t generation = loadGeneration[fileNum].load();
    // Don't save in Boss rush.
    if (fileNum == 0xFF || fileNum == 0xFE) {
        return false;
    }
    // Don't save a nonexistent section
    if (sectionID >= sectionIndex) {
        SPDLOG_ERROR("SaveSection: Section ID not registered.");
        return false;
    }

    LoachQuest::State hunt{};
    if (gSaveContext.ship.newGameConfig.loachEnabled) {
        if (LoachQuest::live.file != fileNum || gSaveContext.fileNum != fileNum || LoachQuest::live.writing) return false;
        hunt = LoachQuest::live.state;
    }
    OrdinaryFish::Snapshot fish{};
    if (IS_LOCAL_WORLD_SHUFFLE) {
        if (gSaveContext.fileNum!=fileNum || OrdinaryFish::boundFile!=fileNum || OrdinaryFish::writing) return false;
        OrdinaryFish::Reconcile(OrdinaryFish::Classify(&gSaveContext.inventory.items[SLOT_BOTTLE_1],hunt,ITEM_FISH));
        fish={OrdinaryFish::live,++OrdinaryFish::requested};
    }
    auto saveContext = std::make_shared<SaveContext>(gSaveContext);
    if (hunt.Owned()) {
        int n = 0;
        for (auto* eq : {&saveContext->equips, &saveContext->childEquips, &saveContext->adultEquips}) {
            auto& mask = hunt.bonusButtons[n++];
            mask = 0;
            for (int i=0; i<7; ++i) {
                if (eq->cButtonSlots[i] != LOACH_BONUS_SLOT) continue;
                if (mask || eq->buttonItems[i+1] != hunt.bonusItem) return false;
                mask = 1 << i;
                eq->cButtonSlots[i] = SLOT_NONE;
                eq->buttonItems[i+1] = ITEM_NONE;
            }
        }
    }
    if (threaded) {
        smThreadPool->detach_task(
            [this, fileNum, saveContext, sectionID, generation, hunt, fish] { SaveFileThreaded(fileNum, *saveContext, sectionID, generation, hunt, fish); });
    } else {
        return SaveFileThreaded(fileNum, *saveContext, sectionID, generation, hunt, fish);
    }
    return true;
}

void SaveManager::SaveFile(int fileNum) {
    SaveSection(fileNum, SECTION_ID_BASE, true);
}

void SaveManager::SaveGlobal() {
    nlohmann::json globalBlock;
    globalBlock["version"] = 1;
    globalBlock["audioSetting"] = gSaveContext.audioSetting;
    globalBlock["zTargetSetting"] = gSaveContext.zTargetSetting;
    globalBlock["language"] = gSaveContext.language;

    const std::filesystem::path sSavePath(Ship::Context::GetPathRelativeToAppDirectory("Save"));
    const std::filesystem::path sGlobalPath = sSavePath / std::string("global.sav");

    WriteFileSafely(sGlobalPath, sSavePath / std::string("global.temp"), globalBlock.dump(1));
}

bool SaveManager::LoadFile(int fileNum) {
    std::lock_guard<std::mutex> guard(saveMtx);
    if (fileNum < 0 || fileNum >= MaxFiles) return false;
    ++loadGeneration[fileNum]; // Invalidate snapshots queued before this load, even if it later succeeds.
    const auto previous = std::make_unique<SaveContext>(gSaveContext);
    const auto previousBlock = saveBlock;
    SPDLOG_INFO("Load File - fileNum: {}", fileNum);
    std::filesystem::path fileName = GetFileName(fileNum);

    std::ifstream input(fileName);

    try {
        saveBlock = nlohmann::json::object();
        input >> saveBlock;
        input.close();
        const auto config = PreflightNewGameConfig(saveBlock);
        const bool fishFile=saveBlock.value("questId",-1)==QUEST_LOCAL_WORLD_SHUFFLE;
        const auto fish=fishFile ? OrdinaryFish::Decode(saveBlock.at("sections"),SLOT_BOTTLE_1,ITEM_FISH)
                                 : OrdinaryFish::Session{};
        const bool isGregforce = ReadGregforceIdentity(saveBlock, config);
        InitFile(false); // Refuse unsupported configuration before any initialization callback.
        if (isGregforce) gSaveContext.ship.quest.id = QUEST_GREGFORCE;
        gSaveContext.ship.newGameConfig = config;
        if (ProgressionInsurance_ConfigEnabled(&config)) {
            gSaveContext.ship.progressionInsurance =
                ParseProgressionInsurance(saveBlock.at("sections").at("progressionInsurance"));
        }
        if (!saveBlock.contains("version")) {
            SPDLOG_ERROR("Save at {} contains no version", fileName.string());
            throw ConfigRefusal("Save has no supported outer version.");
        }
        const bool isLocalWorld = saveBlock.value("questId", -1) == QUEST_LOCAL_WORLD_SHUFFLE;
        const bool hasLocalItems = isLocalWorld &&
            (config.policy == NEW_GAME_CONFIG_LEGACY || config.itemShuffle == NEW_GAME_CONFIG_LOCAL);
        if (NewGameConfig_HasMixedLayout(&config) &&
            (!ResourceMgr_GameHasOriginal() || !ResourceMgr_GameHasMasterQuest()))
            throw ConfigRefusal("Mixed dungeon layouts require both game archives.");
        if (isLocalWorld) gSaveContext.ship.quest.id = QUEST_LOCAL_WORLD_SHUFFLE;
        if (isLocalWorld && NewGameConfig_UsesEnemyOnlyBaseLayout(&config)) {
            gSaveContext.ship.localWorldShuffle.masterQuest =
                saveBlock.at("sections").at("base").at("data").at("isMasterQuest").get<bool>();
        }
        if (hasLocalItems) {
            const int localVersion = saveBlock["sections"].contains("localWorldShuffle") ?
                saveBlock["sections"]["localWorldShuffle"].value("version", 0) : 0;
            if (localVersion != 3 && localVersion != LOCAL_WORLD_SHUFFLE_VERSION) {
                throw std::runtime_error("Missing or unsupported local world shuffle data");
            }
        }
        if (!isLocalWorld && saveBlock.contains("fileType") && saveBlock["fileType"] == FILE_TYPE_SAVE_RANDO) {
            gSaveContext.ship.quest.id = QUEST_RANDOMIZER;
        }
        switch (saveBlock["version"].get<int>()) {
            case 1:
                for (auto& block : saveBlock["sections"].items()) {
                    std::string sectionName = block.key();
                    int sectionVersion = block.value()["version"];
                    if (sectionName == "randomizer" && sectionVersion != 1) {
                        sectionVersion = 1;
                    }
                    if (!sectionLoadHandlers.contains(sectionName)) {
                        // Unloadable sections aren't necessarily errors, they are probably mods that were unloaded
                        // TODO report in a more noticeable manner
                        SPDLOG_WARN("Save {} contains unloadable section {}", GetFileName(fileNum).string(),
                                    sectionName);
                        continue;
                    }
                    SectionLoadHandler& handler = sectionLoadHandlers[sectionName];
                    if (!handler.contains(sectionVersion)) {
                        // A section that has a loader without a handler for the specific version means that the user
                        // has a mod at an earlier version than the save has. In this case, the user probably wants to
                        // load the save. Report the error so that the user can rectify the error.
                        // TODO report in a more noticeable manner
                        SPDLOG_ERROR("Save {} contains section {} with an unloadable version {}",
                                     GetFileName(fileNum).string(), sectionName, sectionVersion);
                        throw ConfigRefusal("Save section version is unsupported.");
                    }
                    if (sectionName=="newGameConfig" && sectionVersion==11) continue;
                    currentJsonContext = &block.value()["data"];
                    if (currentJsonContext->empty()) {
                        continue;
                    }
                    handler[sectionVersion]();
                }
                break;
            default:
                SPDLOG_ERROR("Unrecognized save version {} in {}", saveBlock["version"].get<int>(),
                             GetFileName(fileNum).string());
                throw ConfigRefusal("Save version is unsupported.");
        }
        if (hasLocalItems) {
            if (!LocalWorldShuffle_ValidateData(&gSaveContext.ship.localWorldShuffle,
                                               NewGameConfig_LocalWorldRules(&config), &config)) {
                throw std::runtime_error("Incomplete local world shuffle data");
            }
            gSaveContext.ship.quest.id = QUEST_LOCAL_WORLD_SHUFFLE;
            if (gSaveContext.ship.newGameConfig.policy == NEW_GAME_CONFIG_LEGACY)
                gSaveContext.ship.localDungeonShuffle = {};
        }
        if (isLocalWorld) gSaveContext.ship.quest.id = QUEST_LOCAL_WORLD_SHUFFLE;
        if (isGregforce) {
            gSaveContext.ship.quest.id = QUEST_GREGFORCE;
            InitializeGregforceLocations();
        }
        const auto& baseSection = saveBlock.at("sections").at("base");
        if (baseSection.at("version") != 5) {
            Inventory_InitEquipmentCounts(&gSaveContext);
        }
        if (baseSection.at("version") != 5 || !baseSection.at("data").contains("goronSpareKeys")) {
            GoronKeyRingsShop_ImportLegacy();
        }
        if (const char* reason = NewGameConfig_ValidateForSave(&gSaveContext))
            throw ConfigRefusal(reason);
        configWriteBlocked[fileNum] = false;
        InitMeta(fileNum);
        Gregforce_ResetEnding();
        LoachQuest::live.Bind(config.loachEnabled ? fileNum : -1,config.loachEnabled ?
            LoachQuest::Read(saveBlock.at("sections"),SLOT_BOTTLE_1,ITEM_FISH) : LoachQuest::State{});
#ifdef MO_LH5
        const auto& loadedHunt = LoachQuest::live.state;
        if (loadedHunt.Owned()) {
            int n = 0;
            for (auto* eq : {&gSaveContext.equips, &gSaveContext.childEquips, &gSaveContext.adultEquips}) {
                auto mask = loadedHunt.bonusButtons[n++];
                for (int i=0; i<7; ++i) if (mask & (1<<i)) {
                    eq->cButtonSlots[i] = LOACH_BONUS_SLOT;
                    eq->buttonItems[i+1] = loadedHunt.bonusItem;
                }
            }
        }
        LoachQuest::PublishPond(fileNum, loadedHunt.delivered);
#endif
        OrdinaryFish::Bind(fishFile ? fileNum : -1,fish);
        GameInteractor::Instance->ExecuteHooks<GameInteractor::OnLoadFile>(fileNum);
        return true;
    } catch (const std::exception& e) {
        input.close();
        configWriteBlocked[fileNum] = true;
        fileMetaInfo[fileNum].configBlocked = true;
        gSaveContext = *previous;
        saveBlock = previousBlock;
        currentJsonContext = nullptr;
        ConfigRefusalPopup(fileNum, e.what());
        return false;
    }
}

void SaveManager::ThreadPoolWait() {
    if (smThreadPool) {
        smThreadPool->wait();
    }
}

bool SaveManager::SaveFile_Exist(int fileNum) {
    try {
        return std::filesystem::exists(GetFileName(fileNum));
    } catch ([[maybe_unused]] std::filesystem::filesystem_error const& ex) {
        SPDLOG_ERROR("Filesystem error");
        return false;
    }
}

void SaveManager::AddInitFunction(InitFunc func) {
    initFuncs.emplace_back(func);
}

void SaveManager::AddLoadFunction(const std::string& name, int version, LoadFunc func) {
    if (!sectionLoadHandlers.contains(name)) {
        sectionLoadHandlers[name] = SectionLoadHandler();
    }

    if (sectionLoadHandlers[name].contains(version)) {
        SPDLOG_ERROR("Adding load function for section and version that already has one: {}, {}", name, version);
        assert(false);
        return;
    }

    sectionLoadHandlers[name][version] = func;
}

int SaveManager::AddSaveFunction(const std::string& name, int version, SaveFunc func, bool saveWithBase,
                                 int parentSection = -1) {
    if (sectionRegistry.contains(name)) {
        SPDLOG_ERROR("Adding save function for section that already has one: {}", name);
        assert(false);
        return -1;
    }

    int index = sectionIndex;
    if (coreSectionIDsByName.contains(name)) {
        index = coreSectionIDsByName.find(name)->second;
    } else {
        sectionIndex++;
    }
    SaveFuncInfo sfi = { name, version, func, saveWithBase, parentSection };
    sectionSaveHandlers.emplace(index, sfi);
    sectionRegistry.emplace(name, index);
    return index;
}

void SaveManager::AddPostFunction(const std::string& name, PostFunc func) {
    if (postHandlers.contains(name)) {
        SPDLOG_ERROR("Adding post function for section that already has one: {}", name);
        assert(false);
        return;
    }

    postHandlers[name] = func;
}

// Returns -1 if section name not found
int SaveManager::GetSaveSectionID(std::string& sectionName) {
    if (sectionRegistry.contains(sectionName)) {
        return sectionRegistry.find(sectionName)->second;
    } else {
        return -1;
    }
}

void SaveManager::CreateDefaultGlobal() {
    gSaveContext.audioSetting = 0;
    gSaveContext.zTargetSetting = 0;
    gSaveContext.language = CVarGetInteger(CVAR_SETTING("Languages"), LANGUAGE_ENG);

    SaveGlobal();
}

void SaveManager::LoadBaseVersion1() {
    SaveManager::Instance->LoadData("entranceIndex", gSaveContext.entranceIndex);
    SaveManager::Instance->LoadData("linkAge", gSaveContext.linkAge);
    SaveManager::Instance->LoadData("cutsceneIndex", gSaveContext.cutsceneIndex);
    SaveManager::Instance->LoadData("dayTime", gSaveContext.dayTime);
    SaveManager::Instance->LoadData("nightFlag", gSaveContext.nightFlag);
    SaveManager::Instance->LoadData("totalDays", gSaveContext.totalDays);
    SaveManager::Instance->LoadData("bgsDayCount", gSaveContext.bgsDayCount);
    SaveManager::Instance->LoadData("deaths", gSaveContext.deaths);
    SaveManager::Instance->LoadArray("playerName", ARRAY_COUNT(gSaveContext.playerName),
                                     [](size_t i) { SaveManager::Instance->LoadData("", gSaveContext.playerName[i]); });
    SaveManager::Instance->LoadData("healthCapacity", gSaveContext.healthCapacity);
    SaveManager::Instance->LoadData("health", gSaveContext.health);
    SaveManager::Instance->LoadData("magicLevel", gSaveContext.magicLevel);
    SaveManager::Instance->LoadData("magic", gSaveContext.magic);
    SaveManager::Instance->LoadData("rupees", gSaveContext.rupees);
    SaveManager::Instance->LoadData("swordHealth", gSaveContext.swordHealth);
    SaveManager::Instance->LoadData("naviTimer", gSaveContext.naviTimer);
    SaveManager::Instance->LoadData("magicAcquired", gSaveContext.isMagicAcquired);
    SaveManager::Instance->LoadData("doubleMagic", gSaveContext.isDoubleMagicAcquired);
    SaveManager::Instance->LoadData("doubleDefense", gSaveContext.isDoubleDefenseAcquired);
    SaveManager::Instance->LoadData("bgsFlag", gSaveContext.bgsFlag);
    SaveManager::Instance->LoadData("ocarinaGameRoundNum", gSaveContext.ocarinaGameRoundNum);
    SaveManager::Instance->LoadStruct("childEquips", []() {
        SaveManager::Instance->LoadArray(
            "buttonItems", ARRAY_COUNT(gSaveContext.childEquips.buttonItems), [](size_t i) {
                SaveManager::Instance->LoadData("", gSaveContext.childEquips.buttonItems[i],
                                                static_cast<uint8_t>(ITEM_NONE));
            });
        SaveManager::Instance->LoadArray(
            "cButtonSlots", ARRAY_COUNT(gSaveContext.childEquips.cButtonSlots), [](size_t i) {
                SaveManager::Instance->LoadData("", gSaveContext.childEquips.cButtonSlots[i],
                                                static_cast<uint8_t>(SLOT_NONE));
            });
        SaveManager::Instance->LoadData("equipment", gSaveContext.childEquips.equipment);
    });
    SaveManager::Instance->LoadStruct("adultEquips", []() {
        SaveManager::Instance->LoadArray(
            "buttonItems", ARRAY_COUNT(gSaveContext.adultEquips.buttonItems), [](size_t i) {
                SaveManager::Instance->LoadData("", gSaveContext.adultEquips.buttonItems[i],
                                                static_cast<uint8_t>(ITEM_NONE));
            });
        SaveManager::Instance->LoadArray(
            "cButtonSlots", ARRAY_COUNT(gSaveContext.adultEquips.cButtonSlots), [](size_t i) {
                SaveManager::Instance->LoadData("", gSaveContext.adultEquips.cButtonSlots[i],
                                                static_cast<uint8_t>(SLOT_NONE));
            });
        SaveManager::Instance->LoadData("equipment", gSaveContext.adultEquips.equipment);
    });
    SaveManager::Instance->LoadData("unk_54", gSaveContext.unk_54);
    SaveManager::Instance->LoadData("savedSceneNum", gSaveContext.savedSceneNum);
    SaveManager::Instance->LoadStruct("equips", []() {
        SaveManager::Instance->LoadArray("buttonItems", ARRAY_COUNT(gSaveContext.equips.buttonItems), [](size_t i) {
            SaveManager::Instance->LoadData("", gSaveContext.equips.buttonItems[i], static_cast<uint8_t>(ITEM_NONE));
        });
        SaveManager::Instance->LoadArray("cButtonSlots", ARRAY_COUNT(gSaveContext.equips.cButtonSlots), [](size_t i) {
            SaveManager::Instance->LoadData("", gSaveContext.equips.cButtonSlots[i], static_cast<uint8_t>(SLOT_NONE));
        });
        SaveManager::Instance->LoadData("equipment", gSaveContext.equips.equipment);
    });
    SaveManager::Instance->LoadStruct("inventory", []() {
        SaveManager::Instance->LoadArray("items", ARRAY_COUNT(gSaveContext.inventory.items), [](size_t i) {
            SaveManager::Instance->LoadData("", gSaveContext.inventory.items[i]);
        });
        SaveManager::Instance->LoadArray("ammo", ARRAY_COUNT(gSaveContext.inventory.ammo), [](size_t i) {
            SaveManager::Instance->LoadData("", gSaveContext.inventory.ammo[i]);
        });
        SaveManager::Instance->LoadData("equipment", gSaveContext.inventory.equipment);
        SaveManager::Instance->LoadData("upgrades", gSaveContext.inventory.upgrades);
        SaveManager::Instance->LoadData("questItems", gSaveContext.inventory.questItems);
        SaveManager::Instance->LoadArray(
            "dungeonItems", ARRAY_COUNT(gSaveContext.inventory.dungeonItems),
            [](size_t i) { SaveManager::Instance->LoadData("", gSaveContext.inventory.dungeonItems[i]); });
        SaveManager::Instance->LoadArray("dungeonKeys", ARRAY_COUNT(gSaveContext.inventory.dungeonKeys), [](size_t i) {
            SaveManager::Instance->LoadData("", gSaveContext.inventory.dungeonKeys[i]);
        });
        SaveManager::Instance->LoadData("defenseHearts", gSaveContext.inventory.defenseHearts);
        SaveManager::Instance->LoadData("gsTokens", gSaveContext.inventory.gsTokens);
    });
    SaveManager::Instance->LoadArray("sceneFlags", ARRAY_COUNT(gSaveContext.sceneFlags), [](size_t i) {
        SaveManager::Instance->LoadStruct("", [&i]() {
            SaveManager::Instance->LoadData("chest", gSaveContext.sceneFlags[i].chest);
            SaveManager::Instance->LoadData("swch", gSaveContext.sceneFlags[i].swch);
            SaveManager::Instance->LoadData("clear", gSaveContext.sceneFlags[i].clear);
            SaveManager::Instance->LoadData("collect", gSaveContext.sceneFlags[i].collect);
            SaveManager::Instance->LoadData("unk", gSaveContext.sceneFlags[i].unk);
            SaveManager::Instance->LoadData("rooms", gSaveContext.sceneFlags[i].rooms);
            SaveManager::Instance->LoadData("floors", gSaveContext.sceneFlags[i].floors);
        });
    });
    SaveManager::Instance->LoadStruct("fw", []() {
        SaveManager::Instance->LoadStruct("pos", []() {
            SaveManager::Instance->LoadData("x", gSaveContext.fw.pos.x);
            SaveManager::Instance->LoadData("y", gSaveContext.fw.pos.y);
            SaveManager::Instance->LoadData("z", gSaveContext.fw.pos.z);
        });
        SaveManager::Instance->LoadData("yaw", gSaveContext.fw.yaw);
        SaveManager::Instance->LoadData("playerParams", gSaveContext.fw.playerParams);
        SaveManager::Instance->LoadData("entranceIndex", gSaveContext.fw.entranceIndex);
        SaveManager::Instance->LoadData("roomIndex", gSaveContext.fw.roomIndex);
        SaveManager::Instance->LoadData("set", gSaveContext.fw.set);
        SaveManager::Instance->LoadData("tempSwchFlags", gSaveContext.fw.tempSwchFlags);
        SaveManager::Instance->LoadData("tempCollectFlags", gSaveContext.fw.tempCollectFlags);
    });
    SaveManager::Instance->LoadArray("gsFlags", ARRAY_COUNT(gSaveContext.gsFlags),
                                     [](size_t i) { SaveManager::Instance->LoadData("", gSaveContext.gsFlags[i]); });
    SaveManager::Instance->LoadArray("highScores", ARRAY_COUNT(gSaveContext.highScores),
                                     [](size_t i) { SaveManager::Instance->LoadData("", gSaveContext.highScores[i]); });
    SaveManager::Instance->LoadArray("eventChkInf", ARRAY_COUNT(gSaveContext.eventChkInf), [](size_t i) {
        SaveManager::Instance->LoadData("", gSaveContext.eventChkInf[i]);
    });
    SaveManager::Instance->LoadArray("itemGetInf", ARRAY_COUNT(gSaveContext.itemGetInf),
                                     [](size_t i) { SaveManager::Instance->LoadData("", gSaveContext.itemGetInf[i]); });
    SaveManager::Instance->LoadArray("infTable", ARRAY_COUNT(gSaveContext.infTable),
                                     [](size_t i) { SaveManager::Instance->LoadData("", gSaveContext.infTable[i]); });
    SaveManager::Instance->LoadData("worldMapAreaData", gSaveContext.worldMapAreaData);
    SaveManager::Instance->LoadData("scarecrowCustomSongSet", gSaveContext.scarecrowLongSongSet);
    SaveManager::Instance->LoadArray("scarecrowCustomSong", sizeof(gSaveContext.scarecrowLongSong), [](size_t i) {
        SaveManager::Instance->LoadData("", ((u8*)&gSaveContext.scarecrowLongSong)[i]);
    });
    SaveManager::Instance->LoadData("scarecrowSpawnSongSet", gSaveContext.scarecrowSpawnSongSet);
    SaveManager::Instance->LoadArray("scarecrowSpawnSong", sizeof(gSaveContext.scarecrowSpawnSong), [](size_t i) {
        SaveManager::Instance->LoadData("", ((u8*)&gSaveContext.scarecrowSpawnSong)[i]);
    });
    SaveManager::Instance->LoadStruct("horseData", []() {
        SaveManager::Instance->LoadData("scene", gSaveContext.horseData.scene);
        SaveManager::Instance->LoadStruct("pos", []() {
            SaveManager::Instance->LoadData("x", gSaveContext.horseData.pos.x);
            SaveManager::Instance->LoadData("y", gSaveContext.horseData.pos.y);
            SaveManager::Instance->LoadData("z", gSaveContext.horseData.pos.z);
        });
        SaveManager::Instance->LoadData("angle", gSaveContext.horseData.angle);
    });

    SaveManager::Instance->LoadArray("randomizerInf", ARRAY_COUNT(gSaveContext.ship.randomizerInf), [](size_t i) {
        SaveManager::Instance->LoadData("", gSaveContext.ship.randomizerInf[i]);
    });
}

void SaveManager::LoadBaseVersion2() {
    SaveManager::Instance->LoadData("entranceIndex", gSaveContext.entranceIndex);
    SaveManager::Instance->LoadData("linkAge", gSaveContext.linkAge);
    SaveManager::Instance->LoadData("cutsceneIndex", gSaveContext.cutsceneIndex);
    SaveManager::Instance->LoadData("dayTime", gSaveContext.dayTime);
    SaveManager::Instance->LoadData("nightFlag", gSaveContext.nightFlag);
    SaveManager::Instance->LoadData("totalDays", gSaveContext.totalDays);
    SaveManager::Instance->LoadData("bgsDayCount", gSaveContext.bgsDayCount);
    SaveManager::Instance->LoadData("deaths", gSaveContext.deaths);
    SaveManager::Instance->LoadArray("playerName", ARRAY_COUNT(gSaveContext.playerName),
                                     [](size_t i) { SaveManager::Instance->LoadData("", gSaveContext.playerName[i]); });
    SaveManager::Instance->LoadData("healthCapacity", gSaveContext.healthCapacity);
    SaveManager::Instance->LoadData("health", gSaveContext.health);
    SaveManager::Instance->LoadData("magicLevel", gSaveContext.magicLevel);
    SaveManager::Instance->LoadData("magic", gSaveContext.magic);
    SaveManager::Instance->LoadData("rupees", gSaveContext.rupees);
    SaveManager::Instance->LoadData("swordHealth", gSaveContext.swordHealth);
    SaveManager::Instance->LoadData("naviTimer", gSaveContext.naviTimer);
    SaveManager::Instance->LoadData("magicAcquired", gSaveContext.isMagicAcquired);
    SaveManager::Instance->LoadData("doubleMagic", gSaveContext.isDoubleMagicAcquired);
    SaveManager::Instance->LoadData("doubleDefense", gSaveContext.isDoubleDefenseAcquired);
    SaveManager::Instance->LoadData("bgsFlag", gSaveContext.bgsFlag);
    SaveManager::Instance->LoadData("ocarinaGameRoundNum", gSaveContext.ocarinaGameRoundNum);
    SaveManager::Instance->LoadStruct("childEquips", []() {
        SaveManager::Instance->LoadArray(
            "buttonItems", ARRAY_COUNT(gSaveContext.childEquips.buttonItems), [](size_t i) {
                SaveManager::Instance->LoadData("", gSaveContext.childEquips.buttonItems[i],
                                                static_cast<uint8_t>(ITEM_NONE));
            });
        SaveManager::Instance->LoadArray(
            "cButtonSlots", ARRAY_COUNT(gSaveContext.childEquips.cButtonSlots), [](size_t i) {
                SaveManager::Instance->LoadData("", gSaveContext.childEquips.cButtonSlots[i],
                                                static_cast<uint8_t>(SLOT_NONE));
            });
        SaveManager::Instance->LoadData("equipment", gSaveContext.childEquips.equipment);
    });
    SaveManager::Instance->LoadStruct("adultEquips", []() {
        SaveManager::Instance->LoadArray(
            "buttonItems", ARRAY_COUNT(gSaveContext.adultEquips.buttonItems), [](size_t i) {
                SaveManager::Instance->LoadData("", gSaveContext.adultEquips.buttonItems[i],
                                                static_cast<uint8_t>(ITEM_NONE));
            });
        SaveManager::Instance->LoadArray(
            "cButtonSlots", ARRAY_COUNT(gSaveContext.adultEquips.cButtonSlots), [](size_t i) {
                SaveManager::Instance->LoadData("", gSaveContext.adultEquips.cButtonSlots[i],
                                                static_cast<uint8_t>(SLOT_NONE));
            });
        SaveManager::Instance->LoadData("equipment", gSaveContext.adultEquips.equipment);
    });
    SaveManager::Instance->LoadData("unk_54", gSaveContext.unk_54);
    SaveManager::Instance->LoadData("savedSceneNum", gSaveContext.savedSceneNum);
    SaveManager::Instance->LoadStruct("equips", []() {
        SaveManager::Instance->LoadArray("buttonItems", ARRAY_COUNT(gSaveContext.equips.buttonItems), [](size_t i) {
            SaveManager::Instance->LoadData("", gSaveContext.equips.buttonItems[i], static_cast<uint8_t>(ITEM_NONE));
        });
        SaveManager::Instance->LoadArray("cButtonSlots", ARRAY_COUNT(gSaveContext.equips.cButtonSlots), [](size_t i) {
            SaveManager::Instance->LoadData("", gSaveContext.equips.cButtonSlots[i], static_cast<uint8_t>(SLOT_NONE));
        });
        SaveManager::Instance->LoadData("equipment", gSaveContext.equips.equipment);
    });
    SaveManager::Instance->LoadStruct("inventory", []() {
        SaveManager::Instance->LoadArray("items", ARRAY_COUNT(gSaveContext.inventory.items), [](size_t i) {
            SaveManager::Instance->LoadData("", gSaveContext.inventory.items[i]);
        });
        SaveManager::Instance->LoadArray("ammo", ARRAY_COUNT(gSaveContext.inventory.ammo), [](size_t i) {
            SaveManager::Instance->LoadData("", gSaveContext.inventory.ammo[i]);
        });
        SaveManager::Instance->LoadData("equipment", gSaveContext.inventory.equipment);
        SaveManager::Instance->LoadData("upgrades", gSaveContext.inventory.upgrades);
        SaveManager::Instance->LoadData("questItems", gSaveContext.inventory.questItems);
        SaveManager::Instance->LoadArray(
            "dungeonItems", ARRAY_COUNT(gSaveContext.inventory.dungeonItems),
            [](size_t i) { SaveManager::Instance->LoadData("", gSaveContext.inventory.dungeonItems[i]); });
        SaveManager::Instance->LoadArray("dungeonKeys", ARRAY_COUNT(gSaveContext.inventory.dungeonKeys), [](size_t i) {
            SaveManager::Instance->LoadData("", gSaveContext.inventory.dungeonKeys[i]);
        });
        SaveManager::Instance->LoadData("defenseHearts", gSaveContext.inventory.defenseHearts);
        SaveManager::Instance->LoadData("gsTokens", gSaveContext.inventory.gsTokens);
    });
    SaveManager::Instance->LoadStruct("sohStats", []() {
        SaveManager::Instance->LoadData("heartPieces", gSaveContext.ship.stats.heartPieces);
        SaveManager::Instance->LoadData("heartContainers", gSaveContext.ship.stats.heartContainers);
        SaveManager::Instance->LoadArray("dungeonKeys", ARRAY_COUNT(gSaveContext.ship.stats.dungeonKeys), [](size_t i) {
            SaveManager::Instance->LoadData("", gSaveContext.ship.stats.dungeonKeys[i]);
        });
        SaveManager::Instance->LoadData("rtaTiming", gSaveContext.ship.stats.rtaTiming);
        SaveManager::Instance->LoadData("firstInput", gSaveContext.ship.stats.firstInput);
        SaveManager::Instance->LoadData("fileCreatedAt", gSaveContext.ship.stats.fileCreatedAt);
        SaveManager::Instance->LoadData("playTimer", gSaveContext.ship.stats.playTimer);
        SaveManager::Instance->LoadData("pauseTimer", gSaveContext.ship.stats.pauseTimer);
        SaveManager::Instance->LoadArray(
            "timestamps", ARRAY_COUNT(gSaveContext.ship.stats.itemTimestamp),
            [](size_t i) { SaveManager::Instance->LoadData("", gSaveContext.ship.stats.itemTimestamp[i]); });
        SaveManager::Instance->LoadArray("counts", ARRAY_COUNT(gSaveContext.ship.stats.count), [](size_t i) {
            SaveManager::Instance->LoadData("", gSaveContext.ship.stats.count[i]);
        });
        SaveManager::Instance->LoadArray(
            "scenesDiscovered", ARRAY_COUNT(gSaveContext.ship.stats.scenesDiscovered),
            [](size_t i) { SaveManager::Instance->LoadData("", gSaveContext.ship.stats.scenesDiscovered[i]); });
        SaveManager::Instance->LoadArray(
            "entrancesDiscovered", ARRAY_COUNT(gSaveContext.ship.stats.entrancesDiscovered),
            [](size_t i) { SaveManager::Instance->LoadData("", gSaveContext.ship.stats.entrancesDiscovered[i]); });
    });
    SaveManager::Instance->LoadArray("sceneFlags", ARRAY_COUNT(gSaveContext.sceneFlags), [](size_t i) {
        SaveManager::Instance->LoadStruct("", [&i]() {
            SaveManager::Instance->LoadData("chest", gSaveContext.sceneFlags[i].chest);
            SaveManager::Instance->LoadData("swch", gSaveContext.sceneFlags[i].swch);
            SaveManager::Instance->LoadData("clear", gSaveContext.sceneFlags[i].clear);
            SaveManager::Instance->LoadData("collect", gSaveContext.sceneFlags[i].collect);
            SaveManager::Instance->LoadData("unk", gSaveContext.sceneFlags[i].unk);
            SaveManager::Instance->LoadData("rooms", gSaveContext.sceneFlags[i].rooms);
            SaveManager::Instance->LoadData("floors", gSaveContext.sceneFlags[i].floors);
        });
    });
    SaveManager::Instance->LoadStruct("fw", []() {
        SaveManager::Instance->LoadStruct("pos", []() {
            SaveManager::Instance->LoadData("x", gSaveContext.fw.pos.x);
            SaveManager::Instance->LoadData("y", gSaveContext.fw.pos.y);
            SaveManager::Instance->LoadData("z", gSaveContext.fw.pos.z);
        });
        SaveManager::Instance->LoadData("yaw", gSaveContext.fw.yaw);
        SaveManager::Instance->LoadData("playerParams", gSaveContext.fw.playerParams);
        SaveManager::Instance->LoadData("entranceIndex", gSaveContext.fw.entranceIndex);
        SaveManager::Instance->LoadData("roomIndex", gSaveContext.fw.roomIndex);
        SaveManager::Instance->LoadData("set", gSaveContext.fw.set);
        SaveManager::Instance->LoadData("tempSwchFlags", gSaveContext.fw.tempSwchFlags);
        SaveManager::Instance->LoadData("tempCollectFlags", gSaveContext.fw.tempCollectFlags);
    });
    SaveManager::Instance->LoadArray("gsFlags", ARRAY_COUNT(gSaveContext.gsFlags),
                                     [](size_t i) { SaveManager::Instance->LoadData("", gSaveContext.gsFlags[i]); });
    SaveManager::Instance->LoadArray("highScores", ARRAY_COUNT(gSaveContext.highScores),
                                     [](size_t i) { SaveManager::Instance->LoadData("", gSaveContext.highScores[i]); });
    SaveManager::Instance->LoadArray("eventChkInf", ARRAY_COUNT(gSaveContext.eventChkInf), [](size_t i) {
        SaveManager::Instance->LoadData("", gSaveContext.eventChkInf[i]);
    });
    SaveManager::Instance->LoadArray("itemGetInf", ARRAY_COUNT(gSaveContext.itemGetInf),
                                     [](size_t i) { SaveManager::Instance->LoadData("", gSaveContext.itemGetInf[i]); });
    SaveManager::Instance->LoadArray("infTable", ARRAY_COUNT(gSaveContext.infTable),
                                     [](size_t i) { SaveManager::Instance->LoadData("", gSaveContext.infTable[i]); });
    SaveManager::Instance->LoadData("worldMapAreaData", gSaveContext.worldMapAreaData);
    SaveManager::Instance->LoadData("scarecrowCustomSongSet", gSaveContext.scarecrowLongSongSet);
    SaveManager::Instance->LoadArray("scarecrowCustomSong", ARRAY_COUNT(gSaveContext.scarecrowLongSong), [](size_t i) {
        SaveManager::Instance->LoadStruct("", [&i]() {
            SaveManager::Instance->LoadData("noteIdx", gSaveContext.scarecrowLongSong[i].pitch);
            SaveManager::Instance->LoadData("unk_02", gSaveContext.scarecrowLongSong[i].length);
            SaveManager::Instance->LoadData("volume", gSaveContext.scarecrowLongSong[i].volume);
            SaveManager::Instance->LoadData("vibrato", gSaveContext.scarecrowLongSong[i].vibrato);
            SaveManager::Instance->LoadData("tone", gSaveContext.scarecrowLongSong[i].bend);
            SaveManager::Instance->LoadData("semitone", gSaveContext.scarecrowLongSong[i].bFlat4Flag);
        });
    });
    SaveManager::Instance->LoadData("scarecrowSpawnSongSet", gSaveContext.scarecrowSpawnSongSet);
    SaveManager::Instance->LoadArray("scarecrowSpawnSong", ARRAY_COUNT(gSaveContext.scarecrowSpawnSong), [](size_t i) {
        SaveManager::Instance->LoadStruct("", [&i]() {
            SaveManager::Instance->LoadData("noteIdx", gSaveContext.scarecrowSpawnSong[i].pitch);
            SaveManager::Instance->LoadData("unk_02", gSaveContext.scarecrowSpawnSong[i].length);
            SaveManager::Instance->LoadData("volume", gSaveContext.scarecrowSpawnSong[i].volume);
            SaveManager::Instance->LoadData("vibrato", gSaveContext.scarecrowSpawnSong[i].vibrato);
            SaveManager::Instance->LoadData("tone", gSaveContext.scarecrowSpawnSong[i].bend);
            SaveManager::Instance->LoadData("semitone", gSaveContext.scarecrowSpawnSong[i].bFlat4Flag);
        });
    });
    SaveManager::Instance->LoadStruct("horseData", []() {
        SaveManager::Instance->LoadData("scene", gSaveContext.horseData.scene);
        SaveManager::Instance->LoadStruct("pos", []() {
            SaveManager::Instance->LoadData("x", gSaveContext.horseData.pos.x);
            SaveManager::Instance->LoadData("y", gSaveContext.horseData.pos.y);
            SaveManager::Instance->LoadData("z", gSaveContext.horseData.pos.z);
        });
        SaveManager::Instance->LoadData("angle", gSaveContext.horseData.angle);
    });

    SaveManager::Instance->LoadArray("randomizerInf", ARRAY_COUNT(gSaveContext.ship.randomizerInf), [](size_t i) {
        SaveManager::Instance->LoadData("", gSaveContext.ship.randomizerInf[i]);
    });
    int isMQ = 0;
    SaveManager::Instance->LoadData("isMasterQuest", isMQ);
    if (isMQ && !IS_LOCAL_WORLD_SHUFFLE) {
        gSaveContext.ship.quest.id = QUEST_MASTER;
    }

    // Workaround for breaking save compatibility from 5.0.2 -> 5.1.0 in commit d7c35221421bf712b5ead56a360f81f624aca4bc
    if (!gSaveContext.isMagicAcquired) {
        SaveManager::Instance->LoadData("isMagicAcquired", gSaveContext.isMagicAcquired);
    }
    if (!gSaveContext.isDoubleMagicAcquired) {
        SaveManager::Instance->LoadData("isDoubleMagicAcquired", gSaveContext.isDoubleMagicAcquired);
    }
    if (!gSaveContext.isDoubleDefenseAcquired) {
        SaveManager::Instance->LoadData("isDoubleDefenseAcquired", gSaveContext.isDoubleDefenseAcquired);
    }
    if (!gSaveContext.scarecrowLongSongSet) {
        SaveManager::Instance->LoadData("scarecrowLongSongSet", gSaveContext.scarecrowLongSongSet);
        if (gSaveContext.scarecrowLongSongSet) {
            SaveManager::Instance->LoadArray(
                "scarecrowLongSong", ARRAY_COUNT(gSaveContext.scarecrowLongSong), [](size_t i) {
                    SaveManager::Instance->LoadStruct("", [&i]() {
                        SaveManager::Instance->LoadData("noteIdx", gSaveContext.scarecrowLongSong[i].pitch);
                        SaveManager::Instance->LoadData("unk_02", gSaveContext.scarecrowLongSong[i].length);
                        SaveManager::Instance->LoadData("volume", gSaveContext.scarecrowLongSong[i].volume);
                        SaveManager::Instance->LoadData("vibrato", gSaveContext.scarecrowLongSong[i].vibrato);
                        SaveManager::Instance->LoadData("tone", gSaveContext.scarecrowLongSong[i].bend);
                        SaveManager::Instance->LoadData("semitone", gSaveContext.scarecrowLongSong[i].bFlat4Flag);
                    });
                });
        }
    }
}

void SaveManager::LoadBaseVersion3() {
    SaveManager::Instance->LoadData("entranceIndex", gSaveContext.entranceIndex);
    SaveManager::Instance->LoadData("linkAge", gSaveContext.linkAge);
    SaveManager::Instance->LoadData("cutsceneIndex", gSaveContext.cutsceneIndex);
    SaveManager::Instance->LoadData("dayTime", gSaveContext.dayTime);
    SaveManager::Instance->LoadData("nightFlag", gSaveContext.nightFlag);
    SaveManager::Instance->LoadData("totalDays", gSaveContext.totalDays);
    SaveManager::Instance->LoadData("bgsDayCount", gSaveContext.bgsDayCount);
    SaveManager::Instance->LoadData("deaths", gSaveContext.deaths);
    SaveManager::Instance->LoadArray("playerName", ARRAY_COUNT(gSaveContext.playerName),
                                     [](size_t i) { SaveManager::Instance->LoadData("", gSaveContext.playerName[i]); });
    SaveManager::Instance->LoadData("healthCapacity", gSaveContext.healthCapacity);
    SaveManager::Instance->LoadData("health", gSaveContext.health);
    SaveManager::Instance->LoadData("magicLevel", gSaveContext.magicLevel);
    SaveManager::Instance->LoadData("magic", gSaveContext.magic);
    SaveManager::Instance->LoadData("rupees", gSaveContext.rupees);
    SaveManager::Instance->LoadData("swordHealth", gSaveContext.swordHealth);
    SaveManager::Instance->LoadData("naviTimer", gSaveContext.naviTimer);
    SaveManager::Instance->LoadData("isMagicAcquired", gSaveContext.isMagicAcquired);
    SaveManager::Instance->LoadData("isDoubleMagicAcquired", gSaveContext.isDoubleMagicAcquired);
    SaveManager::Instance->LoadData("isDoubleDefenseAcquired", gSaveContext.isDoubleDefenseAcquired);
    SaveManager::Instance->LoadData("bgsFlag", gSaveContext.bgsFlag);
    SaveManager::Instance->LoadData("ocarinaGameRoundNum", gSaveContext.ocarinaGameRoundNum);
    SaveManager::Instance->LoadStruct("childEquips", []() {
        SaveManager::Instance->LoadArray(
            "buttonItems", ARRAY_COUNT(gSaveContext.childEquips.buttonItems), [](size_t i) {
                SaveManager::Instance->LoadData("", gSaveContext.childEquips.buttonItems[i],
                                                static_cast<uint8_t>(ITEM_NONE));
            });
        SaveManager::Instance->LoadArray(
            "cButtonSlots", ARRAY_COUNT(gSaveContext.childEquips.cButtonSlots), [](size_t i) {
                SaveManager::Instance->LoadData("", gSaveContext.childEquips.cButtonSlots[i],
                                                static_cast<uint8_t>(SLOT_NONE));
            });
        SaveManager::Instance->LoadData("equipment", gSaveContext.childEquips.equipment);
    });
    SaveManager::Instance->LoadStruct("adultEquips", []() {
        SaveManager::Instance->LoadArray(
            "buttonItems", ARRAY_COUNT(gSaveContext.adultEquips.buttonItems), [](size_t i) {
                SaveManager::Instance->LoadData("", gSaveContext.adultEquips.buttonItems[i],
                                                static_cast<uint8_t>(ITEM_NONE));
            });
        SaveManager::Instance->LoadArray(
            "cButtonSlots", ARRAY_COUNT(gSaveContext.adultEquips.cButtonSlots), [](size_t i) {
                SaveManager::Instance->LoadData("", gSaveContext.adultEquips.cButtonSlots[i],
                                                static_cast<uint8_t>(SLOT_NONE));
            });
        SaveManager::Instance->LoadData("equipment", gSaveContext.adultEquips.equipment);
    });
    SaveManager::Instance->LoadData("unk_54", gSaveContext.unk_54);
    SaveManager::Instance->LoadData("savedSceneNum", gSaveContext.savedSceneNum);
    SaveManager::Instance->LoadStruct("equips", []() {
        SaveManager::Instance->LoadArray("buttonItems", ARRAY_COUNT(gSaveContext.equips.buttonItems), [](size_t i) {
            SaveManager::Instance->LoadData("", gSaveContext.equips.buttonItems[i], static_cast<uint8_t>(ITEM_NONE));
        });
        SaveManager::Instance->LoadArray("cButtonSlots", ARRAY_COUNT(gSaveContext.equips.cButtonSlots), [](size_t i) {
            SaveManager::Instance->LoadData("", gSaveContext.equips.cButtonSlots[i], static_cast<uint8_t>(SLOT_NONE));
        });
        SaveManager::Instance->LoadData("equipment", gSaveContext.equips.equipment);
    });
    SaveManager::Instance->LoadStruct("inventory", []() {
        SaveManager::Instance->LoadArray("items", ARRAY_COUNT(gSaveContext.inventory.items), [](size_t i) {
            SaveManager::Instance->LoadData("", gSaveContext.inventory.items[i]);
        });
        SaveManager::Instance->LoadArray("ammo", ARRAY_COUNT(gSaveContext.inventory.ammo), [](size_t i) {
            SaveManager::Instance->LoadData("", gSaveContext.inventory.ammo[i]);
        });
        SaveManager::Instance->LoadData("equipment", gSaveContext.inventory.equipment);
        SaveManager::Instance->LoadData("upgrades", gSaveContext.inventory.upgrades);
        SaveManager::Instance->LoadData("questItems", gSaveContext.inventory.questItems);
        SaveManager::Instance->LoadArray(
            "dungeonItems", ARRAY_COUNT(gSaveContext.inventory.dungeonItems),
            [](size_t i) { SaveManager::Instance->LoadData("", gSaveContext.inventory.dungeonItems[i]); });
        SaveManager::Instance->LoadArray("dungeonKeys", ARRAY_COUNT(gSaveContext.inventory.dungeonKeys), [](size_t i) {
            SaveManager::Instance->LoadData("", gSaveContext.inventory.dungeonKeys[i]);
        });
        SaveManager::Instance->LoadData("defenseHearts", gSaveContext.inventory.defenseHearts);
        SaveManager::Instance->LoadData("gsTokens", gSaveContext.inventory.gsTokens);
    });
    SaveManager::Instance->LoadStruct("sohStats", []() {
        SaveManager::Instance->LoadCharArray("buildVersion", gSaveContext.ship.stats.buildVersion,
                                             ARRAY_COUNT(gSaveContext.ship.stats.buildVersion));
        SaveManager::Instance->LoadData("buildVersionMajor", gSaveContext.ship.stats.buildVersionMajor);
        SaveManager::Instance->LoadData("buildVersionMinor", gSaveContext.ship.stats.buildVersionMinor);
        SaveManager::Instance->LoadData("buildVersionPatch", gSaveContext.ship.stats.buildVersionPatch);

        SaveManager::Instance->LoadData("heartPieces", gSaveContext.ship.stats.heartPieces);
        SaveManager::Instance->LoadData("heartContainers", gSaveContext.ship.stats.heartContainers);
        SaveManager::Instance->LoadArray("dungeonKeys", ARRAY_COUNT(gSaveContext.ship.stats.dungeonKeys), [](size_t i) {
            SaveManager::Instance->LoadData("", gSaveContext.ship.stats.dungeonKeys[i]);
        });
        SaveManager::Instance->LoadData("rtaTiming", gSaveContext.ship.stats.rtaTiming);
        SaveManager::Instance->LoadData("firstInput", gSaveContext.ship.stats.firstInput);
        SaveManager::Instance->LoadData("fileCreatedAt", gSaveContext.ship.stats.fileCreatedAt);
        SaveManager::Instance->LoadData("playTimer", gSaveContext.ship.stats.playTimer);
        SaveManager::Instance->LoadData("pauseTimer", gSaveContext.ship.stats.pauseTimer);
        SaveManager::Instance->LoadArray(
            "itemTimestamps", ARRAY_COUNT(gSaveContext.ship.stats.itemTimestamp),
            [](size_t i) { SaveManager::Instance->LoadData("", gSaveContext.ship.stats.itemTimestamp[i]); });
        SaveManager::Instance->LoadArray(
            "sceneTimestamps", ARRAY_COUNT(gSaveContext.ship.stats.sceneTimestamps), [](size_t i) {
                SaveManager::Instance->LoadStruct("", [&i]() {
                    SaveManager::Instance->LoadData("scene", gSaveContext.ship.stats.sceneTimestamps[i].scene);
                    SaveManager::Instance->LoadData("room", gSaveContext.ship.stats.sceneTimestamps[i].room);
                    SaveManager::Instance->LoadData("sceneTime", gSaveContext.ship.stats.sceneTimestamps[i].sceneTime);
                    SaveManager::Instance->LoadData("roomTime", gSaveContext.ship.stats.sceneTimestamps[i].roomTime);
                    SaveManager::Instance->LoadData("isRoom", gSaveContext.ship.stats.sceneTimestamps[i].isRoom);
                });
            });
        SaveManager::Instance->LoadData("tsIdx", gSaveContext.ship.stats.tsIdx);
        SaveManager::Instance->LoadArray("counts", ARRAY_COUNT(gSaveContext.ship.stats.count), [](size_t i) {
            SaveManager::Instance->LoadData("", gSaveContext.ship.stats.count[i]);
        });
        SaveManager::Instance->LoadArray(
            "scenesDiscovered", ARRAY_COUNT(gSaveContext.ship.stats.scenesDiscovered),
            [](size_t i) { SaveManager::Instance->LoadData("", gSaveContext.ship.stats.scenesDiscovered[i]); });
        SaveManager::Instance->LoadArray(
            "entrancesDiscovered", ARRAY_COUNT(gSaveContext.ship.stats.entrancesDiscovered),
            [](size_t i) { SaveManager::Instance->LoadData("", gSaveContext.ship.stats.entrancesDiscovered[i]); });
    });
    SaveManager::Instance->LoadArray("sceneFlags", ARRAY_COUNT(gSaveContext.sceneFlags), [](size_t i) {
        SaveManager::Instance->LoadStruct("", [&i]() {
            SaveManager::Instance->LoadData("chest", gSaveContext.sceneFlags[i].chest);
            SaveManager::Instance->LoadData("swch", gSaveContext.sceneFlags[i].swch);
            SaveManager::Instance->LoadData("clear", gSaveContext.sceneFlags[i].clear);
            SaveManager::Instance->LoadData("collect", gSaveContext.sceneFlags[i].collect);
            SaveManager::Instance->LoadData("unk", gSaveContext.sceneFlags[i].unk);
            SaveManager::Instance->LoadData("rooms", gSaveContext.sceneFlags[i].rooms);
            SaveManager::Instance->LoadData("floors", gSaveContext.sceneFlags[i].floors);
        });
    });
    SaveManager::Instance->LoadStruct("fw", []() {
        SaveManager::Instance->LoadStruct("pos", []() {
            SaveManager::Instance->LoadData("x", gSaveContext.fw.pos.x);
            SaveManager::Instance->LoadData("y", gSaveContext.fw.pos.y);
            SaveManager::Instance->LoadData("z", gSaveContext.fw.pos.z);
        });
        SaveManager::Instance->LoadData("yaw", gSaveContext.fw.yaw);
        SaveManager::Instance->LoadData("playerParams", gSaveContext.fw.playerParams);
        SaveManager::Instance->LoadData("entranceIndex", gSaveContext.fw.entranceIndex);
        SaveManager::Instance->LoadData("roomIndex", gSaveContext.fw.roomIndex);
        SaveManager::Instance->LoadData("set", gSaveContext.fw.set);
        SaveManager::Instance->LoadData("tempSwchFlags", gSaveContext.fw.tempSwchFlags);
        SaveManager::Instance->LoadData("tempCollectFlags", gSaveContext.fw.tempCollectFlags);
    });
    SaveManager::Instance->LoadArray("gsFlags", ARRAY_COUNT(gSaveContext.gsFlags),
                                     [](size_t i) { SaveManager::Instance->LoadData("", gSaveContext.gsFlags[i]); });
    SaveManager::Instance->LoadArray("highScores", ARRAY_COUNT(gSaveContext.highScores),
                                     [](size_t i) { SaveManager::Instance->LoadData("", gSaveContext.highScores[i]); });
    SaveManager::Instance->LoadArray("eventChkInf", ARRAY_COUNT(gSaveContext.eventChkInf), [](size_t i) {
        SaveManager::Instance->LoadData("", gSaveContext.eventChkInf[i]);
    });
    SaveManager::Instance->LoadArray("itemGetInf", ARRAY_COUNT(gSaveContext.itemGetInf),
                                     [](size_t i) { SaveManager::Instance->LoadData("", gSaveContext.itemGetInf[i]); });
    SaveManager::Instance->LoadArray("infTable", ARRAY_COUNT(gSaveContext.infTable),
                                     [](size_t i) { SaveManager::Instance->LoadData("", gSaveContext.infTable[i]); });
    SaveManager::Instance->LoadData("worldMapAreaData", gSaveContext.worldMapAreaData);
    SaveManager::Instance->LoadData("scarecrowLongSongSet", gSaveContext.scarecrowLongSongSet);
    SaveManager::Instance->LoadArray("scarecrowLongSong", ARRAY_COUNT(gSaveContext.scarecrowLongSong), [](size_t i) {
        SaveManager::Instance->LoadStruct("", [&i]() {
            SaveManager::Instance->LoadData("noteIdx", gSaveContext.scarecrowLongSong[i].pitch);
            SaveManager::Instance->LoadData("unk_02", gSaveContext.scarecrowLongSong[i].length);
            SaveManager::Instance->LoadData("volume", gSaveContext.scarecrowLongSong[i].volume);
            SaveManager::Instance->LoadData("vibrato", gSaveContext.scarecrowLongSong[i].vibrato);
            SaveManager::Instance->LoadData("tone", gSaveContext.scarecrowLongSong[i].bend);
            SaveManager::Instance->LoadData("semitone", gSaveContext.scarecrowLongSong[i].bFlat4Flag);
        });
    });
    SaveManager::Instance->LoadData("scarecrowSpawnSongSet", gSaveContext.scarecrowSpawnSongSet);
    SaveManager::Instance->LoadArray("scarecrowSpawnSong", ARRAY_COUNT(gSaveContext.scarecrowSpawnSong), [](size_t i) {
        SaveManager::Instance->LoadStruct("", [&i]() {
            SaveManager::Instance->LoadData("noteIdx", gSaveContext.scarecrowSpawnSong[i].pitch);
            SaveManager::Instance->LoadData("unk_02", gSaveContext.scarecrowSpawnSong[i].length);
            SaveManager::Instance->LoadData("volume", gSaveContext.scarecrowSpawnSong[i].volume);
            SaveManager::Instance->LoadData("vibrato", gSaveContext.scarecrowSpawnSong[i].vibrato);
            SaveManager::Instance->LoadData("tone", gSaveContext.scarecrowSpawnSong[i].bend);
            SaveManager::Instance->LoadData("semitone", gSaveContext.scarecrowSpawnSong[i].bFlat4Flag);
        });
    });
    SaveManager::Instance->LoadStruct("horseData", []() {
        SaveManager::Instance->LoadData("scene", gSaveContext.horseData.scene);
        SaveManager::Instance->LoadStruct("pos", []() {
            SaveManager::Instance->LoadData("x", gSaveContext.horseData.pos.x);
            SaveManager::Instance->LoadData("y", gSaveContext.horseData.pos.y);
            SaveManager::Instance->LoadData("z", gSaveContext.horseData.pos.z);
        });
        SaveManager::Instance->LoadData("angle", gSaveContext.horseData.angle);
    });

    SaveManager::Instance->LoadArray("randomizerInf", ARRAY_COUNT(gSaveContext.ship.randomizerInf), [](size_t i) {
        SaveManager::Instance->LoadData("", gSaveContext.ship.randomizerInf[i]);
    });
    int isMQ = 0;
    SaveManager::Instance->LoadData("isMasterQuest", isMQ);
    if (isMQ && !IS_LOCAL_WORLD_SHUFFLE) {
        gSaveContext.ship.quest.id = QUEST_MASTER;
    }
    SaveManager::Instance->LoadStruct("backupFW", []() {
        SaveManager::Instance->LoadStruct("pos", []() {
            SaveManager::Instance->LoadData("x", gSaveContext.ship.backupFW.pos.x);
            SaveManager::Instance->LoadData("y", gSaveContext.ship.backupFW.pos.y);
            SaveManager::Instance->LoadData("z", gSaveContext.ship.backupFW.pos.z);
        });
        SaveManager::Instance->LoadData("yaw", gSaveContext.ship.backupFW.yaw);
        SaveManager::Instance->LoadData("playerParams", gSaveContext.ship.backupFW.playerParams);
        SaveManager::Instance->LoadData("entranceIndex", gSaveContext.ship.backupFW.entranceIndex);
        SaveManager::Instance->LoadData("roomIndex", gSaveContext.ship.backupFW.roomIndex);
        SaveManager::Instance->LoadData("set", gSaveContext.ship.backupFW.set);
        SaveManager::Instance->LoadData("tempSwchFlags", gSaveContext.ship.backupFW.tempSwchFlags);
        SaveManager::Instance->LoadData("tempCollectFlags", gSaveContext.ship.backupFW.tempCollectFlags);
    });
    SaveManager::Instance->LoadData("dogParams", gSaveContext.dogParams);
}

void SaveManager::LoadBaseVersion4() {
    SaveManager::Instance->LoadData("entranceIndex", gSaveContext.entranceIndex);
    SaveManager::Instance->LoadData("linkAge", gSaveContext.linkAge);
    SaveManager::Instance->LoadData("cutsceneIndex", gSaveContext.cutsceneIndex);
    SaveManager::Instance->LoadData("dayTime", gSaveContext.dayTime);
    SaveManager::Instance->LoadData("nightFlag", gSaveContext.nightFlag);
    SaveManager::Instance->LoadData("totalDays", gSaveContext.totalDays);
    SaveManager::Instance->LoadData("bgsDayCount", gSaveContext.bgsDayCount);
    SaveManager::Instance->LoadData("deaths", gSaveContext.deaths);
    SaveManager::Instance->LoadArray("playerName", ARRAY_COUNT(gSaveContext.playerName),
                                     [](size_t i) { SaveManager::Instance->LoadData("", gSaveContext.playerName[i]); });
    SaveManager::Instance->LoadData("healthCapacity", gSaveContext.healthCapacity);
    SaveManager::Instance->LoadData("health", gSaveContext.health);
    SaveManager::Instance->LoadData("magicLevel", gSaveContext.magicLevel);
    SaveManager::Instance->LoadData("magic", gSaveContext.magic);
    SaveManager::Instance->LoadData("rupees", gSaveContext.rupees);
    SaveManager::Instance->LoadData("swordHealth", gSaveContext.swordHealth);
    SaveManager::Instance->LoadData("naviTimer", gSaveContext.naviTimer);
    SaveManager::Instance->LoadData("isMagicAcquired", gSaveContext.isMagicAcquired);
    SaveManager::Instance->LoadData("isDoubleMagicAcquired", gSaveContext.isDoubleMagicAcquired);
    SaveManager::Instance->LoadData("isDoubleDefenseAcquired", gSaveContext.isDoubleDefenseAcquired);
    SaveManager::Instance->LoadData("bgsFlag", gSaveContext.bgsFlag);
    SaveManager::Instance->LoadData("ocarinaGameRoundNum", gSaveContext.ocarinaGameRoundNum);
    SaveManager::Instance->LoadStruct("childEquips", []() {
        SaveManager::Instance->LoadArray(
            "buttonItems", ARRAY_COUNT(gSaveContext.childEquips.buttonItems), [](size_t i) {
                SaveManager::Instance->LoadData("", gSaveContext.childEquips.buttonItems[i],
                                                static_cast<uint8_t>(ITEM_NONE));
            });
        SaveManager::Instance->LoadArray(
            "cButtonSlots", ARRAY_COUNT(gSaveContext.childEquips.cButtonSlots), [](size_t i) {
                SaveManager::Instance->LoadData("", gSaveContext.childEquips.cButtonSlots[i],
                                                static_cast<uint8_t>(SLOT_NONE));
            });
        SaveManager::Instance->LoadData("equipment", gSaveContext.childEquips.equipment);
    });
    SaveManager::Instance->LoadStruct("adultEquips", []() {
        SaveManager::Instance->LoadArray(
            "buttonItems", ARRAY_COUNT(gSaveContext.adultEquips.buttonItems), [](size_t i) {
                SaveManager::Instance->LoadData("", gSaveContext.adultEquips.buttonItems[i],
                                                static_cast<uint8_t>(ITEM_NONE));
            });
        SaveManager::Instance->LoadArray(
            "cButtonSlots", ARRAY_COUNT(gSaveContext.adultEquips.cButtonSlots), [](size_t i) {
                SaveManager::Instance->LoadData("", gSaveContext.adultEquips.cButtonSlots[i],
                                                static_cast<uint8_t>(SLOT_NONE));
            });
        SaveManager::Instance->LoadData("equipment", gSaveContext.adultEquips.equipment);
    });
    SaveManager::Instance->LoadData("unk_54", gSaveContext.unk_54);
    SaveManager::Instance->LoadData("savedSceneNum", gSaveContext.savedSceneNum);
    SaveManager::Instance->LoadStruct("equips", []() {
        SaveManager::Instance->LoadArray("buttonItems", ARRAY_COUNT(gSaveContext.equips.buttonItems), [](size_t i) {
            SaveManager::Instance->LoadData("", gSaveContext.equips.buttonItems[i], static_cast<uint8_t>(ITEM_NONE));
        });
        SaveManager::Instance->LoadArray("cButtonSlots", ARRAY_COUNT(gSaveContext.equips.cButtonSlots), [](size_t i) {
            SaveManager::Instance->LoadData("", gSaveContext.equips.cButtonSlots[i], static_cast<uint8_t>(SLOT_NONE));
        });
        SaveManager::Instance->LoadData("equipment", gSaveContext.equips.equipment);
    });
    SaveManager::Instance->LoadStruct("inventory", []() {
        SaveManager::Instance->LoadArray("items", ARRAY_COUNT(gSaveContext.inventory.items), [](size_t i) {
            SaveManager::Instance->LoadData("", gSaveContext.inventory.items[i]);
        });
        SaveManager::Instance->LoadArray("ammo", ARRAY_COUNT(gSaveContext.inventory.ammo), [](size_t i) {
            SaveManager::Instance->LoadData("", gSaveContext.inventory.ammo[i]);
        });
        SaveManager::Instance->LoadData("equipment", gSaveContext.inventory.equipment);
        SaveManager::Instance->LoadData("upgrades", gSaveContext.inventory.upgrades);
        SaveManager::Instance->LoadData("questItems", gSaveContext.inventory.questItems);
        SaveManager::Instance->LoadArray(
            "dungeonItems", ARRAY_COUNT(gSaveContext.inventory.dungeonItems),
            [](size_t i) { SaveManager::Instance->LoadData("", gSaveContext.inventory.dungeonItems[i]); });
        SaveManager::Instance->LoadArray("dungeonKeys", ARRAY_COUNT(gSaveContext.inventory.dungeonKeys), [](size_t i) {
            SaveManager::Instance->LoadData("", gSaveContext.inventory.dungeonKeys[i]);
        });
        SaveManager::Instance->LoadData("defenseHearts", gSaveContext.inventory.defenseHearts);
        SaveManager::Instance->LoadData("gsTokens", gSaveContext.inventory.gsTokens);
    });
    SaveManager::Instance->LoadArray("sceneFlags", ARRAY_COUNT(gSaveContext.sceneFlags), [](size_t i) {
        SaveManager::Instance->LoadStruct("", [&i]() {
            SaveManager::Instance->LoadData("chest", gSaveContext.sceneFlags[i].chest);
            SaveManager::Instance->LoadData("swch", gSaveContext.sceneFlags[i].swch);
            SaveManager::Instance->LoadData("clear", gSaveContext.sceneFlags[i].clear);
            SaveManager::Instance->LoadData("collect", gSaveContext.sceneFlags[i].collect);
            SaveManager::Instance->LoadData("unk", gSaveContext.sceneFlags[i].unk);
            SaveManager::Instance->LoadData("rooms", gSaveContext.sceneFlags[i].rooms);
            SaveManager::Instance->LoadData("floors", gSaveContext.sceneFlags[i].floors);
        });
    });
    SaveManager::Instance->LoadStruct("fw", []() {
        SaveManager::Instance->LoadStruct("pos", []() {
            SaveManager::Instance->LoadData("x", gSaveContext.fw.pos.x);
            SaveManager::Instance->LoadData("y", gSaveContext.fw.pos.y);
            SaveManager::Instance->LoadData("z", gSaveContext.fw.pos.z);
        });
        SaveManager::Instance->LoadData("yaw", gSaveContext.fw.yaw);
        SaveManager::Instance->LoadData("playerParams", gSaveContext.fw.playerParams);
        SaveManager::Instance->LoadData("entranceIndex", gSaveContext.fw.entranceIndex);
        SaveManager::Instance->LoadData("roomIndex", gSaveContext.fw.roomIndex);
        SaveManager::Instance->LoadData("set", gSaveContext.fw.set);
        SaveManager::Instance->LoadData("tempSwchFlags", gSaveContext.fw.tempSwchFlags);
        SaveManager::Instance->LoadData("tempCollectFlags", gSaveContext.fw.tempCollectFlags);
    });
    SaveManager::Instance->LoadArray("gsFlags", ARRAY_COUNT(gSaveContext.gsFlags),
                                     [](size_t i) { SaveManager::Instance->LoadData("", gSaveContext.gsFlags[i]); });
    SaveManager::Instance->LoadArray("highScores", ARRAY_COUNT(gSaveContext.highScores),
                                     [](size_t i) { SaveManager::Instance->LoadData("", gSaveContext.highScores[i]); });
    SaveManager::Instance->LoadArray("eventChkInf", ARRAY_COUNT(gSaveContext.eventChkInf), [](size_t i) {
        SaveManager::Instance->LoadData("", gSaveContext.eventChkInf[i]);
    });
    SaveManager::Instance->LoadArray("itemGetInf", ARRAY_COUNT(gSaveContext.itemGetInf),
                                     [](size_t i) { SaveManager::Instance->LoadData("", gSaveContext.itemGetInf[i]); });
    SaveManager::Instance->LoadArray("infTable", ARRAY_COUNT(gSaveContext.infTable),
                                     [](size_t i) { SaveManager::Instance->LoadData("", gSaveContext.infTable[i]); });
    SaveManager::Instance->LoadData("worldMapAreaData", gSaveContext.worldMapAreaData);
    SaveManager::Instance->LoadData("scarecrowLongSongSet", gSaveContext.scarecrowLongSongSet);
    SaveManager::Instance->LoadArray("scarecrowLongSong", ARRAY_COUNT(gSaveContext.scarecrowLongSong), [](size_t i) {
        SaveManager::Instance->LoadStruct("", [&i]() {
            SaveManager::Instance->LoadData("noteIdx", gSaveContext.scarecrowLongSong[i].pitch);
            SaveManager::Instance->LoadData("unk_02", gSaveContext.scarecrowLongSong[i].length);
            SaveManager::Instance->LoadData("volume", gSaveContext.scarecrowLongSong[i].volume);
            SaveManager::Instance->LoadData("vibrato", gSaveContext.scarecrowLongSong[i].vibrato);
            SaveManager::Instance->LoadData("tone", gSaveContext.scarecrowLongSong[i].bend);
            SaveManager::Instance->LoadData("semitone", gSaveContext.scarecrowLongSong[i].bFlat4Flag);
        });
    });
    SaveManager::Instance->LoadData("scarecrowSpawnSongSet", gSaveContext.scarecrowSpawnSongSet);
    SaveManager::Instance->LoadArray("scarecrowSpawnSong", ARRAY_COUNT(gSaveContext.scarecrowSpawnSong), [](size_t i) {
        SaveManager::Instance->LoadStruct("", [&i]() {
            SaveManager::Instance->LoadData("noteIdx", gSaveContext.scarecrowSpawnSong[i].pitch);
            SaveManager::Instance->LoadData("unk_02", gSaveContext.scarecrowSpawnSong[i].length);
            SaveManager::Instance->LoadData("volume", gSaveContext.scarecrowSpawnSong[i].volume);
            SaveManager::Instance->LoadData("vibrato", gSaveContext.scarecrowSpawnSong[i].vibrato);
            SaveManager::Instance->LoadData("tone", gSaveContext.scarecrowSpawnSong[i].bend);
            SaveManager::Instance->LoadData("semitone", gSaveContext.scarecrowSpawnSong[i].bFlat4Flag);
        });
    });
    SaveManager::Instance->LoadStruct("horseData", []() {
        SaveManager::Instance->LoadData("scene", gSaveContext.horseData.scene);
        SaveManager::Instance->LoadStruct("pos", []() {
            SaveManager::Instance->LoadData("x", gSaveContext.horseData.pos.x);
            SaveManager::Instance->LoadData("y", gSaveContext.horseData.pos.y);
            SaveManager::Instance->LoadData("z", gSaveContext.horseData.pos.z);
        });
        SaveManager::Instance->LoadData("angle", gSaveContext.horseData.angle);
    });

    SaveManager::Instance->LoadArray("randomizerInf", ARRAY_COUNT(gSaveContext.ship.randomizerInf), [](size_t i) {
        SaveManager::Instance->LoadData("", gSaveContext.ship.randomizerInf[i]);
    });
    int isMQ = 0;
    SaveManager::Instance->LoadData("isMasterQuest", isMQ);
    if (isMQ && !IS_LOCAL_WORLD_SHUFFLE) {
        gSaveContext.ship.quest.id = QUEST_MASTER;
    }
    SaveManager::Instance->LoadStruct("backupFW", []() {
        SaveManager::Instance->LoadStruct("pos", []() {
            SaveManager::Instance->LoadData("x", gSaveContext.ship.backupFW.pos.x);
            SaveManager::Instance->LoadData("y", gSaveContext.ship.backupFW.pos.y);
            SaveManager::Instance->LoadData("z", gSaveContext.ship.backupFW.pos.z);
        });
        SaveManager::Instance->LoadData("yaw", gSaveContext.ship.backupFW.yaw);
        SaveManager::Instance->LoadData("playerParams", gSaveContext.ship.backupFW.playerParams);
        SaveManager::Instance->LoadData("entranceIndex", gSaveContext.ship.backupFW.entranceIndex);
        SaveManager::Instance->LoadData("roomIndex", gSaveContext.ship.backupFW.roomIndex);
        SaveManager::Instance->LoadData("set", gSaveContext.ship.backupFW.set);
        SaveManager::Instance->LoadData("tempSwchFlags", gSaveContext.ship.backupFW.tempSwchFlags);
        SaveManager::Instance->LoadData("tempCollectFlags", gSaveContext.ship.backupFW.tempCollectFlags);
    });
    SaveManager::Instance->LoadData("dogParams", gSaveContext.dogParams);
    SaveManager::Instance->LoadData("filenameLanguage", gSaveContext.ship.filenameLanguage);
    SaveManager::Instance->LoadData("maskMemory", gSaveContext.ship.maskMemory);
}

void SaveManager::LoadBaseVersion5() {
    LoadBaseVersion4();
    gSaveContext.ship.equipmentCounts = ParseEquipmentCounts(SaveManager::Instance->saveBlock.at("sections").at("base"));
    const auto& base = SaveManager::Instance->saveBlock.at("sections").at("base").at("data");
    if (base.contains("goronSpareKeys")) {
        const auto& shop = base.at("goronSpareKeys");
        const auto stages = ConfigInteger(shop, "secondaryStages", 0x11F);
        if ((stages & 0xE0) != 0) {
            throw ConfigRefusal("Goron Key Ring stages are invalid.");
        }
        gSaveContext.ship.goronSecondaryStages = static_cast<u16>(stages);
        const auto& keys = shop.at("collected");
        if (!keys.is_array() || keys.size() != ARRAY_COUNT(gSaveContext.ship.collectedSmallKeys)) {
            throw ConfigRefusal("Goron spare key counts are invalid.");
        }
        for (size_t i = 0; i < keys.size(); ++i) {
            gSaveContext.ship.collectedSmallKeys[i] =
                static_cast<u8>(ConfigInteger({{ "count", keys[i] }}, "count", INT8_MAX));
        }
    }
}

void SaveManager::SaveBase(const SaveContext& saveContext, int sectionID, bool fullSave) {
    SaveManager::Instance->SaveStruct("goronSpareKeys", [&]() {
        SaveManager::Instance->SaveData("secondaryStages", saveContext.ship.goronSecondaryStages);
        SaveManager::Instance->SaveArray("collected", ARRAY_COUNT(saveContext.ship.collectedSmallKeys), [&](size_t i) {
            SaveManager::Instance->SaveData("", saveContext.ship.collectedSmallKeys[i]);
        });
    });
    SaveManager::Instance->SaveData("entranceIndex", saveContext.entranceIndex);
    SaveManager::Instance->SaveData("linkAge", saveContext.linkAge);
    SaveManager::Instance->SaveData("cutsceneIndex", saveContext.cutsceneIndex);
    SaveManager::Instance->SaveData("dayTime", saveContext.dayTime);
    SaveManager::Instance->SaveData("nightFlag", saveContext.nightFlag);
    SaveManager::Instance->SaveData("totalDays", saveContext.totalDays);
    SaveManager::Instance->SaveData("bgsDayCount", saveContext.bgsDayCount);
    SaveManager::Instance->SaveData("deaths", saveContext.deaths);
    SaveManager::Instance->SaveArray("playerName", ARRAY_COUNT(saveContext.playerName),
                                     [&](size_t i) { SaveManager::Instance->SaveData("", saveContext.playerName[i]); });
    SaveManager::Instance->SaveData("healthCapacity", saveContext.healthCapacity);
    SaveManager::Instance->SaveData("health", saveContext.health);
    SaveManager::Instance->SaveData("magicLevel", saveContext.magicLevel);
    SaveManager::Instance->SaveData("magic", saveContext.magic);
    SaveManager::Instance->SaveData("rupees", saveContext.rupees);
    SaveManager::Instance->SaveData("swordHealth", saveContext.swordHealth);
    SaveManager::Instance->SaveData("naviTimer", saveContext.naviTimer);
    SaveManager::Instance->SaveData("isMagicAcquired", saveContext.isMagicAcquired);
    SaveManager::Instance->SaveData("isDoubleMagicAcquired", saveContext.isDoubleMagicAcquired);
    SaveManager::Instance->SaveData("isDoubleDefenseAcquired", saveContext.isDoubleDefenseAcquired);
    SaveManager::Instance->SaveData("bgsFlag", saveContext.bgsFlag);
    SaveManager::Instance->SaveData("ocarinaGameRoundNum", saveContext.ocarinaGameRoundNum);
    SaveManager::Instance->SaveStruct("childEquips", [&]() {
        SaveManager::Instance->SaveArray(
            "buttonItems", ARRAY_COUNT(saveContext.childEquips.buttonItems),
            [&](size_t i) { SaveManager::Instance->SaveData("", saveContext.childEquips.buttonItems[i]); });
        SaveManager::Instance->SaveArray(
            "cButtonSlots", ARRAY_COUNT(saveContext.childEquips.cButtonSlots),
            [&](size_t i) { SaveManager::Instance->SaveData("", saveContext.childEquips.cButtonSlots[i]); });
        SaveManager::Instance->SaveData("equipment", saveContext.childEquips.equipment);
    });
    SaveManager::Instance->SaveStruct("adultEquips", [&]() {
        SaveManager::Instance->SaveArray(
            "buttonItems", ARRAY_COUNT(saveContext.adultEquips.buttonItems),
            [&](size_t i) { SaveManager::Instance->SaveData("", saveContext.adultEquips.buttonItems[i]); });
        SaveManager::Instance->SaveArray(
            "cButtonSlots", ARRAY_COUNT(saveContext.adultEquips.cButtonSlots),
            [&](size_t i) { SaveManager::Instance->SaveData("", saveContext.adultEquips.cButtonSlots[i]); });
        SaveManager::Instance->SaveData("equipment", saveContext.adultEquips.equipment);
    });
    SaveManager::Instance->SaveData("unk_54", saveContext.unk_54);
    SaveManager::Instance->SaveData("savedSceneNum", saveContext.savedSceneNum);
    SaveManager::Instance->SaveStruct("equips", [&]() {
        SaveManager::Instance->SaveArray("buttonItems", ARRAY_COUNT(saveContext.equips.buttonItems), [&](size_t i) {
            SaveManager::Instance->SaveData("", saveContext.equips.buttonItems[i]);
        });
        SaveManager::Instance->SaveArray("cButtonSlots", ARRAY_COUNT(saveContext.equips.cButtonSlots), [&](size_t i) {
            SaveManager::Instance->SaveData("", saveContext.equips.cButtonSlots[i]);
        });
        SaveManager::Instance->SaveData("equipment", saveContext.equips.equipment);
    });
    SaveManager::Instance->SaveStruct("inventory", [&]() {
        SaveManager::Instance->SaveArray("items", ARRAY_COUNT(saveContext.inventory.items), [&](size_t i) {
            SaveManager::Instance->SaveData("", saveContext.inventory.items[i]);
        });
        SaveManager::Instance->SaveArray("ammo", ARRAY_COUNT(saveContext.inventory.ammo), [&](size_t i) {
            SaveManager::Instance->SaveData("", saveContext.inventory.ammo[i]);
        });
        SaveManager::Instance->SaveData("equipment", saveContext.inventory.equipment);
        const auto& counts = saveContext.ship.equipmentCounts;
        if (!EquipmentCountsMatch(saveContext.inventory.equipment, counts)) {
            throw ConfigRefusal("Equipment quantities conflict with ownership.");
        }
        SaveManager::Instance->SaveStruct("equipmentCounts", [&]() {
            SaveManager::Instance->SaveData("dekuShield", counts.dekuShield);
            SaveManager::Instance->SaveData("hylianShield", counts.hylianShield);
            SaveManager::Instance->SaveData("goronTunic", counts.goronTunic);
            SaveManager::Instance->SaveData("zoraTunic", counts.zoraTunic);
        });
        SaveManager::Instance->SaveData("upgrades", saveContext.inventory.upgrades);
        SaveManager::Instance->SaveData("questItems", saveContext.inventory.questItems);
        SaveManager::Instance->SaveArray(
            "dungeonItems", ARRAY_COUNT(saveContext.inventory.dungeonItems),
            [&](size_t i) { SaveManager::Instance->SaveData("", saveContext.inventory.dungeonItems[i]); });
        SaveManager::Instance->SaveArray("dungeonKeys", ARRAY_COUNT(saveContext.inventory.dungeonKeys), [&](size_t i) {
            SaveManager::Instance->SaveData("", saveContext.inventory.dungeonKeys[i]);
        });
        SaveManager::Instance->SaveData("defenseHearts", saveContext.inventory.defenseHearts);
        SaveManager::Instance->SaveData("gsTokens", saveContext.inventory.gsTokens);
    });
    SaveManager::Instance->SaveArray("sceneFlags", ARRAY_COUNT(saveContext.sceneFlags), [&](size_t i) {
        SaveManager::Instance->SaveStruct("", [&]() {
            SaveManager::Instance->SaveData("chest", saveContext.sceneFlags[i].chest);
            SaveManager::Instance->SaveData("swch", saveContext.sceneFlags[i].swch);
            SaveManager::Instance->SaveData("clear", saveContext.sceneFlags[i].clear);
            SaveManager::Instance->SaveData("collect", saveContext.sceneFlags[i].collect);
            SaveManager::Instance->SaveData("unk", saveContext.sceneFlags[i].unk);
            SaveManager::Instance->SaveData("rooms", saveContext.sceneFlags[i].rooms);
            SaveManager::Instance->SaveData("floors", saveContext.sceneFlags[i].floors);
        });
    });
    SaveManager::Instance->SaveStruct("fw", [&]() {
        SaveManager::Instance->SaveStruct("pos", [&]() {
            SaveManager::Instance->SaveData("x", saveContext.fw.pos.x);
            SaveManager::Instance->SaveData("y", saveContext.fw.pos.y);
            SaveManager::Instance->SaveData("z", saveContext.fw.pos.z);
        });
        SaveManager::Instance->SaveData("yaw", saveContext.fw.yaw);
        SaveManager::Instance->SaveData("playerParams", saveContext.fw.playerParams);
        SaveManager::Instance->SaveData("entranceIndex", saveContext.fw.entranceIndex);
        SaveManager::Instance->SaveData("roomIndex", saveContext.fw.roomIndex);
        SaveManager::Instance->SaveData("set", saveContext.fw.set);
        SaveManager::Instance->SaveData("tempSwchFlags", saveContext.fw.tempSwchFlags);
        SaveManager::Instance->SaveData("tempCollectFlags", saveContext.fw.tempCollectFlags);
    });
    SaveManager::Instance->SaveArray("gsFlags", ARRAY_COUNT(saveContext.gsFlags),
                                     [&](size_t i) { SaveManager::Instance->SaveData("", saveContext.gsFlags[i]); });
    SaveManager::Instance->SaveArray("highScores", ARRAY_COUNT(saveContext.highScores),
                                     [&](size_t i) { SaveManager::Instance->SaveData("", saveContext.highScores[i]); });
    SaveManager::Instance->SaveArray("eventChkInf", ARRAY_COUNT(saveContext.eventChkInf), [&](size_t i) {
        SaveManager::Instance->SaveData("", saveContext.eventChkInf[i]);
    });
    SaveManager::Instance->SaveArray("itemGetInf", ARRAY_COUNT(saveContext.itemGetInf),
                                     [&](size_t i) { SaveManager::Instance->SaveData("", saveContext.itemGetInf[i]); });
    SaveManager::Instance->SaveArray("infTable", ARRAY_COUNT(saveContext.infTable),
                                     [&](size_t i) { SaveManager::Instance->SaveData("", saveContext.infTable[i]); });
    SaveManager::Instance->SaveData("worldMapAreaData", saveContext.worldMapAreaData);
    SaveManager::Instance->SaveData("scarecrowLongSongSet", saveContext.scarecrowLongSongSet);
    SaveManager::Instance->SaveArray("scarecrowLongSong", ARRAY_COUNT(saveContext.scarecrowLongSong), [&](size_t i) {
        SaveManager::Instance->SaveStruct("", [&]() {
            SaveManager::Instance->SaveData("noteIdx", saveContext.scarecrowLongSong[i].pitch);
            SaveManager::Instance->SaveData("unk_02", saveContext.scarecrowLongSong[i].length);
            SaveManager::Instance->SaveData("volume", saveContext.scarecrowLongSong[i].volume);
            SaveManager::Instance->SaveData("vibrato", saveContext.scarecrowLongSong[i].vibrato);
            SaveManager::Instance->SaveData("tone", saveContext.scarecrowLongSong[i].bend);
            SaveManager::Instance->SaveData("semitone", saveContext.scarecrowLongSong[i].bFlat4Flag);
        });
    });
    SaveManager::Instance->SaveData("scarecrowSpawnSongSet", saveContext.scarecrowSpawnSongSet);
    SaveManager::Instance->SaveArray("scarecrowSpawnSong", ARRAY_COUNT(saveContext.scarecrowSpawnSong), [&](size_t i) {
        SaveManager::Instance->SaveStruct("", [&]() {
            SaveManager::Instance->SaveData("noteIdx", saveContext.scarecrowSpawnSong[i].pitch);
            SaveManager::Instance->SaveData("unk_02", saveContext.scarecrowSpawnSong[i].length);
            SaveManager::Instance->SaveData("volume", saveContext.scarecrowSpawnSong[i].volume);
            SaveManager::Instance->SaveData("vibrato", saveContext.scarecrowSpawnSong[i].vibrato);
            SaveManager::Instance->SaveData("tone", saveContext.scarecrowSpawnSong[i].bend);
            SaveManager::Instance->SaveData("semitone", saveContext.scarecrowSpawnSong[i].bFlat4Flag);
        });
    });
    SaveManager::Instance->SaveStruct("horseData", [&]() {
        SaveManager::Instance->SaveData("scene", saveContext.horseData.scene);
        SaveManager::Instance->SaveStruct("pos", [&]() {
            SaveManager::Instance->SaveData("x", saveContext.horseData.pos.x);
            SaveManager::Instance->SaveData("y", saveContext.horseData.pos.y);
            SaveManager::Instance->SaveData("z", saveContext.horseData.pos.z);
        });
        SaveManager::Instance->SaveData("angle", saveContext.horseData.angle);
    });

    SaveManager::Instance->SaveArray("randomizerInf", ARRAY_COUNT(saveContext.ship.randomizerInf), [&](size_t i) {
        SaveManager::Instance->SaveData("", saveContext.ship.randomizerInf[i]);
    });
    SaveManager::Instance->SaveData("isMasterQuest", saveContext.ship.quest.id == QUEST_MASTER ||
        (saveContext.ship.quest.id == QUEST_LOCAL_WORLD_SHUFFLE && saveContext.ship.localWorldShuffle.masterQuest));
    SaveManager::Instance->SaveStruct("backupFW", [&]() {
        SaveManager::Instance->SaveStruct("pos", [&]() {
            SaveManager::Instance->SaveData("x", saveContext.ship.backupFW.pos.x);
            SaveManager::Instance->SaveData("y", saveContext.ship.backupFW.pos.y);
            SaveManager::Instance->SaveData("z", saveContext.ship.backupFW.pos.z);
        });
        SaveManager::Instance->SaveData("yaw", saveContext.ship.backupFW.yaw);
        SaveManager::Instance->SaveData("playerParams", saveContext.ship.backupFW.playerParams);
        SaveManager::Instance->SaveData("entranceIndex", saveContext.ship.backupFW.entranceIndex);
        SaveManager::Instance->SaveData("roomIndex", saveContext.ship.backupFW.roomIndex);
        SaveManager::Instance->SaveData("set", saveContext.ship.backupFW.set);
        SaveManager::Instance->SaveData("tempSwchFlags", saveContext.ship.backupFW.tempSwchFlags);
        SaveManager::Instance->SaveData("tempCollectFlags", saveContext.ship.backupFW.tempCollectFlags);
    });
    SaveManager::Instance->SaveData("dogParams", saveContext.dogParams);
    SaveManager::Instance->SaveData("filenameLanguage", saveContext.ship.filenameLanguage);
    SaveManager::Instance->SaveData("maskMemory", saveContext.ship.maskMemory);
}

// Load a string into a char array based on size and ensuring it is null terminated when overflowed
void SaveManager::LoadCharArray(const std::string& name, char* destination, size_t size) {
    std::string temp;
    SaveManager::Instance->LoadData(name, temp);
    SohUtils::CopyStringToCharArray(destination, temp, size);
}

void SaveManager::SaveArray(const std::string& name, const size_t size, SaveArrayFunc func) {
    // Create an empty array and set it as the current save context, then call the function that saves an array entry.
    nlohmann::json* saveJsonContext = currentJsonContext;
    currentJsonContext = &(*currentJsonContext)[name.c_str()];
    *currentJsonContext = nlohmann::json::array();
    for (size_t i = 0; i < size; i++) {
        func(i);
    }
    currentJsonContext = saveJsonContext;
}

void SaveManager::SaveStruct(const std::string& name, SaveStructFunc func) {
    // Create an empty struct and set it as the current save context, then call the function that saves the struct.
    // If it is an array entry, save it to the array instead.
    if (name == "") {
        nlohmann::json* saveJsonContext = currentJsonContext;
        nlohmann::json object = nlohmann::json::object();
        currentJsonContext = &object;
        func();
        currentJsonContext = saveJsonContext;
        (*currentJsonContext).push_back(object);
    } else {
        nlohmann::json* saveJsonContext = currentJsonContext;
        currentJsonContext = &(*currentJsonContext)[name.c_str()];
        *currentJsonContext = nlohmann::json::object();
        func();
        currentJsonContext = saveJsonContext;
    }
}

void SaveManager::LoadArray(const std::string& name, const size_t size, LoadArrayFunc func) {
    // Create an empty array and set it as the current save context, then call the function that loads an array entry.
    nlohmann::json* saveJsonContext = currentJsonContext;
    currentJsonContext = &(*currentJsonContext)[name.c_str()];
    currentJsonArrayContext = currentJsonContext->begin();
    size_t i = 0;
    for (; (currentJsonArrayContext != currentJsonContext->end()) && (i < size); i++, currentJsonArrayContext++) {
        func(i);
    }
    // Handle remainer of items. Either this was data that was manually deleted, or a later version extended the size of
    // the array. The later members will be default constructed.
    for (; i < size; i++) {
        func(i);
    }
    currentJsonContext = saveJsonContext;
}

void SaveManager::LoadStruct(const std::string& name, LoadStructFunc func) {
    // Create an empty struct and set it as the current load context, then call the function that loads the struct.
    // If it is an array entry, load it from the array instead.
    if (name == "") {
        nlohmann::json* saveJsonContext = currentJsonContext;
        nlohmann::json emptyObject = nlohmann::json::object();
        if (currentJsonArrayContext != currentJsonContext->end()) {
            currentJsonContext = &currentJsonArrayContext.value();
        } else {
            // This array member is past the data in the json file. Therefore, default construct it.
            // By assigning an empty object here, all attempts to load data members of it will default construct them.
            currentJsonContext = &emptyObject;
        }
        func();
        currentJsonContext = saveJsonContext;
    } else {
        nlohmann::json* saveJsonContext = currentJsonContext;
        currentJsonContext = &(*currentJsonContext)[name.c_str()];
        func();
        currentJsonContext = saveJsonContext;
    }
}

bool SaveManager::CopyZeldaFile(int from, int to) {
    ThreadPoolWait();
    std::lock_guard<std::mutex> guard(saveMtx);
    if (from < 0 || from >= MaxFiles || to < 0 || to >= MaxFiles || from == to ||
        configWriteBlocked[from] || configWriteBlocked[to] || fileMetaInfo[to].valid) {
        return false;
    }

    try {
        const auto destination = GetFileName(to);
        if (std::filesystem::exists(destination)) return false;

        std::ifstream source(GetFileName(from), std::ios::binary | std::ios::ate);
        const auto size = source.tellg();
        if (size <= 0) throw std::runtime_error("Source save is missing or empty.");
        std::string contents(static_cast<size_t>(size), '\0');
        source.seekg(0);
        if (!source.read(contents.data(), size)) throw std::runtime_error("Could not read source save.");

        PreflightNewGameConfig(nlohmann::json::parse(contents));
        // Flush and publish the validated bytes in the same directory, without replacing an occupied slot.
        if (!WriteFileSafely(destination, GetFileTempName(to), contents, true)) return false;

        fileMetaInfo[to] = fileMetaInfo[from];
        return true;
    } catch (const std::exception& error) {
        SPDLOG_ERROR("Save copy refused for slot {}: {}", from, error.what());
        return false;
    }
}

void SaveManager::DeleteZeldaFile(int fileNum) {
    ThreadPoolWait();
    if (fileNum < 0 || fileNum >= MaxFiles) return;
    if (std::filesystem::exists(GetFileName(fileNum))) {
        std::filesystem::remove(GetFileName(fileNum));
    }
    if (LoachQuest::live.file == fileNum) LoachQuest::live.Bind(-1,{});
    if (OrdinaryFish::boundFile==fileNum) OrdinaryFish::Bind(-1);
    ++loadGeneration[fileNum]; // An explicit user deletion starts a new slot lifetime.
    configWriteBlocked[fileNum] = false;
    fileMetaInfo[fileNum].configBlocked = false;
    fileMetaInfo[fileNum].valid = false;
    fileMetaInfo[fileNum].randoSave = false;
    fileMetaInfo[fileNum].gregforceSave = false;
    fileMetaInfo[fileNum].localWorldShuffle = false;
    fileMetaInfo[fileNum].requiresMasterQuest = false;
    fileMetaInfo[fileNum].requiresOriginal = false;
    GameInteractor::Instance->ExecuteHooks<GameInteractor::OnDeleteFile>(fileNum);
}

bool SaveManager::IsRandoFile() {
    return IS_RANDO;
}

// Functionality required to convert old saves into versioned saves

// DO NOT EDIT ANY OF THE FOLLOWING STRUCTS
// They MUST remain unchanged to handle parsing the binary saves of old

typedef struct {
    /* 0x00 */ u8 buttonItems[4];
    /* 0x04 */ u8 cButtonSlots[3];
    /* 0x08 */ u16 equipment;
} ItemEquips_v0; // size = 0x0A

typedef struct {
    /* 0x00 */ u8 items[24];
    /* 0x18 */ s8 ammo[16];
    /* 0x28 */ u16 equipment;
    /* 0x2C */ u32 upgrades;
    /* 0x30 */ u32 questItems;
    /* 0x34 */ u8 dungeonItems[20];
    /* 0x48 */ s8 dungeonKeys[19];
    /* 0x5B */ s8 defenseHearts;
    /* 0x5C */ s16 gsTokens;
} Inventory_v0; // size = 0x5E

typedef struct {
    /* 0x00 */ u32 chest;
    /* 0x04 */ u32 swch;
    /* 0x08 */ u32 clear;
    /* 0x0C */ u32 collect;
    /* 0x10 */ u32 unk;
    /* 0x14 */ u32 rooms;
    /* 0x18 */ u32 floors;
} SavedSceneFlags_v0; // size = 0x1C

typedef struct {
    s32 x, y, z;
} Vec3i_v0; // size = 0x0C

typedef struct {
    /* 0x00 */ Vec3i_v0 pos;
    /* 0x0C */ s32 yaw;
    /* 0x10 */ s32 playerParams;
    /* 0x14 */ s32 entranceIndex;
    /* 0x18 */ s32 roomIndex;
    /* 0x1C */ s32 set;
    /* 0x20 */ s32 tempSwchFlags;
    /* 0x24 */ s32 tempCollectFlags;
} FaroresWindData_v0; // size = 0x28

typedef struct {
    s16 x, y, z;
} Vec3s_v0; // size = 0x06

typedef struct {
    /* 0x00 */ s16 scene;
    /* 0x02 */ Vec3s_v0 pos;
    /* 0x08 */ s16 angle;
} HorseData_v0; // size = 0x0A

typedef struct {
    f32 x, y, z;
} Vec3f_v0; // size = 0x0C

typedef struct {
    /* 0x00 */ Vec3f_v0 pos;
    /* 0x0C */ s16 yaw;
    /* 0x0E */ s16 playerParams;
    /* 0x10 */ s16 entranceIndex;
    /* 0x12 */ u8 roomIndex;
    /* 0x13 */ s8 data;
    /* 0x14 */ u32 tempSwchFlags;
    /* 0x18 */ u32 tempCollectFlags;
} RespawnData_v0; // size = 0x1C

typedef struct {
    /* 0x0000 */ s32 entranceIndex; // start of `save` substruct, originally called "memory"
    /* 0x0004 */ s32 linkAge;       // 0: Adult; 1: Child
    /* 0x0008 */ s32 cutsceneIndex;
    /* 0x000C */ u16 dayTime; // "zelda_time"
    /* 0x0010 */ s32 nightFlag;
    /* 0x0014 */ s32 totalDays;
    /* 0x0018 */ s32 bgsDayCount; // increments with totalDays, can be cleared with `Environment_ClearBgsDayCount`
    /* 0x001C */ char newf[6];    // string "ZELDAZ". start of `info` substruct, originally called "information"
    /* 0x0022 */ u16 deaths;
    /* 0x0024 */ char playerName[8];
    /* 0x002C */ s16 n64ddFlag;
    /* 0x002E */ s16 healthCapacity; // "max_life"
    /* 0x0030 */ s16 health;         // "now_life"
    /* 0x0032 */ s8 magicLevel;
    /* 0x0033 */ s8 magic;
    /* 0x0034 */ s16 rupees;
    /* 0x0036 */ u16 swordHealth;
    /* 0x0038 */ u16 naviTimer;
    /* 0x003A */ u8 magicAcquired;
    /* 0x003B */ char unk_3B[0x01];
    /* 0x003C */ u8 doubleMagic;
    /* 0x003D */ u8 doubleDefense;
    /* 0x003E */ u8 bgsFlag;
    /* 0x003F */ u8 ocarinaGameRoundNum;
    /* 0x0040 */ ItemEquips_v0 childEquips;
    /* 0x004A */ ItemEquips_v0 adultEquips;
    /* 0x0054 */ u32 unk_54; // this may be incorrect, currently used for alignement
    /* 0x0058 */ char unk_58[0x0E];
    /* 0x0066 */ s16 savedSceneNum;
    /* 0x0068 */ ItemEquips_v0 equips;
    /* 0x0074 */ Inventory_v0 inventory;
    /* 0x00D4 */ SavedSceneFlags_v0 sceneFlags[124];
    /* 0x0E64 */ FaroresWindData_v0 fw;
    /* 0x0E8C */ char unk_E8C[0x10];
    /* 0x0E9C */ s32 gsFlags[6];
    /* 0x0EB4 */ char unk_EB4[0x4];
    /* 0x0EB8 */ s32 highScores[7];
    /* 0x0ED4 */ u16 eventChkInf[14]; // "event_chk_inf"
    /* 0x0EF0 */ u16 itemGetInf[4];   // "item_get_inf"
    /* 0x0EF8 */ u16 infTable[30];    // "inf_table"
    /* 0x0F34 */ char unk_F34[0x04];
    /* 0x0F38 */ u32 worldMapAreaData; // "area_arrival"
    /* 0x0F3C */ char unk_F3C[0x4];
    /* 0x0F40 */ u8 scarecrowCustomSongSet;
    /* 0x0F41 */ u8 scarecrowCustomSong[0x360];
    /* 0x12A1 */ char unk_12A1[0x24];
    /* 0x12C5 */ u8 scarecrowSpawnSongSet;
    /* 0x12C6 */ u8 scarecrowSpawnSong[0x80];
    /* 0x1346 */ char unk_1346[0x02];
    /* 0x1348 */ HorseData_v0 horseData;
    /* 0x1352 */ u16 checksum; // "check_sum"
    /* 0x1354 */ s32 fileNum;  // "file_no"
    /* 0x1358 */ char unk_1358[0x0004];
    /* 0x135C */ s32 gameMode;
    /* 0x1360 */ s32 sceneLayer;
    /* 0x1364 */ s32 respawnFlag;           // "restart_flag"
    /* 0x1368 */ RespawnData_v0 respawn[3]; // "restart_data"
    /* 0x13BC */ f32 entranceSpeed;
    /* 0x13C0 */ u16 entranceSound;
    /* 0x13C2 */ char unk_13C2[0x0001];
    /* 0x13C3 */ u8 unk_13C3;
    /* 0x13C4 */ s16 dogParams;
    /* 0x13C6 */ u8 textTriggerFlags;
    /* 0x13C7 */ u8 showTitleCard;
    /* 0x13C8 */ s16 nayrusLoveTimer;
    /* 0x13CA */ char unk_13CA[0x0002];
    /* 0x13CC */ s16 rupeeAccumulator;
    /* 0x13CE */ s16 timerState;
    /* 0x13D0 */ s16 timerSeconds;
    /* 0x13D2 */ s16 subTimerState;
    /* 0x13D4 */ s16 subTimerSeconds;
    /* 0x13D6 */ s16 timerX[TIMER_ID_MAX];
    /* 0x13DA */ s16 timerY[TIMER_ID_MAX];
    /* 0x13DE */ char unk_13DE[0x0002];
    /* 0x13E0 */ u8 seqId;
    /* 0x13E1 */ u8 natureAmbienceId;
    /* 0x13E2 */ u8 buttonStatus[5];
    /* 0x13E7 */ u8 forceRisingButtonAlphas; // alpha related
    /* 0x13E8 */ u16 unk_13E8;               // alpha type?
    /* 0x13EA */ u16 unk_13EA;               // also alpha type?
    /* 0x13EC */ u16 unk_13EC;               // alpha type counter?
    /* 0x13EE */ u16 unk_13EE;               // previous alpha type?
    /* 0x13F0 */ s16 unk_13F0;               // magic related
    /* 0x13F2 */ s16 unk_13F2;               // magic related
    /* 0x13F4 */ s16 unk_13F4;               // magic related
    /* 0x13F6 */ s16 unk_13F6;               // magic related
    /* 0x13F8 */ s16 unk_13F8;               // magic related
    /* 0x13FA */ u16 eventInf[4];            // "event_inf"
    /* 0x1402 */ u16 mapIndex;               // intended for maps/minimaps but commonly used as the dungeon index
    /* 0x1404 */ u16 minigameState;
    /* 0x1406 */ u16 minigameScore; // "yabusame_total"
    /* 0x1408 */ char unk_1408[0x0001];
    /* 0x1409 */ u8 language; // NTSC 0: Japanese; 1: English | PAL 0: English; 1: German; 2: French
    /* 0x140A */ u8 audioSetting;
    /* 0x140B */ char unk_140B[0x0001];
    /* 0x140C */ u8 zTargetSetting; // 0: Switch; 1: Hold
    /* 0x140E */ u16 forcedSeqId;   // immediately start playing the sequence if set
    /* 0x1410 */ u8 unk_1410;       // transition related
    /* 0x1411 */ char unk_1411[0x0001];
    /* 0x1412 */ u16 nextCutsceneIndex;
    /* 0x1414 */ u8 cutsceneTrigger;
    /* 0x1415 */ u8 chamberCutsceneNum;
    /* 0x1416 */ u16 nextDayTime; // "next_zelda_time"
    /* 0x1418 */ u8 fadeDuration;
    /* 0x1419 */ u8 unk_1419; // transition related
    /* 0x141A */ u16 skyboxTime;
    /* 0x141C */ u8 dogIsLost;
    /* 0x141D */ u8 nextTransition;
    /* 0x141E */ char unk_141E[0x0002];
    /* 0x1420 */ s16 worldMapArea;
    /* 0x1422 */ s16 sunsSongState; // controls the effects of suns song
    /* 0x1424 */ s16 healthAccumulator;
} SaveContext_v0; // size = 0x1428

void CopyV0Save(SaveContext_v0& src, SaveContext& dst) {
    dst.entranceIndex = src.entranceIndex;
    dst.linkAge = src.linkAge;
    dst.cutsceneIndex = src.cutsceneIndex;
    dst.dayTime = src.dayTime;
    dst.nightFlag = src.nightFlag;
    dst.totalDays = src.totalDays;
    dst.bgsDayCount = src.bgsDayCount;
    dst.deaths = src.deaths;
    for (size_t i = 0; i < ARRAY_COUNT(src.playerName); i++) {
        dst.playerName[i] = src.playerName[i];
    }
    dst.n64ddFlag = src.n64ddFlag;
    dst.healthCapacity = src.healthCapacity;
    dst.health = src.health;
    dst.magicLevel = src.magicLevel;
    dst.magic = src.magic;
    dst.rupees = src.rupees;
    dst.swordHealth = src.swordHealth;
    dst.naviTimer = src.naviTimer;
    dst.isMagicAcquired = src.magicAcquired;
    dst.isDoubleMagicAcquired = src.doubleMagic;
    dst.isDoubleDefenseAcquired = src.doubleDefense;
    dst.bgsFlag = src.bgsFlag;
    dst.ocarinaGameRoundNum = src.ocarinaGameRoundNum;
    for (size_t i = 0; i < ARRAY_COUNT(src.childEquips.buttonItems); i++) {
        dst.childEquips.buttonItems[i] = src.childEquips.buttonItems[i];
    }
    for (size_t i = 0; i < ARRAY_COUNT(src.childEquips.cButtonSlots); i++) {
        dst.childEquips.cButtonSlots[i] = src.childEquips.cButtonSlots[i];
    }
    dst.childEquips.equipment = src.childEquips.equipment;
    for (size_t i = 0; i < ARRAY_COUNT(src.adultEquips.buttonItems); i++) {
        dst.adultEquips.buttonItems[i] = src.adultEquips.buttonItems[i];
    }
    for (size_t i = 0; i < ARRAY_COUNT(src.adultEquips.cButtonSlots); i++) {
        dst.adultEquips.cButtonSlots[i] = src.adultEquips.cButtonSlots[i];
    }
    dst.adultEquips.equipment = src.adultEquips.equipment;
    dst.unk_54 = src.unk_54;
    dst.savedSceneNum = src.savedSceneNum;
    for (size_t i = 0; i < ARRAY_COUNT(src.equips.buttonItems); i++) {
        dst.equips.buttonItems[i] = src.equips.buttonItems[i];
    }
    for (size_t i = 0; i < ARRAY_COUNT(src.equips.cButtonSlots); i++) {
        dst.equips.cButtonSlots[i] = src.equips.cButtonSlots[i];
    }
    dst.equips.equipment = src.equips.equipment;
    for (size_t i = 0; i < ARRAY_COUNT(src.inventory.items); i++) {
        dst.inventory.items[i] = src.inventory.items[i];
    }
    for (size_t i = 0; i < ARRAY_COUNT(src.inventory.ammo); i++) {
        dst.inventory.ammo[i] = src.inventory.ammo[i];
    }
    dst.inventory.equipment = src.inventory.equipment;
    Inventory_InitEquipmentCounts(&dst);
    dst.inventory.upgrades = src.inventory.upgrades;
    dst.inventory.questItems = src.inventory.questItems;
    for (size_t i = 0; i < ARRAY_COUNT(src.inventory.dungeonItems); i++) {
        dst.inventory.dungeonItems[i] = src.inventory.dungeonItems[i];
    }
    for (size_t i = 0; i < ARRAY_COUNT(src.inventory.dungeonKeys); i++) {
        dst.inventory.dungeonKeys[i] = src.inventory.dungeonKeys[i];
    }
    dst.inventory.defenseHearts = src.inventory.defenseHearts;
    dst.inventory.gsTokens = src.inventory.gsTokens;
    for (size_t i = 0; i < ARRAY_COUNT(src.sceneFlags); i++) {
        dst.sceneFlags[i].chest = src.sceneFlags[i].chest;
        dst.sceneFlags[i].swch = src.sceneFlags[i].swch;
        dst.sceneFlags[i].clear = src.sceneFlags[i].clear;
        dst.sceneFlags[i].collect = src.sceneFlags[i].collect;
        dst.sceneFlags[i].unk = src.sceneFlags[i].unk;
        dst.sceneFlags[i].rooms = src.sceneFlags[i].rooms;
        dst.sceneFlags[i].floors = src.sceneFlags[i].floors;
    }
    dst.fw.pos.x = src.fw.pos.x;
    dst.fw.pos.y = src.fw.pos.y;
    dst.fw.pos.z = src.fw.pos.z;
    dst.fw.yaw = src.fw.yaw;
    dst.fw.playerParams = src.fw.playerParams;
    dst.fw.entranceIndex = src.fw.entranceIndex;
    dst.fw.roomIndex = src.fw.roomIndex;
    dst.fw.set = src.fw.set;
    dst.fw.tempSwchFlags = src.fw.tempSwchFlags;
    dst.fw.tempCollectFlags = src.fw.tempCollectFlags;
    for (size_t i = 0; i < ARRAY_COUNT(src.gsFlags); i++) {
        dst.gsFlags[i] = src.gsFlags[i];
    }
    for (size_t i = 0; i < ARRAY_COUNT(src.highScores); i++) {
        dst.highScores[i] = src.highScores[i];
    }
    for (size_t i = 0; i < ARRAY_COUNT(src.eventChkInf); i++) {
        dst.eventChkInf[i] = src.eventChkInf[i];
    }
    for (size_t i = 0; i < ARRAY_COUNT(src.itemGetInf); i++) {
        dst.itemGetInf[i] = src.itemGetInf[i];
    }
    for (size_t i = 0; i < ARRAY_COUNT(src.infTable); i++) {
        dst.infTable[i] = src.infTable[i];
    }
    dst.worldMapAreaData = src.worldMapAreaData;
    dst.scarecrowLongSongSet = src.scarecrowCustomSongSet;
    memcpy(&dst.scarecrowLongSong[0], &src.scarecrowCustomSong[0], sizeof(src.scarecrowCustomSong));
    dst.scarecrowSpawnSongSet = src.scarecrowSpawnSongSet;
    memcpy(&dst.scarecrowSpawnSong[0], &src.scarecrowSpawnSong[0], sizeof(src.scarecrowSpawnSong));
    dst.horseData.scene = src.horseData.scene;
    dst.horseData.pos.x = src.horseData.pos.x;
    dst.horseData.pos.y = src.horseData.pos.y;
    dst.horseData.pos.z = src.horseData.pos.z;
    dst.horseData.angle = src.horseData.angle;
}

void SaveManager::ConvertFromUnversioned() {
    static char sZeldaMagic[] = { '\0', '\0', '\0', '\x98', '\x09', '\x10', '\x21', 'Z', 'E', 'L', 'D', 'A' };
#define SLOT_SIZE (sizeof(SaveContext_v0) + 0x28)
#define SLOT_OFFSET(index) (SRAM_HEADER_SIZE + 0x10 + (index * SLOT_SIZE))

    std::ifstream input(Ship::Context::GetPathRelativeToAppDirectory("oot_save.sav"), std::ios::binary);

    std::vector<char> data(std::istreambuf_iterator<char>(input), {});
    input.close();

    // Couldn't read the file, or it's too short to hold all three slots
    if (data.size() < SLOT_OFFSET(3)) {
        CreateDefaultGlobal();
        return;
    }

    for (size_t i = 0; i < ARRAY_COUNT(sZeldaMagic) - 3; i++) {
        if (sZeldaMagic[i + SRAM_HEADER_MAGIC] != data[i + SRAM_HEADER_MAGIC]) {
            CreateDefaultGlobal();
            return;
        }
    }

    gSaveContext.audioSetting = data[SRAM_HEADER_SOUND] & 3;
    gSaveContext.zTargetSetting = data[SRAM_HEADER_ZTARGET] & 1;
    gSaveContext.language = data[SRAM_HEADER_LANGUAGE];
    if (gSaveContext.language >= LANGUAGE_MAX) {
        gSaveContext.language = CVarGetInteger(CVAR_SETTING("Languages"), LANGUAGE_ENG);
    }
    SaveGlobal();

    for (int fileNum = 0; fileNum < 3; fileNum++) {
        SaveContext_v0* file = reinterpret_cast<SaveContext_v0*>(&data[SLOT_OFFSET(fileNum)]);
        if ((file->newf[0] == 'Z') && (file->newf[1] == 'E') && (file->newf[2] == 'L') && (file->newf[3] == 'D') &&
            (file->newf[4] == 'A') && (file->newf[5] == 'Z')) {
            // If a save is valid, convert the save by storing the current save context, converting the file, loading
            // it, saving it, then restoring the save context.
            static SaveContext saveContextSave = gSaveContext;
            InitFile(false);
            CopyV0Save(*file, gSaveContext);
            SaveSection(fileNum, SECTION_ID_BASE, false);
            InitMeta(fileNum);
            gSaveContext = saveContextSave;
        }
    }

#undef SLOT_SIZE
#undef SLOT_OFFSET
}

// C to C++ bridge

extern "C" void Save_Init(void) {
    SaveManager::Instance->Init();
}

extern "C" void Save_InitGregforceData(void) {
    if (IS_GREGFORCE) InitializeGregforceLocations();
}

extern "C" void Save_InitFile(int isDebug) {
    Gregforce_ResetEnding();
    SaveManager::Instance->InitFile(isDebug != 0);
}

extern "C" void Save_SaveFile(void) {
    SaveManager::Instance->SaveFile(gSaveContext.fileNum);
}

extern "C" void Save_SaveSection(int sectionID) {
    SaveManager::Instance->SaveSection(gSaveContext.fileNum, sectionID, true);
}

extern "C" void Save_SaveGlobal(void) {
    SaveManager::Instance->SaveGlobal();
}

extern "C" s32 Save_LoadFile(void) {
    SaveManager::Instance->ThreadPoolWait();
    auto context = Rando::Context::GetInstance();
    // Keep the singleton's identity, but move its entire owned state aside. A
    // shallow shared_ptr backup would alias the very state being deserialized.
    auto previousContext = std::make_unique<Rando::Context>(std::move(*context));
    auto replacement = std::make_unique<Rando::Context>();
    *context = std::move(*replacement);
    context->GetLogic()->SetContext(context);
    context->GetLogic()->SetSaveContext(&gSaveContext);
    Rando::Settings::GetInstance()->AssignContext(context);
    context->AddExcludedOptions();
    if (!SaveManager::Instance->LoadFile(gSaveContext.fileNum)) {
        context->GetLogic()->SetContext(nullptr);
        *context = std::move(*previousContext);
        Rando::Settings::GetInstance()->AssignContext(context);
        return false;
    }
    previousContext->GetLogic()->SetContext(nullptr);
    return true;
}

extern "C" SaveFileMetaInfo* Save_GetSaveMetaInfo(int fileNum) {
    return &SaveManager::Instance->fileMetaInfo[fileNum];
}

extern "C" int Save_CopyFile(int from, int to) {
    if (SaveManager::Instance->CopyZeldaFile(from, to)) return true;
    SohGui::RegisterPopup("Save Copy Failed", "The save could not be copied. Choose an empty slot and try again.");
    return false;
}

extern "C" void Save_DeleteFile(int fileNum) {
    SaveManager::Instance->DeleteZeldaFile(fileNum);
}
