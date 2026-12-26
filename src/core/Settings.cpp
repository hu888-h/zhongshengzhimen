#include "core/Settings.h"

#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <exception>
#include <filesystem>
#include <fstream>
#include <vector>

#include <nlohmann/json.hpp>

#include "core/Assets.h"
#include "core/Config.h"
#include "core/Paths.h"

namespace zszm {

namespace fs = std::filesystem;

Settings& Settings::Instance() {
    static Settings instance;
    return instance;
}

namespace {

fs::path SettingsPath() { return GetExeDir() / "settings.json"; }

float Clamp01(float v) { return std::clamp(v, 0.0f, 1.0f); }

}  // namespace

std::string Settings::PathString() const { return SettingsPath().string(); }

bool Settings::Exists() const {
    std::error_code ec;
    return fs::exists(SettingsPath(), ec);
}

void Settings::Load() {
    master_ = 0.8f;
    sfx_ = 0.85f;
    music_ = 0.6f;
    fullscreen_ = false;
    minimap_ = true;
    hasBindings_ = false;

    std::vector<unsigned char> bytes;
    if (!ReadFileBytes(SettingsPath(), bytes)) return;
    try {
        const nlohmann::json doc = nlohmann::json::parse(bytes.begin(), bytes.end());
        if (doc.contains("master")) master_ = Clamp01(doc.value("master", master_));
        if (doc.contains("sfx")) sfx_ = Clamp01(doc.value("sfx", sfx_));
        if (doc.contains("music")) music_ = Clamp01(doc.value("music", music_));
        if (doc.contains("fullscreen")) fullscreen_ = doc.value("fullscreen", fullscreen_);
        if (doc.contains("minimap")) minimap_ = doc.value("minimap", minimap_);
        if (doc.contains("bindings") && doc["bindings"].is_object()) {
            const nlohmann::json& b = doc["bindings"];
            bool any = false;
            for (int i = 0; i < kRebindableCount; ++i) {
                const Action a = kRebindableActions[i];
                const std::string name(InputMap::ActionName(a));
                customBindings_[static_cast<size_t>(i)] = {kKeyNone, kKeyNone};
                if (!b.contains(name) || !b[name].is_array()) continue;
                const nlohmann::json& arr = b[name];
                if (arr.size() > 0 && arr[0].is_number_integer()) customBindings_[static_cast<size_t>(i)][0] = arr[0].get<int>();
                if (arr.size() > 1 && arr[1].is_number_integer()) customBindings_[static_cast<size_t>(i)][1] = arr[1].get<int>();
                any = true;
            }
            hasBindings_ = any;
        }
    } catch (const std::exception& e) {
        std::fprintf(stderr, "[settings] bad settings.json: %s (using defaults)\n", e.what());
        hasBindings_ = false;
    }
}

bool Settings::Save() const {
    nlohmann::json doc;
    doc["version"] = kVersion;
    doc["master"] = master_;
    doc["sfx"] = sfx_;
    doc["music"] = music_;
    doc["fullscreen"] = fullscreen_;
    doc["minimap"] = minimap_;
    nlohmann::json bindings = nlohmann::json::object();
    for (int i = 0; i < kRebindableCount; ++i) {
        const Action a = kRebindableActions[i];
        const std::string name(InputMap::ActionName(a));
        int k0 = kKeyNone;
        int k1 = kKeyNone;
        if (hasBindings_) {
            k0 = customBindings_[static_cast<size_t>(i)][0];
            k1 = customBindings_[static_cast<size_t>(i)][1];
        } else {
            k0 = InputMap::Instance().Key(a, 0);
            k1 = InputMap::Instance().Key(a, 1);
        }
        bindings[name] = nlohmann::json::array({k0, k1});
    }
    doc["bindings"] = std::move(bindings);

    std::error_code ec;
    fs::create_directories(GetExeDir(), ec);
    std::ofstream out(SettingsPath(), std::ios::binary | std::ios::trunc);
    if (!out) {
        std::fprintf(stderr, "[settings] cannot write %s\n", SettingsPath().string().c_str());
        return false;
    }
    const std::string text = doc.dump(2);
    out.write(text.data(), static_cast<std::streamsize>(text.size()));
    return out.good();
}

void Settings::ApplyBindings() const {
    if (!hasBindings_) return;
    InputMap& input = InputMap::Instance();
    for (int i = 0; i < kRebindableCount; ++i) {
        const Action a = kRebindableActions[i];
        input.Bind(a, customBindings_[static_cast<size_t>(i)][0], 0);
        input.Bind(a, customBindings_[static_cast<size_t>(i)][1], 1);
    }
}

void Settings::ApplyAudio() const {
    Assets& assets = Assets::Instance();
    assets.SetSfxMaster(Clamp01(master_ * sfx_));
    assets.SetBgmMaster(Clamp01(master_ * music_));
}

void Settings::ApplyDisplay() const {
    if (!IsWindowReady()) return;
    const bool now = IsWindowFullscreen();
    if (now != fullscreen_) ToggleFullscreen();
}

void Settings::SetMaster(float v) {
    master_ = Clamp01(v);
    ApplyAudio();
    Save();
}

void Settings::SetSfx(float v) {
    sfx_ = Clamp01(v);
    ApplyAudio();
    Save();
}

void Settings::SetMusic(float v) {
    music_ = Clamp01(v);
    ApplyAudio();
    Save();
}

void Settings::SetFullscreen(bool on) {
    fullscreen_ = on;
    if (IsWindowReady()) {
        const bool now = IsWindowFullscreen();
        if (now != fullscreen_) ToggleFullscreen();
    }
    Save();
}

void Settings::SetMinimap(bool on) {
    minimap_ = on;
    Save();
}

void Settings::Rebind(Action action, int key) {
    if (key == kKeyNone) return;
    InputMap& input = InputMap::Instance();
    // 冲突处理：从所有可重绑定动作的两个槽位里移除这个键
    for (int i = 0; i < kRebindableCount; ++i) {
        const Action a = kRebindableActions[i];
        for (int slot = 0; slot < InputMap::kMaxBindings; ++slot) {
            if (input.Key(a, slot) == key) input.Unbind(a, slot);
        }
    }
    input.Bind(action, key, 0);
    // 同步缓存
    for (int i = 0; i < kRebindableCount; ++i) {
        const Action a = kRebindableActions[i];
        customBindings_[static_cast<size_t>(i)] = {input.Key(a, 0), input.Key(a, 1)};
    }
    hasBindings_ = true;
    Save();
}

void Settings::ResetBindings() {
    InputMap::Instance().ResetToDefaults();
    hasBindings_ = false;
    for (auto& b : customBindings_) b = {kKeyNone, kKeyNone};
    Save();
}

}  // namespace zszm