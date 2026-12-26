#include "system/Quest.h"

#include <algorithm>
#include <cstdio>

namespace zszm {

namespace {

std::vector<QuestDef> BuildDefs() {
    std::vector<QuestDef> d;

    auto main_quest = [&d](const char* id, const char* step, bool autoComplete, const char* next,
                           std::vector<QuestObjective> objs) {
        QuestDef q;
        q.id = id;
        q.title = "执行者考核·第三项";
        q.step = step;
        q.isMain = true;
        q.autoComplete = autoComplete;
        q.next = next;
        q.objectives = std::move(objs);
        d.push_back(std::move(q));
    };

    // ---- 主线 S0–S8（DESIGN §6.2） ----
    main_quest("main_s0", "与山新对话", true, "main_s1",
               {{ObjectiveType::TalkTo, "shanxin", 1, "与山新对话"}});
    d.back().rewardItem = ItemId::EyeOfLevel;
    d.back().rewardItemCount = 1;

    main_quest("main_s1", "升到 3 级", true, "main_s2",
               {{ObjectiveType::ReachLevel, "", 3, "升到 3 级"}});
    main_quest("main_s2", "击退狼群（任意一群）", true, "main_s3",
               {{ObjectiveType::KillPack, "", 1, "击退任意一群狼"}});
    main_quest("main_s3", "升到 8 级", true, "main_s4",
               {{ObjectiveType::ReachLevel, "", 8, "升到 8 级"}});
    main_quest("main_s4", "讨伐红名玩家：赤练、鬼针", true, "main_s5",
               {{ObjectiveType::KillTarget, "chilian", 1, "讨伐赤练"},
                {ObjectiveType::KillTarget, "guizhen", 1, "讨伐鬼针"}});
    main_quest("main_s5", "通关古遗迹「门槛试炼」", true, "main_s6",
               {{ObjectiveType::KillTarget, "ruinguard", 1, "通关门槛试炼（击败遗迹守卫）"}});
    main_quest("main_s6", "获得妖王令", true, "main_s7",
               {{ObjectiveType::CollectItem, "demonkingtoken", 1, "获得妖王令"}});
    main_quest("main_s7", "在妖王祭坛提交三件信物", true, "main_s8",
               {{ObjectiveType::CollectItem, "eyeoflevel", 1, "等级之眼"},
                {ObjectiveType::CollectItem, "thresholdkey", 1, "门槛钥匙"},
                {ObjectiveType::CollectItem, "demonkingtoken", 1, "妖王令"},
                {ObjectiveType::ReachArea, "altar_submit", 1, "在妖王祭坛提交"}});
    main_quest("main_s8", "击败钧天", true, "",
               {{ObjectiveType::KillTarget, "juntian", 1, "击败钧天"}});

    // ---- 支线（DESIGN §2.5） ----
    {
        QuestDef q;
        q.id = "side_deer";
        q.title = "走失的灵鹿";
        q.step = "在灵森林找到走失的灵鹿，并护送到南出口";
        q.objectives = {{ObjectiveType::TalkTo, "lost_deer", 1, "找到走失的灵鹿"},
                        {ObjectiveType::ReachArea, "deer_exit", 1, "把灵鹿护送到灵森林南出口"}};
        q.rewardItem = ItemId::RevivePill;
        q.rewardItemCount = 3;
        q.turnIn = "board";
        d.push_back(std::move(q));
    }
    {
        QuestDef q;
        q.id = "side_chilian";
        q.title = "悬赏：赤练";
        q.step = "击败红名玩家「赤练」";
        q.objectives = {{ObjectiveType::KillTarget, "chilian", 1, "击败赤练"}};
        q.rewardSpirit = 300;
        q.turnIn = "board";
        d.push_back(std::move(q));
    }
    {
        QuestDef q;
        q.id = "side_badge";
        q.title = "山新的徽章";
        q.step = "在狼原找回山新的徽章";
        q.objectives = {{ObjectiveType::CollectItem, "shanxinbadge", 1, "在狼原找到山新的徽章"}};
        q.rewardItem = ItemId::FeatherBoots;
        q.rewardItemCount = 1;
        q.turnIn = "shanxin_spot";
        d.push_back(std::move(q));
    }
    return d;
}

constexpr std::string_view kUiTexts[] = {
    "执行者考核·第三项", "与山新对话", "升到 3 级", "击退狼群（任意一群）", "击退任意一群狼", "升到 8 级",
    "讨伐红名玩家：赤练、鬼针", "讨伐赤练", "讨伐鬼针", "通关古遗迹「门槛试炼」", "通关门槛试炼（击败遗迹守卫）",
    "获得妖王令", "在妖王祭坛提交三件信物", "等级之眼", "门槛钥匙", "妖王令", "在妖王祭坛提交",
    "击败钧天", "走失的灵鹿", "在灵森林找到走失的灵鹿，并护送到南出口", "找到走失的灵鹿",
    "把灵鹿护送到灵森林南出口", "悬赏：赤练", "击败红名玩家「赤练」", "击败赤练", "山新的徽章",
    "在狼原找回山新的徽章", "在狼原找到山新的徽章", "（已完成）", "（Lv", " / Lv", " / ", "）",
    "主线", "支线", "可交付", "进行中",
};

}  // namespace

const std::vector<QuestDef>& AllQuestDefs() {
    static const std::vector<QuestDef> defs = BuildDefs();
    return defs;
}

const QuestDef* FindQuestDef(const std::string& id) {
    for (const QuestDef& q : AllQuestDefs()) {
        if (q.id == id) return &q;
    }
    return nullptr;
}

std::string_view QuestStatusName(QuestStatus s) {
    switch (s) {
        case QuestStatus::NotStarted: return "未接取";
        case QuestStatus::InProgress: return "进行中";
        case QuestStatus::ReadyToTurnIn: return "可交付";
        case QuestStatus::Completed: return "已完成";
    }
    return "未知";
}

void QuestSystem::Reset() {
    states_.assign(AllQuestDefs().size(), QuestState{});
    talks_.clear();
    kills_.clear();
    areas_.clear();
    packs_cleared_ = 0;
    events_.clear();
}

int QuestSystem::IndexOf(const std::string& id) const {
    const auto& defs = AllQuestDefs();
    for (size_t i = 0; i < defs.size(); ++i) {
        if (defs[i].id == id) return static_cast<int>(i);
    }
    return -1;
}

void QuestSystem::StartQuest(const std::string& id) {
    const int i = IndexOf(id);
    if (i < 0) return;
    if (states_[i].status != QuestStatus::NotStarted) return;
    states_[i].status = QuestStatus::InProgress;
    events_.push_back({Event::Started, id});
}

bool QuestSystem::CompleteQuest(const std::string& id) {
    const int i = IndexOf(id);
    if (i < 0) return false;
    if (states_[i].status != QuestStatus::ReadyToTurnIn) return false;
    states_[i].status = QuestStatus::Completed;
    events_.push_back({Event::Completed, id});
    return true;
}

void QuestSystem::NotifyTalk(const std::string& target) { talks_[target] += 1; }
void QuestSystem::NotifyKill(const std::string& target) { kills_[target] += 1; }
void QuestSystem::NotifyPack(const std::string& packId) {
    (void)packId;
    packs_cleared_ += 1;
}
void QuestSystem::NotifyArea(const std::string& area) {
    if (areas_[area] == 0) areas_[area] = 1;
}

void QuestSystem::Update(const Inventory& inv, int level) {
    const auto& defs = AllQuestDefs();
    for (size_t i = 0; i < defs.size(); ++i) {
        if (states_[i].status != QuestStatus::InProgress) continue;
        const QuestDef& def = defs[i];
        bool all = !def.objectives.empty();
        for (const QuestObjective& o : def.objectives) {
            if (ObjectiveProgress(def, o, inv, level) < o.amount) {
                all = false;
                break;
            }
        }
        if (!all) continue;
        if (def.autoComplete) {
            states_[i].status = QuestStatus::Completed;
            events_.push_back({Event::Completed, def.id});
            if (!def.next.empty()) StartQuest(def.next);
        } else {
            states_[i].status = QuestStatus::ReadyToTurnIn;
            events_.push_back({Event::Ready, def.id});
        }
    }
}

QuestStatus QuestSystem::Status(const std::string& id) const {
    const int i = IndexOf(id);
    if (i < 0) return QuestStatus::NotStarted;
    return states_[i].status;
}

bool QuestSystem::IsActiveOrReady(const std::string& id) const {
    const QuestStatus s = Status(id);
    return s == QuestStatus::InProgress || s == QuestStatus::ReadyToTurnIn;
}

int QuestSystem::ObjectiveProgress(const QuestDef& def, const QuestObjective& obj, const Inventory& inv,
                                   int level) const {
    (void)def;
    int cur = 0;
    switch (obj.type) {
        case ObjectiveType::TalkTo: {
            auto it = talks_.find(obj.target);
            cur = (it != talks_.end() && it->second > 0) ? 1 : 0;
            break;
        }
        case ObjectiveType::ReachLevel:
            cur = std::min(std::max(level, 0), obj.amount);
            break;
        case ObjectiveType::KillTarget: {
            auto it = kills_.find(obj.target);
            cur = it != kills_.end() ? it->second : 0;
            break;
        }
        case ObjectiveType::KillPack:
            cur = packs_cleared_ > 0 ? std::min(packs_cleared_, obj.amount) : 0;
            break;
        case ObjectiveType::CollectItem: {
            ItemId id = ItemId::Count;
            if (ItemIdFromString(obj.target, id)) cur = inv.count(id);
            break;
        }
        case ObjectiveType::ReachArea: {
            auto it = areas_.find(obj.target);
            cur = (it != areas_.end() && it->second > 0) ? 1 : 0;
            break;
        }
    }
    return std::min(cur, obj.amount);
}

std::string QuestSystem::ProgressLine(const QuestDef& def, const Inventory& inv, int level) const {
    if (def.objectives.empty()) return def.step;
    std::string out = def.step;
    if (def.objectives.size() == 1) {
        const QuestObjective& o = def.objectives[0];
        const int cur = ObjectiveProgress(def, o, inv, level);
        if (o.type == ObjectiveType::ReachLevel) {
            char buf[96];
            std::snprintf(buf, sizeof(buf), "（Lv%d / Lv%d）", cur, o.amount);
            out += buf;
        } else if (o.type == ObjectiveType::KillTarget || o.type == ObjectiveType::CollectItem ||
                   o.type == ObjectiveType::KillPack) {
            char buf[96];
            std::snprintf(buf, sizeof(buf), "（%d / %d）", cur, o.amount);
            out += buf;
        } else if (cur >= o.amount) {
            out += "（已完成）";
        }
        return out;
    }

    bool allKill = true, allCollect = true;
    int sumCur = 0, sumMax = 0, doneCount = 0;
    for (const QuestObjective& o : def.objectives) {
        if (o.type != ObjectiveType::KillTarget) allKill = false;
        if (o.type != ObjectiveType::CollectItem) allCollect = false;
        const int cur = ObjectiveProgress(def, o, inv, level);
        sumCur += cur;
        sumMax += o.amount;
        if (cur >= o.amount) doneCount += 1;
    }
    char buf[96];
    if (allKill || allCollect) {
        std::snprintf(buf, sizeof(buf), "（%d / %d）", sumCur, sumMax);
    } else {
        std::snprintf(buf, sizeof(buf), "（%d / %d）", doneCount, static_cast<int>(def.objectives.size()));
    }
    out += buf;
    return out;
}

const QuestDef* QuestSystem::CurrentMain() const {
    const auto& defs = AllQuestDefs();
    for (size_t i = 0; i < defs.size(); ++i) {
        if (!defs[i].isMain) continue;
        if (states_[i].status == QuestStatus::InProgress || states_[i].status == QuestStatus::ReadyToTurnIn) {
            return &defs[i];
        }
    }
    return nullptr;
}

std::vector<QuestSystem::Event> QuestSystem::TakeEvents() {
    std::vector<Event> out = std::move(events_);
    events_.clear();
    return out;
}

int QuestSystem::side_completed() const {
    const auto& defs = AllQuestDefs();
    int n = 0;
    for (size_t i = 0; i < defs.size(); ++i) {
        if (!defs[i].isMain && states_[i].status == QuestStatus::Completed) ++n;
    }
    return n;
}

int QuestSystem::side_in_progress() const {
    const auto& defs = AllQuestDefs();
    int n = 0;
    for (size_t i = 0; i < defs.size(); ++i) {
        if (!defs[i].isMain && (states_[i].status == QuestStatus::InProgress ||
                                states_[i].status == QuestStatus::ReadyToTurnIn)) {
            ++n;
        }
    }
    return n;
}

void QuestSystem::RestoreStates(const std::vector<QuestState>& states, const std::map<std::string, int>& talks,
                                const std::map<std::string, int>& kills, const std::map<std::string, int>& areas,
                                int packsCleared) {
    states_ = states;
    if (states_.size() != AllQuestDefs().size()) states_.assign(AllQuestDefs().size(), QuestState{});
    talks_ = talks;
    kills_ = kills;
    areas_ = areas;
    packs_cleared_ = packsCleared;
    events_.clear();
}

std::span<const std::string_view> QuestUiTexts() { return kUiTexts; }

}  // namespace zszm