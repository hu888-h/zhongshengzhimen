#!/usr/bin/env python3
"""M6 美术素材生成器（PIL）：瓦片图集 / 角色精灵帧 / 道具与技能图标。

产物（写入仓库 assets/art/）：
  tileset.png        256×64   8 列 × 2 行，32px 单元，按 Tileset.h 的 TileId 0..15 顺序
  hero_xiaohei.png   432×192  9 列 × 4 行，48px 单元：行=朝向(0 下/1 左/2 右/3 上)，列=待机 0-1 / 行走 2-5 / 攻击 6-8
  hero_xiaobai.png   同上（小白）
  hero_agen.png      同上（阿根）
  hero_shanxin.png   同上（山新）
  icons.png          192×64   6 列 × 2 行，32px 单元：0-8 道具（按 ItemId 顺序）、9 传送、10 领域、11 爪击

用法：python3 tools/gen_art.py
"""
from __future__ import annotations

import os
import random
from PIL import Image, ImageDraw

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
OUT = os.path.join(ROOT, "assets", "art")
T = 32  # 瓦片 / 图标单元
CELL = 48  # 角色帧单元


def _canvas(w: int, h: int) -> tuple[Image.Image, ImageDraw.ImageDraw]:
    img = Image.new("RGBA", (w, h), (0, 0, 0, 0))
    return img, ImageDraw.Draw(img)


def _speckle(d: ImageDraw.ImageDraw, x0: int, y0: int, base: tuple[int, int, int], rng: random.Random,
             n: int = 26, amp: int = 18) -> None:
    for _ in range(n):
        px = x0 + rng.randrange(T)
        py = y0 + rng.randrange(T)
        k = rng.randint(-amp, amp)
        d.point((px, py), (max(0, min(255, base[0] + k)), max(0, min(255, base[1] + k)),
                           max(0, min(255, base[2] + k)), 255))


# ---------------------------------------------------------------------------
# 1) 瓦片图集
# ---------------------------------------------------------------------------

def draw_tile(idx: int, x0: int, y0: int, img: Image.Image, d: ImageDraw.ImageDraw, rng: random.Random) -> None:
    # 底色
    bases = {
        0: (86, 140, 84), 1: (64, 114, 70), 2: (168, 138, 96), 3: (128, 126, 118),
        4: (62, 124, 168), 5: (78, 128, 78), 6: (80, 134, 82), 7: (78, 130, 80),
        8: (80, 134, 82), 9: (104, 102, 110), 10: (98, 150, 92), 11: (150, 116, 76),
        12: (196, 180, 126), 13: (112, 108, 116), 14: (130, 126, 122), 15: (34, 66, 48),
    }
    base = bases[idx]
    d.rectangle([x0, y0, x0 + T - 1, y0 + T - 1], fill=base + (255,))

    if idx in (0, 1, 10):
        _speckle(d, x0, y0, base, rng, 30, 16)
        if idx == 10:  # Flowers：点缀小花
            for _ in range(7):
                px = x0 + rng.randint(3, T - 4)
                py = y0 + rng.randint(3, T - 4)
                col = rng.choice([(255, 214, 220), (255, 236, 150), (236, 190, 255), (255, 255, 255)])
                d.ellipse([px - 1, py - 1, px + 1, py + 1], fill=col + (255,))
                d.point((px, py + 2), (54, 104, 62, 255))
    elif idx == 2:  # Dirt
        _speckle(d, x0, y0, base, rng, 34, 22)
        for _ in range(5):
            px, py = x0 + rng.randint(4, T - 6), y0 + rng.randint(4, T - 6)
            d.ellipse([px, py, px + 2, py + 1], fill=(136, 108, 74, 255))
    elif idx == 3:  # Cobble：圆角石板
        for r in range(2):
            for c in range(2):
                ox = x0 + c * 16 + (2 if r else 0)
                oy = y0 + r * 16 + 2
                d.rounded_rectangle([ox, oy, ox + 12, oy + 11], radius=3, fill=(154, 150, 140, 255))
                d.rounded_rectangle([ox + 1, oy + 1, ox + 10, oy + 6], radius=2, fill=(170, 166, 154, 255))
        _speckle(d, x0, y0, base, rng, 10, 12)
    elif idx == 4:  # Water
        for i in range(5):
            y = y0 + 4 + i * 6
            off = (i % 2) * 5
            for x in range(x0 + off, x0 + T, 16):
                d.arc([x, y, x + 10, y + 4], 200, 340, fill=(140, 196, 232, 255))
        d.rectangle([x0, y0, x0 + T - 1, y0 + T - 1], outline=(46, 98, 144, 180))
    elif idx == 5:  # Tree
        d.rectangle([x0 + 14, y0 + 18, x0 + 18, y0 + 31], fill=(96, 68, 46, 255))
        d.ellipse([x0 + 4, y0 + 2, x0 + 20, y0 + 20], fill=(40, 96, 62, 255))
        d.ellipse([x0 + 12, y0 + 2, x0 + 28, y0 + 20], fill=(46, 108, 68, 255))
        d.ellipse([x0 + 8, y0 - 2, x0 + 24, y0 + 14], fill=(58, 126, 78, 255))
        d.ellipse([x0 + 11, y0 + 1, x0 + 18, y0 + 7], fill=(84, 152, 96, 255))
    elif idx == 6:  # Rock
        d.polygon([(x0 + 5, y0 + 27), (x0 + 10, y0 + 12), (x0 + 18, y0 + 8), (x0 + 26, y0 + 18), (x0 + 27, y0 + 27)],
                  fill=(120, 122, 126, 255))
        d.polygon([(x0 + 10, y0 + 14), (x0 + 18, y0 + 10), (x0 + 21, y0 + 18), (x0 + 13, y0 + 21)],
                  fill=(158, 160, 166, 255))
        d.line([(x0 + 18, y0 + 9), (x0 + 22, y0 + 17), (x0 + 20, y0 + 26)], fill=(86, 88, 94, 255))
    elif idx == 7:  # Bush
        for cx, cy, r in ((10, 20, 8), (20, 18, 9), (24, 24, 7), (14, 25, 7)):
            d.ellipse([x0 + cx - r, y0 + cy - r, x0 + cx + r, y0 + cy + r], fill=(46, 106, 62, 255))
        d.ellipse([x0 + 12, y0 + 10, x0 + 22, y0 + 18], fill=(74, 140, 84, 255))
        for _ in range(4):
            px, py = x0 + rng.randint(8, 24), y0 + rng.randint(14, 26)
            d.point((px, py), (232, 118, 128, 255))
    elif idx == 8:  # Fence
        for px in (5, 14, 23):
            d.rectangle([x0 + px, y0 + 8, x0 + px + 4, y0 + 29], fill=(140, 104, 66, 255))
            d.rectangle([x0 + px, y0 + 8, x0 + px + 1, y0 + 29], fill=(176, 136, 90, 255))
            d.polygon([(x0 + px, y0 + 8), (x0 + px + 2, y0 + 5), (x0 + px + 4, y0 + 8)], fill=(150, 112, 72, 255))
        d.rectangle([x0 + 2, y0 + 14, x0 + T - 2, y0 + 17], fill=(156, 118, 76, 255))
        d.rectangle([x0 + 2, y0 + 23, x0 + T - 2, y0 + 26], fill=(128, 94, 58, 255))
    elif idx == 9:  # Wall：错缝石砖
        mortar = (70, 70, 80, 255)
        d.rectangle([x0, y0, x0 + T - 1, y0 + T - 1], outline=mortar)
        for row in range(4):
            y = y0 + row * 8
            d.line([x0, y + 8, x0 + T - 1, y + 8], fill=mortar)
            off = 0 if row % 2 == 0 else 8
            for cx in range(x0 + off, x0 + T, 16):
                d.line([cx, y, cx, y + 7], fill=mortar)
        for row in range(4):
            for col in range(2):
                ox = x0 + ((col * 16 + (0 if row % 2 == 0 else 8)) % T)
                if ox + 14 > x0 + T:
                    continue
                d.line([ox + 2, y0 + row * 8 + 1, ox + 12, y0 + row * 8 + 1], fill=(126, 124, 134, 255))
    elif idx == 11:  # Bridge：木板桥面
        for i in range(4):
            y = y0 + i * 8
            d.rectangle([x0, y, x0 + T - 1, y + 7], fill=(166, 130, 86, 255) if i % 2 == 0 else (154, 118, 78, 255))
            d.line([x0, y + 7, x0 + T - 1, y + 7], fill=(108, 78, 50, 255))
        _speckle(d, x0, y0, base, rng, 10, 10)
        d.rectangle([x0, y0, x0 + 2, y0 + T - 1], fill=(118, 86, 54, 255))
        d.rectangle([x0 + T - 3, y0, x0 + T - 1, y0 + T - 1], fill=(118, 86, 54, 255))
    elif idx == 12:  # Sand
        _speckle(d, x0, y0, base, rng, 40, 18)
    elif idx == 13:  # RuinFloor：大块残破石砖 + 青苔
        for r in range(2):
            for c in range(2):
                ox, oy = x0 + c * 16, y0 + r * 16
                d.rectangle([ox, oy, ox + 15, oy + 15], fill=(124, 120, 126, 255), outline=(84, 82, 90, 255))
                d.line([ox + 1, oy + 1, ox + 14, oy + 1], fill=(142, 138, 144, 255))
        for _ in range(3):
            px, py = x0 + rng.randint(6, 26), y0 + rng.randint(6, 26)
            d.ellipse([px - 2, py - 1, px + 2, py + 1], fill=(84, 120, 84, 255))
        d.line([x0 + 4, y0 + 10, x0 + 10, y0 + 16, x0 + 8, y0 + 22], fill=(78, 76, 84, 255))
    elif idx == 14:  # StoneStep：横向台阶
        for i in range(4):
            y = y0 + i * 8
            d.rectangle([x0, y, x0 + T - 1, y + 7], fill=(146, 142, 136, 255) if i % 2 == 0 else (132, 128, 124, 255))
            d.line([x0, y + 7, x0 + T - 1, y + 7], fill=(92, 90, 88, 255))
            d.line([x0, y, x0 + T - 1, y], fill=(170, 166, 160, 255))
    elif idx == 15:  # DeepForest：浓密树冠
        _speckle(d, x0, y0, base, rng, 18, 10)
        for cx, cy, r in ((8, 10, 8), (22, 9, 9), (15, 20, 10), (26, 24, 7), (6, 25, 6)):
            d.ellipse([x0 + cx - r, y0 + cy - r, x0 + cx + r, y0 + cy + r], fill=(24, 58, 42, 255))
        d.ellipse([x0 + 10, y0 + 6, x0 + 22, y0 + 16], fill=(38, 84, 60, 255))
        d.ellipse([x0 + 13, y0 + 9, x0 + 19, y0 + 13], fill=(54, 108, 74, 255))


def gen_tileset() -> None:
    rng = random.Random(20261226)
    img, d = _canvas(256, 64)
    for idx in range(16):
        col, row = idx % 8, idx // 8
        draw_tile(idx, col * T, row * T, img, d, rng)
    img.save(os.path.join(OUT, "tileset.png"))


# ---------------------------------------------------------------------------
# 2) 角色精灵帧（48px，9 列 × 4 行）
# ---------------------------------------------------------------------------

HEROES = {
    "xiaohei": {
        "skin": (246, 220, 196), "hair": (34, 34, 44), "hair_hi": (72, 74, 92),
        "top": (44, 44, 58), "top_hi": (78, 80, 102), "bottom": (30, 30, 40),
        "acc": (124, 245, 196), "cat": True, "ears": True,
    },
    "xiaobai": {
        "skin": (252, 224, 204), "hair": (232, 240, 250), "hair_hi": (255, 255, 255),
        "top": (236, 226, 240), "top_hi": (255, 250, 255), "bottom": (196, 180, 214),
        "acc": (255, 150, 190), "twintail": True,
    },
    "agen": {
        "skin": (250, 224, 198), "hair": (44, 86, 64), "hair_hi": (72, 124, 92),
        "top": (74, 128, 92), "top_hi": (104, 160, 118), "bottom": (54, 92, 70),
        "acc": (168, 236, 150), "leaf": True,
    },
    "shanxin": {
        "skin": (252, 226, 204), "hair": (124, 84, 56), "hair_hi": (164, 120, 82),
        "top": (240, 174, 84), "top_hi": (255, 206, 120), "bottom": (190, 124, 58),
        "acc": (120, 190, 250), "buns": True,
    },
}


def draw_hero_cell(d: ImageDraw.ImageDraw, ox: int, oy: int, pal: dict, direction: int, frame: int) -> None:
    """direction: 0 下 / 1 左 / 2 右 / 3 上；frame: 0-1 idle, 2-5 walk, 6-8 attack。"""
    cx = ox + CELL // 2
    feet_y = oy + 42
    bob = 0
    lean = 0
    leg_phase = 0
    arm_fwd = 0
    if frame in (2, 3, 4, 5):
        k = frame - 2
        bob = (-2, 0, -1, 1)[k]
        leg_phase = (-3, 3, -2, 2)[k]
    elif frame in (6, 7, 8):
        k = frame - 6
        lean = (2, 4, 3)[k]
        bob = (0, -2, 0)[k]
        arm_fwd = (6, 12, 9)[k]
    elif frame == 1:
        bob = -1

    side = direction in (1, 2)
    facing_sign = -1 if direction == 1 else 1
    back = direction == 3
    fy = feet_y + bob

    # 影子
    d.ellipse([cx - 12, feet_y - 3, cx + 12, feet_y + 4], fill=(0, 0, 0, 90))

    # 腿
    lx = cx - 5 - (leg_phase if side else 0)
    rx = cx + 4 + (leg_phase if side else 0)
    d.rounded_rectangle([lx, fy - 12, lx + 6, fy], radius=2, fill=pal["bottom"] + (255,))
    d.rounded_rectangle([rx, fy - 12, rx + 6, fy], radius=2, fill=pal["bottom"] + (255,))

    bx = cx + lean * (facing_sign if side else 0)
    # 身体
    d.rounded_rectangle([bx - 9, fy - 26, bx + 9, fy - 8], radius=6, fill=pal["top"] + (255,))
    d.rounded_rectangle([bx - 6, fy - 24, bx + 1, fy - 16], radius=4, fill=pal["top_hi"] + (255,))
    d.rectangle([bx - 9, fy - 14, bx + 9, fy - 12], fill=pal["acc"] + (255,))  # 腰带

    # 手 / 爪
    hand_y = fy - 16
    if side:
        hx = bx + facing_sign * (10 + arm_fwd)
        d.ellipse([hx - 3, hand_y - 3, hx + 3, hand_y + 3], fill=pal["top_hi"] + (255,))
        if frame in (6, 7, 8):  # 爪击弧线
            ax = hx + facing_sign * 6
            d.arc([ax - 9, hand_y - 9, ax + 9, hand_y + 9], 300 if facing_sign > 0 else 120,
                  60 if facing_sign > 0 else 240, fill=pal["acc"] + (255,), width=2)
    else:
        d.ellipse([bx - 13, hand_y - 3, bx - 7, hand_y + 3], fill=pal["top"] + (255,))
        d.ellipse([bx + 7, hand_y - 3, bx + 13, hand_y + 3], fill=pal["top"] + (255,))
        if frame in (6, 7, 8):
            d.arc([bx - 12, hand_y - 2, bx + 12, hand_y + 20], 20, 160, fill=pal["acc"] + (255,), width=2)

    # 头
    hx = bx + (facing_sign * 4 if side else 0)
    hy = fy - 34
    if pal.get("cat"):  # 猫耳
        for s in (-1, 1):
            if side and s * facing_sign < 0:
                continue
            d.polygon([(hx + s * 4, hy - 8), (hx + s * 9, hy - 16 - (2 if frame in (0, 1) else 0)), (hx + s * 11, hy - 5)],
                      fill=pal["hair"] + (255,))
            d.polygon([(hx + s * 6, hy - 8), (hx + s * 9, hy - 13), (hx + s * 10, hy - 6)], fill=pal["acc"] + (200,))
    d.ellipse([hx - 11, hy - 11, hx + 11, hy + 11], fill=pal["skin"] + (255,))
    # 头发（上半覆盖 + 刘海）
    if not back:
        d.pieslice([hx - 12, hy - 13, hx + 12, hy + 7], 180, 360, fill=pal["hair"] + (255,))
        d.ellipse([hx - 12, hy - 12, hx - 2, hy + 4], fill=pal["hair"] + (255,))
        d.ellipse([hx + 2, hy - 12, hx + 12, hy + 4], fill=pal["hair"] + (255,))
        d.arc([hx - 8, hy - 12, hx + 2, hy - 2], 200, 320, fill=pal["hair_hi"] + (255,))
    else:
        d.ellipse([hx - 12, hy - 12, hx + 12, hy + 10], fill=pal["hair"] + (255,))
        d.arc([hx - 8, hy - 9, hx + 4, hy + 2], 200, 320, fill=pal["hair_hi"] + (255,))

    if pal.get("twintail"):  # 小白双马尾
        for s in (-1, 1):
            tx = hx + s * 14
            d.ellipse([tx - 4, hy - 4, tx + 4, hy + 10], fill=pal["hair"] + (255,))
            d.ellipse([tx - 2, hy + 1, tx + 2, hy + 5], fill=pal["acc"] + (255,))
    if pal.get("leaf"):
        d.ellipse([hx - 2, hy - 17, hx + 5, hy - 12], fill=pal["acc"] + (255,))
        d.line([hx + 1, hy - 17, hx + 4, hy - 20], fill=pal["hair"] + (255,))
    if pal.get("buns"):
        for s in (-1, 1):
            bxx = hx + s * 9
            d.ellipse([bxx - 4, hy - 13, bxx + 4, hy - 5], fill=pal["hair"] + (255,))
            d.ellipse([bxx - 2, hy - 11, bxx + 1, hy - 8], fill=pal["acc"] + (255,))

    # 五官（背面不画）
    if not back:
        eye_y = hy + 2
        ex_off = facing_sign * 3 if side else 0
        if side:
            exs = [hx + ex_off + 2]
        else:
            exs = [hx - 4, hx + 4]
        for ex in exs:
            if frame in (6, 7, 8):  # 攻击：眯眼
                d.line([ex - 2, eye_y, ex + 2, eye_y], fill=(30, 26, 24, 255), width=1)
            else:
                d.ellipse([ex - 2, eye_y - 3, ex + 2, eye_y + 3], fill=(30, 26, 24, 255) if not pal.get("cat") else
                          (pal["acc"] + (255,)))
                d.point((ex - 1, eye_y - 1), (255, 255, 255, 255))
        if pal.get("cat") and frame in (0, 3, 4, 5):
            pass
        # 腮红
        if not pal.get("cat"):
            for s in (-1, 1):
                if side and s * facing_sign < 0:
                    continue
                d.point((hx + s * 7 + (facing_sign * 3 if side else 0), hy + 5), (255, 160, 160, 180))

    # 小黑尾巴（猫）
    if pal.get("cat"):
        wob = (0, 1, 2, 0, 2, 1, 3, 4, 3)[frame % 9]
        tx = bx - (facing_sign * 6 if side else 0)
        ty = fy - 12
        pts = [(tx, ty), (tx - 9, ty - 2 - wob), (tx - 13, ty - 10 - wob), (tx - 9, ty - 16 - wob)]
        d.line(pts, fill=pal["hair"] + (255,), width=4, joint="curve")
        d.ellipse([pts[-1][0] - 2, pts[-1][1] - 2, pts[-1][0] + 2, pts[-1][1] + 2], fill=pal["hair"] + (255,))


def gen_hero(name: str) -> None:
    pal = HEROES[name]
    img, d = _canvas(9 * CELL, 4 * CELL)
    for row in range(4):
        for col in range(9):
            draw_hero_cell(d, col * CELL, row * CELL, pal, row, col)
    img.save(os.path.join(OUT, f"hero_{name}.png"))


# ---------------------------------------------------------------------------
# 3) 图标图集（6 列 × 2 行，32px）
# ---------------------------------------------------------------------------

def gen_icons() -> None:
    img, d = _canvas(6 * T, 2 * T)
    def cell(i: int) -> tuple[int, int]:
        return (i % 6) * T, (i // 6) * T

    # 0 回春丹：红金丹药
    x, y = cell(0)
    d.ellipse([x + 5, y + 7, x + 27, y + 27], fill=(198, 62, 58, 255))
    d.ellipse([x + 8, y + 9, x + 20, y + 17], fill=(255, 132, 112, 255))
    d.arc([x + 5, y + 7, x + 27, y + 27], 200, 340, fill=(255, 214, 110, 255), width=2)
    # 1 聚灵丹：蓝色丹药
    x, y = cell(1)
    d.ellipse([x + 5, y + 7, x + 27, y + 27], fill=(62, 122, 208, 255))
    d.ellipse([x + 8, y + 9, x + 20, y + 17], fill=(152, 208, 255, 255))
    d.arc([x + 5, y + 7, x + 27, y + 27], 200, 340, fill=(214, 236, 255, 255), width=2)
    # 2 铁爪：三道爪痕
    x, y = cell(2)
    for i, ox in enumerate((8, 14, 20)):
        d.line([(x + ox, y + 24), (x + ox + 5, y + 7)], fill=(206, 212, 224, 255), width=3)
        d.line([(x + ox + 1, y + 22), (x + ox + 5, y + 9)], fill=(255, 255, 255, 255))
    # 3 轻羽靴：靴 + 羽毛
    x, y = cell(3)
    d.rounded_rectangle([x + 8, y + 12, x + 17, y + 26], radius=3, fill=(140, 96, 60, 255))
    d.rounded_rectangle([x + 8, y + 20, x + 27, y + 27], radius=4, fill=(166, 116, 72, 255))
    d.polygon([(x + 6, y + 10), (x + 12, y + 4), (x + 10, y + 14)], fill=(180, 232, 255, 255))
    # 4 护心镜：铜镜
    x, y = cell(4)
    d.ellipse([x + 5, y + 5, x + 27, y + 27], fill=(184, 140, 72, 255))
    d.ellipse([x + 9, y + 9, x + 23, y + 23], fill=(226, 206, 150, 255))
    d.ellipse([x + 12, y + 11, x + 18, y + 16], fill=(255, 250, 232, 255))
    # 5 等级之眼：金色竖瞳
    x, y = cell(5)
    d.polygon([(x + 4, y + 16), (x + 16, y + 7), (x + 28, y + 16), (x + 16, y + 25)], fill=(244, 240, 223, 255))
    d.ellipse([x + 11, y + 10, x + 21, y + 22], fill=(255, 206, 110, 255))
    d.ellipse([x + 15, y + 12, x + 17, y + 20], fill=(38, 30, 20, 255))
    # 6 门槛钥匙
    x, y = cell(6)
    d.ellipse([x + 4, y + 9, x + 15, y + 20], outline=(226, 206, 130, 255), width=3)
    d.line([(x + 13, y + 17), (x + 27, y + 24)], fill=(226, 206, 130, 255), width=3)
    d.line([(x + 22, y + 21), (x + 22, y + 27)], fill=(226, 206, 130, 255), width=2)
    d.line([(x + 26, y + 23), (x + 26, y + 28)], fill=(226, 206, 130, 255), width=2)
    # 7 妖王令
    x, y = cell(7)
    d.rounded_rectangle([x + 8, y + 5, x + 24, y + 28], radius=3, fill=(70, 40, 90, 255))
    d.rounded_rectangle([x + 10, y + 7, x + 22, y + 26], radius=2, outline=(255, 206, 156, 255), width=1)
    d.ellipse([x + 13, y + 11, x + 19, y + 17], fill=(236, 120, 108, 255))
    d.line([(x + 13, y + 21), (x + 19, y + 21)], fill=(255, 206, 156, 255))
    # 8 山新的徽章
    x, y = cell(8)
    d.ellipse([x + 6, y + 6, x + 26, y + 26], fill=(240, 174, 84, 255))
    d.ellipse([x + 10, y + 10, x + 22, y + 22], fill=(255, 206, 120, 255))
    d.polygon([(x + 16, y + 11), (x + 21, y + 19), (x + 11, y + 19)], fill=(120, 190, 250, 255))

    # 9 传送：青色螺旋
    x, y = cell(9)
    d.arc([x + 5, y + 5, x + 27, y + 27], 20, 320, fill=(124, 245, 196, 255), width=2)
    d.arc([x + 10, y + 10, x + 22, y + 22], 120, 420, fill=(196, 255, 232, 255), width=2)
    d.ellipse([x + 14, y + 14, x + 18, y + 18], fill=(124, 245, 196, 255))
    # 10 领域：多层圆环
    x, y = cell(10)
    d.ellipse([x + 4, y + 4, x + 28, y + 28], outline=(124, 245, 196, 255), width=2)
    d.ellipse([x + 9, y + 9, x + 23, y + 23], outline=(196, 255, 232, 220), width=2)
    d.ellipse([x + 14, y + 14, x + 18, y + 18], fill=(255, 214, 110, 255))
    # 11 爪击：挥爪弧线
    x, y = cell(11)
    d.arc([x + 3, y + 3, x + 29, y + 29], 200, 330, fill=(255, 214, 110, 255), width=3)
    d.arc([x + 7, y + 6, x + 27, y + 26], 210, 320, fill=(244, 240, 223, 220), width=2)
    d.line([(x + 22, y + 9), (x + 28, y + 4)], fill=(255, 132, 112, 255), width=2)

    img.save(os.path.join(OUT, "icons.png"))


def main() -> None:
    os.makedirs(OUT, exist_ok=True)
    gen_tileset()
    for name in HEROES:
        gen_hero(name)
    gen_icons()
    print("[gen_art] wrote assets/art: tileset.png icons.png " + " ".join(f"hero_{k}.png" for k in HEROES))


if __name__ == "__main__":
    main()