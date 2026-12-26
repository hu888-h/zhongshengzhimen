#include "system/Story.h"

namespace zszm::story {

namespace {
DialogueLine L(const char* speaker, const char* text, int tone) {
    return DialogueLine{speaker, text, tone};
}
}  // namespace

DialogueScript MakeShanxinIntro() {
    DialogueScript s;
    s.title = "序章 · 众生之门";
    s.lines = {
        L("系统", "「众生之门」——所有有意识的生物，在这里都由玩家扮演。", dialogue_tone::kSystem),
        L("山新", "这就是《众生之门》？全都是真人玩家……那我们可别随便死啊！", dialogue_tone::kShanxin),
        L("小白", "小黑，我们一起走！", dialogue_tone::kXiaobai),
        L("阿根", "死亡会归零：装备和丹药都会清空，只有关键信物和任务进度能留下。", dialogue_tone::kAgen),
        L("山新", "执行者考核的第三项：升到 8 级，讨伐红名赤练和鬼针，通关古遗迹的门槛试炼，再集齐三件信物。",
          dialogue_tone::kShanxin),
        L("山新", "这枚「等级之眼」你先拿着。走，先去灵森林！", dialogue_tone::kShanxin),
    };
    return s;
}

DialogueScript MakeXiaobaiShort() {
    DialogueScript s;
    s.title = "序章 · 众生之门";
    s.lines = {L("小白", "小黑，山新在广场那边等你呢，快过去吧。", dialogue_tone::kXiaobai)};
    return s;
}

DialogueScript MakeAgenShort() {
    DialogueScript s;
    s.title = "序章 · 众生之门";
    s.lines = {L("阿根", "人都到齐了，先听山新把任务说完。", dialogue_tone::kAgen)};
    return s;
}

DialogueScript MakeMayor() {
    DialogueScript s;
    s.title = "云栖镇长";
    s.lines = {
        L("云栖镇长", "欢迎来到云栖镇，这里是安全区，没有人会在镇上动手。", dialogue_tone::kNpc),
        L("云栖镇长", "往东是灵森林，往北是狼原；穿过狼原就是古遗迹，遗迹北面是裂隙台地。", dialogue_tone::kNpc),
        L("云栖镇长", "出门前记得激活传送阵，再到存档点把状态记下来。", dialogue_tone::kNpc),
    };
    return s;
}

DialogueScript MakeGuard(int which) {
    DialogueScript s;
    if (which == 0) {
        s.title = "守卫 · 阿青";
        s.lines = {L("守卫·阿青", "镇子里不准动手。顶着红名回来的人，可别怪我们不客气。", dialogue_tone::kNpc)};
    } else {
        s.title = "守卫 · 阿石";
        s.lines = {L("守卫·阿石", "灵森林里的野兔和林鹿会逃跑，追得上就打，追不上就别追。", dialogue_tone::kNpc)};
    }
    return s;
}

DialogueScript MakeWolfAlert() {
    DialogueScript s;
    s.title = "狼原 · 狼群";
    s.lines = {
        L("山新", "等等！十米之内，狼群共享一条血条！不一口气清空血池，一只狼都杀不死！", dialogue_tone::kShanxin),
        L("阿根", "那就把狼拉到十米外逐个击破，或者全力集火同一个狼群。", dialogue_tone::kAgen),
        L("小白", "血池清零，整群狼会一起倒下！", dialogue_tone::kXiaobai),
    };
    return s;
}

DialogueScript MakeChilianTaunt() {
    DialogueScript s;
    s.lines = {L("赤练", "又一个来送经验的？红名就在这里，有本事来拿！", dialogue_tone::kRed)};
    return s;
}

DialogueScript MakeGuizhenTaunt() {
    DialogueScript s;
    s.lines = {L("鬼针", "别跟猎物废话，先把他身上的丹药爆出来。", dialogue_tone::kRed)};
    return s;
}

DialogueScript MakeTrialStart() {
    DialogueScript s;
    s.title = "古遗迹 · 门槛试炼";
    s.lines = {
        L("系统", "门槛钥匙嵌入石门，古老的试炼场亮起微光。", dialogue_tone::kSystem),
        L("系统", "试炼共四波：三波守卫与学徒，最后是遗迹守卫。做好准备！", dialogue_tone::kSystem),
    };
    return s;
}

DialogueScript MakeDeer() {
    DialogueScript s;
    s.title = "走失的灵鹿";
    s.lines = {
        L("系统", "一只走失的灵鹿警惕地望着你。你轻声安抚，它慢慢跟了上来。", dialogue_tone::kSystem),
        L("小白", "它好像愿意跟我们走了，我们把它送到南出口吧。", dialogue_tone::kXiaobai),
    };
    return s;
}

DialogueScript MakeDeerExit() {
    DialogueScript s;
    s.title = "灵森林 · 南出口";
    s.lines = {
        L("系统", "灵鹿在林间回头望了一眼，转身消失在树影里。", dialogue_tone::kSystem),
        L("系统", "回云栖镇告示牌交付委托，可以领取报酬。", dialogue_tone::kSystem),
    };
    return s;
}

DialogueScript MakeBadgeOffer() {
    DialogueScript s;
    s.title = "山新的徽章";
    s.lines = {
        L("山新", "糟了！我的徽章掉在狼原了，就在高台窄道附近。", dialogue_tone::kShanxin),
        L("山新", "小黑，你帮我找找嘛，找到了我还你一件好东西！", dialogue_tone::kShanxin),
    };
    return s;
}

DialogueScript MakeBadgeReturn() {
    DialogueScript s;
    s.title = "山新的徽章";
    s.lines = {
        L("山新", "找到啦！谢谢你小黑！", dialogue_tone::kShanxin),
        L("山新", "这双「轻羽靴」送给你，跑起来可轻快了。", dialogue_tone::kShanxin),
    };
    return s;
}

DialogueScript MakeAltarMissing(const std::string& missing) {
    DialogueScript s;
    s.title = "妖王祭坛";
    s.lines = {L("系统", ("妖王祭坛没有反应……还需要：" + missing).c_str(), dialogue_tone::kSystem)};
    return s;
}

DialogueScript MakeAltarIdle() {
    DialogueScript s;
    s.title = "妖王祭坛";
    s.lines = {L("系统", "妖王祭坛已经沉寂，三件信物安静地嵌在凹槽里。", dialogue_tone::kSystem)};
    return s;
}

DialogueScript MakeAltarSubmit() {
    DialogueScript s;
    s.title = "妖王祭坛";
    s.lines = {
        L("系统", "三件信物嵌入祭坛的凹槽，妖王祭坛缓缓亮起。", dialogue_tone::kSystem),
        L("钧天", "四个新手，也想拿妖王令？", dialogue_tone::kBoss),
        L("赤霄", "围住他们，一个都别放走！", dialogue_tone::kRed),
    };
    return s;
}

DialogueScript MakeAmbushDown() {
    DialogueScript s;
    s.title = "裂隙台地 · 围剿";
    s.lines = {
        L("小白", "小黑……快走……！", dialogue_tone::kXiaobai),
        L("系统", "赤霄、墨白、青岚同时出手，小白、阿根、山新相继倒下。", dialogue_tone::kSystem),
        L("小黑", "……！", dialogue_tone::kXiaohei),
        L("小黑", "领域，全开。", dialogue_tone::kXiaohei),
    };
    return s;
}

DialogueScript MakeBossStart() {
    DialogueScript s;
    s.title = "裂隙台地 · 妖王祭坛";
    s.lines = {L("钧天", "有点意思。那就让我亲自来试试你。", dialogue_tone::kBoss)};
    return s;
}

DialogueScript MakeRest() {
    DialogueScript s;
    s.title = "存档点";
    s.lines = {L("系统", "在存档点休整片刻——生命与灵力已恢复，进度已记录。", dialogue_tone::kSystem)};
    return s;
}

DialogueScript MakePortalTitle() {
    DialogueScript s;
    s.title = "传送阵";
    s.lines = {L("系统", "传送阵已激活，请选择目的地。", dialogue_tone::kSystem)};
    return s;
}

namespace {
// 全部静态文本（确保启动时字形完整；对话场景 OnEnter 也会再兜底一次）
constexpr std::string_view kUiTexts[] = {
    "序章 · 众生之门", "系统", "山新", "小白", "阿根", "小黑", "钧天", "赤霄", "赤练", "鬼针", "云栖镇长",
    "守卫·阿青", "守卫·阿石",
    "「众生之门」——所有有意识的生物，在这里都由玩家扮演。",
    "这就是《众生之门》？全都是真人玩家……那我们可别随便死啊！",
    "小黑，我们一起走！",
    "死亡会归零：装备和丹药都会清空，只有关键信物和任务进度能留下。",
    "执行者考核的第三项：升到 8 级，讨伐红名赤练和鬼针，通关古遗迹的门槛试炼，再集齐三件信物。",
    "这枚「等级之眼」你先拿着。走，先去灵森林！",
    "小黑，山新在广场那边等你呢，快过去吧。",
    "人都到齐了，先听山新把任务说完。",
    "欢迎来到云栖镇，这里是安全区，没有人会在镇上动手。",
    "往东是灵森林，往北是狼原；穿过狼原就是古遗迹，遗迹北面是裂隙台地。",
    "出门前记得激活传送阵，再到存档点把状态记下来。",
    "镇子里不准动手。顶着红名回来的人，可别怪我们不客气。",
    "灵森林里的野兔和林鹿会逃跑，追得上就打，追不上就别追。",
    "狼原 · 狼群", "等等！十米之内，狼群共享一条血条！不一口气清空血池，一只狼都杀不死！",
    "那就把狼拉到十米外逐个击破，或者全力集火同一个狼群。", "血池清零，整群狼会一起倒下！",
    "又一个来送经验的？红名就在这里，有本事来拿！", "别跟猎物废话，先把他身上的丹药爆出来。",
    "古遗迹 · 门槛试炼", "门槛钥匙嵌入石门，古老的试炼场亮起微光。",
    "试炼共四波：三波守卫与学徒，最后是遗迹守卫。做好准备！",
    "走失的灵鹿", "一只走失的灵鹿警惕地望着你。你轻声安抚，它慢慢跟了上来。",
    "它好像愿意跟我们走了，我们把它送到南出口吧。", "灵森林 · 南出口",
    "灵鹿在林间回头望了一眼，转身消失在树影里。", "回云栖镇告示牌交付委托，可以领取报酬。",
    "山新的徽章", "糟了！我的徽章掉在狼原了，就在高台窄道附近。", "小黑，你帮我找找嘛，找到了我还你一件好东西！",
    "找到啦！谢谢你小黑！", "这双「轻羽靴」送给你，跑起来可轻快了。",
    "妖王祭坛", "妖王祭坛没有反应……还需要：", "妖王祭坛已经沉寂，三件信物安静地嵌在凹槽里。",
    "三件信物嵌入祭坛的凹槽，妖王祭坛缓缓亮起。", "四个新手，也想拿妖王令？", "围住他们，一个都别放走！",
    "裂隙台地 · 围剿", "小黑……快走……！", "赤霄、墨白、青岚同时出手，小白、阿根、山新相继倒下。", "……！",
    "领域，全开。", "有点意思。那就让我亲自来试试你。", "存档点",
    "在存档点休整片刻——生命与灵力已恢复，进度已记录。", "传送阵", "传送阵已激活，请选择目的地。",
    "、", "还需要：等级之眼", "还需要：门槛钥匙", "还需要：妖王令",
};
}  // namespace

std::span<const std::string_view> StoryUiTexts() { return kUiTexts; }

}  // namespace zszm::story