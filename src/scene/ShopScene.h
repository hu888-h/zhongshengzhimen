#pragma once

#include <memory>
#include <string>
#include <vector>

#include "app/Scene.h"
#include "system/Inventory.h"

namespace zszm {

struct ShopResult {
    bool closed = false;
    int spent = 0;
    int purchases = 0;
    std::string lastItem;
    std::string lastName;
};

// 商店覆盖层（M5-2）：W/S 选择，Enter 购买，Esc 离开
class ShopScene final : public Scene {
public:
    ShopScene(Inventory& inv, int* spirit, std::shared_ptr<ShopResult> out);

    bool IsOverlay() const override { return true; }
    void OnEnter(Game& game) override;
    void Update(Game& game, float dt) override;
    void Draw(const Game& game) override;
    void PrintDiagnostics() const override;

private:
    void TryBuy();
    void Say(std::string msg);

    Inventory& inv_;
    int* spirit_;
    std::shared_ptr<ShopResult> out_;
    std::vector<ItemId> goods_;
    int selected_ = 0;
    float t_ = 0.0f;
    std::string message_;
    float messageTimer_ = 0.0f;
};

}  // namespace zszm