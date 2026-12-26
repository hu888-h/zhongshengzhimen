#pragma once

#include <map>
#include <span>
#include <string>
#include <string_view>
#include <vector>

#include "system/Inventory.h"

namespace zszm {

// 任务系统（DESIGN §6.1，M5-5）
// 状态机：未接取 → 进行中 → 可交付 → 已完成（主线任务自动交付并接续下一环）
enum class QuestStatus { NotStarted = 0, InProgress, ReadyToTurnIn, Completed };

enum class ObjectiveType { TalkTo, ReachLevel, KillTarget, KillPack, CollectItem, ReachArea };

struct QuestObjective {
    ObjectiveType type = ObjectiveType::TalkTo;
    std::string target;   // npc id / 等级 / 敌人 kindId / 物品 idStr / 区域 id（KillPack 为空）
    int amount = 1;
    std::string text;     // 目标描述（静态）
};

struct QuestDef {
    std::string id;
    std::string title;      // 任务标题
    std::string step;       // 当前目标短句（HUD 追踪用）
    bool isMain = false;
    bool autoComplete = false;  // 主线：达成即自动完成并接续下一环
    std::string next;           // 主线下一环 id
    std::vector<QuestObjective> objectives;
    int rewardSpirit = 0;
    ItemId rewardItem = ItemId::Count;
    int rewardItemCount = 0;
    std::string turnIn;  // 交付点（board / shanxin_spot），仅支线
};

struct QuestState {
    QuestStatus status = QuestStatus::NotStarted;
};

// 全部任务定义（固定顺序：主线 main_s0..main_s8，随后 3 条支线）
const std::vector<QuestDef>& AllQuestDefs();
const QuestDef* FindQuestDef(const std::string& id);
std::string_view QuestStatusName(QuestStatus s);

class QuestSystem {
public:
    struct Event {
        enum Kind { Started, Ready, Completed } kind;
        std::string id;
    };

    QuestSystem() { Reset(); }
    void Reset();

    void StartQuest(const std::string& id);
    // 支线交付：ReadyToTurnIn → Completed（奖励由 WorldScene 根据 Completed 事件发放）
    bool CompleteQuest(const std::string& id);

    void NotifyTalk(const std::string& target);
    void NotifyKill(const std::string& target);
    void NotifyPack(const std::string& packId);
    void NotifyArea(const std::string& area);

    // 每帧调用：按当前等级与背包重算目标进度，处理自动完成与支线可交付
    void Update(const Inventory& inv, int level);

    QuestStatus Status(const std::string& id) const;
    bool IsActiveOrReady(const std::string& id) const;

    // 任务目标进度（0..amount）
    int ObjectiveProgress(const QuestDef& def, const QuestObjective& obj, const Inventory& inv, int level) const;
    // 单行进度文本，如「升到 8 级（Lv5 / Lv8）」「讨伐红名玩家：赤练、鬼针（1 / 2）」
    std::string ProgressLine(const QuestDef& def, const Inventory& inv, int level) const;
    // 当前进行中的主线任务定义；全部完成返回 nullptr
    const QuestDef* CurrentMain() const;

    std::vector<Event> TakeEvents();
    int side_completed() const;
    int side_in_progress() const;
    int packs_cleared() const { return packs_cleared_; }

    // 存档 / 死亡继承
    const std::vector<QuestState>& states() const { return states_; }
    const std::map<std::string, int>& talks() const { return talks_; }
    const std::map<std::string, int>& kills() const { return kills_; }
    const std::map<std::string, int>& areas() const { return areas_; }
    void RestoreStates(const std::vector<QuestState>& states, const std::map<std::string, int>& talks,
                       const std::map<std::string, int>& kills, const std::map<std::string, int>& areas,
                       int packsCleared);

private:
    int IndexOf(const std::string& id) const;

    std::vector<QuestState> states_;
    std::map<std::string, int> talks_;
    std::map<std::string, int> kills_;
    std::map<std::string, int> areas_;
    int packs_cleared_ = 0;
    std::vector<Event> events_;
};

std::span<const std::string_view> QuestUiTexts();

}  // namespace zszm