#include "core/Assets.h"

#include <algorithm>
#include <cstdio>
#include <cstring>
#include <exception>
#include <utility>
#include <vector>

#include "core/Fonts.h"
#include "core/Paths.h"

namespace zszm {

Assets& Assets::Instance() {
    static Assets instance;
    return instance;
}

bool Assets::Init(std::span<const std::string_view> uiTexts,
                  std::span<const std::string_view> titleTexts) {
    if (ready_) return true;
    ready_ = Fonts::Instance().Load(uiTexts, titleTexts);
    return ready_;
}

void Assets::Shutdown() {
    for (auto& [id, sound] : sounds_) {
        (void)id;
        if (sound.frameCount > 0) UnloadSound(sound);
    }
    sounds_.clear();
    if (audio_ready_) {
        CloseAudioDevice();
        audio_ready_ = false;
    }
    for (auto& [id, tex] : textures_) {
        (void)id;
        if (tex.id != 0) UnloadTexture(tex);
    }
    textures_.clear();
    jsons_.clear();
    Fonts::Instance().Unload();
    ready_ = false;
}

Texture2D Assets::AdoptTexture(const std::string& id, Texture2D texture) {
    auto it = textures_.find(id);
    if (it != textures_.end()) {
        if (it->second.id != 0 && it->second.id != texture.id) UnloadTexture(it->second);
        it->second = texture;
        return it->second;
    }
    textures_.emplace(id, texture);
    return texture;
}

Texture2D Assets::LoadTexture(const std::string& id, const std::string& relPath) {
    if (auto it = textures_.find(id); it != textures_.end()) return it->second;

    std::vector<unsigned char> bytes;
    if (!ReadFileBytes(ResolveAsset(relPath), bytes)) {
        std::fprintf(stderr, "[assets] cannot read texture %s\n", relPath.c_str());
        return Texture2D{};
    }
    const char* ext = std::strrchr(relPath.c_str(), '.');
    Image image = LoadImageFromMemory(ext != nullptr ? ext : ".png", bytes.data(),
                                      static_cast<int>(bytes.size()));
    if (image.data == nullptr) {
        std::fprintf(stderr, "[assets] cannot decode texture %s\n", relPath.c_str());
        return Texture2D{};
    }
    Texture2D texture = LoadTextureFromImage(image);
    UnloadImage(image);
    if (texture.id == 0) return Texture2D{};
    textures_.emplace(id, texture);
    return texture;
}

Texture2D Assets::FindTexture(std::string_view id) const {
    auto it = textures_.find(std::string(id));
    return it != textures_.end() ? it->second : Texture2D{};
}

const nlohmann::json* Assets::LoadJson(const std::string& id, const std::string& relPath) {
    if (auto it = jsons_.find(id); it != jsons_.end()) return it->second.get();

    std::vector<unsigned char> bytes;
    if (!ReadFileBytes(ResolveAsset(relPath), bytes)) {
        std::fprintf(stderr, "[assets] cannot read json %s\n", relPath.c_str());
        return nullptr;
    }
    auto doc = std::make_unique<nlohmann::json>();
    try {
        *doc = nlohmann::json::parse(bytes.begin(), bytes.end());
    } catch (const std::exception& e) {
        std::fprintf(stderr, "[assets] bad json %s: %s\n", relPath.c_str(), e.what());
        return nullptr;
    }
    const nlohmann::json* raw = doc.get();
    jsons_.emplace(id, std::move(doc));
    return raw;
}

const nlohmann::json* Assets::FindJson(std::string_view id) const {
    auto it = jsons_.find(std::string(id));
    return it != jsons_.end() ? it->second.get() : nullptr;
}

Sound Assets::AdoptSound(const std::string& id, Sound sound) {
    auto it = sounds_.find(id);
    if (it != sounds_.end()) {
        if (it->second.frameCount > 0 && it->second.stream.buffer != sound.stream.buffer) {
            UnloadSound(it->second);
        }
        it->second = sound;
        return it->second;
    }
    sounds_.emplace(id, sound);
    return sound;
}

Sound Assets::LoadSound(const std::string& id, const std::string& relPath) {
    if (auto it = sounds_.find(id); it != sounds_.end()) return it->second;
    if (!audio_ready_) {
        if (audio_failed_) return Sound{};
        InitAudioDevice();
        audio_ready_ = IsAudioDeviceReady();
        if (!audio_ready_) {
            audio_failed_ = true;
            std::fprintf(stderr, "[assets] audio device unavailable, sound %s skipped\n",
                         relPath.c_str());
            return Sound{};
        }
    }
    std::vector<unsigned char> bytes;
    if (!ReadFileBytes(ResolveAsset(relPath), bytes)) {
        std::fprintf(stderr, "[assets] cannot read sound %s\n", relPath.c_str());
        return Sound{};
    }
    const char* ext = std::strrchr(relPath.c_str(), '.');
    Wave wave = LoadWaveFromMemory(ext != nullptr ? ext : ".wav", bytes.data(),
                                   static_cast<int>(bytes.size()));
    if (wave.data == nullptr) return Sound{};
    Sound sound = LoadSoundFromWave(wave);
    UnloadWave(wave);
    if (sound.frameCount == 0) return Sound{};
    sounds_.emplace(id, sound);
    return sound;
}

Sound Assets::FindSound(std::string_view id) const {
    auto it = sounds_.find(std::string(id));
    return it != sounds_.end() ? it->second : Sound{};
}

void Assets::PlaySfx(std::string_view id, float volume) {
    auto it = sounds_.find(std::string(id));
    if (it == sounds_.end()) return;
    Sound& sound = it->second;
    if (sound.frameCount == 0 || sound.stream.buffer == nullptr) return;
    if (!IsAudioDeviceReady()) return;
    SetSoundVolume(sound, std::clamp(volume * sfxMaster_, 0.0f, 1.0f));
    PlaySound(sound);
}

// ---------------------------------------------------------------------------
// M6：BGM（WAV 读入内存后作为 Sound 播放；播完在 UpdateBgm 里重播实现循环）
// ---------------------------------------------------------------------------

void Assets::PlayBgm(const std::string& id, const std::string& relPath) {
    if (bgmId_ == id && bgm_playing()) return;  // 同一曲目继续播，不重头开始
    if (!bgmId_.empty()) StopBgm();
    bgmId_ = id;
    Sound sound = LoadSound("bgm." + id, relPath);
    if (sound.frameCount == 0) {
        bgmId_.clear();
        return;
    }
    if (!IsAudioDeviceReady()) return;
    SetSoundVolume(sound, std::clamp(bgmMaster_, 0.0f, 1.0f));
    PlaySound(sound);
    std::printf("[bgm] play %s\n", id.c_str());
}

void Assets::StopBgm() {
    if (!bgmId_.empty()) {
        if (sound_count() > 0) {
            auto it = sounds_.find("bgm." + bgmId_);
            if (it != sounds_.end() && it->second.frameCount > 0 && IsAudioDeviceReady()) StopSound(it->second);
        }
        bgmId_.clear();
    }
}

void Assets::UpdateBgm() {
    if (bgmId_.empty() || !IsAudioDeviceReady()) return;
    auto it = sounds_.find("bgm." + bgmId_);
    if (it == sounds_.end() || it->second.frameCount == 0) return;
    if (!IsSoundPlaying(it->second)) {
        SetSoundVolume(it->second, std::clamp(bgmMaster_, 0.0f, 1.0f));
        PlaySound(it->second);
    }
}

void Assets::SetBgmMaster(float v) {
    bgmMaster_ = std::clamp(v, 0.0f, 1.0f);
    if (bgmId_.empty() || !IsAudioDeviceReady()) return;
    auto it = sounds_.find("bgm." + bgmId_);
    if (it != sounds_.end() && it->second.frameCount > 0) SetSoundVolume(it->second, bgmMaster_);
}

bool Assets::bgm_playing() const {
    if (bgmId_.empty() || !IsAudioDeviceReady()) return false;
    auto it = sounds_.find("bgm." + bgmId_);
    if (it == sounds_.end() || it->second.frameCount == 0) return false;
    return IsSoundPlaying(it->second);
}

}  // namespace zszm