#pragma once

#include <string>
#include <vector>

#include "raylib.h"

namespace zszm {

// 世界坐标下的战斗反馈特效：伤害数字、命中粒子、爪痕弧光、尘土、死亡消散
// 由 WorldScene 在 BeginMode2D 内调用 Draw()。
class CombatEffects {
public:
    void Clear();

    // 飘字：数字或文字（如「闪避」）
    void AddDamageNumber(Vector2 pos, int amount, bool crit, bool toPlayer);
    void AddTextPopup(Vector2 pos, std::string text, Color color);

    // 爪痕 / 挥砍弧光（stage：1/2/3，敌方攻击用 stage=1 且 enemy=true）
    void AddSlash(Vector2 pos, Vector2 facing, float range, float arcDeg, int stage, bool enemy);

    // 命中粒子（沿 dir 方向喷溅）
    void AddHitBurst(Vector2 pos, Vector2 dir, Color color, int count);
    // 死亡消散粒子
    void AddDeathBurst(Vector2 pos, Color color);
    // 奔跑尘土
    void AddDust(Vector2 pos);

    // M4：技能 / 队友特效 —— 光束（传送轨迹 / 火球 / 飞镖 / 藤鞭 / 治愈连线）与扩散光环（领域展开 / 爆炸 / 治愈）
    void AddBolt(Vector2 from, Vector2 to, Color color, float width = 3.0f, float life = 0.16f);
    void AddRing(Vector2 pos, float radius, Color color, float life = 0.38f);

    void Update(float dt);
    void Draw() const;  // 世界坐标（BeginMode2D 内）

    std::size_t damage_number_count() const { return numbers_.size(); }
    std::size_t particle_count() const { return particles_.size(); }
    std::size_t slash_count() const { return slashes_.size(); }

private:
    struct DamageNumber {
        Vector2 pos{};
        std::string text;
        bool crit = false;
        bool toPlayer = false;
        bool customColor = false;
        Color color{};
        float t = 0.0f;
        float life = 0.75f;
    };
    struct Particle {
        Vector2 pos{};
        Vector2 vel{};
        float life = 0.0f;
        float maxLife = 0.0f;
        float size = 2.0f;
        float drag = 6.0f;
        float gravity = 0.0f;
        Color color{};
    };
    struct Slash {
        Vector2 pos{};
        float angle = 0.0f;  // 朝向角（弧度）
        float sweep = 1.0f;  // 扫掠方向（+1 / -1）
        float range = 64.0f;
        float arcDeg = 110.0f;
        float t = 0.0f;
        float life = 0.22f;
        int stage = 1;
        bool enemy = false;
    };
    struct Bolt {
        Vector2 from{};
        Vector2 to{};
        Color color{};
        float width = 3.0f;
        float t = 0.0f;
        float life = 0.16f;
    };
    struct Ring {
        Vector2 pos{};
        float radius = 40.0f;
        Color color{};
        float t = 0.0f;
        float life = 0.38f;
    };

    std::vector<DamageNumber> numbers_;
    std::vector<Particle> particles_;
    std::vector<Slash> slashes_;
    std::vector<Bolt> bolts_;
    std::vector<Ring> rings_;
};

}  // namespace zszm