#include "core/Fonts.h"

#include <algorithm>
#include <cstdio>
#include <cstring>
#include <iterator>
#include <string>
#include <vector>

#include "core/Paths.h"
#include "core/Utf8.h"

namespace zszm {

namespace {

constexpr const char* kTitleFontFile = "fonts/MaShanZheng-Regular.ttf";
constexpr const char* kUiFontFile = "fonts/LXGWWenKai-Regular.ttf";
constexpr int kTitleBaseSize = 160;
constexpr int kUiBaseSize = 40;
constexpr int kGlyphPadding = 4;

// 常用中文标点与符号
constexpr int kBasePunctuation[] = {
    0x00B7,  // ·
    0x00D7,  // ×
    0x2014,  // —
    0x2018,  // ‘
    0x2019,  // ’
    0x201C,  // “
    0x201D,  // ”
    0x2026,  // …
    0x2192,  // →
    0x3001,  // 、
    0x3002,  // 。
    0x300A,  // 《
    0x300B,  // 》
    0x300C,  // 「
    0x300D,  // 」
    0x3010,  // 【
    0x3011,  // 】
    0xFF01,  // ！
    0xFF08,  // （
    0xFF09,  // ）
    0xFF0C,  // ，
    0xFF1A,  // ：
    0xFF1B,  // ；
    0xFF1F,  // ？
    0xFF5E,  // ～
    0xFFE5,  // ￥
};

std::vector<int> BuildCodepointSet(std::span<const std::string_view> texts, bool withBase) {
    std::vector<int> cps;
    if (withBase) {
        for (int c = 32; c <= 126; ++c) cps.push_back(c);
        for (int c : kBasePunctuation) cps.push_back(c);
    }
    for (std::string_view text : texts) {
        for (int cp : Utf8ToCodepoints(text)) cps.push_back(cp);
    }
    std::sort(cps.begin(), cps.end());
    cps.erase(std::unique(cps.begin(), cps.end()), cps.end());
    return cps;
}

// 把 texts 中的码点并入 cps；出现新码点时返回 true
bool MergeCodepoints(std::vector<int>& cps, std::span<const std::string_view> texts) {
    std::vector<int> incoming;
    for (std::string_view text : texts) {
        for (int cp : Utf8ToCodepoints(text)) incoming.push_back(cp);
    }
    if (incoming.empty()) return false;
    std::sort(incoming.begin(), incoming.end());
    incoming.erase(std::unique(incoming.begin(), incoming.end()), incoming.end());

    std::vector<int> merged;
    merged.reserve(cps.size() + incoming.size());
    std::set_union(cps.begin(), cps.end(), incoming.begin(), incoming.end(), std::back_inserter(merged));
    if (merged.size() == cps.size()) return false;
    cps.swap(merged);
    return true;
}

// 自建字体图集（shelf 打包，放不下就把图集边长翻倍）。
// raylib 5.5 的 GenImageFontAtlas 对少量大字会按面积低估图集高度，
// 放不下的字模被静默丢弃（rec 全 0，绘制时变成一条杂线），因此这里不用它。
Font BuildFontFromMemory(const std::vector<unsigned char>& bytes, int fontSize,
                         std::vector<int>& cps) {
    if (bytes.empty() || cps.empty()) return Font{};
    GlyphInfo* glyphs = LoadFontData(bytes.data(), static_cast<int>(bytes.size()), fontSize,
                                     cps.data(), static_cast<int>(cps.size()), FONT_DEFAULT);
    if (glyphs == nullptr) return Font{};

    const int count = static_cast<int>(cps.size());

    int atlasW = 512;
    int atlasH = 512;
    std::vector<unsigned char> pixels;
    std::vector<Rectangle> recs(static_cast<size_t>(count));

    for (;;) {
        pixels.assign(static_cast<size_t>(atlasW) * static_cast<size_t>(atlasH), 0);
        int cursorX = kGlyphPadding;
        int cursorY = kGlyphPadding;
        int rowH = 0;
        bool allFit = true;

        for (int i = 0; i < count; ++i) {
            const int w = glyphs[i].image.width;
            const int h = glyphs[i].image.height;
            if (w <= 0 || h <= 0 || glyphs[i].image.data == nullptr) {
                recs[static_cast<size_t>(i)] = Rectangle{0, 0, 0, 0};
                continue;
            }
            if (cursorX + w + kGlyphPadding > atlasW) {  // 换行
                cursorX = kGlyphPadding;
                cursorY += rowH + kGlyphPadding;
                rowH = 0;
            }
            if (cursorY + h + kGlyphPadding > atlasH || w + 2 * kGlyphPadding > atlasW) {
                allFit = false;
                break;
            }

            // 复制灰度字模位图
            for (int y = 0; y < h; ++y) {
                const auto* src = static_cast<const unsigned char*>(glyphs[i].image.data) +
                                  static_cast<size_t>(y) * static_cast<size_t>(w);
                unsigned char* dst = pixels.data() +
                                     static_cast<size_t>(cursorY + y) * static_cast<size_t>(atlasW) +
                                     static_cast<size_t>(cursorX);
                std::memcpy(dst, src, static_cast<size_t>(w));
            }
            recs[static_cast<size_t>(i)] = Rectangle{static_cast<float>(cursorX),
                                                     static_cast<float>(cursorY),
                                                     static_cast<float>(w),
                                                     static_cast<float>(h)};
            cursorX += w + kGlyphPadding;
            if (h > rowH) rowH = h;
        }

        if (allFit) break;
        atlasW *= 2;
        atlasH *= 2;
        if (atlasW > 8192) {
            UnloadFontData(glyphs, count);
            return Font{};
        }
    }

    // 灰度 → 灰度+透明（RGB=255，A=覆盖率），与 raylib 字体图集格式一致
    std::vector<unsigned char> grayAlpha(pixels.size() * 2);
    for (size_t i = 0; i < pixels.size(); ++i) {
        grayAlpha[i * 2] = 255;
        grayAlpha[i * 2 + 1] = pixels[i];
    }

    Image atlas{};
    atlas.data = grayAlpha.data();
    atlas.width = atlasW;
    atlas.height = atlasH;
    atlas.mipmaps = 1;
    atlas.format = PIXELFORMAT_UNCOMPRESSED_GRAY_ALPHA;

    Font font{};
    font.baseSize = fontSize;
    font.glyphCount = count;
    font.glyphPadding = kGlyphPadding;
    font.texture = LoadTextureFromImage(atlas);
    font.glyphs = glyphs;
    font.recs = static_cast<Rectangle*>(MemAlloc(static_cast<unsigned int>(recs.size() * sizeof(Rectangle))));
    if (font.recs == nullptr || font.texture.id == 0) {
        if (font.recs != nullptr) MemFree(font.recs);
        if (font.texture.id != 0) UnloadTexture(font.texture);
        UnloadFontData(glyphs, count);
        return Font{};
    }
    std::memcpy(font.recs, recs.data(), recs.size() * sizeof(Rectangle));

    // 与 raylib 的做法保持一致：glyphs[i].image 换成图集切片（UnloadFont 会逐个释放）
    for (int i = 0; i < count; ++i) {
        UnloadImage(glyphs[i].image);
        if (font.recs[i].width > 0.0f && font.recs[i].height > 0.0f) {
            glyphs[i].image = ImageFromImage(atlas, font.recs[i]);
        } else {
            glyphs[i].image = Image{};
        }
    }
    return font;
}

bool LoadFontBytes(const char* relPath, std::vector<unsigned char>& bytes) {
    if (!ReadFileBytes(ResolveAsset(relPath), bytes)) {
        std::fprintf(stderr, "[fonts] cannot read %s\n", relPath);
        bytes.clear();
        return false;
    }
    return true;
}

}  // namespace

Fonts& Fonts::Instance() {
    static Fonts instance;
    return instance;
}

bool Fonts::Load(std::span<const std::string_view> uiTexts,
                 std::span<const std::string_view> titleTexts) {
    if (ready_) return true;

    if (!LoadFontBytes(kUiFontFile, uiBytes_) || !LoadFontBytes(kTitleFontFile, titleBytes_)) {
        Unload();
        return false;
    }
    uiCps_ = BuildCodepointSet(uiTexts, true);
    titleCps_ = BuildCodepointSet(titleTexts, false);

    if (!RebuildUi() || !RebuildTitle()) {
        Unload();
        return false;
    }
    ready_ = true;
    return true;
}

bool Fonts::EnsureUiTexts(std::span<const std::string_view> texts) {
    if (!ready_) return false;
    if (!MergeCodepoints(uiCps_, texts)) return true;
    return RebuildUi();
}

bool Fonts::EnsureTitleTexts(std::span<const std::string_view> texts) {
    if (!ready_) return false;
    if (!MergeCodepoints(titleCps_, texts)) return true;
    return RebuildTitle();
}

bool Fonts::RebuildUi() {
    Font font = BuildFontFromMemory(uiBytes_, kUiBaseSize, uiCps_);
    if (!IsFontValid(font)) return false;
    SetTextureFilter(font.texture, TEXTURE_FILTER_BILINEAR);
    if (IsFontValid(ui_)) UnloadFont(ui_);
    ui_ = font;
    return true;
}

bool Fonts::RebuildTitle() {
    Font font = BuildFontFromMemory(titleBytes_, kTitleBaseSize, titleCps_);
    if (!IsFontValid(font)) return false;
    SetTextureFilter(font.texture, TEXTURE_FILTER_BILINEAR);
    if (IsFontValid(title_)) UnloadFont(title_);
    title_ = font;
    return true;
}

void Fonts::Unload() {
    if (IsFontValid(title_)) UnloadFont(title_);
    if (IsFontValid(ui_)) UnloadFont(ui_);
    title_ = Font{};
    ui_ = Font{};
    titleCps_.clear();
    uiCps_.clear();
    titleBytes_.clear();
    uiBytes_.clear();
    ready_ = false;
}

void DrawTextF(Font font, std::string_view text, float x, float y,
               float fontSize, float spacing, Color color) {
    const std::string s(text);
    DrawTextEx(font, s.c_str(), Vector2{x, y}, fontSize, spacing, color);
}

float MeasureTextF(Font font, std::string_view text, float fontSize, float spacing) {
    const std::string s(text);
    return MeasureTextEx(font, s.c_str(), fontSize, spacing).x;
}

}  // namespace zszm