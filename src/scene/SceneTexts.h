#pragma once

#include <span>
#include <string_view>

namespace zszm {

// 全部场景的界面文本汇总（供 Assets::Init 扫描字体码点）
std::span<const std::string_view> AllUiTexts();
std::span<const std::string_view> TitleTexts();

}  // namespace zszm