#pragma once

#include <cstddef>
#include <memory>
#include <span>
#include <string>
#include <string_view>
#include <unordered_map>
#include <vector>

#include <nlohmann/json.hpp>

#include "raylib.h"

namespace zszm {

// 统一资源管理：字体、贴图、音效、数据表（JSON）的加载与缓存
class Assets {
public:
    static Assets& Instance();

    // 加载字体；其余资源按需加载并缓存（重复加载同一 id 直接返回缓存）
    bool Init(std::span<const std::string_view> uiTexts,
              std::span<const std::string_view> titleTexts);
    void Shutdown();
    bool IsReady() const { return ready_; }

    // ---- 贴图 ----
    Texture2D AdoptTexture(const std::string& id, Texture2D texture);          // 接管所有权
    Texture2D LoadTexture(const std::string& id, const std::string& relPath);  // 读取 assets/<relPath>
    Texture2D FindTexture(std::string_view id) const;                          // 未找到返回空 Texture2D{}

    // ---- 数据表 ----
    const nlohmann::json* LoadJson(const std::string& id, const std::string& relPath);
    const nlohmann::json* FindJson(std::string_view id) const;

    // ---- 音效（M6 填充素材；音频设备在首次加载音效时才初始化） ----
    Sound AdoptSound(const std::string& id, Sound sound);
    Sound LoadSound(const std::string& id, const std::string& relPath);
    Sound FindSound(std::string_view id) const;
    // 播放已加载音效（未加载 / 音频设备不可用时静默跳过）
    void PlaySfx(std::string_view id, float volume = 1.0f);

    // ---- M8：BGM（流式 Music，支持 OGG；从内存缓冲解码，避免中文路径 fopen 问题）+ 音量主控 ----
    // 切歌：同一 id 正在播放则忽略；relPath 如 "bgm/town.ogg"；音频不可用时静默跳过
    void PlayBgm(const std::string& id, const std::string& relPath);
    void StopBgm();
    void UpdateBgm();  // 每帧调用：推进音频流（Music::looping 负责无缝循环）
    void SetSfxMaster(float v) { sfxMaster_ = v; }
    void SetBgmMaster(float v);
    float sfx_master() const { return sfxMaster_; }
    float bgm_master() const { return bgmMaster_; }
    const std::string& bgm_id() const { return bgmId_; }
    bool bgm_playing() const;
    bool audio_ready() const { return audio_ready_; }

    std::size_t texture_count() const { return textures_.size(); }
    std::size_t json_count() const { return jsons_.size(); }
    std::size_t sound_count() const { return sounds_.size(); }

private:
    Assets() = default;
    Assets(const Assets&) = delete;
    Assets& operator=(const Assets&) = delete;

    std::unordered_map<std::string, Texture2D> textures_;
    std::unordered_map<std::string, std::unique_ptr<nlohmann::json>> jsons_;
    std::unordered_map<std::string, Sound> sounds_;
    Music bgmMusic_{};
    std::vector<unsigned char> bgmBytes_;  // LoadMusicStreamFromMemory 需要缓冲在播放期间保持有效
    bool bgmLoaded_ = false;
    std::string bgmId_;
    float sfxMaster_ = 1.0f;
    float bgmMaster_ = 0.6f;
    bool audio_ready_ = false;
    bool audio_failed_ = false;
    bool ready_ = false;
};

}  // namespace zszm