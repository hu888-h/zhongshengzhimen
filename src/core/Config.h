#pragma once

namespace zszm {

// ---- 窗口与版本 ----
inline constexpr int kScreenWidth = 1280;
inline constexpr int kScreenHeight = 720;
inline constexpr int kTargetFps = 60;

inline constexpr const char* kGameName = "众生之门";
inline constexpr const char* kWindowTitle = "众生之门 · 罗小黑同人游戏";
inline constexpr const char* kVersion = "0.9.0";
inline constexpr const char* kStageTag = "M8 优化与扩展";

// M6：3 个存档槽位（slot1.json .. slot3.json）
inline constexpr int kSaveSlots = 3;

}  // namespace zszm