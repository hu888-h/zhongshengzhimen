#pragma once

namespace zszm {

class Game;

// 场景接口：标题、世界、暂停、死亡、结局等都实现它
class Scene {
public:
    virtual ~Scene() = default;

    // 覆盖层（如暂停菜单）：绘制时保留下层画面，但下层不更新
    virtual bool IsOverlay() const { return false; }

    virtual void OnEnter(Game& game) { (void)game; }
    virtual void OnExit(Game& game) { (void)game; }
    virtual void Update(Game& game, float dt) = 0;
    virtual void Draw(const Game& game) = 0;

    // 冒烟测试结束时打印该场景的状态诊断（可覆盖）
    virtual void PrintDiagnostics() const {}
};

}  // namespace zszm