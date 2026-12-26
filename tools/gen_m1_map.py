#!/usr/bin/env python3
"""生成测试地图 assets/maps/m1_test_field.json（确定性、可重复运行）。

用法（在仓库根目录）：
    python3 tools/gen_m1_map.py

地图：64×44 格，每格 32px（世界 2048×1408）。三层：ground / decor / collision。
瓦片 ID 与 src/world/Tileset.h 中的 TileId 保持一致。
M2 起附带 enemies 数组（敌人出生配置，kind 对应 entity/Enemy.h 的 EnemyDef::kindId）。
M3 起 enemies 增加狼群共享血池（pack 字段）与玩家 NPC（guard / wanderer / chilian / guizhen）。
同时校验 M1 冒烟行走路线、出生点与敌人出生点均无意外阻挡。
"""

from __future__ import annotations

import json
from pathlib import Path

W, H, T = 64, 44, 32

# ---- 瓦片 ID（与 src/world/Tileset.h 对齐） ----
GRASS, GRASS_DARK, DIRT, COBBLE, WATER, TREE, ROCK, BUSH = 0, 1, 2, 3, 4, 5, 6, 7
FENCE, WALL, FLOWERS, BRIDGE, SAND, RUIN_FLOOR, STONE_STEP, DEEP_FOREST = 8, 9, 10, 11, 12, 13, 14, 15
BLOCKED = {WATER, TREE, ROCK, BUSH, FENCE, WALL, DEEP_FOREST}
GRASSY = {GRASS, GRASS_DARK, FLOWERS}

ground = [GRASS] * (W * H)
decor = [0] * (W * H)


def idx(x: int, y: int) -> int:
    return y * W + x


def inside(x: int, y: int) -> bool:
    return 0 <= x < W and 0 <= y < H


def gset(x: int, y: int, t: int) -> None:
    if inside(x, y):
        ground[idx(x, y)] = t


def gget(x: int, y: int) -> int:
    return ground[idx(x, y)] if inside(x, y) else -1


def h(x: int, y: int, s: int) -> float:
    """确定性 hash → [0, 1)。"""
    v = (x * 374761393 + y * 668265263 + s * 2147483647) & 0xFFFFFFFF
    v = ((v ^ (v >> 13)) * 1274126177) & 0xFFFFFFFF
    v ^= v >> 16
    return (v & 0xFFFFFF) / float(0x1000000)


def fill_rect(x0: int, y0: int, x1: int, y1: int, t: int) -> None:
    for y in range(y0, y1 + 1):
        for x in range(x0, x1 + 1):
            gset(x, y, t)


# 1. 草地基底（深浅 + 花地变化）
for y in range(H):
    for x in range(W):
        r = h(x, y, 1)
        if r < 0.30:
            ground[idx(x, y)] = GRASS_DARK
        elif r > 0.93:
            ground[idx(x, y)] = FLOWERS

# 2. 道路：西侧石板村口 + 东西向土路 + 南向支路（通往木桥）+ 遗迹石板引路
fill_rect(3, 11, 6, 14, COBBLE)
fill_rect(3, 12, 61, 13, DIRT)
fill_rect(33, 13, 34, 31, DIRT)
fill_rect(43, 14, 45, 15, COBBLE)
gset(43, 13, COBBLE)
gset(44, 13, COBBLE)

# 3. 静水湖：椭圆水面 + 沙岸
POND_CX, POND_CY, POND_RX, POND_RY = 33.5, 34.8, 8.5, 3.4
for y in range(H):
    for x in range(W):
        dx = (x + 0.5 - POND_CX) / POND_RX
        dy = (y + 0.5 - POND_CY) / POND_RY
        d = dx * dx + dy * dy
        if d <= 1.0:
            gset(x, y, WATER)
        elif d <= 1.55 and gget(x, y) in GRASSY:
            gset(x, y, SAND)

# 4. 木桥（纵跨湖面，连接南向支路与南岸）
fill_rect(33, 30, 34, 39, BRIDGE)

# 5. 古遗迹：石砖地面 + 石墙 + 西/南两个开口 + 内部残墙与石台
fill_rect(47, 11, 57, 20, RUIN_FLOOR)
for x in range(46, 59):
    gset(x, 10, WALL)
    gset(x, 21, WALL)
for y in range(10, 22):
    gset(46, y, WALL)
    gset(58, y, WALL)
# 西开口（连接石板引路）与南开口（石阶）
gset(46, 14, COBBLE)
gset(46, 15, COBBLE)
gset(51, 21, STONE_STEP)
gset(52, 21, STONE_STEP)
gset(51, 22, STONE_STEP)
gset(52, 22, STONE_STEP)
# 内部残墙（中部留 3 格通道）与石台
fill_rect(52, 12, 53, 13, WALL)
fill_rect(52, 17, 53, 18, WALL)
fill_rect(49, 14, 50, 15, STONE_STEP)

# 6. 演示用岩石障碍（出生点正东）：cols 19..20, rows 7..12
fill_rect(19, 7, 20, 12, ROCK)
for y in range(8, 12):
    gset(21, y, ROCK)
gset(20, 6, ROCK)

# 7. 西南农田（木栅栏围起，东侧留门）
for x in range(5, 12):
    gset(x, 17, FENCE)
    gset(x, 22, FENCE)
for y in range(17, 23):
    gset(5, y, FENCE)
    gset(11, y, FENCE)
gset(11, 19, DIRT)
gset(11, 20, DIRT)
for y in range(18, 22):
    for x in range(6, 11):
        gset(x, y, DIRT if (x + y) % 2 == 0 else FLOWERS)

# 8. 树木（避开道路、湖面、遗迹与演示路线）
trees = [
    # 西北树林
    (4, 6), (5, 6), (4, 7), (5, 7), (6, 7), (5, 8), (7, 8),
    # 北侧林带
    (12, 5), (13, 5), (12, 6), (16, 4), (17, 4), (16, 5),
    (24, 4), (25, 4), (24, 5), (25, 5), (26, 5),
    # 中北树丛
    (36, 6), (37, 6), (36, 7), (37, 7), (38, 7),
    # 西部
    (8, 24), (9, 24), (8, 25), (13, 19), (14, 19), (13, 20),
    # 中部（避让演示走廊 cols 26..27）
    (22, 26), (23, 26), (22, 27),
    (30, 24), (31, 24), (30, 25),
    (29, 28), (30, 28),
    # 东部（遗迹西侧）
    (39, 16), (40, 16), (39, 17), (40, 17), (41, 17),
    # 东侧
    (60, 8), (60, 9), (59, 9), (61, 24), (60, 25), (61, 25),
    (44, 27), (45, 27), (44, 28),
    # 西南与南侧
    (5, 30), (6, 30), (5, 31), (12, 36), (13, 36), (12, 37),
    (16, 39), (17, 39), (16, 40), (8, 38), (9, 38), (8, 39),
    (22, 39), (23, 39), (22, 40),
    # 东南
    (48, 30), (49, 30), (48, 31), (54, 26), (55, 26), (54, 27),
    (58, 32), (59, 32), (58, 33),
]
for tx, ty in trees:
    if gget(tx, ty) in GRASSY:
        gset(tx, ty, TREE)

# 树旁随机灌木（只落在草地上）
for y in range(H):
    for x in range(W):
        if gget(x, y) != TREE:
            continue
        for ox, oy in ((-1, 0), (1, 0), (0, -1), (0, 1), (-1, 1), (1, -1)):
            nx, ny = x + ox, y + oy
            if inside(nx, ny) and gget(nx, ny) in GRASSY and h(nx, ny, 7) < 0.22:
                gset(nx, ny, BUSH)

# 9. 散落岩石
for tx, ty in [(41, 8), (43, 9), (57, 25), (56, 25), (12, 34), (11, 34),
               (7, 28), (44, 33), (39, 30), (37, 29)]:
    if gget(tx, ty) in GRASSY:
        gset(tx, ty, ROCK)

# 10. 地图边框：外圈密林 + 内圈树木（不可通行）
for y in range(H):
    for x in range(W):
        edge = min(x, y, W - 1 - x, H - 1 - y)
        if edge == 0:
            gset(x, y, DEEP_FOREST)
        elif edge == 1:
            gset(x, y, TREE)

# 11. 碰撞层（由瓦片推导；0 = 可走，1 = 阻挡）
collision = [1 if t in BLOCKED else 0 for t in ground]

# 12. 装饰层（0 = 无；1 草丛 / 2 碎石 / 3 小白花 / 4 蘑菇）
for y in range(H):
    for x in range(W):
        i = idx(x, y)
        if collision[i]:
            continue
        t = ground[i]
        r = h(x, y, 11)
        if t in (GRASS, GRASS_DARK):
            if r < 0.10:
                decor[i] = 1
            elif r < 0.115:
                decor[i] = 4
            elif r < 0.14:
                decor[i] = 3
        elif t == FLOWERS:
            if r < 0.20:
                decor[i] = 1
        elif t in (DIRT, SAND, COBBLE, RUIN_FLOOR):
            if r < 0.10:
                decor[i] = 2

# 13. 出生点（像素坐标）
spawns = [
    {"id": "start", "name": "出生点 · 西北林口", "x": 14 * T + 16, "y": 12 * T + 16},
    {"id": "road_east", "name": "东侧大路", "x": 40 * T + 16, "y": 12 * T + 16},
    {"id": "lake_bridge", "name": "湖畔木桥", "x": 33 * T + 16, "y": 29 * T + 16},
    {"id": "ruin_gate", "name": "古遗迹门前", "x": 44 * T + 16, "y": 14 * T + 16},
    {"id": "ruin_hall", "name": "遗迹大厅", "x": 49 * T + 16, "y": 15 * T + 16},
    {"id": "wolf_meadow", "name": "狼群草甸", "x": 43 * T + 16, "y": 25 * T + 16},
]

# 14. 路牌对象（x, y = 碰撞盒中心；solid = true 参与碰撞）
objects = [
    {"id": "sign_start", "type": "sign", "label": "路牌：西 · 云栖镇（M5 开放）",
     "x": 16 * T + 16, "y": 14 * T + 24, "w": 22, "h": 12, "solid": True},
    {"id": "sign_lake", "type": "sign", "label": "路牌：南 · 静水湖",
     "x": 32 * T + 16, "y": 15 * T + 16, "w": 22, "h": 12, "solid": True},
    {"id": "sign_ruin", "type": "sign", "label": "路牌：东 · 古遗迹",
     "x": 42 * T + 16, "y": 15 * T + 16, "w": 22, "h": 12, "solid": True},
]

# 15. 敌人 / 玩家 NPC 出生配置（M2 起；M3 扩充；x, y = 出生中心，patrol_radius = 巡逻半径 px）
#   guard_1    出生镇守卫：起始出生点正西 96px 的路面（仅对红名敌对）
#   imp_1      小妖学徒：东侧大路（road_east 出生点正东 112px，落入 150px 索敌半径）
#   imp_2      小妖学徒：湖东南原野
#   bandit_1   抢怪的玩家：古遗迹大厅内
#   wanderer_1 踏青玩家（人族 Lv4 中立）：湖西草地（lake_bridge 西南 132px）
#   chilian    红名「赤练」（人族 Lv7）：古遗迹东北角
#   guizhen    红名「鬼针」（人族 Lv9）：古遗迹东南角
#   wolf_1..4  狼群（4 只共享血池 4×60）：湖东草甸 2×2（wolf_meadow 出生点西侧 64~96px）
enemies = [
    {"id": "guard_1", "kind": "guard", "x": 11 * T + 16, "y": 12 * T + 16, "patrol_radius": 20},
    {"id": "imp_1", "kind": "imp", "x": 43 * T + 16, "y": 12 * T + 16, "patrol_radius": 40},
    {"id": "imp_2", "kind": "imp", "x": 37 * T + 16, "y": 24 * T + 16, "patrol_radius": 56},
    {"id": "bandit_1", "kind": "bandit", "x": 50 * T + 16, "y": 17 * T + 16, "patrol_radius": 36},
    {"id": "wanderer_1", "kind": "wanderer", "x": 29 * T + 16, "y": 30 * T + 16, "patrol_radius": 40},
    {"id": "chilian", "kind": "chilian", "x": 55 * T + 16, "y": 13 * T + 16, "patrol_radius": 30},
    {"id": "guizhen", "kind": "guizhen", "x": 55 * T + 16, "y": 18 * T + 16, "patrol_radius": 30},
    {"id": "wolf_1", "kind": "wolf", "x": 40 * T + 16, "y": 25 * T + 16, "patrol_radius": 36, "pack": "wolfpack_1"},
    {"id": "wolf_2", "kind": "wolf", "x": 41 * T + 16, "y": 25 * T + 16, "patrol_radius": 36, "pack": "wolfpack_1"},
    {"id": "wolf_3", "kind": "wolf", "x": 40 * T + 16, "y": 26 * T + 16, "patrol_radius": 36, "pack": "wolfpack_1"},
    {"id": "wolf_4", "kind": "wolf", "x": 41 * T + 16, "y": 26 * T + 16, "patrol_radius": 36, "pack": "wolfpack_1"},
]

# ---- 校验：M1 冒烟行走路线与出生点均无意外阻挡 ----
def check(cond: bool, msg: str) -> None:
    if not cond:
        raise SystemExit(f"[gen_m1_map] validation failed: {msg}")


for sp in spawns:
    tx, ty = int(sp["x"] // T), int(sp["y"] // T)
    check(collision[idx(tx, ty)] == 0, f"spawn {sp['id']} blocked at {(tx, ty)}")
    # 出生点 10px 半径内不能压到实心对象
    for ob in objects:
        if not ob["solid"]:
            continue
        dx = max(abs(sp["x"] - ob["x"]) - ob["w"] / 2, 0.0)
        dy = max(abs(sp["y"] - ob["y"]) - ob["h"] / 2, 0.0)
        check(dx * dx + dy * dy >= 12 * 12, f"spawn {sp['id']} overlaps object {ob['id']}")

# 阶段 A：row 12, cols 14..18 可走，col 19 为岩石
for x in range(14, 19):
    check(collision[idx(x, 12)] == 0, f"demo A blocked at {(x, 12)}")
check(ground[idx(19, 12)] == ROCK, "demo A rock missing at (19,12)")

# 阶段 B：cols 19..27, rows 13..22 可走
for y in range(13, 23):
    for x in range(19, 28):
        check(collision[idx(x, y)] == 0, f"demo B blocked at {(x, y)}")

# 阶段 C：cols 26..27, rows 22..31 可走，且正下方 (27,32) 为水（将玩家挡在湖岸）
for y in range(22, 32):
    for x in range(26, 28):
        check(collision[idx(x, y)] == 0, f"demo C blocked at {(x, y)}")
check(ground[idx(27, 32)] == WATER and ground[idx(26, 32)] == SAND,
      "demo C: expected water at (27,32) and sand at (26,32)")

# 阶段 D：row 32, cols 13..26 可走（贴湖岸向西滑行）
for x in range(13, 27):
    check(collision[idx(x, 32)] == 0, f"demo D blocked at {(x, 32)}")

# 路牌不落在演示走廊（中心 10px 圆 + 盒子不能相交）
for ob in objects:
    x0, x1 = ob["x"] - ob["w"] / 2 - 10, ob["x"] + ob["w"] / 2 + 10
    y0, y1 = ob["y"] - ob["h"] / 2 - 10, ob["y"] + ob["h"] / 2 + 10
    corridor = [
        (14 * T, 12 * T + 16, 18 * T + 16, 12 * T + 16),          # A
        (19 * T - 10, 12 * T + 16, 27 * T, 21 * T + 20),          # B 大致区域
        (26 * T, 22 * T, 27 * T + 32, 32 * T + 16),               # C
        (13 * T, 32 * T, 27 * T, 32 * T + 32),                    # D
    ]
    for cx0, cy0, cx1, cy1 in corridor:
        overlap = not (x1 < cx0 or x0 > cx1 or y1 < cy0 or y0 > cy1)
        check(not overlap, f"object {ob['id']} overlaps demo corridor")

# 敌人：3×3 邻域可走、不压实心对象、不落入演示走廊（含 16px 余量）、离出生点至少 48px
for en in enemies:
    tx, ty = int(en["x"] // T), int(en["y"] // T)
    for dy in (-1, 0, 1):
        for dx in (-1, 0, 1):
            check(inside(tx + dx, ty + dy) and collision[idx(tx + dx, ty + dy)] == 0,
                  f"enemy {en['id']} blocked near {(tx + dx, ty + dy)}")
    for ob in objects:
        if not ob["solid"]:
            continue
        ddx = max(abs(en["x"] - ob["x"]) - ob["w"] / 2, 0.0)
        ddy = max(abs(en["y"] - ob["y"]) - ob["h"] / 2, 0.0)
        check(ddx * ddx + ddy * ddy >= 16 * 16, f"enemy {en['id']} overlaps object {ob['id']}")
    ex0, ex1 = en["x"] - 16, en["x"] + 16
    ey0, ey1 = en["y"] - 16, en["y"] + 16
    corridor = [
        (14 * T, 12 * T + 16, 18 * T + 16, 12 * T + 16),
        (19 * T - 10, 12 * T + 16, 27 * T, 21 * T + 20),
        (26 * T, 22 * T, 27 * T + 32, 32 * T + 16),
        (13 * T, 32 * T, 27 * T, 32 * T + 32),
    ]
    for cx0, cy0, cx1, cy1 in corridor:
        overlap = not (ex1 < cx0 or ex0 > cx1 or ey1 < cy0 or ey0 > cy1)
        check(not overlap, f"enemy {en['id']} overlaps demo corridor")
    for sp in spawns:
        d = ((en["x"] - sp["x"]) ** 2 + (en["y"] - sp["y"]) ** 2) ** 0.5
        check(d >= 48, f"enemy {en['id']} too close to spawn {sp['id']} ({d:.1f}px)")


def fmt_grid(arr: list[int]) -> str:
    rows = []
    for y in range(H):
        rows.append("      [" + ",".join(str(v) for v in arr[y * W:(y + 1) * W]) + "]")
    return "[\n" + ",\n".join(rows) + "\n    ]"


def dump_list(items: list[dict]) -> str:
    return json.dumps(items, ensure_ascii=False, indent=2).replace("\n", "\n  ")


text = f"""{{
  "name": "试炼原野",
  "subtitle": "M4 众生之门 · 幽林与静水湖",
  "width": {W},
  "height": {H},
  "tile_size": {T},
  "layers": {{
    "ground": {fmt_grid(ground)},
    "decor": {fmt_grid(decor)},
    "collision": {fmt_grid(collision)}
  }},
  "objects": {dump_list(objects)},
  "spawns": {dump_list(spawns)},
  "enemies": {dump_list(enemies)}
}}
"""

root = Path(__file__).resolve().parent.parent
out = root / "assets" / "maps" / "m1_test_field.json"
out.parent.mkdir(parents=True, exist_ok=True)
out.write_text(text, encoding="utf-8", newline="\n")

blocked_count = sum(collision)
print(f"[gen_m1_map] wrote {out} ({out.stat().st_size} bytes) "
      f"tiles={W*H} walkable={W*H - blocked_count} blocked={blocked_count} enemies={len(enemies)}")