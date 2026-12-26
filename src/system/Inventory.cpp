#include "system/Inventory.h"

#include <algorithm>

namespace zszm {

namespace {

constexpr Color kIvory = {244, 240, 223, 255};
constexpr Color kAccent = {124, 245, 196, 255};
constexpr Color kCrit = {255, 214, 110, 255};
constexpr Color kBlue = {104, 196, 246, 255};

constexpr ItemDef kDefs[] = {
    {ItemId::RevivePill, "revivepill", "回春丹", ItemType::Consumable, "回复 40% 最大生命", 50, {150, 255, 190, 255}},
    {ItemId::SpiritPill, "spiritpill", "聚灵丹", ItemType::Consumable, "回复 50 点灵力", 40, kBlue},
    {ItemId::IronClaw, "ironclaw", "铁爪", ItemType::Weapon, "武器：攻击 +4", 200, {214, 220, 226, 255}},
    {ItemId::FeatherBoots, "featherboots", "轻羽靴", ItemType::Accessory, "饰品：移动速度 +15", 300, {190, 236, 220, 255}},
    {ItemId::HeartMirror, "heartmirror", "护心镜", ItemType::Accessory, "饰品：防御 +3", 250, kCrit},
    {ItemId::EyeOfLevel, "eyeoflevel", "等级之眼", ItemType::Key, "关键道具：显示所有玩家的等级", 0, kAccent},
    {ItemId::ThresholdKey, "thresholdkey", "门槛钥匙", ItemType::Key, "关键道具：开启古遗迹「门槛试炼」", 0, kCrit},
    {ItemId::DemonKingToken, "demonkingtoken", "妖王令", ItemType::Key, "关键道具：主线提交物 · 妖王祭坛", 0, {255, 170, 110, 255}},
    {ItemId::ShanxinBadge, "shanxinbadge", "山新的徽章", ItemType::Quest, "山新落在狼原的徽章", 0, {255, 184, 96, 255}},
};

constexpr std::string_view kTypeNames[] = {"消耗品", "武器", "饰品", "关键道具", "任务道具"};

constexpr std::string_view kUiTexts[] = {
    "回春丹", "聚灵丹", "铁爪", "轻羽靴", "护心镜", "等级之眼", "门槛钥匙", "妖王令", "山新的徽章",
    "回复 40% 最大生命", "回复 50 点灵力", "武器：攻击 +4", "饰品：移动速度 +15", "饰品：防御 +3",
    "关键道具：显示所有玩家的等级", "关键道具：开启古遗迹「门槛试炼」", "关键道具：主线提交物 · 妖王祭坛",
    "山新落在狼原的徽章", "消耗品", "武器", "饰品", "关键道具", "任务道具",
};

}  // namespace

const ItemDef& ItemDefOf(ItemId id) {
    const int i = static_cast<int>(id);
    if (i < 0 || i >= kItemCount) return kDefs[0];
    return kDefs[i];
}

bool ItemIdFromString(std::string_view s, ItemId& out) {
    for (const ItemDef& d : kDefs) {
        if (s == d.idStr) {
            out = d.id;
            return true;
        }
    }
    return false;
}

std::string_view ItemTypeName(ItemType t) {
    const int i = static_cast<int>(t);
    if (i < 0 || i >= static_cast<int>(sizeof(kTypeNames) / sizeof(kTypeNames[0]))) return kTypeNames[0];
    return kTypeNames[i];
}

bool IsEquipment(ItemType t) { return t == ItemType::Weapon || t == ItemType::Accessory; }

bool IsKeptOnDeath(ItemId id) {
    const ItemType t = ItemDefOf(id).type;
    return t == ItemType::Key || t == ItemType::Quest;
}

std::span<const std::string_view> ItemUiTexts() { return kUiTexts; }

void Inventory::Clear() {
    for (int& c : counts_) c = 0;
    weapon_ = ItemId::Count;
    accessory_ = ItemId::Count;
}

int Inventory::count(ItemId id) const {
    const int i = static_cast<int>(id);
    if (i < 0 || i >= kItemCount) return 0;
    return counts_[i];
}

bool Inventory::Has(ItemId id, int n) const { return n > 0 && count(id) >= n; }

void Inventory::Add(ItemId id, int n) {
    const int i = static_cast<int>(id);
    if (i < 0 || i >= kItemCount || n <= 0) return;
    counts_[i] += n;
}

bool Inventory::Remove(ItemId id, int n) {
    if (n <= 0 || !Has(id, n)) return false;
    counts_[static_cast<int>(id)] -= n;
    return true;
}

void Inventory::Acquire(ItemId id, int n) {
    Add(id, n);
    if (n <= 0) return;
    const ItemDef& d = ItemDefOf(id);
    if (d.type == ItemType::Weapon) weapon_ = id;
    else if (d.type == ItemType::Accessory) accessory_ = id;
}

float Inventory::bonusAttack() const {
    float v = 0.0f;
    if (weapon_ == ItemId::IronClaw) v += 4.0f;
    return v;
}

float Inventory::bonusDefense() const {
    float v = 0.0f;
    if (accessory_ == ItemId::HeartMirror) v += 3.0f;
    return v;
}

float Inventory::bonusSpeed() const {
    float v = 0.0f;
    if (accessory_ == ItemId::FeatherBoots) v += 15.0f;
    return v;
}

void Inventory::ClearOnDeath() {
    for (int i = 0; i < kItemCount; ++i) {
        const ItemId id = static_cast<ItemId>(i);
        if (!IsKeptOnDeath(id)) counts_[i] = 0;
    }
    weapon_ = ItemId::Count;
    accessory_ = ItemId::Count;
}

int Inventory::total_items() const {
    int total = 0;
    for (int c : counts_) total += c;
    return total;
}

void Inventory::Restore(const int (&counts)[kItemCount], ItemId weapon, ItemId accessory) {
    for (int i = 0; i < kItemCount; ++i) counts_[i] = counts[i] < 0 ? 0 : counts[i];
    weapon_ = (weapon >= ItemId::Count) ? ItemId::Count : weapon;
    accessory_ = (accessory >= ItemId::Count) ? ItemId::Count : accessory;
}

}  // namespace zszm