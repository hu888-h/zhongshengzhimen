#include "system/SaveSystem.h"

#include <cstdio>
#include <ctime>
#include <exception>
#include <fstream>
#include <map>
#include <set>
#include <string>
#include <system_error>
#include <vector>

#include <nlohmann/json.hpp>

#include "core/Config.h"
#include "core/Paths.h"

namespace zszm {

namespace fs = std::filesystem;

namespace {

std::string JoinSet(const std::set<std::string>& s) {
    std::string out;
    for (const std::string& v : s) {
        if (!out.empty()) out += ",";
        out += v;
    }
    return out;
}

std::set<std::string> SplitSet(const std::string& s) {
    std::set<std::string> out;
    std::size_t pos = 0;
    while (pos < s.size()) {
        std::size_t end = s.find(',', pos);
        if (end == std::string::npos) end = s.size();
        if (end > pos) out.insert(s.substr(pos, end - pos));
        pos = end + 1;
    }
    return out;
}

std::string JoinIntMap(const std::map<std::string, int>& m) {
    std::string out;
    for (const auto& [k, v] : m) {
        if (!out.empty()) out += ",";
        out += k + "=" + std::to_string(v);
    }
    return out;
}

std::map<std::string, int> SplitIntMap(const std::string& s) {
    std::map<std::string, int> out;
    std::size_t pos = 0;
    while (pos < s.size()) {
        std::size_t end = s.find(',', pos);
        if (end == std::string::npos) end = s.size();
        const std::string item = s.substr(pos, end - pos);
        const std::size_t eq = item.find('=');
        if (eq != std::string::npos && eq > 0) {
            try {
                out[item.substr(0, eq)] = std::stoi(item.substr(eq + 1));
            } catch (...) {
            }
        }
        pos = end + 1;
    }
    return out;
}

}  // namespace

fs::path SaveDir() { return GetExeDir() / "saves"; }

fs::path SlotPath(int slot) {
    if (slot < 0 || slot >= 3) slot = 0;
    return SaveDir() / ("slot" + std::to_string(slot + 1) + ".json");
}

std::string FormatPlayTime(int seconds) {
    if (seconds < 0) seconds = 0;
    const int h = seconds / 3600;
    const int m = (seconds % 3600) / 60;
    const int s = seconds % 60;
    char buf[32];
    if (h > 0) std::snprintf(buf, sizeof(buf), "%d:%02d:%02d", h, m, s);
    else std::snprintf(buf, sizeof(buf), "%02d:%02d", m, s);
    return buf;
}

std::string NowTimestamp() {
    const std::time_t now = std::time(nullptr);
    std::tm tm{};
#ifdef _WIN32
    localtime_s(&tm, &now);
#else
    localtime_r(&now, &tm);
#endif
    char buf[32];
    std::snprintf(buf, sizeof(buf), "%04d-%02d-%02d %02d:%02d", tm.tm_year + 1900, tm.tm_mon + 1, tm.tm_mday,
                  tm.tm_hour, tm.tm_min);
    return buf;
}

SaveMeta PeekSlot(int slot) {
    SaveMeta meta;
    meta.slot = slot;
    std::vector<unsigned char> bytes;
    if (!ReadFileBytes(SlotPath(slot), bytes)) return meta;  // 空槽位
    try {
        const nlohmann::json j = nlohmann::json::parse(bytes.begin(), bytes.end());
        meta.valid = true;
        meta.dead = j.value("dead", false);
        meta.savedAt = j.value("saved_at", std::string("-"));
        meta.mapId = j.value("map", std::string("town"));
        meta.mapName = j.value("map_name", std::string("-"));
        meta.race = j.value("race", std::string("demon"));
        meta.mainQuest = j.value("main_quest", std::string("none"));
        meta.level = j.value("level", 1);
        meta.xpPool = j.value("xp_pool", 0);
        meta.spirit = j.value("spirit", 0);
        meta.playSeconds = j.value("play_seconds", 0);
        meta.sideDone = j.value("side_done", 0);
    } catch (const std::exception&) {
        meta = SaveMeta{};
        meta.slot = slot;
        meta.corrupted = true;
    }
    return meta;
}

bool WriteSlot(int slot, const WorldPersist& p, const SaveMeta& meta, std::string* outPath) {
    using nlohmann::json;
    if (slot < 0 || slot >= 3) return false;
    json j;
    j["version"] = kVersion;
    j["slot"] = slot + 1;  // 面向玩家的 1..3
    j["saved_at"] = meta.savedAt.empty() ? NowTimestamp() : meta.savedAt;
    j["dead"] = meta.dead;
    j["play_seconds"] = meta.playSeconds;
    j["map"] = p.mapId.empty() ? "town" : p.mapId;
    j["map_name"] = meta.mapName;
    j["pos"] = json::array({p.posX, p.posY});
    j["race"] = p.race;
    j["spirit"] = p.spirit;
    j["kills"] = p.kills;
    j["team_formed"] = p.teamFormed;
    j["level"] = p.level;
    j["xp_pool"] = p.xpPool;
    j["main_quest"] = meta.mainQuest;
    j["side_done"] = meta.sideDone;

    json items = json::object();
    for (int i = 0; i < kItemCount; ++i) {
        const ItemId id = static_cast<ItemId>(i);
        const int c = p.inventory.count(id);
        if (c > 0) items[ItemDefOf(id).idStr] = c;
    }
    j["inventory"]["items"] = items;
    j["inventory"]["weapon"] = p.inventory.weapon() == ItemId::Count ? "" : ItemDefOf(p.inventory.weapon()).idStr;
    j["inventory"]["accessory"] =
        p.inventory.accessory() == ItemId::Count ? "" : ItemDefOf(p.inventory.accessory()).idStr;

    json quests = json::array();
    const auto& defs = AllQuestDefs();
    const auto& states = p.quests.states();
    for (std::size_t i = 0; i < defs.size() && i < states.size(); ++i) {
        json q;
        q["id"] = defs[i].id;
        q["status"] = static_cast<int>(states[i].status);
        quests.push_back(q);
    }
    j["quests"]["states"] = quests;
    j["quests"]["packs_cleared"] = p.quests.packs_cleared();
    j["quests"]["talks"] = JoinIntMap(p.quests.talks());
    j["quests"]["kills"] = JoinIntMap(p.quests.kills());
    j["quests"]["areas"] = JoinIntMap(p.quests.areas());

    j["world"]["defeated"] = JoinSet(p.defeated);
    j["world"]["opened_chests"] = JoinSet(p.openedChests);
    j["world"]["claimed_pickups"] = JoinSet(p.claimedPickups);
    j["world"]["unlocked_portals"] = JoinSet(p.unlockedPortals);
    j["world"]["flags"] = JoinSet(p.flags);
    j["world"]["notified_packs"] = JoinSet(p.notifiedPacks);  // M7-1：修复读档后狼群任务进度被重复通知

    std::error_code ec;
    fs::create_directories(SaveDir(), ec);
    const fs::path path = SlotPath(slot);
    const fs::path tmp = fs::path(path.string() + ".tmp");
    // M7-3：先写临时文件再原子替换，避免写档中途崩溃留下半截 JSON
    {
        std::ofstream ofs(tmp, std::ios::binary | std::ios::trunc);
        if (!ofs) return false;
        const std::string text = j.dump(2);
        ofs.write(text.data(), static_cast<std::streamsize>(text.size()));
        ofs.flush();
        if (!ofs.good()) {
            ofs.close();
            fs::remove(tmp, ec);
            return false;
        }
    }
    fs::remove(path, ec);
    ec.clear();
    fs::rename(tmp, path, ec);
    if (ec) {
        fs::remove(tmp, ec);
        return false;
    }
    if (outPath) *outPath = path.string();
    return true;
}

std::optional<SaveData> ReadSlot(int slot) {
    std::vector<unsigned char> bytes;
    if (!ReadFileBytes(SlotPath(slot), bytes)) return std::nullopt;
    try {
        const nlohmann::json j = nlohmann::json::parse(bytes.begin(), bytes.end());
        SaveData out;
        out.meta.slot = slot;
        out.meta.valid = true;
        out.meta.dead = j.value("dead", false);
        out.meta.savedAt = j.value("saved_at", std::string("-"));
        out.meta.playSeconds = j.value("play_seconds", 0);
        out.meta.mapId = j.value("map", std::string("town"));
        out.meta.mapName = j.value("map_name", std::string("-"));
        out.meta.race = j.value("race", std::string("demon"));
        out.meta.mainQuest = j.value("main_quest", std::string("none"));
        out.meta.level = j.value("level", 1);
        out.meta.xpPool = j.value("xp_pool", 0);
        out.meta.spirit = j.value("spirit", 0);
        out.meta.sideDone = j.value("side_done", 0);

        WorldPersist& p = out.persist;
        p.spirit = j.value("spirit", 0);
        p.kills = j.value("kills", 0);
        p.teamFormed = j.value("team_formed", false);
        p.race = j.value("race", std::string("demon"));
        p.level = j.value("level", 1);
        p.xpPool = j.value("xp_pool", 0);
        p.mapId = j.value("map", std::string("town"));
        p.posX = -1.0f;
        p.posY = -1.0f;
        if (j.contains("pos") && j["pos"].is_array() && j["pos"].size() >= 2 && j["pos"][0].is_number() &&
            j["pos"][1].is_number()) {
            p.posX = j["pos"][0].get<float>();
            p.posY = j["pos"][1].get<float>();
        }
        p.playSeconds = out.meta.playSeconds;

        // 背包 / 装备
        int counts[kItemCount] = {0};
        ItemId weapon = ItemId::Count;
        ItemId accessory = ItemId::Count;
        if (j.contains("inventory") && j["inventory"].is_object()) {
            const nlohmann::json& inv = j["inventory"];
            if (inv.contains("items") && inv["items"].is_object()) {
                for (auto it = inv["items"].begin(); it != inv["items"].end(); ++it) {
                    ItemId id = ItemId::Count;
                    if (ItemIdFromString(it.key(), id) && it.value().is_number_integer()) {
                        counts[static_cast<int>(id)] = it.value().get<int>();
                    }
                }
            }
            ItemId tmp = ItemId::Count;
            if (inv.contains("weapon") && inv["weapon"].is_string() && ItemIdFromString(inv["weapon"].get<std::string>(), tmp)) {
                weapon = tmp;
            }
            if (inv.contains("accessory") && inv["accessory"].is_string() &&
                ItemIdFromString(inv["accessory"].get<std::string>(), tmp)) {
                accessory = tmp;
            }
        }
        p.inventory.Restore(counts, weapon, accessory);

        // 任务
        const auto& defs = AllQuestDefs();
        std::vector<QuestState> states(defs.size());
        int packsCleared = 0;
        std::map<std::string, int> talks, kills, areas;
        if (j.contains("quests") && j["quests"].is_object()) {
            const nlohmann::json& q = j["quests"];
            if (q.contains("states") && q["states"].is_array()) {
                for (const auto& item : q["states"]) {
                    if (!item.is_object() || !item.contains("id") || !item["id"].is_string()) continue;
                    const std::string id = item["id"].get<std::string>();
                    for (std::size_t i = 0; i < defs.size(); ++i) {
                        if (defs[i].id != id) continue;
                        states[i].status = static_cast<QuestStatus>(item.value("status", 0));
                        break;
                    }
                }
            }
            packsCleared = q.value("packs_cleared", 0);
            if (q.contains("talks") && q["talks"].is_string()) talks = SplitIntMap(q["talks"].get<std::string>());
            if (q.contains("kills") && q["kills"].is_string()) kills = SplitIntMap(q["kills"].get<std::string>());
            if (q.contains("areas") && q["areas"].is_string()) areas = SplitIntMap(q["areas"].get<std::string>());
        }
        p.quests.RestoreStates(states, talks, kills, areas, packsCleared);

        // 世界标记
        if (j.contains("world") && j["world"].is_object()) {
            const nlohmann::json& w = j["world"];
            p.defeated = SplitSet(w.value("defeated", std::string()));
            p.openedChests = SplitSet(w.value("opened_chests", std::string()));
            p.claimedPickups = SplitSet(w.value("claimed_pickups", std::string()));
            p.unlockedPortals = SplitSet(w.value("unlocked_portals", std::string()));
            p.flags = SplitSet(w.value("flags", std::string()));
            p.notifiedPacks = SplitSet(w.value("notified_packs", std::string()));  // 旧存档缺省为空集
        }
        return out;
    } catch (const std::exception&) {
        return std::nullopt;
    }
}

bool DeleteSlot(int slot) {
    std::error_code ec;
    if (slot < 0 || slot >= 3) return false;
    fs::remove(SlotPath(slot), ec);
    return !ec;
}

int FirstEmptySlot() {
    for (int s = 0; s < 3; ++s) {
        std::error_code ec;
        if (!fs::exists(SlotPath(s), ec)) return s;
    }
    return -1;
}

}  // namespace zszm