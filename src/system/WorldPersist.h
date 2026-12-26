#pragma once

#include <optional>
#include <set>
#include <string>

#include "system/Inventory.h"
#include "system/Quest.h"

namespace zszm {

// 跨地图 / 死亡继承 / 存读档的会话状态（M5：死亡归零后保留任务进度与关键道具；M6：3 槽位存档）
struct WorldPersist {
    int spirit = 0;
    int kills = 0;
    bool teamFormed = false;
    std::string race;  // "demon" / "human" / "beast"

    // ---- M6：读档恢复（死亡继承时忽略 level / xpPool / 位置，归零处理） ----
    int level = 1;
    int xpPool = 0;
    std::string mapId;        // 存档所在 / 读档目标地图
    float posX = -1.0f;       // 读档位置（< 0 表示用出生点）
    float posY = -1.0f;
    bool fromLoad = false;    // true = 读档恢复（不回退等级 / 位置 / 装备）；false = 死亡继承
    int activeSlot = -1;      // 读档恢复时带入的存档槽位（0..2）
    int playSeconds = 0;      // M6：累计游玩秒数（读档延续）

    Inventory inventory;
    QuestSystem quests;

    std::set<std::string> defeated;        // "<mapId>:<enemyId>" 已被击败的敌人（不再刷新）
    std::set<std::string> openedChests;    // "<mapId>:<chestId>"
    std::set<std::string> claimedPickups;  // "<mapId>:<pickupId>"
    std::set<std::string> unlockedPortals; // "portal_<map>"
    std::set<std::string> flags;           // 剧情一次性标记
    std::set<std::string> notifiedPacks;   // 已计入任务进度（KillPack）的狼群
};

// 死亡后重新登录 / 读档后进入世界：进入前 Store，新 WorldScene 启动时 Take 并恢复
namespace world_respawn {
inline std::optional<WorldPersist> g_pending;

inline void Store(const WorldPersist& p) { g_pending = p; }
inline bool Take(WorldPersist& out) {
    if (!g_pending.has_value()) return false;
    out = std::move(*g_pending);
    g_pending.reset();
    return true;
}
inline bool Has() { return g_pending.has_value(); }
inline void Clear() { g_pending.reset(); }
}  // namespace world_respawn

}  // namespace zszm