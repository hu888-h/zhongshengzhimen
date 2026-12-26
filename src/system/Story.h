#pragma once

#include <span>
#include <string>
#include <string_view>

#include "scene/DialogueScene.h"

namespace zszm::story {

// 主线序章：与山新对话（S0，结束后发放等级之眼并组队）
DialogueScript MakeShanxinIntro();
DialogueScript MakeXiaobaiShort();
DialogueScript MakeAgenShort();
DialogueScript MakeMayor();
DialogueScript MakeGuard(int which);

// 狼原提示 / 红名嘲讽
DialogueScript MakeWolfAlert();
DialogueScript MakeChilianTaunt();
DialogueScript MakeGuizhenTaunt();

// 门槛试炼
DialogueScript MakeTrialStart();

// 支线：走失的灵鹿 / 山新的徽章
DialogueScript MakeDeer();
DialogueScript MakeDeerExit();
DialogueScript MakeBadgeOffer();
DialogueScript MakeBadgeReturn();

// 妖王祭坛与终局
DialogueScript MakeAltarMissing(const std::string& missing);
DialogueScript MakeAltarIdle();
DialogueScript MakeAltarSubmit();
DialogueScript MakeAmbushDown();
DialogueScript MakeBossStart();

// 存档点 / 传送阵
DialogueScript MakeRest();
DialogueScript MakePortalTitle();

// 全部静态剧情文本（启动时扫描字形）
std::span<const std::string_view> StoryUiTexts();

}  // namespace zszm::story