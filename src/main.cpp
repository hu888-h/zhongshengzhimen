#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <utility>

#include "app/Game.h"
#include "core/Paths.h"

namespace {

void PrintUsage() {
    std::printf(
        "众生之门 (zhongshengzhimen)\n"
        "用法: zhongshengzhimen [选项]\n"
        "  --smoke-test         固定步长渲染若干帧后退出（用于自动化验收）\n"
        "  --frames N           冒烟测试帧数（默认 120）\n"
        "  --screenshot PATH    冒烟测试截图保存路径\n"
        "  --start title|world|ending  起始场景（默认 title；ending = 直接看结局画面）\n"
        "  --map ID             起始地图（M5）：town（默认新游戏）/ forest / wolfplain / ruins / rift / m1_test_field（旧测试场）\n"
        "  --spawn ID           起始出生点 id（M5 冒烟测试；空 = 默认 start）\n"
        "  --race demon|human|beast  起始种族（默认 demon 妖族；M3）\n"
        "  --load N             直接读取存档槽位 N（1..3）进入世界（M6）\n"
        "  --new-slot N         新游戏绑定到指定存档槽位 N（1..3；M6）\n"
        "  --rebind Action=Key  重绑定动作主键并写入 settings.json（可多次；如 Attack=K）\n"
        "  --script SCRIPT      冒烟测试输入脚本，格式 \"帧:动作:down|up|press;...\"\n"
        "                       动作: MoveUp MoveDown MoveLeft MoveRight Attack Dodge Teleport Domain TeamCommand Confirm Pause\n"
        "                             QuestPanel Interact UseHeal UseMp DebugMap DebugStory\n"
        "                             DebugOverlay DebugTeleport DebugShake DebugDeath DebugEnding DebugHurt\n"
        "                             DebugXp DebugRace DebugRed DebugAlly 等\n"
        "  --combat-log         输出 [combat] 战斗 / 成长 / 技能 / 队友 / 任务事件日志\n"
        "  --help               显示本帮助\n");
}

}  // namespace

int main(int argc, char** argv) {
    zszm::EnableUtf8Console();

    zszm::LaunchOptions options;
    for (int i = 1; i < argc; ++i) {
        const char* arg = argv[i];
        if (std::strcmp(arg, "--smoke-test") == 0) {
            options.smokeTest = true;
        } else if (std::strcmp(arg, "--screenshot") == 0 && i + 1 < argc) {
            options.screenshotPath = argv[++i];
        } else if (std::strcmp(arg, "--frames") == 0 && i + 1 < argc) {
            options.smokeFrames = std::atoi(argv[++i]);
        } else if (std::strcmp(arg, "--start") == 0 && i + 1 < argc) {
            options.startScene = argv[++i];
        } else if (std::strcmp(arg, "--map") == 0 && i + 1 < argc) {
            options.startMap = argv[++i];
        } else if (std::strcmp(arg, "--spawn") == 0 && i + 1 < argc) {
            options.startSpawn = argv[++i];
        } else if (std::strcmp(arg, "--race") == 0 && i + 1 < argc) {
            options.startRace = argv[++i];
        } else if (std::strcmp(arg, "--script") == 0 && i + 1 < argc) {
            options.script = argv[++i];
        } else if (std::strcmp(arg, "--combat-log") == 0) {
            options.combatLog = true;
        } else if (std::strcmp(arg, "--load") == 0 && i + 1 < argc) {
            options.loadSlot = std::atoi(argv[++i]);
        } else if (std::strcmp(arg, "--new-slot") == 0 && i + 1 < argc) {
            options.newSlot = std::atoi(argv[++i]);
        } else if (std::strcmp(arg, "--rebind") == 0 && i + 1 < argc) {
            options.rebinds.emplace_back(argv[++i]);
        } else if (std::strcmp(arg, "--help") == 0 || std::strcmp(arg, "-h") == 0) {
            PrintUsage();
            return 0;
        }
    }

    zszm::Game game(std::move(options));
    return game.Run();
}