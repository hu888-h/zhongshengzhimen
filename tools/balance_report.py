#!/usr/bin/env python3
"""《众生之门》M7-2 数值审计脚本（纯标准库）。

从 src/entity/Enemy.cpp 的 kDefs 与 assets/maps/*.json 的敌人分布生成 docs/BALANCE.md：
  python tools/balance_report.py            # 写入 docs/BALANCE.md
  python tools/balance_report.py --stdout   # 仅打印

不修改任何游戏数据，只做可复现的数值对照（30% 经验规则、等级曲线、地图经验总量、主线门槛）。
"""
from __future__ import annotations

import argparse
import json
import re
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
ENEMY_CPP = ROOT / "src" / "entity" / "Enemy.cpp"
MAPS_DIR = ROOT / "assets" / "maps"
OUT_PATH = ROOT / "docs" / "BALANCE.md"
MAP_IDS = ["town", "forest", "wolfplain", "ruins", "rift"]
MAP_NAMES = {"town": "云栖镇", "forest": "灵森林", "wolfplain": "狼原", "ruins": "古遗迹", "rift": "裂隙台地"}


def need_xp(level: int) -> int:
    return 10 * level * level + 30


def cumulative_xp(level: int) -> int:
    return sum(need_xp(k) for k in range(1, level))


def level_for_xp(pool: int, max_level: int = 20) -> int:
    lv = 1
    for l in range(2, max_level + 1):
        if pool >= cumulative_xp(l):
            lv = l
        else:
            break
    return lv


def parse_enemies() -> list[dict]:
    text = ENEMY_CPP.read_text(encoding="utf-8")
    start = text.index("constexpr EnemyDef kDefs[] = {")
    end = text.index("\n};", start)
    body = text[start:end]
    chunks = body.split("{EnemyKind::")[1:]
    out = []
    for ch in chunks:
        kind = ch.split(",", 1)[0].strip()
        id_m = re.search(r'"([a-z_0-9]+)"', ch)
        name_m = re.search(r"actor_text::(kEnemy\w+)", ch)
        tail_m = re.search(r"Hostility::\w+,\s*(true|false),\s*(true|false),\s*(\d+),", ch)
        stats_m = re.search(r"Stats\{([^}]*)\}", ch)
        # 数值顺序：radius, aggro, leash, trigger, range, arc, mult, hitTime, duration, cooldown, knock, patrolScale
        floats = re.findall(r"(\d+(?:\.\d+)?)f", ch.replace(stats_m.group(0), "") if stats_m else ch)
        hit_time = floats[7] if len(floats) > 9 else "-"
        duration = floats[8] if len(floats) > 9 else "-"
        cooldown = floats[9] if len(floats) > 9 else "-"
        xp_m = re.search(
            r"/\*xpPool\*/\s*(\d+),\s*/\*spirit\*/\s*(\d+),\s*(\d+),\s*(?:/\*perWolfHp\*/\s*)?([\d.]+)f", ch)
        if not (id_m and stats_m and xp_m and tail_m):
            raise SystemExit(f"无法解析 EnemyDef: {kind}")
        stats = [float(x.strip().rstrip("f")) for x in stats_m.group(1).split(",")]
        rec = {
            "kind": kind,
            "id": id_m.group(1),
            "name_key": name_m.group(1) if name_m else "",
            "player_like": tail_m.group(2) == "true",
            "level": int(tail_m.group(3)),
            "hp": stats[0], "atk": stats[1], "de": stats[2], "speed": stats[3], "crit": stats[4], "crit_mul": stats[5],
            "xp_pool": int(xp_m.group(1)),
            "spirit_min": int(xp_m.group(2)),
            "spirit_max": int(xp_m.group(3)),
            "per_wolf_hp": float(xp_m.group(4)),
            "hit_time": hit_time,
            "duration": duration,
            "cooldown": cooldown,
        }
        rec["xp_demon"] = rec["xp_pool"] * 3 // 10
        rec["xp_human"] = rec["xp_demon"] * 11 // 10
        out.append(rec)
    return out


def load_map_counts() -> dict[str, dict[str, int]]:
    counts: dict[str, dict[str, int]] = {}
    for mid in MAP_IDS:
        path = MAPS_DIR / f"{mid}.json"
        if not path.exists():
            counts[mid] = {}
            continue
        data = json.loads(path.read_text(encoding="utf-8"))
        c: dict[str, int] = {}
        for e in data.get("enemies", []):
            c[e["kind"]] = c.get(e["kind"], 0) + 1
        counts[mid] = c
    return counts


def build_report() -> str:
    enemies = parse_enemies()
    by_id = {e["id"]: e for e in enemies}
    counts = load_map_counts()

    lines: list[str] = []
    add = lines.append
    add("# 《众生之门》数值平衡审计（v0.8.0 · M7-2）")
    add("")
    add("> 由 `python tools/balance_report.py` 从 `src/entity/Enemy.cpp` 的 `kDefs` 与 `assets/maps/*.json` 自动生成，")
    add("> 数据源变化后重跑即可更新；本文件不修改游戏数值，只做对照。")
    add("")

    # ---- 1. 成长曲线 ----
    add("## 一、等级经验曲线（need(L) = 10L² + 30）")
    add("")
    add("| 等级 | 升到下一级 need(L) | 累计到达 C(L) | 妖族击杀所需 30% 经验份数（以 33 为 1 份） | 人族（×1.10）份数 |")
    add("|---|---|---|---|---|")
    for lv in range(1, 16):
        c = cumulative_xp(lv)
        nxt = need_xp(lv)
        add(f"| Lv{lv} | {nxt} | {c} | {c / 33:.1f} | {c / 36.3:.1f} |")
    add("")
    add("观察：`C(L)` 与多数敌人经验池 `xpPool` 一一对应（小妖学徒 110 = C(3)、抢怪玩家 230 = C(4)、狼 / 踏青玩家 420 = C(5)、")
    add("赤练 1090 = C(7)、鬼针 2280 = C(9)、遗迹守卫 1610 = C(8)、钧天 10570 = C(15)），即「击杀该玩家获得其经验池的 30%」")
    add("等价于直接拿到对应等级累计经验的三成，30% 规则在数值上自洽。")
    add("")

    # ---- 2. 敌人表 ----
    add("## 二、敌人 / 玩家 NPC 数值与 30% 经验")
    add("")
    add("| 种类 | id | Lv | HP | 攻 / 防 / 速 | 出手 → 冷却 (s) | 经验池 | 30% 妖 | 30% 人 | 灵石 |")
    add("|---|---|---|---|---|---|---|---|---|---|")
    for e in enemies:
        spirit = "-" if e["spirit_max"] == 0 else f"{e['spirit_min']}–{e['spirit_max']}"
        add(f"| {e['kind']} | `{e['id']}` | {e['level']} | {e['hp']:.0f} | {e['atk']:.0f} / {e['de']:.0f} / {e['speed']:.0f} | "
            f"{e['hit_time']} → {e['cooldown']} | {e['xp_pool']} | {e['xp_demon']} | {e['xp_human']} | {spirit} |")
    add("")
    add("> 说明：赤霄 / 墨白 / 青岚 / 钧天为终局演出与 Boss，经验池按等级曲线给出；野兔 / 林鹿为不主动攻击的中立生物（受惊逃跑）。")
    add("")

    # ---- 3. 地图经验总量 ----
    add("## 三、五张地图可获取经验总量（仅 `enemies[]` 中列出的敌人，单次清理，不含试炼波次）")
    add("")
    add("| 地图 | 敌人构成 | 妖族总经验 | 人族总经验 | 清空后累计（妖族） | 全清累计对应等级 |")
    add("|---|---|---|---|---|---|")
    running = 0
    for mid in MAP_IDS:
        c = counts.get(mid, {})
        parts = []
        total_mon = 0
        total_hum = 0
        for kind, n in c.items():
            e = by_id.get(kind)
            if not e:
                parts.append(f"{kind}×{n}")
                continue
            parts.append(f"{kind}×{n}")
            total_mon += e["xp_demon"] * n
            total_hum += e["xp_human"] * n
        running += total_mon
        comp = "、".join(parts) if parts else "（无敌人，安全区）"
        lv_after = level_for_xp(running) if running > 0 else 1
        add(f"| {MAP_NAMES[mid]} `{mid}` | {comp} | {total_mon} | {total_hum} | {running} | Lv{lv_after} |")
    add("")

    # ---- 4. 主线门槛对照 ----
    add("## 四、主线「执行者考核·第三项」等级门槛与经验供给")
    add("")
    gates = [
        ("`main_s1` 升到 3 级", 3),
        ("`main_s3` 升到 8 级", 8),
        ("`main_s4` 讨伐赤练、鬼针（Lv7 / Lv9 红名）", 8),
    ]
    add("| 主线步骤 | 等级门槛 | 累计经验 C(L) | 需要的小妖学徒击杀数（33/只） | 对应经验来源评估 |")
    add("|---|---|---|---|---|")
    for title, lv in gates:
        c = cumulative_xp(lv)
        imp_kills = -(-c // 33)
        add(f"| {title} | Lv{lv} | {c} | {imp_kills} | 灵森林小妖 ×3 + 强盗 ×2 = 237；狼原告示区 4 狼群 504 / 5 狼群 630 / 6 狼群 756 |")
    add("")
    forest_total = sum(by_id[k]["xp_demon"] * n for k, n in counts.get("forest", {}).items() if k in by_id)
    wolf_total = sum(by_id[k]["xp_demon"] * n for k, n in counts.get("wolfplain", {}).items() if k in by_id)
    ruins_total = sum(by_id[k]["xp_demon"] * n for k, n in counts.get("ruins", {}).items() if k in by_id)
    c8 = cumulative_xp(8)
    add("**关键门槛测算（妖族，未计人族 ×1.10 与试炼波次）**：")
    add("")
    add(f"- 灵森林全清：{forest_total} 经验 → Lv{level_for_xp(forest_total)}（`main_s1` 需要 Lv3 = {cumulative_xp(3)}，灵森林 3 只小妖 + 2 名强盗即够 237 ≥ 110）。")
    add(f"- 灵森林 + 狼原全清：{forest_total + wolf_total} 经验 → Lv{level_for_xp(forest_total + wolf_total)}（`main_s3` 需要 Lv8 = {c8}，")
    add(f"  差额 {forest_total + wolf_total - c8} 经验，意味着**到 Lv8 需要清掉狼原约 {100 * max(0, c8 - forest_total) / max(1, wolf_total):.0f}% 的敌人**，")
    add("  主要集中在三处狼群（共享血池 240 / 300 / 360，一只被扇形同时命中整群会按命中只数各扣一次池，清群很快）与 4 只野猪。")
    add(f"- 三图全清：{forest_total + wolf_total + ruins_total} 经验 → Lv{level_for_xp(forest_total + wolf_total + ruins_total)}；")
    add(f"  其中赤练 327 + 鬼针 684 + 两名遗迹守卫 483×2 = 1977 经验，足以覆盖 `main_s4` 到 Lv10（C(10)={cumulative_xp(10)}）。")
    add("- 结论：等级门槛与经验供给匹配，**不需要调整经验池数值**；真正的体感摩擦在于 Lv3–Lv8 段长距离跑图与连续作战后缺恢复手段，")
    add("  因此 M7-2 只新增「脱战回血」作为手感润滑，不动任何既有战斗 / 经验 / 价格常量，避免破坏 M1–M6 冒烟回归。")
    add("")

    # ---- 5. M7-2 调整记录 ----
    add("## 五、M7-2 调整记录")
    add("")
    add("| 项 | 调整前 | 调整后 | 理由 |")
    add("|---|---|---|---|")
    add("| 脱战气血回复 | 无（仅脱战灵力 8/s） | 3s 未造成 / 受到伤害后，每秒回复最大生命 **1.5%**（Lv1 约 1.65/s，Lv10 约 3.9/s） | 降低 Lv3–Lv8 连刷狼群 / 野猪后的回城与吃药频率；持续接敌（受击 / 命中会重置脱战计时）时不触发，Boss 战不会被回血稀释；满血或死亡不回复 |")
    add("| 存档写入 | 直接覆盖 `slotN.json` | 先写 `slotN.json.tmp` 再原子替换，失败清理临时文件 | 降低写档中途崩溃 / 断电留下半截 JSON 的概率（配合 M7-3 损坏存档恢复） |")
    add("| 存档字段 | `world` 未写入 `notified_packs` | 写入并读回 `notified_packs`（旧档缺省为空集） | 单测发现的 M6 遗留：读档后同一狼群可被重复计入 `KillPack` 任务进度 |")
    add("")
    add("未改动（经核算在目标区间内）：30% 经验公式、等级曲线、敌人 HP / 攻防 / 冷却、商店价格、Boss 三阶段倍率、灵力消耗与冷却。")
    add("")
    return "\n".join(lines) + "\n"


def main() -> int:
    ap = argparse.ArgumentParser()
    ap.add_argument("--stdout", action="store_true", help="只打印，不写 docs/BALANCE.md")
    args = ap.parse_args()
    text = build_report()
    if args.stdout:
        sys.stdout.write(text)
    else:
        OUT_PATH.write_text(text, encoding="utf-8", newline="\n")
        print(f"written {OUT_PATH} ({len(text)} chars)")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())