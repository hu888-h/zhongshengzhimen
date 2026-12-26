#pragma once

#include <memory>
#include <string>
#include <vector>

#include "app/Scene.h"
#include "app/SceneStack.h"
#include "core/Input.h"
#include "raylib.h"

namespace zszm {

struct LaunchOptions {
    bool smokeTest = false;            // 冒烟测试：固定步长渲染若干帧后退出
    int smokeFrames = 120;
    std::string screenshotPath;        // 冒烟测试截图路径（空则不截图）
    std::string startScene = "title";  // 起始场景："title" / "world" / "ending"
    std::string startMap = "";         // 起始地图（M5）：空 = town 新游戏；m1_test_field = 旧测试场
    std::string startSpawn = "";       // 起始出生点 id（M5 冒烟测试用；空 = 默认 start）
    std::string startRace = "demon";   // 起始种族（M3）："demon" 妖族（默认）/"human" 人族/"beast" 兽族
    std::string script;                // 冒烟测试输入脚本："帧:动作:down|up|press;..."
    bool combatLog = false;            // 输出 [combat] 战斗事件日志（冒烟验证用）
    // ---- M6 ----
    int loadSlot = -1;                 // --load N：直接读取槽位 N（1..3）进入世界
    int newSlot = -1;                  // --new-slot N：新游戏绑定到槽位 N（1..3）
    std::vector<std::string> rebinds;  // --rebind Action=Key（可多次）：启动时重绑定并写盘
};

// 应用外壳：初始化窗口 / 资源 / 输入，主循环，场景栈
class Game {
public:
    explicit Game(LaunchOptions options);
    int Run();

    // 场景栈操作（帧末生效）
    void PushScene(std::unique_ptr<Scene> scene);
    void PopScene();
    void ReplaceScene(std::unique_ptr<Scene> scene);
    void ResetScene(std::unique_ptr<Scene> scene);
    void RequestQuit() { quitRequested_ = true; }

    float elapsed() const { return elapsed_; }
    float fps() const { return fps_; }
    const LaunchOptions& options() const { return options_; }

private:
    void Tick(float dt);
    void ApplyScriptEvents();
    void Shutdown();

    LaunchOptions options_;
    SceneStack scenes_;
    RenderTexture2D target_{};  // M6：固定 1280×720 渲染目标（窗口缩放 / 全屏时等比 letterbox）
    std::vector<InputScriptEvent> scriptEvents_;
    int scriptFrame_ = 0;
    bool quitRequested_ = false;
    float elapsed_ = 0.0f;
    float fps_ = 60.0f;
};

}  // namespace zszm