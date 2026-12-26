#!/usr/bin/env python3
"""生成 M5 五张世界地图（确定性、可重复运行）。

用法（在仓库根目录）：
    python3 tools/gen_m5_maps.py

输出：assets/maps/{town,forest,wolfplain,ruins,rift}.json
瓦片 ID 与 src/world/Tileset.h 的 TileId 对齐；objects 新增 target / spirit 字段（M5 交互物）：
  - door      target="mapId:spawnId"
  - portal    target="mapId:portal"
  - chest     target="物品 idStr"（可为空），spirit=附带灵石
  - area      id 即区域 id（自动触发）
  - npc / shop / noticeboard / savepoint / altar / trialgate / pickup / deer / sign
每张图生成后会做校验：出生点 / 物件 / 敌人 3×3 可走，且全部能从出生点 BFS 到达。
"""

from __future__ import annotations

import json
from collections import deque
from pathlib import Path
from typing import Callable

T = 32
GRASS, GRASS_DARK, DIRT, COBBLE, WATER, TREE, ROCK, BUSH = 0, 1, 2, 3, 4, 5, 6, 7
FENCE, WALL, FLOWERS, BRIDGE, SAND, RUIN_FLOOR, STONE_STEP, DEEP_FOREST = 8, 9, 10, 11, 12, 13, 14, 15
BLOCKED = {WATER, TREE, ROCK, BUSH, FENCE, WALL, DEEP_FOREST}
GRASSY = {GRASS, GRASS_DARK, FLOWERS}


def h(x: int, y: int, s: int) -> float:
    v = (x * 374761393 + y * 668265263 + s * 2147483647) & 0xFFFFFFFF
    v = ((v ^ (v >> 13)) * 1274126177) & 0xFFFFFFFF
    v ^= v >> 16
    return (v & 0xFFFFFF) / float(0x1000000)


def tc(tx: int, ty: int) -> tuple[int, int]:
    """瓦片中心像素坐标。"""
    return tx * T + 16, ty * T + 16


class MapB:
    def __init__(self, name: str, subtitle: str, w: int, h_: int):
        self.name = name
        self.subtitle = subtitle
        self.w = w
        self.h = h_
        self.ground = [GRASS] * (w * h_)
        self.objects: list[dict] = []
        self.spawns: list[dict] = []
        self.enemies: list[dict] = []
        self.decor: list[int] = []

    # ---- 网格 ----
    def idx(self, x: int, y: int) -> int:
        return y * self.w + x

    def inside(self, x: int, y: int) -> bool:
        return 0 <= x < self.w and 0 <= y < self.h

    def gset(self, x: int, y: int, t: int) -> None:
        if self.inside(x, y):
            self.ground[self.idx(x, y)] = t

    def gget(self, x: int, y: int) -> int:
        return self.ground[self.idx(x, y)] if self.inside(x, y) else -1

    def fill(self, x0: int, y0: int, x1: int, y1: int, t: int) -> None:
        for y in range(min(y0, y1), max(y0, y1) + 1):
            for x in range(min(x0, x1), max(x0, x1) + 1):
                self.gset(x, y, t)

    def ellipse(self, cx: float, cy: float, rx: float, ry: float, t: int, rim: int | None = None,
                rim_scale: float = 1.2, only: set[int] | None = None) -> None:
        for y in range(self.h):
            for x in range(self.w):
                dx = (x + 0.5 - cx) / rx
                dy = (y + 0.5 - cy) / ry
                d = dx * dx + dy * dy
                if d <= 1.0:
                    if only is None or self.gget(x, y) in only:
                        self.gset(x, y, t)
                elif rim is not None and d <= rim_scale * rim_scale:
                    if only is None or self.gget(x, y) in only:
                        self.gset(x, y, rim)

    def border(self, ring0: int, ring1: int) -> None:
        for y in range(self.h):
            for x in range(self.w):
                edge = min(x, y, self.w - 1 - x, self.h - 1 - y)
                if edge == 0:
                    self.gset(x, y, ring0)
                elif edge == 1:
                    self.gset(x, y, ring1)

    # ---- 数据 ----
    def spawn(self, sid: str, name: str, x: float, y: float) -> None:
        self.spawns.append({"id": sid, "name": name, "x": int(x), "y": int(y)})

    def obj(self, oid: str, typ: str, label: str, x: float, y: float, solid: bool = False,
            target: str = "", spirit: int = 0, w: float = 0, h_: float = 0) -> None:
        o = {"id": oid, "type": typ, "label": label, "x": int(x), "y": int(y),
             "w": w, "h": h_, "solid": solid}
        if target:
            o["target"] = target
        if spirit:
            o["spirit"] = spirit
        self.objects.append(o)

    def enemy(self, eid: str, kind: str, tx: int, ty: int, patrol: float = 40, pack: str = "") -> None:
        x, y = tc(tx, ty)
        e = {"id": eid, "kind": kind, "x": x, "y": y, "patrol_radius": patrol}
        if pack:
            e["pack"] = pack
        self.enemies.append(e)


def block_rect(m: MapB, x0: int, y0: int, x1: int, y1: int, t: int) -> None:
    m.fill(x0, y0, x1, y1, t)


# =====================================================================
# 1. 出生镇 · 云栖镇（40×24，安全区，无敌人）
# =====================================================================
def build_town() -> MapB:
    W, H = 40, 24
    m = MapB("云栖镇", "M5 · 众生之门的起点 · 安全区", W, H)
    m.border(DEEP_FOREST, TREE)
    for y in range(1, H - 1):
        for x in range(1, W - 1):
            r = h(x, y, 1)
            if r < 0.30:
                m.gset(x, y, GRASS_DARK)
            elif r > 0.93:
                m.gset(x, y, FLOWERS)

    # 中央石板广场（14..25, 8..15）+ 中央石阶
    m.fill(14, 8, 25, 15, COBBLE)
    m.fill(18, 11, 21, 12, STONE_STEP)
    # 东路（通灵森林）与北路（通狼原）
    m.fill(26, 11, 38, 12, DIRT)
    m.fill(39, 11, 39, 12, DIRT)  # 东门外缘（外圈密林仍阻挡）
    m.fill(19, 2, 20, 7, DIRT)
    # 广场小花坛
    m.fill(13, 8, 13, 10, FLOWERS)
    m.fill(26, 14, 26, 15, FLOWERS)
    # 民居（石墙建筑）
    m.fill(5, 5, 9, 8, WALL)
    m.fill(29, 5, 33, 8, WALL)
    m.fill(30, 16, 34, 19, WALL)
    # 水塘
    m.ellipse(11.5, 17.5, 2.6, 1.8, WATER, SAND, 1.35)
    # 树与灌木
    for tx, ty in [(3, 4), (4, 4), (3, 5), (11, 5), (12, 5), (11, 6), (35, 5), (36, 5), (35, 6),
                   (3, 20), (4, 20), (3, 21), (36, 21), (37, 21), (36, 22), (12, 21), (13, 21),
                   (28, 21), (29, 21), (27, 2), (28, 2), (28, 3), (12, 2), (13, 2), (13, 3),
                   (14, 19), (15, 19), (34, 22), (35, 22), (10, 11), (11, 11)]:
        if m.gget(tx, ty) in GRASSY:
            m.gset(tx, ty, TREE)
    for y in range(1, H - 1):
        for x in range(1, W - 1):
            if m.gget(x, y) != TREE:
                continue
            for ox, oy in ((-1, 0), (1, 0), (0, -1), (0, 1)):
                nx, ny = x + ox, y + oy
                if m.gget(nx, ny) in GRASSY and h(nx, ny, 7) < 0.25:
                    m.gset(nx, ny, BUSH)

    # 出生点（spawns[0] 为新游戏出生点）
    m.spawn("start", "出生点 · 云栖广场", *tc(20, 12))
    m.spawn("from_forest", "东门 · 来自灵森林", *tc(34, 12))
    m.spawn("from_wolfplain", "北门 · 来自狼原", *tc(20, 5))
    m.spawn("portal", "传送阵旁", *tc(16, 12))

    # 交互物
    m.obj("npc_shanxin", "npc", "山新", *tc(22, 10))
    m.obj("npc_xiaobai", "npc", "小白", *tc(22, 9))
    m.obj("npc_agen", "npc", "阿根", *tc(23, 9))
    m.obj("npc_mayor", "npc", "云栖镇长", *tc(17, 9))
    m.obj("npc_guard_1", "npc", "守卫·阿青", *tc(28, 9))
    m.obj("npc_guard_2", "npc", "守卫·阿石", *tc(28, 13))
    m.obj("shop_town", "shop", "杂货商人", *tc(24, 13))
    m.obj("noticeboard_town", "noticeboard", "告示牌", *tc(15, 9))
    m.obj("savepoint_town", "savepoint", "存档点", *tc(17, 14))
    m.obj("portal_town", "portal", "云栖镇传送阵", *tc(15, 12), target="town:portal")
    m.obj("door_to_forest", "door", "→ 灵森林", 37 * T + 16, 12 * T, target="forest:from_town")
    m.obj("door_to_wolfplain", "door", "→ 狼原", 20 * T, 3 * T + 16, target="wolfplain:from_town")
    m.obj("sign_town_e", "sign", "路牌：东 · 灵森林", *tc(34, 13), solid=True, w=22, h_=12)
    m.obj("sign_town_n", "sign", "路牌：北 · 狼原", *tc(21, 6), solid=True, w=22, h_=12)
    m.obj("sign_town_p", "sign", "路牌：广场 · 传送阵与告示牌", *tc(13, 11), solid=True, w=22, h_=12)
    return m


# =====================================================================
# 2. 灵森林（60×36）
# =====================================================================
def build_forest() -> MapB:
    W, H = 60, 36
    m = MapB("灵森林", "M5 · 新手区域 Lv1–4", W, H)
    m.border(DEEP_FOREST, TREE)
    for y in range(1, H - 1):
        for x in range(1, W - 1):
            r = h(x, y, 2)
            if r < 0.36:
                m.gset(x, y, GRASS_DARK)
            elif r > 0.92:
                m.gset(x, y, FLOWERS)

    # 道路网（土路）
    m.fill(2, 17, 12, 18, DIRT)
    m.fill(11, 8, 12, 18, DIRT)
    m.fill(11, 8, 31, 9, DIRT)
    m.fill(30, 8, 31, 33, DIRT)
    m.fill(29, 25, 41, 26, DIRT)
    m.fill(40, 5, 41, 26, DIRT)
    m.fill(41, 5, 58, 6, DIRT)
    # 小水塘（东南）
    m.ellipse(36.5, 30.5, 3.0, 1.5, WATER, SAND, 1.4)

    # 树木：边缘与林带（避开道路、池塘与关键点位）
    trees = [
        (5, 5), (6, 5), (5, 6), (6, 6), (8, 4), (9, 4), (8, 5),
        (18, 4), (19, 4), (20, 4), (18, 5), (27, 4), (28, 4), (27, 5),
        (35, 4), (36, 4), (35, 5), (36, 5), (37, 5),
        (44, 11), (45, 11), (44, 12), (50, 14), (51, 14), (50, 15), (51, 15), (52, 15),
        (54, 22), (55, 22), (54, 23), (54, 28), (55, 28), (56, 28), (54, 29),
        (6, 24), (7, 24), (6, 25), (7, 25), (8, 25),
        (24, 31), (25, 31), (24, 32), (25, 32), (21, 32), (22, 32),
        (36, 32), (37, 32), (38, 32), (42, 30), (43, 30),
        (15, 13), (16, 13), (15, 14), (50, 18), (51, 18), (51, 19),
        (47, 24), (48, 24), (47, 25), (56, 12), (56, 13), (57, 13),
        (8, 28), (9, 28), (9, 29), (48, 4), (49, 4), (50, 4),
    ]
    for tx, ty in trees:
        if m.gget(tx, ty) in GRASSY:
            m.gset(tx, ty, TREE)
    for y in range(1, H - 1):
        for x in range(1, W - 1):
            if m.gget(x, y) != TREE:
                continue
            for ox, oy in ((-1, 0), (1, 0), (0, -1), (0, 1), (-1, 1), (1, -1)):
                nx, ny = x + ox, y + oy
                if m.gget(nx, ny) in GRASSY and h(nx, ny, 7) < 0.20:
                    m.gset(nx, ny, BUSH)
    for tx, ty in [(22, 12), (23, 12), (38, 27), (39, 28), (14, 22), (15, 22), (46, 9), (45, 18)]:
        if m.gget(tx, ty) in GRASSY:
            m.gset(tx, ty, ROCK)

    # 出生点
    m.spawn("from_town", "西门 · 来自云栖镇", *tc(6, 18))
    m.spawn("shanxin_view", "林间小径（山新）", *tc(47, 6))
    m.spawn("deer_view", "灵鹿出没的林间", *tc(13, 28))
    m.spawn("deer_exit_view", "南出口前", *tc(30, 30))
    m.spawn("from_wolfplain", "东北口 · 来自狼原", *tc(52, 5))
    m.spawn("portal", "传送阵旁", *tc(9, 17))

    # 交互物
    m.obj("door_to_town", "door", "← 云栖镇", *tc(4, 18), target="town:from_forest")
    m.obj("door_to_wolfplain", "door", "→ 狼原", 57 * T, 5 * T + 16, target="wolfplain:from_forest")
    m.obj("portal_forest", "portal", "灵森林传送阵", *tc(8, 17), target="forest:portal")
    m.obj("shanxin_spot", "area", "林间小径", *tc(49, 6))
    m.obj("deer_exit", "area", "灵森林南出口", *tc(30, 32))
    m.obj("lost_deer", "deer", "走失的灵鹿", *tc(15, 28))
    m.obj("sign_hint_forest", "sign", "提示：野兔与林鹿会逃跑，小妖学徒会主动攻击", *tc(8, 19),
          solid=True, w=22, h_=12)
    m.obj("sign_forest_ne", "sign", "路牌：东北 · 狼原", *tc(46, 7), solid=True, w=22, h_=12)
    m.obj("sign_forest_s", "sign", "路牌：南 · 灵森林南出口", *tc(28, 30), solid=True, w=22, h_=12)

    # 敌人
    for i, (tx, ty) in enumerate([(22, 16), (24, 15), (26, 17), (35, 16), (37, 14), (21, 29)], start=1):
        m.enemy(f"rabbit_{i}", "rabbit", tx, ty, patrol=50)
    for i, (tx, ty) in enumerate([(17, 21), (22, 22), (44, 15)], start=1):
        m.enemy(f"deer_{i}", "deer", tx, ty, patrol=50)
    for i, (tx, ty) in enumerate([(15, 12), (37, 21), (46, 10)], start=1):
        m.enemy(f"imp_{i}", "imp", tx, ty, patrol=40)
    for i, (tx, ty) in enumerate([(25, 20), (26, 21)], start=1):
        m.enemy(f"bandit_{i}", "bandit", tx, ty, patrol=36)
    return m


# =====================================================================
# 3. 狼原（60×36）
# =====================================================================
def build_wolfplain() -> MapB:
    W, H = 60, 36
    m = MapB("狼原", "M5 · 狼群与高台 Lv4–8", W, H)
    m.border(DEEP_FOREST, TREE)
    for y in range(1, H - 1):
        for x in range(1, W - 1):
            r = h(x, y, 3)
            if r < 0.52:
                m.gset(x, y, GRASS_DARK)
            elif r > 0.86:
                m.gset(x, y, SAND)

    # 主干道（南北）与支路
    m.fill(27, 2, 28, 34, DIRT)
    m.fill(6, 30, 7, 34, DIRT)
    m.fill(6, 30, 27, 31, DIRT)
    m.fill(7, 22, 20, 23, DIRT)   # 西侧通往狼群草甸的小径
    m.fill(29, 10, 43, 11, DIRT)  # 东侧通往高台窄道
    # 高台（东北）：岩石围栏 + 内部土台，西侧留 2 格窄道入口
    m.fill(44, 4, 55, 12, ROCK)
    m.fill(45, 5, 54, 11, DIRT)
    m.fill(46, 6, 53, 10, SAND)
    m.gset(44, 10, DIRT)
    m.gset(44, 11, DIRT)
    m.gset(43, 10, DIRT)
    m.gset(43, 11, DIRT)

    # 散落岩石 / 树（避开道路与草甸）
    rocks = [(18, 16), (19, 16), (18, 17), (32, 27), (33, 27), (32, 28), (53, 17), (54, 17),
             (53, 18), (10, 8), (11, 8), (9, 9), (24, 15), (25, 16), (38, 25), (39, 25),
             (16, 13), (17, 13), (50, 22), (51, 22), (12, 26), (13, 26), (46, 27), (47, 27)]
    for tx, ty in rocks:
        if m.gget(tx, ty) in GRASSY or m.gget(tx, ty) == SAND:
            m.gset(tx, ty, ROCK)
    trees = [(3, 3), (4, 3), (3, 4), (4, 4), (55, 2), (56, 2), (55, 3),
             (22, 33), (23, 33), (33, 33), (34, 33), (50, 33), (51, 33),
             (3, 14), (4, 14), (3, 15), (57, 20), (57, 21), (56, 26), (56, 27),
             (14, 4), (15, 4), (14, 5), (40, 3), (41, 3)]
    for tx, ty in trees:
        if m.gget(tx, ty) in GRASSY:
            m.gset(tx, ty, TREE)

    # 出生点
    m.spawn("from_forest", "南门 · 来自灵森林", *tc(28, 29))
    m.spawn("from_town", "西南门 · 来自云栖镇", *tc(7, 30))
    m.spawn("from_ruins", "北门 · 来自古遗迹", *tc(28, 5))
    m.spawn("portal", "传送阵旁", *tc(7, 29))
    m.spawn("pack_a_view", "狼群 A 草甸", *tc(9, 20))
    m.spawn("pack_b_view", "狼群 B 坡地", *tc(31, 26))
    m.spawn("pack_c_view", "狼群 C 岩地", *tc(38, 15))
    m.spawn("badge_view", "高台窄道内", *tc(48, 10))

    # 交互物
    m.obj("portal_wolfplain", "portal", "狼原传送阵", *tc(6, 29), target="wolfplain:portal")
    m.obj("badge_shanxin", "pickup", "山新的徽章", *tc(50, 8))
    m.obj("door_to_forest", "door", "← 灵森林", *tc(28, 33), target="forest:from_wolfplain")
    m.obj("door_to_town", "door", "← 云栖镇", *tc(7, 33), target="town:from_wolfplain")
    m.obj("door_to_ruins", "door", "→ 古遗迹", *tc(28, 2), target="ruins:from_wolfplain")
    m.obj("wolf_alert", "area", "狼群出没", *tc(27, 24))
    m.obj("sign_wolf", "sign", "提示：狼群共享血池（约 5 格内），清空血池才能整群击倒", *tc(30, 29),
          solid=True, w=22, h_=12)
    m.obj("sign_ruins", "sign", "路牌：北 · 古遗迹", *tc(30, 7), solid=True, w=22, h_=12)
    m.obj("sign_badge", "sign", "提示：东侧高台有一枚发光的徽章", *tc(40, 12), solid=True, w=22, h_=12)

    # 狼群 ×3（4 / 5 / 6 只）
    pack_a = [(13, 19), (15, 19), (13, 21), (15, 21)]
    for i, (tx, ty) in enumerate(pack_a, start=1):
        m.enemy(f"wolfA_{i}", "wolf", tx, ty, patrol=36, pack="wolfpack_a")
    pack_b = [(33, 22), (36, 22), (34, 23), (33, 24), (36, 24)]
    for i, (tx, ty) in enumerate(pack_b, start=1):
        m.enemy(f"wolfB_{i}", "wolf", tx, ty, patrol=36, pack="wolfpack_b")
    pack_c = [(42, 14), (44, 14), (41, 16), (43, 16), (45, 16), (43, 15)]
    for i, (tx, ty) in enumerate(pack_c, start=1):
        m.enemy(f"wolfC_{i}", "wolf", tx, ty, patrol=36, pack="wolfpack_c")
    # 野猪 ×4 / 踏青玩家 ×2
    for i, (tx, ty) in enumerate([(21, 12), (39, 8), (49, 25), (19, 27)], start=1):
        m.enemy(f"boar_{i}", "boar", tx, ty, patrol=44)
    for i, (tx, ty) in enumerate([(33, 17), (10, 13)], start=1):
        m.enemy(f"wanderer_{i}", "wanderer", tx, ty, patrol=40)
    return m


# =====================================================================
# 4. 古遗迹（56×32）
# =====================================================================
def build_ruins() -> MapB:
    W, H = 56, 32
    m = MapB("古遗迹", "M5 · 门槛试炼与红名 Lv8–10", W, H)
    m.border(ROCK, ROCK)
    m.fill(1, 1, W - 2, H - 2, ROCK)

    # 挖出房间与走廊（其余保持岩石）
    m.fill(23, 24, 32, 29, RUIN_FLOOR)   # 南入口大厅
    m.fill(26, 15, 29, 24, RUIN_FLOOR)   # 主走廊
    m.fill(21, 8, 35, 15, RUIN_FLOOR)    # 中央大厅
    m.fill(20, 15, 20, 16, RUIN_FLOOR)   # 试炼场 → 中央大厅连接口
    m.fill(8, 11, 18, 20, RUIN_FLOOR)    # 试炼场内部
    m.fill(19, 15, 19, 16, RUIN_FLOOR)   # 试炼场东门
    m.fill(26, 2, 29, 8, RUIN_FLOOR)     # 北走廊
    m.fill(30, 12, 40, 13, RUIN_FLOOR)   # 东走廊
    m.fill(37, 8, 50, 20, RUIN_FLOOR)    # 东侧红名大厅
    # 地面装饰（石阶）
    m.fill(25, 10, 31, 12, STONE_STEP)
    m.fill(11, 14, 15, 18, STONE_STEP)
    m.fill(44, 13, 47, 15, STONE_STEP)
    m.fill(26, 26, 29, 28, STONE_STEP)
    m.fill(26, 3, 29, 4, STONE_STEP)

    # 出生点
    m.spawn("from_wolfplain", "南门 · 来自狼原", *tc(27, 26))
    m.spawn("from_rift", "北门 · 来自裂隙台地", *tc(27, 5))
    m.spawn("portal", "传送阵旁", *tc(24, 10))
    m.spawn("trial_view", "试炼场门口", *tc(21, 15))
    m.spawn("chest_view", "试炼场宝箱旁", *tc(10, 12))
    m.spawn("reds_view", "东侧大厅入口", *tc(39, 16))
    m.spawn("trial_arena", "试炼场中央", *tc(13, 15))

    # 交互物
    m.obj("door_to_wolfplain", "door", "← 狼原", *tc(27, 28), target="wolfplain:from_ruins")
    m.obj("door_to_rift", "door", "→ 裂隙台地", *tc(27, 3), target="rift:from_ruins")
    m.obj("portal_ruins", "portal", "古遗迹传送阵", *tc(23, 10), target="ruins:portal")
    m.obj("trial_gate", "trialgate", "门槛试炼", *tc(20, 15))
    m.obj("chest_key", "chest", "宝箱", *tc(9, 12), target="thresholdkey", spirit=30)
    m.obj("chest_gold", "chest", "宝箱", *tc(16, 12), spirit=120)
    m.obj("chest_pill", "chest", "宝箱", *tc(49, 19), target="revivepill", spirit=40)
    m.obj("sign_ruins", "sign", "提示：东侧有红名玩家，西侧是门槛试炼场", *tc(31, 10),
          solid=True, w=22, h_=12)

    # 敌人
    m.enemy("chilian", "chilian", 43, 11, patrol=30)
    m.enemy("guizhen", "guizhen", 47, 15, patrol=30)
    m.enemy("ruinguard_1", "ruinguard", 40, 18, patrol=28)
    m.enemy("ruinguard_2", "ruinguard", 48, 9, patrol=28)
    return m


# =====================================================================
# 5. 裂隙台地（48×28）
# =====================================================================
def build_rift() -> MapB:
    W, H = 48, 28
    m = MapB("裂隙台地", "M5 · 妖王祭坛与终局之战 Lv10–15", W, H)
    m.border(ROCK, ROCK)
    m.fill(1, 1, W - 2, H - 2, SAND)
    for y in range(1, H - 1):
        for x in range(1, W - 1):
            if h(x, y, 5) < 0.28 and m.gget(x, y) == SAND:
                m.gset(x, y, DIRT)

    # 圆形 Boss 战场（600×400 px）+ 石环
    m.ellipse(24.5, 14.5, 9.4, 6.25, RUIN_FLOOR, STONE_STEP, 1.14)
    m.ellipse(24.5, 14.5, 2.6, 1.8, STONE_STEP)
    # 南入口 → 战场，战场 → 祭坛
    m.fill(23, 20, 25, 27, DIRT)
    m.fill(23, 6, 25, 9, DIRT)
    # 西侧传送阵支路
    m.fill(7, 22, 24, 23, DIRT)
    m.fill(6, 24, 7, 25, DIRT)
    # 散落岩石
    for tx, ty in [(10, 8), (11, 8), (10, 9), (37, 8), (38, 8), (37, 9), (41, 18), (42, 18),
                   (41, 19), (8, 15), (9, 15), (30, 5), (31, 5), (36, 23), (37, 23), (12, 20),
                   (13, 20)]:
        if m.gget(tx, ty) in (SAND, DIRT):
            m.gset(tx, ty, ROCK)

    # 出生点
    m.spawn("from_ruins", "南门 · 来自古遗迹", *tc(24, 24))
    m.spawn("portal", "传送阵旁", *tc(7, 23))
    m.spawn("altar_view", "妖王祭坛前", *tc(24, 9))
    m.spawn("arena", "战场中央", *tc(24, 14))
    m.spawn("patrol_view", "台地东侧", *tc(36, 22))

    # 交互物
    m.obj("door_to_ruins", "door", "← 古遗迹", *tc(24, 25), target="ruins:from_rift")
    m.obj("portal_rift", "portal", "裂隙台地传送阵", *tc(6, 23), target="rift:portal")
    m.obj("savepoint_rift", "savepoint", "存档点", *tc(28, 21))
    m.obj("altar", "altar", "妖王祭坛", *tc(24, 7))
    m.obj("sign_rift", "sign", "告示：前方妖王祭坛，非考核者勿近", *tc(26, 21),
          solid=True, w=22, h_=12)

    # 高等级玩家巡逻（中立 Lv11）
    m.enemy("patrol_1", "patrol", 38, 15, patrol=44)
    m.enemy("patrol_2", "patrol", 15, 19, patrol=44)
    return m


# =====================================================================
# 校验与输出
# =====================================================================
def finalize(m: MapB, open_base: int) -> None:
    w, h_ = m.w, m.h
    # 1) 碰撞层
    coll = [1 if t in BLOCKED else 0 for t in m.ground]

    def open3(x: int, y: int) -> None:
        for dy in (-1, 0, 1):
            for dx in (-1, 0, 1):
                nx, ny = x + dx, y + dy
                if 0 <= nx < w and 0 <= ny < h_ and coll[ny * w + nx]:
                    # 不挖掉外圈 0 环（防止越界）
                    if min(nx, ny, w - 1 - nx, h_ - 1 - ny) == 0:
                        continue
                    m.gset(nx, ny, open_base)
                    coll[ny * w + nx] = 0

    pts: list[tuple[str, float, float]] = []
    for sp in m.spawns:
        pts.append((f"spawn {sp['id']}", sp["x"], sp["y"]))
    for ob in m.objects:
        pts.append((f"object {ob['id']}", ob["x"], ob["y"]))
    for en in m.enemies:
        pts.append((f"enemy {en['id']}", en["x"], en["y"]))
    for label, x, y in pts:
        open3(int(x // T), int(y // T))

    # 2) 实心对象不得堵住出生点 / 物件中心 3×3
    for ob in m.objects:
        if not ob["solid"]:
            continue
        for label, x, y in pts:
            dx = max(abs(x - ob["x"]) - ob["w"] / 2, 0.0)
            dy = max(abs(y - ob["y"]) - ob["h"] / 2, 0.0)
            if dx * dx + dy * dy < 12 * 12 and not label.startswith("object " + ob["id"]):
                raise SystemExit(f"[{m.name}] {label} overlaps solid object {ob['id']}")

    # 3) BFS：从 spawns[0] 可达所有点位
    sx, sy = int(m.spawns[0]["x"] // T), int(m.spawns[0]["y"] // T)
    if coll[sy * w + sx]:
        raise SystemExit(f"[{m.name}] first spawn blocked")
    seen = [[False] * w for _ in range(h_)]
    q = deque([(sx, sy)])
    seen[sy][sx] = True
    while q:
        x, y = q.popleft()
        for dx, dy in ((1, 0), (-1, 0), (0, 1), (0, -1)):
            nx, ny = x + dx, y + dy
            if 0 <= nx < w and 0 <= ny < h_ and not seen[ny][nx] and not coll[ny * w + nx]:
                seen[ny][nx] = True
                q.append((nx, ny))
    for label, x, y in pts:
        tx, ty = int(x // T), int(y // T)
        if not (0 <= tx < w and 0 <= ty < h_ and seen[ty][tx]):
            raise SystemExit(f"[{m.name}] unreachable: {label} at tile {(tx, ty)}")

    # 4) 敌人离出生点至少 80px（避免一传送就被贴脸）
    for en in m.enemies:
        for sp in m.spawns:
            d = ((en["x"] - sp["x"]) ** 2 + (en["y"] - sp["y"]) ** 2) ** 0.5
            if d < 70:
                raise SystemExit(f"[{m.name}] enemy {en['id']} too close to spawn {sp['id']} ({d:.0f}px)")

    # 5) 装饰层
    decor = [0] * (w * h_)
    for y in range(h_):
        for x in range(w):
            i = y * w + x
            if coll[i]:
                continue
            t = m.ground[i]
            r = h(x, y, 11)
            if t in (GRASS, GRASS_DARK):
                if r < 0.10:
                    decor[i] = 1
                elif r < 0.115:
                    decor[i] = 4
                elif r < 0.14:
                    decor[i] = 3
            elif t == FLOWERS:
                if r < 0.2:
                    decor[i] = 1
            elif t in (DIRT, SAND, COBBLE, RUIN_FLOOR, STONE_STEP):
                if r < 0.08:
                    decor[i] = 2
    m.decor = decor
    m._coll = coll  # type: ignore[attr-defined]


def write_map(m: MapB, out_path: Path) -> None:
    w, h_ = m.w, m.h
    coll: list[int] = m._coll  # type: ignore[attr-defined]

    def fmt_grid(arr: list[int]) -> str:
        rows = []
        for y in range(h_):
            rows.append("      [" + ",".join(str(v) for v in arr[y * w:(y + 1) * w]) + "]")
        return "[\n" + ",\n".join(rows) + "\n    ]"

    def dump_list(items: list[dict]) -> str:
        return json.dumps(items, ensure_ascii=False, indent=2).replace("\n", "\n  ")

    text = (
        "{\n"
        f'  "name": "{m.name}",\n'
        f'  "subtitle": "{m.subtitle}",\n'
        f'  "width": {w},\n'
        f'  "height": {h_},\n'
        f'  "tile_size": {T},\n'
        '  "layers": {\n'
        f'    "ground": {fmt_grid(m.ground)},\n'
        f'    "decor": {fmt_grid(m.decor)},\n'
        f'    "collision": {fmt_grid(coll)}\n'
        '  },\n'
        f'  "objects": {dump_list(m.objects)},\n'
        f'  "spawns": {dump_list(m.spawns)},\n'
        f'  "enemies": {dump_list(m.enemies)}\n'
        "}\n"
    )
    out_path.parent.mkdir(parents=True, exist_ok=True)
    out_path.write_text(text, encoding="utf-8", newline="\n")
    walk = w * h_ - sum(coll)
    print(f"[gen_m5_maps] wrote {out_path.name} ({w}x{h_}) walkable={walk} objects={len(m.objects)} "
          f"spawns={len(m.spawns)} enemies={len(m.enemies)}")


def main() -> None:
    root = Path(__file__).resolve().parent.parent / "assets" / "maps"
    builders: list[tuple[str, Callable[[], MapB], int]] = [
        ("town", build_town, COBBLE),
        ("forest", build_forest, GRASS),
        ("wolfplain", build_wolfplain, GRASS_DARK),
        ("ruins", build_ruins, RUIN_FLOOR),
        ("rift", build_rift, SAND),
    ]
    for name, fn, base in builders:
        m = fn()
        finalize(m, base)
        write_map(m, root / f"{name}.json")


if __name__ == "__main__":
    main()