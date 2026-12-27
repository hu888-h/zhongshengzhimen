#!/usr/bin/env python3
"""把 assets/bgm/*.wav 转为 OGG Vorbis（M8 BGM 流式播放用）。

依赖：soundfile（libsndfile，WSL Arch 已装）。可在 WSL 中运行：
    python3 tools/convert_bgm_ogg.py            # 生成 assets/bgm/*.ogg
    python3 tools/convert_bgm_ogg.py --keep-wav # 保留原 WAV（默认转换后删除 WAV，避免发布包重复）
"""
from __future__ import annotations

import argparse
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
BGM_DIR = ROOT / "assets" / "bgm"


def main() -> int:
    ap = argparse.ArgumentParser(description="BGM WAV → OGG Vorbis")
    ap.add_argument("--keep-wav", action="store_true", help="转换后保留 WAV 文件")
    args = ap.parse_args()

    try:
        import soundfile as sf
    except Exception as e:  # pragma: no cover
        print(f"[ogg] 需要 soundfile：{e}", file=sys.stderr)
        return 1

    wavs = sorted(BGM_DIR.glob("*.wav"))
    if not wavs:
        print(f"[ogg] 没有 WAV：{BGM_DIR}")
        return 1
    total_wav = 0
    total_ogg = 0
    for wav in wavs:
        data, sr = sf.read(str(wav), dtype="float32")
        out = wav.with_suffix(".ogg")
        sf.write(str(out), data, sr, format="OGG", subtype="VORBIS")
        wb, ob = wav.stat().st_size, out.stat().st_size
        total_wav += wb
        total_ogg += ob
        print(f"[ogg] {wav.name} ({wb // 1024} KB) -> {out.name} ({ob // 1024} KB)")
        if not args.keep_wav:
            wav.unlink()
    print(f"[ogg] total {total_wav // 1024} KB -> {total_ogg // 1024} KB")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())