#!/usr/bin/env python3
"""生成 M2 占位音效 assets/sfx/*.wav（确定性合成；16-bit PCM 单声道 22050Hz）。

用法（在仓库根目录）：
    python3 tools/gen_sfx.py

文件名与代码中的资源 ID 对应（Assets::LoadSound("sfx.xxx", "sfx/xxx.wav")）：
    attack1 / attack2 / attack3   爪击三段挥空
    hit / crit                    命中 / 暴击
    hurt                          玩家受击
    dodge                         闪避
    enemy_attack                  敌人起手挥击
    enemy_die / player_die        敌人死亡 / 玩家死亡
    teleport / domain / heal      传送 / 领域展开 / 治愈（M4）
    ally_attack / skill           队友普攻 / 队友技能（M4）
M6 用正式素材替换，文件名保持不变。
"""

from __future__ import annotations

import math
import random
import struct
import wave
from pathlib import Path

SR = 22050
ROOT = Path(__file__).resolve().parent.parent


def clamp(v: float, lo: float = -1.0, hi: float = 1.0) -> float:
    return max(lo, min(hi, v))


def env_ad(t: float, dur: float, attack: float = 0.004, power: float = 2.0) -> float:
    """起音 attack 秒线性上升，随后 power 次幂衰减到 0。"""
    if t < 0.0 or t > dur:
        return 0.0
    a = min(1.0, t / max(attack, 1e-5))
    d = max(0.0, 1.0 - t / dur) ** power
    return a * d


def whoosh(dur: float, k0: float, k1: float, seed: int, power: float = 2.2, noise: float = 1.0) -> list[float]:
    """随时间变化的单极点低通噪声（挥空 / 布料声）。k 越大越亮。"""
    rng = random.Random(seed)
    n = int(SR * dur)
    y = 0.0
    out: list[float] = []
    for i in range(n):
        t = i / SR
        k = k0 + (k1 - k0) * (t / dur)
        x = rng.uniform(-1.0, 1.0) * noise
        y += k * (x - y)
        out.append(y * env_ad(t, dur, 0.012, power))
    return out


def thump(dur: float, f0: float, f1: float, seed: int, noise_amt: float = 0.25,
          attack: float = 0.003, power: float = 2.4, harmonic: float = 0.0) -> list[float]:
    """下滑音 + 少量噪声（打击 / 受击 / 死亡叫声）。"""
    rng = random.Random(seed)
    n = int(SR * dur)
    ph = 0.0
    out: list[float] = []
    for i in range(n):
        t = i / SR
        f = f0 + (f1 - f0) * (t / dur)
        ph += 2.0 * math.pi * f / SR
        v = math.sin(ph)
        if harmonic > 0.0:
            v += harmonic * math.sin(ph * 3.0) * 0.5
        v += noise_amt * rng.uniform(-1.0, 1.0)
        out.append(v * env_ad(t, dur, attack, power))
    return out


def ping(dur: float, freq: float, power: float = 3.0, attack: float = 0.002) -> list[float]:
    n = int(SR * dur)
    out: list[float] = []
    for i in range(n):
        t = i / SR
        out.append(math.sin(2.0 * math.pi * freq * t) * env_ad(t, dur, attack, power))
    return out


def mix(a: list[float], b: list[float], gain_b: float = 1.0) -> list[float]:
    n = max(len(a), len(b))
    out: list[float] = []
    for i in range(n):
        va = a[i] if i < len(a) else 0.0
        vb = b[i] if i < len(b) else 0.0
        out.append(va + vb * gain_b)
    return out


def write(name: str, samples: list[float], peak: float = 0.7) -> None:
    m = max(1e-9, max(abs(s) for s in samples))
    frames = b"".join(struct.pack("<h", int(clamp(s / m * peak) * 32767)) for s in samples)
    out = ROOT / "assets" / "sfx" / name
    out.parent.mkdir(parents=True, exist_ok=True)
    with wave.open(str(out), "wb") as w:
        w.setnchannels(1)
        w.setsampwidth(2)
        w.setframerate(SR)
        w.writeframes(frames)
    rel = out.relative_to(ROOT)
    print(f"[gen_sfx] wrote {rel} ({len(samples) / SR:.2f}s, {out.stat().st_size} bytes)")


def main() -> None:
    # 爪击三段：挥空噪声，二段更短更亮，三段更沉更长
    write("attack1.wav", whoosh(0.12, 0.10, 0.38, 11), 0.62)
    write("attack2.wav", whoosh(0.10, 0.14, 0.46, 12), 0.62)
    write("attack3.wav", mix(whoosh(0.24, 0.06, 0.30, 13, 1.8), thump(0.18, 150.0, 70.0, 14, 0.1, 0.004, 2.2), 0.5), 0.72)

    # 命中 / 暴击
    write("hit.wav", thump(0.13, 190.0, 68.0, 21, 0.35, 0.002, 2.6), 0.72)
    write("crit.wav", mix(thump(0.16, 240.0, 90.0, 22, 0.25, 0.002, 2.4), ping(0.16, 1240.0, 3.2), 0.45), 0.78)

    # 玩家受击 / 闪避
    write("hurt.wav", thump(0.22, 430.0, 165.0, 23, 0.20, 0.003, 1.9, 0.35), 0.7)
    write("dodge.wav", whoosh(0.17, 0.42, 0.10, 24, 1.7), 0.55)

    # 敌人起手 / 敌人死亡 / 玩家死亡
    write("enemy_attack.wav", mix(thump(0.15, 150.0, 75.0, 25, 0.42, 0.01, 2.0), whoosh(0.14, 0.10, 0.30, 26, 2.0), 0.6), 0.6)
    write("enemy_die.wav", thump(0.32, 560.0, 130.0, 27, 0.25, 0.004, 1.7, 0.2), 0.66)
    write("player_die.wav", mix(thump(0.50, 330.0, 70.0, 28, 0.14, 0.005, 1.4, 0.3), ping(0.45, 520.0, 2.0), 0.22), 0.68)

    # M4：传送 / 领域 / 治愈 / 队友普攻 / 队友技能
    write("teleport.wav", mix(whoosh(0.20, 0.50, 0.08, 31, 1.5), ping(0.18, 980.0, 2.8), 0.35), 0.6)
    write("domain.wav", mix(thump(0.55, 92.0, 44.0, 32, 0.12, 0.02, 1.6, 0.3), ping(0.50, 330.0, 1.8), 0.4), 0.7)
    write("heal.wav", mix(ping(0.35, 660.0, 2.4), ping(0.35, 990.0, 2.6), 0.6), 0.55)
    write("ally_attack.wav", whoosh(0.12, 0.30, 0.55, 33, 2.2), 0.5)
    write("skill.wav", mix(thump(0.22, 220.0, 90.0, 34, 0.2, 0.004, 2.0), ping(0.22, 520.0, 2.6), 0.45), 0.66)


if __name__ == "__main__":
    main()