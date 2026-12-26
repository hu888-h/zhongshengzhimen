#pragma once

#include <cstddef>
#include <memory>
#include <vector>

#include "app/Scene.h"

namespace zszm {

class Game;

// 场景栈：Push 叠覆盖层 / Pop 弹出栈顶 / Replace 替换栈顶 / Reset 清空后重来。
// 所有切换先登记，帧末由 ApplyPending 统一执行，保证 OnExit / OnEnter 顺序确定。
// 更新：只更新栈顶场景；绘制：从最上层连续覆盖层之下第一个场景开始，逐层绘制到栈顶。
class SceneStack {
public:
    void Push(std::unique_ptr<Scene> scene);
    void Pop();
    void Replace(std::unique_ptr<Scene> scene);
    void Reset(std::unique_ptr<Scene> scene);

    void ApplyPending(Game& game);
    void Update(Game& game, float dt);
    void Draw(const Game& game) const;
    void PrintDiagnostics() const;
    void Shutdown(Game& game);

    Scene* Top() const;
    std::size_t size() const { return scenes_.size(); }

private:
    enum class OpKind { Push, Pop, Replace, Reset };
    struct Op {
        OpKind kind = OpKind::Push;
        std::unique_ptr<Scene> scene;
    };

    std::vector<std::unique_ptr<Scene>> scenes_;
    std::vector<Op> pending_;
};

}  // namespace zszm