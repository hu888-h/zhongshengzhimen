#pragma once

#include <filesystem>
#include <optional>
#include <string>

#include "system/WorldPersist.h"

namespace zszm {

// M6 存档系统：3 个槽位（saves/slot1.json ~ slot3.json），支持写档 / 读档 / 元数据预览 / 删除
struct SaveMeta {
    int slot = -1;          // 0..2
    bool valid = false;     // 文件存在且解析成功
    bool corrupted = false; // 文件存在但解析失败
    bool dead = false;      // 最近一次写档是死亡归零（Lv1 / 0 经验 / 0 灵石）
    std::string savedAt;    // "2026-12-26 21:05"
    std::string mapId;      // "town" ...
    std::string mapName;    // "云栖镇"
    std::string race;       // "demon" / "human" / "beast"
    std::string mainQuest;  // "main_s2" / "none" / "done"
    int level = 1;
    int xpPool = 0;
    int spirit = 0;
    int playSeconds = 0;
    int sideDone = 0;
};

struct SaveData {
    SaveMeta meta;
    WorldPersist persist;
};

// ---- 路径与工具 ----
std::filesystem::path SaveDir();
std::filesystem::path SlotPath(int slot);       // slot 0..2 → saves/slot<slot+1>.json
std::string FormatPlayTime(int seconds);         // "03:25" / "1:02:05"
std::string NowTimestamp();                      // "YYYY-MM-DD HH:MM"（本地时间）

// ---- 槽位操作 ----
SaveMeta PeekSlot(int slot);                     // 只读元数据（菜单列表用；空槽 valid=false）
bool WriteSlot(int slot, const WorldPersist& p, const SaveMeta& meta, std::string* outPath = nullptr);
std::optional<SaveData> ReadSlot(int slot);      // 读完整存档；失败返回 nullopt
bool DeleteSlot(int slot);                       // 删除槽位文件（不存在也返回 true）
int FirstEmptySlot();                            // 第一个空槽位；全满返回 -1

}  // namespace zszm