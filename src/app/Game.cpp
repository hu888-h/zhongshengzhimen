#include "app/Game.h"

#include <algorithm>
#include <cstdio>
#include <utility>
#include <vector>

#include "raylib.h"
#include "rlgl.h"

#include "core/Assets.h"
#include "core/Config.h"
#include "core/Input.h"
#include "core/Settings.h"
#include "scene/EndingScene.h"
#include "scene/LoadScene.h"
#include "scene/SceneTexts.h"
#include "scene/SettingsScene.h"
#include "scene/TitleScene.h"
#include "scene/WorldScene.h"
#include "system/SaveSystem.h"
#include "world/Tileset.h"

namespace zszm {

namespace {

// 冒烟测试截图：按渲染分辨率直接读回像素（raylib 自带的 TakeScreenshot 在高 DPI 缩放下会读错尺寸）
bool SaveScreenImage(const char* screenshotPath) {
    const int w = GetScreenWidth();
    const int h = GetScreenHeight();
    unsigned char* pixels = rlReadScreenPixels(w, h);
    if (pixels == nullptr) return false;
    Image shot{};
    shot.data = pixels;
    shot.width = w;
    shot.height = h;
    shot.mipmaps = 1;
    shot.format = PIXELFORMAT_UNCOMPRESSED_R8G8B8A8;
    const bool ok = ExportImage(shot, screenshotPath);
    UnloadImage(shot);
    return ok;
}

}  // namespace

Game::Game(LaunchOptions options) : options_(std::move(options)) {}

int Game::Run() {
    SetTraceLogLevel(LOG_WARNING);
    // M6：窗口可缩放（内容仍按 1280×720 渲染后等比缩放）
    // M7：冒烟测试不启用垂直同步（固定步长模拟，不再被 60Hz 刷新率拖慢，长时稳定性测试由分钟级降到秒级）
    int flags = FLAG_MSAA_4X_HINT | FLAG_WINDOW_RESIZABLE;
    if (!options_.smokeTest) flags |= FLAG_VSYNC_HINT;
    SetConfigFlags(flags);
    InitWindow(kScreenWidth, kScreenHeight, kWindowTitle);
    if (!IsWindowReady()) {
        std::fprintf(stderr, "[fatal] window creation failed\n");
        return 1;
    }

    SetExitKey(KEY_NULL);  // Esc 由场景自己处理
    SetTargetFPS(options_.smokeTest ? 0 : kTargetFps);

    std::string scriptError;
    if (!ParseInputScript(options_.script, scriptEvents_, &scriptError)) {
        std::fprintf(stderr, "[fatal] bad --script: %s\n", scriptError.c_str());
        CloseWindow();
        return 1;
    }
    // M6：先读 settings.json（键位 / 音量 / 全屏 / 小地图），默认键位之上再应用自定义绑定与命令行重绑定
    Settings& settings = Settings::Instance();
    settings.Load();
    InputMap::Instance().LoadDefaults();
    settings.ApplyBindings();
    for (const std::string& rb : options_.rebinds) {
        const std::size_t eq = rb.find('=');
        if (eq == std::string::npos) continue;
        Action act = Action::Count;
        const std::string an = rb.substr(0, eq);
        const std::string kn = rb.substr(eq + 1);
        const int key = KeyFromName(kn);
        if (InputMap::ActionFromName(an, act) && key != kKeyNone) {
            settings.Rebind(act, key);
            std::printf("[settings] cli-rebind action=%s key=%s code=%d\n", an.c_str(), kn.c_str(), key);
        } else {
            std::fprintf(stderr, "[settings] bad --rebind '%s'\n", rb.c_str());
        }
    }

    Assets& assets = Assets::Instance();
    if (!assets.Init(AllUiTexts(), TitleTexts())) {
        std::fprintf(stderr, "[fatal] assets init failed: check assets/fonts\n");
        CloseWindow();
        return 1;
    }
    assets.AdoptTexture("tileset.placeholder", BuildPlaceholderTileset());
    settings.ApplyAudio();
    if (!options_.smokeTest) settings.ApplyDisplay();
    // M8：手柄检测日志（Xbox 布局默认映射见 Input.cpp；最多 4 个，取第一个已连接手柄生效）
    {
        const int pads = ConnectedGamepads();
        if (pads > 0) {
            std::printf("[input] gamepad=%d name=%s\n", pads, GamepadDisplayName(0).c_str());
        } else {
            std::printf("[input] gamepad=0 (keyboard+mouse)\n");
        }
    }
    // M6：界面音效（确认 / 移动 / 返回）提前加载，标题与菜单场景可直接播放
    for (const char* id : {"heal", "dodge", "teleport"}) {
        assets.LoadSound(std::string("sfx.") + id, std::string("sfx/") + id + ".wav");
    }

    // M6：固定 1280×720 渲染目标
    target_ = LoadRenderTexture(kScreenWidth, kScreenHeight);
    SetTextureFilter(target_.texture, TEXTURE_FILTER_BILINEAR);

    // M6：--load N 直接读档进入世界；--new-slot N 只影响新游戏槽位绑定
    bool loadedFromCli = false;
    if (options_.loadSlot >= 1 && options_.loadSlot <= kSaveSlots) {
        const int slot = options_.loadSlot - 1;
        if (auto data = ReadSlot(slot)) {
            data->persist.fromLoad = true;
            data->persist.activeSlot = slot;
            world_respawn::Store(data->persist);
            options_.startScene = "world";
            loadedFromCli = true;
            std::printf("[load] slot=%d ok=1 source=cli map=%s lv=%d\n", options_.loadSlot,
                        data->persist.mapId.c_str(), data->persist.level);
        } else {
            std::fprintf(stderr, "[load] slot=%d ok=0 source=cli\n", options_.loadSlot);
        }
    }
    if (options_.newSlot >= 1 && options_.newSlot <= kSaveSlots) {
        options_.newSlot -= 1;  // 内部用 0..2
    } else {
        options_.newSlot = -1;
    }

    if (options_.startScene == "world") {
        scenes_.Reset(std::make_unique<WorldScene>());
    } else if (options_.startScene == "ending") {
        scenes_.Reset(std::make_unique<EndingScene>());
    } else if (options_.startScene == "load") {
        scenes_.Reset(std::make_unique<LoadScene>());
    } else if (options_.startScene == "settings") {
        scenes_.Reset(std::make_unique<SettingsScene>());
    } else {
        scenes_.Reset(std::make_unique<TitleScene>());
    }
    (void)loadedFromCli;
    scenes_.ApplyPending(*this);

    if (options_.smokeTest) {
        constexpr float kFixedDt = 1.0f / 60.0f;
        for (int i = 0; i < options_.smokeFrames; ++i) {
            Tick(kFixedDt);
        }
        if (!options_.screenshotPath.empty()) {
            const bool saved = SaveScreenImage(options_.screenshotPath.c_str());
            std::printf("[smoke] screenshot: %s\n", saved ? "saved" : "FAILED");
        }
        scenes_.PrintDiagnostics();
        std::printf("[smoke] frames=%d elapsed=%.2fs\n", options_.smokeFrames, elapsed_);
    } else {
        while (!quitRequested_ && !WindowShouldClose()) {
            Tick(std::min(GetFrameTime(), 0.05f));
        }
    }

    Shutdown();
    return 0;
}

void Game::PushScene(std::unique_ptr<Scene> scene) { scenes_.Push(std::move(scene)); }
void Game::PopScene() { scenes_.Pop(); }
void Game::ReplaceScene(std::unique_ptr<Scene> scene) { scenes_.Replace(std::move(scene)); }
void Game::ResetScene(std::unique_ptr<Scene> scene) { scenes_.Reset(std::move(scene)); }

void Game::ApplyScriptEvents() {
    InputMap& input = InputMap::Instance();
    for (const InputScriptEvent& ev : scriptEvents_) {
        if (ev.frame != scriptFrame_) continue;
        switch (ev.mode) {
            case InputScriptEvent::Mode::Down: input.SimulateHold(ev.action, true); break;
            case InputScriptEvent::Mode::Up: input.SimulateHold(ev.action, false); break;
            case InputScriptEvent::Mode::Press: input.SimulatePulse(ev.action); break;
        }
    }
    ++scriptFrame_;
}

void Game::Tick(float dt) {
    ApplyScriptEvents();
    elapsed_ += dt;
    fps_ = options_.smokeTest ? 1.0f / std::max(dt, 0.0001f) : static_cast<float>(GetFPS());

    scenes_.Update(*this, dt);
    scenes_.ApplyPending(*this);
    InputMap::Instance().EndFrame();
    Assets::Instance().UpdateBgm();  // M6：BGM 播完自动重播（循环）

    // M6：先画到固定 1280×720 渲染目标，再按窗口尺寸等比居中（letterbox）
    BeginTextureMode(target_);
    ClearBackground(BLACK);
    scenes_.Draw(*this);
    EndTextureMode();

    BeginDrawing();
    ClearBackground(BLACK);
    const float winW = static_cast<float>(GetScreenWidth());
    const float winH = static_cast<float>(GetScreenHeight());
    const float scale = std::min(winW / static_cast<float>(kScreenWidth), winH / static_cast<float>(kScreenHeight));
    const float dstW = static_cast<float>(kScreenWidth) * scale;
    const float dstH = static_cast<float>(kScreenHeight) * scale;
    const Rectangle src{0.0f, 0.0f, static_cast<float>(kScreenWidth), -static_cast<float>(kScreenHeight)};
    const Rectangle dst{(winW - dstW) * 0.5f, (winH - dstH) * 0.5f, dstW, dstH};
    DrawTexturePro(target_.texture, src, dst, Vector2{0.0f, 0.0f}, 0.0f, WHITE);
    EndDrawing();
}

void Game::Shutdown() {
    scenes_.Shutdown(*this);
    if (target_.id != 0) UnloadRenderTexture(target_);
    Assets::Instance().Shutdown();
    CloseWindow();
}

}  // namespace zszm