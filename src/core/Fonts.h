#pragma once

#include <span>
#include <string_view>
#include <vector>

#include "raylib.h"

namespace zszm {

// 全局字体：标题字体（马善政楷书）+ 界面正文字体（霞鹜文楷）
// 只加载传入文本实际用到的码点，避免大字体图集；支持运行期追加文本（出现新码点时重建字体）。
class Fonts {
public:
    static Fonts& Instance();

    // uiTexts: 正文字体用到的全部文本；titleTexts: 标题字体用到的文本
    bool Load(std::span<const std::string_view> uiTexts,
              std::span<const std::string_view> titleTexts);
    // 追加文本：出现新码点时重建对应字体（供地图、对话等数据驱动文本使用）
    bool EnsureUiTexts(std::span<const std::string_view> texts);
    bool EnsureTitleTexts(std::span<const std::string_view> texts);
    void Unload();

    bool IsReady() const { return ready_; }
    Font title() const { return title_; }
    Font ui() const { return ui_; }

private:
    Fonts() = default;
    Fonts(const Fonts&) = delete;
    Fonts& operator=(const Fonts&) = delete;

    bool RebuildUi();
    bool RebuildTitle();

    std::vector<unsigned char> uiBytes_;
    std::vector<unsigned char> titleBytes_;
    std::vector<int> uiCps_;
    std::vector<int> titleCps_;
    Font title_{};
    Font ui_{};
    bool ready_ = false;
};

// 用指定字体绘制 UTF-8 文本 / 测量宽度（fontSize 为像素字号，spacing 为字符间距）
void DrawTextF(Font font, std::string_view text, float x, float y,
               float fontSize, float spacing, Color color);
float MeasureTextF(Font font, std::string_view text, float fontSize, float spacing);

}  // namespace zszm