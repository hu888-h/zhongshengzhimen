#include "app/SceneStack.h"

#include <utility>

#include "app/Game.h"

namespace zszm {

void SceneStack::Push(std::unique_ptr<Scene> scene) {
    pending_.push_back(Op{OpKind::Push, std::move(scene)});
}

void SceneStack::Pop() {
    pending_.push_back(Op{OpKind::Pop, nullptr});
}

void SceneStack::Replace(std::unique_ptr<Scene> scene) {
    pending_.push_back(Op{OpKind::Replace, std::move(scene)});
}

void SceneStack::Reset(std::unique_ptr<Scene> scene) {
    pending_.push_back(Op{OpKind::Reset, std::move(scene)});
}

void SceneStack::ApplyPending(Game& game) {
    if (pending_.empty()) return;
    std::vector<Op> ops = std::move(pending_);
    pending_.clear();

    for (Op& op : ops) {
        switch (op.kind) {
            case OpKind::Push:
                if (op.scene) {
                    scenes_.push_back(std::move(op.scene));
                    scenes_.back()->OnEnter(game);
                }
                break;
            case OpKind::Pop:
                if (!scenes_.empty()) {
                    scenes_.back()->OnExit(game);
                    scenes_.pop_back();
                }
                break;
            case OpKind::Replace:
                if (!scenes_.empty()) {
                    scenes_.back()->OnExit(game);
                    scenes_.pop_back();
                }
                if (op.scene) {
                    scenes_.push_back(std::move(op.scene));
                    scenes_.back()->OnEnter(game);
                }
                break;
            case OpKind::Reset:
                while (!scenes_.empty()) {
                    scenes_.back()->OnExit(game);
                    scenes_.pop_back();
                }
                if (op.scene) {
                    scenes_.push_back(std::move(op.scene));
                    scenes_.back()->OnEnter(game);
                }
                break;
        }
    }
}

void SceneStack::Update(Game& game, float dt) {
    if (Scene* top = Top()) top->Update(game, dt);
}

void SceneStack::Draw(const Game& game) const {
    if (scenes_.empty()) return;
    std::size_t start = scenes_.size() - 1;
    while (start > 0 && scenes_[start]->IsOverlay()) --start;
    for (std::size_t i = start; i < scenes_.size(); ++i) {
        scenes_[i]->Draw(game);
    }
}

void SceneStack::PrintDiagnostics() const {
    if (Scene* top = Top()) top->PrintDiagnostics();
}

void SceneStack::Shutdown(Game& game) {
    pending_.clear();
    while (!scenes_.empty()) {
        scenes_.back()->OnExit(game);
        scenes_.pop_back();
    }
}

Scene* SceneStack::Top() const {
    return scenes_.empty() ? nullptr : scenes_.back().get();
}

}  // namespace zszm