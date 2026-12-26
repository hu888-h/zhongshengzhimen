#!/usr/bin/env python3
"""M6 BGM 生成器（纯标准库）：22050Hz / 16bit / 单声道 WAV，可无缝循环。

产物（写入 assets/bgm/）：
  town.wav     云栖镇 · 宁静（84 BPM，C 大调五声，约 23s）
  explore.wav  野外探索（96 BPM，A 小调，约 25s）
  boss.wav     钧天终战（138 BPM，D 小调，约 21s）

用法：python3 tools/gen_music.py
"""
from __future__ import annotations

import array
import math
import os
import random
import wave

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
OUT = os.path.join(ROOT, "assets", "bgm")
SR = 22050
TWO_PI = 2.0 * math.pi


def midi(n: float) -> float:
    return 440.0 * (2.0 ** ((n - 69.0) / 12.0))


def envelope(t: float, dur: float, attack: float, release: float, decay: float | None = None) -> float:
    if t < 0.0 or t >= dur:
        return 0.0
    a = t / attack if attack > 0.0 and t < attack else 1.0
    r = (dur - t) / release if release > 0.0 and t > dur - release else 1.0
    v = min(a, r)
    if decay is not None:
        v *= math.exp(-decay * t)
    return max(0.0, v)


def add_note(buf: list[float], start: float, dur: float, freq: float, amp: float, kind: str = "sine",
             attack: float = 0.01, release: float = 0.05, decay: float | None = None) -> None:
    i0 = int(start * SR)
    n = int(dur * SR)
    total = len(buf)
    for i in range(n):
        idx = i0 + i
        if idx < 0 or idx >= total:
            continue
        t = i / SR
        e = envelope(t, dur, attack, release, decay)
        if e <= 0.0:
            continue
        ph = TWO_PI * freq * t
        if kind == "sine":
            s = math.sin(ph)
        elif kind == "tri":
            s = (2.0 / math.pi) * math.asin(math.sin(ph))
        elif kind == "pluck":
            s = math.sin(ph) + 0.45 * math.sin(2.0 * ph) * math.exp(-6.0 * t) + 0.2 * math.sin(3.0 * ph) * math.exp(-12.0 * t)
            s *= 0.8
        elif kind == "bell":
            s = math.sin(ph) + 0.35 * math.sin(2.76 * ph) * math.exp(-4.0 * t)
            s *= 0.8
        elif kind == "pad":
            s = 0.55 * math.sin(ph) + 0.35 * math.sin(ph * 1.003) + 0.2 * math.sin(ph * 2.0)
        elif kind == "bass":
            s = 0.8 * math.sin(ph) + 0.35 * (2.0 / math.pi) * math.asin(math.sin(ph))
        else:
            s = math.sin(ph)
        buf[idx] += s * amp * e


def add_noise(buf: list[float], start: float, dur: float, amp: float, rng: random.Random, decay: float = 30.0,
              highpass: bool = True) -> None:
    i0 = int(start * SR)
    n = int(dur * SR)
    total = len(buf)
    prev = 0.0
    for i in range(n):
        idx = i0 + i
        if idx < 0 or idx >= total:
            continue
        t = i / SR
        x = rng.uniform(-1.0, 1.0)
        if highpass:
            hp = x - prev
            prev = x
            x = hp * 0.7
        buf[idx] += x * amp * math.exp(-decay * t)


def write_wav(name: str, buf: list[float], peak: float = 0.82) -> None:
    mx = max(1e-6, max(abs(v) for v in buf))
    scale = peak / mx * 32767.0
    pcm = array.array("h", (int(max(-1.0, min(1.0, v)) * scale) for v in buf))
    path = os.path.join(OUT, name)
    with wave.open(path, "wb") as w:
        w.setnchannels(1)
        w.setsampwidth(2)
        w.setframerate(SR)
        w.writeframes(pcm.tobytes())
    print(f"[gen_music] {name}: {len(buf) / SR:.2f}s")


def new_buf(seconds: float) -> list[float]:
    return [0.0] * int(round(seconds * SR))


# ---------------------------------------------------------------------------
# 1) town.wav —— C 大调五声，温暖柔和
# ---------------------------------------------------------------------------

def gen_town() -> None:
    bpm = 84.0
    beat = 60.0 / bpm
    bars = 8
    chords = [  # (根音 midi, 三和弦音)
        (48, (60, 64, 67)),  # C
        (45, (57, 60, 64)),  # Am
        (41, (53, 57, 60)),  # F
        (43, (55, 59, 62)),  # G
        (48, (60, 64, 67)),
        (45, (57, 60, 64)),
        (41, (53, 57, 60)),
        (43, (55, 59, 62)),
    ]
    # 五声旋律（每小节 4 拍，每拍 2 个八分音符；None = 留白）
    melody = [
        [72, None, 74, 76, 79, None, 76, 74],
        [72, None, 69, 72, 76, None, 72, None],
        [69, 72, 74, None, 72, 69, 67, None],
        [67, None, 69, 72, 74, None, 72, None],
        [76, None, 79, 81, 79, None, 76, 74],
        [72, None, 76, 74, 72, None, 69, None],
        [67, 69, 72, None, 74, 72, 69, None],
        [67, None, 69, 72, 74, None, 72, None],
    ]
    total = bars * 4 * beat
    buf = new_buf(total)

    for b in range(bars):
        t0 = b * 4 * beat
        root, triad = chords[b]
        # 铺底和声 pad
        for n in triad:
            add_note(buf, t0, 4 * beat, midi(n), 0.07, "pad", attack=0.35, release=0.5)
        add_note(buf, t0, 4 * beat, midi(root), 0.14, "sine", attack=0.1, release=0.4)
        # 低音：1、3 拍
        add_note(buf, t0, beat * 0.9, midi(root), 0.17, "tri", attack=0.02, release=0.2, decay=1.2)
        add_note(buf, t0 + 2 * beat, beat * 0.9, midi(root + 7), 0.12, "tri", attack=0.02, release=0.2, decay=1.5)
        # 分解和弦（8 分音符 pluck）
        arp = [triad[0], triad[1], triad[2], triad[1] + 12, triad[2], triad[1], triad[0] + 12, triad[1]]
        for i, n in enumerate(arp):
            add_note(buf, t0 + i * beat * 0.5, beat * 0.55, midi(n), 0.085, "pluck", attack=0.005, release=0.12,
                     decay=3.5)
        # 主旋律
        for i, n in enumerate(melody[b]):
            if n is None:
                continue
            add_note(buf, t0 + i * beat * 0.5, beat * 0.9, midi(n), 0.16, "bell", attack=0.008, release=0.25,
                     decay=2.6)
    write_wav("town.wav", buf)


# ---------------------------------------------------------------------------
# 2) explore.wav —— A 小调，空旷的野外
# ---------------------------------------------------------------------------

def gen_explore() -> None:
    bpm = 96.0
    beat = 60.0 / bpm
    bars = 10
    roots = [45, 40, 41, 48, 45, 40, 41, 43, 45, 45]  # A2 E2 F2 C3 A2 E2 F2 G2 A2 A2
    chords = {
        45: (57, 60, 64),  # Am
        40: (52, 55, 59),  # Em
        41: (53, 57, 60),  # F
        48: (55, 60, 64),  # C
        43: (55, 59, 62),  # G
    }
    melody = [
        [69, None, None, 72, 76, None, 74, None],
        [71, None, 67, None, 64, None, None, None],
        [72, None, 69, 72, 77, None, 76, None],
        [76, None, None, 72, 67, None, None, None],
        [69, None, 72, None, 76, 79, None, 76],
        [74, None, 71, None, 67, None, None, None],
        [72, 69, None, 72, 74, None, 77, None],
        [74, None, 71, None, 67, None, 62, None],
        [69, None, None, 72, 76, None, 72, None],
        [69, None, None, None, None, None, None, None],
    ]
    total = bars * 4 * beat
    buf = new_buf(total)
    rng = random.Random(77)
    for b in range(bars):
        t0 = b * 4 * beat
        root = roots[b]
        triad = chords[root]
        for n in triad:
            add_note(buf, t0, 4 * beat, midi(n), 0.055, "pad", attack=0.5, release=0.6)
        add_note(buf, t0, 2 * beat, midi(root), 0.16, "tri", attack=0.03, release=0.3, decay=0.8)
        add_note(buf, t0 + 2 * beat, 2 * beat, midi(root - 12 if root >= 45 else root), 0.13, "sine", attack=0.05,
                 release=0.4, decay=0.9)
        # 轻拨分解
        for i, n in enumerate((triad[0], triad[2], triad[1], triad[2])):
            add_note(buf, t0 + i * beat, beat * 1.2, midi(n), 0.06, "pluck", attack=0.004, release=0.2, decay=2.2)
        # 沙锤轻点（反拍）
        for i in (1, 3):
            add_noise(buf, t0 + i * beat, 0.08, 0.035, rng, decay=40.0)
        for i, n in enumerate(melody[b]):
            if n is None:
                continue
            add_note(buf, t0 + i * beat * 0.5, beat * 1.1, midi(n), 0.15, "pluck", attack=0.006, release=0.3,
                     decay=1.8)
    write_wav("explore.wav", buf)


# ---------------------------------------------------------------------------
# 3) boss.wav —— D 小调，急促的终局战
# ---------------------------------------------------------------------------

def gen_boss() -> None:
    bpm = 138.0
    beat = 60.0 / bpm
    bars = 12
    roots = [38, 34, 36, 38, 38, 34, 36, 38, 41, 36, 34, 38]  # D2 Bb1 C2 D2 ... F2 C2 Bb1 D2
    chords = {
        38: (62, 65, 69),  # Dm
        34: (62, 65, 70),  # Bb
        36: (60, 64, 67),  # C
        41: (60, 65, 69),  # F
    }
    lead = [  # 16 个八分音符 / 小节（None = 休止）
        [74, None, 74, 77, 76, None, 74, None, 72, None, 74, None, 69, None, 72, None],
        [74, None, 74, 77, 79, None, 77, 76, 74, None, 72, None, 70, None, 72, None],
        [76, None, 76, 79, 77, None, 76, None, 74, None, 76, None, 72, None, 74, None],
        [74, 77, 81, 77, 74, 72, 74, 77, 79, 77, 76, 74, 72, 74, 76, 77],
        [74, None, 74, 77, 76, None, 74, None, 72, None, 74, None, 69, None, 72, None],
        [74, None, 74, 77, 79, None, 77, 76, 74, None, 72, None, 70, None, 72, None],
        [79, None, 79, 76, 74, None, 72, None, 74, None, 76, None, 77, None, 79, None],
        [81, None, 79, 77, 76, 74, 72, 74, 77, None, 74, None, 72, None, 74, None],
        [77, None, 77, 81, 79, None, 77, None, 76, None, 77, None, 72, None, 76, None],
        [76, None, 76, 79, 77, None, 76, None, 74, None, 76, None, 72, None, 74, None],
        [74, None, 74, 77, 76, None, 74, None, 70, None, 72, None, 74, None, 77, None],
        [74, 72, 74, 77, 79, 81, 79, 77, 76, 74, 72, 74, 77, 76, 74, 72],
    ]
    total = bars * 4 * beat
    buf = new_buf(total)
    rng = random.Random(138)
    for b in range(bars):
        t0 = b * 4 * beat
        root = roots[b]
        triad = chords[root]
        # 低音 8 分音符驱动（根音 / 高八度交替）
        for i in range(8):
            n = root if i % 2 == 0 else root + 12
            add_note(buf, t0 + i * beat * 0.5, beat * 0.48, midi(n), 0.22, "bass", attack=0.004, release=0.03,
                     decay=4.0)
        # 鼓：底鼓 1/3 拍 + 军鼓 2/4 拍 + 踩镲 8 分
        for i in (0, 2):
            add_note(buf, t0 + i * beat, 0.14, 52.0, 0.30, "sine", attack=0.002, release=0.05, decay=18.0)
        for i in (1, 3):
            add_noise(buf, t0 + i * beat, 0.16, 0.16, rng, decay=22.0, highpass=False)
        for i in range(8):
            add_noise(buf, t0 + i * beat * 0.5, 0.045, 0.045, rng, decay=60.0)
        # 和声刺音（1 拍 / 3 拍）
        for i in (0, 2):
            for n in triad:
                add_note(buf, t0 + i * beat, beat * 0.35, midi(n), 0.055, "tri", attack=0.004, release=0.05, decay=7.0)
        # 主旋律（锯齿感 tri）
        for i, n in enumerate(lead[b]):
            if n is None:
                continue
            add_note(buf, t0 + i * beat * 0.5, beat * 0.46, midi(n), 0.15, "tri", attack=0.004, release=0.05,
                     decay=2.0)
    write_wav("boss.wav", buf)


def main() -> None:
    os.makedirs(OUT, exist_ok=True)
    gen_town()
    gen_explore()
    gen_boss()


if __name__ == "__main__":
    main()