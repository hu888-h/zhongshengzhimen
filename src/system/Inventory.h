#pragma once

#include <span>
#include <string>
#include <string_view>

#include "raylib.h"

namespace zszm {

// 道具与装备（DESIGN §4.10，M5-3）
enum class ItemId : int {
    RevivePill = 0,    // 回春丹：消耗品，回复 40% 最大 HP
    SpiritPill,        // 聚灵丹：消耗品，回复 50 灵力
    IronClaw,          // 铁爪：武器，攻击 +4
    FeatherBoots,      // 轻羽靴：饰品，移速 +15
    HeartMirror,       // 护心镜：饰品，防御 +3
    EyeOfLevel,        // 等级之眼：关键道具（主线序章）
    ThresholdKey,      // 门槛钥匙：关键道具（开启门槛试炼）
    DemonKingToken,    // 妖王令：关键道具（试炼通关奖励 / 祭坛提交物）
    ShanxinBadge,      // 山新的徽章：支线任务道具
    Count,
};

enum class ItemType { Consumable, Weapon, Accessory, Key, Quest };

struct ItemDef {
    ItemId id;
    const char* idStr;         // JSON / 日志 / 命令行 id
    std::string_view name;     // 中文名
    ItemType type;
    std::string_view desc;     // 效果说明
    int price = 0;             // 商店价格（0 = 非卖品）
    Color color = {244, 240, 223, 255};
};

inline constexpr int kItemCount = static_cast<int>(ItemId::Count);

const ItemDef& ItemDefOf(ItemId id);
bool ItemIdFromString(std::string_view s, ItemId& out);
std::string_view ItemTypeName(ItemType t);
bool IsEquipment(ItemType t);   // 武器 / 饰品
bool IsKeptOnDeath(ItemId id);  // 关键道具 / 任务道具：死亡保留

// 全部道具文本（供字体扫描码点）
std::span<const std::string_view> ItemUiTexts();

// 背包 + 简化装备栏（武器 1 槽、饰品 1 槽，获得即自动装备）
class Inventory {
public:
    Inventory() { Clear(); }

    void Clear();
    int count(ItemId id) const;
    bool Has(ItemId id, int n = 1) const;
    void Add(ItemId id, int n = 1);
    bool Remove(ItemId id, int n = 1);
    // 获得道具：入包，若是武器 / 饰品则自动换装到对应槽位
    void Acquire(ItemId id, int n = 1);

    ItemId weapon() const { return weapon_; }
    ItemId accessory() const { return accessory_; }
    bool equipped(ItemId id) const { return weapon_ == id || accessory_ == id; }

    float bonusAttack() const;
    float bonusDefense() const;
    float bonusSpeed() const;

    // 死亡归零：清空消耗品、武器与饰品（卸下装备）；保留关键道具与任务道具
    void ClearOnDeath();

    // 三件主线信物持有情况（HUD 追踪用）
    bool has_eye() const { return Has(ItemId::EyeOfLevel); }
    bool has_key() const { return Has(ItemId::ThresholdKey); }
    bool has_token() const { return Has(ItemId::DemonKingToken); }
    int key_item_count() const { return (has_eye() ? 1 : 0) + (has_key() ? 1 : 0) + (has_token() ? 1 : 0); }

    int total_items() const;

    // M6 存档：读取 / 恢复完整背包与装备槽（读档恢复，不触发自动换装）
    const int (&counts() const)[kItemCount] { return counts_; }
    void Restore(const int (&counts)[kItemCount], ItemId weapon, ItemId accessory);

private:
    int counts_[kItemCount]{};
    ItemId weapon_ = ItemId::Count;
    ItemId accessory_ = ItemId::Count;
};

}  // namespace zszm