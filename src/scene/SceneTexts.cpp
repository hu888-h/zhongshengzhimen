#include "scene/SceneTexts.h"

#include <cstddef>
#include <vector>

#include "scene/DeathScene.h"
#include "scene/DialogueScene.h"
#include "scene/EndingScene.h"
#include "scene/LoadScene.h"
#include "scene/PauseScene.h"
#include "scene/SettingsScene.h"
#include "scene/TitleScene.h"
#include "scene/WorldScene.h"
#include "system/Inventory.h"
#include "system/Quest.h"
#include "system/Story.h"

namespace zszm {

namespace {

template <std::size_t N>
void Append(std::vector<std::string_view>& dst, const std::string_view (&arr)[N]) {
    dst.insert(dst.end(), arr, arr + N);
}

void AppendSpan(std::vector<std::string_view>& dst, std::span<const std::string_view> src) {
    dst.insert(dst.end(), src.begin(), src.end());
}

// 对话覆盖层中直接绘制、但不在脚本内容里的固定文本（M5-4）
constexpr std::string_view kDialogueStaticTexts[] = {
    "请选择",
    "W/S 选择 · Enter 确认",
    "系统",
    "Enter 继续",
    "Enter 结束",
    "W/S 选择",
    "Enter 确认",
};

}  // namespace

std::span<const std::string_view> AllUiTexts() {
    static const std::vector<std::string_view> texts = [] {
        std::vector<std::string_view> v;
        Append(v, title_text::kUiTexts);
        Append(v, world_text::kUiTexts);
        Append(v, pause_text::kUiTexts);
        Append(v, death_text::kUiTexts);
        Append(v, ending_text::kUiTexts);
        // M6：设置 / 读档菜单 / 键位名 / 小地图 / 新手引导 / 存档反馈
        Append(v, settings_text::kUiTexts);
        Append(v, load_text::kUiTexts);
        // M5：道具 / 任务 / 剧情脚本 / 对话固定文本
        AppendSpan(v, ItemUiTexts());
        AppendSpan(v, QuestUiTexts());
        AppendSpan(v, story::StoryUiTexts());
        Append(v, kDialogueStaticTexts);
        return v;
    }();
    return texts;
}

std::span<const std::string_view> TitleTexts() {
    return title_text::kTitleTexts;
}

}  // namespace zszm