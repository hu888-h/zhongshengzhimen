#!/usr/bin/env python3
"""M7-4 发布打包脚本（纯标准库）。

把 build/bin 下的发布文件整理成 dist/zhongshengzhimen-v<版本>-win64.zip：
    zhongshengzhimen-v<版本>-win64/
        zhongshengzhimen.exe
        assets/            （fonts / art / bgm / sfx / maps）
        README.md
        ../../LICENSE? 无

不会打入：saves/、settings.json、quick.json、*.tmp、zsm_tests.exe、docs/。

用法：
    python tools/package.py            # 打包
    python tools/package.py --check    # 打包后校验 zip 内容（大小 / 条目 / 禁止项）
"""
from __future__ import annotations

import argparse
import re
import sys
import zipfile
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
CMAKE = ROOT / "CMakeLists.txt"
BIN = ROOT / "build" / "bin"
DIST = ROOT / "dist"

FORBIDDEN_NAMES = {"saves", "settings.json", "quick.json", "zsm_tests.exe"}
FORBIDDEN_SUFFIXES = (".tmp",)


def read_version() -> str:
    text = CMAKE.read_text(encoding="utf-8")
    m = re.search(r"project\s*\(\s*zhongshengzhimen\s+VERSION\s+([0-9]+\.[0-9]+\.[0-9]+)", text)
    if not m:
        raise SystemExit("[package] 无法从 CMakeLists.txt 读取 VERSION")
    return m.group(1)


def collect_files() -> list[tuple[Path, str]]:
    """返回 (本地绝对路径, zip 内相对路径) 列表。"""
    exe = BIN / "zhongshengzhimen.exe"
    assets = BIN / "assets"
    readme = ROOT / "README.md"
    for p in (exe, assets, readme):
        if not p.exists():
            raise SystemExit(f"[package] 缺少发布文件：{p}（请先构建）")
    items: list[tuple[Path, str]] = [(exe, exe.name)]
    for f in sorted(assets.rglob("*")):
        if f.is_dir():
            continue
        rel = f.relative_to(assets).as_posix()
        if any(part in FORBIDDEN_NAMES for part in Path(rel).parts):
            continue
        if f.name.endswith(FORBIDDEN_SUFFIXES):
            continue
        items.append((f, f"assets/{rel}"))
    items.append((readme, "README.md"))
    return items


def main() -> int:
    ap = argparse.ArgumentParser(description="打包《众生之门》Windows 发布包")
    ap.add_argument("--check", action="store_true", help="打包后校验 zip 内容")
    ap.add_argument("-o", "--out-dir", default=str(DIST), help="输出目录（默认 dist/）")
    args = ap.parse_args()

    ver = read_version()
    out_dir = Path(args.out_dir)
    out_dir.mkdir(parents=True, exist_ok=True)
    top = f"zhongshengzhimen-v{ver}-win64"
    zip_path = out_dir / f"{top}.zip"
    items = collect_files()

    # 安全检查：禁止把存档 / 设置 / 测试程序打进发布包
    for local, rel in items:
        if any(part in FORBIDDEN_NAMES for part in Path(rel).parts) or local.name.endswith(FORBIDDEN_SUFFIXES):
            raise SystemExit(f"[package] 拒绝打包禁止项：{local}")

    with zipfile.ZipFile(zip_path, "w", compression=zipfile.ZIP_DEFLATED, compresslevel=9) as zf:
        for local, rel in items:
            zf.write(local, f"{top}/{rel}")

    raw = sum(local.stat().st_size for local, _ in items)
    size = zip_path.stat().st_size
    print(f"[package] version={ver}")
    print(f"[package] files={len(items)} raw={raw / 1024 / 1024:.2f}MB zip={size / 1024 / 1024:.2f}MB")
    print(f"[package] OK -> {zip_path}")

    if args.check:
        with zipfile.ZipFile(zip_path) as zf:
            names = zf.namelist()
            bad = [n for n in names if any(part in FORBIDDEN_NAMES for part in Path(n).parts) or n.endswith(FORBIDDEN_SUFFIXES)]
            must = [f"{top}/zhongshengzhimen.exe", f"{top}/README.md", f"{top}/assets/maps/town.json"]
            missing = [m for m in must if m not in names]
            bad_crc = zf.testzip()
            print(f"[check] entries={len(names)} must-present={len(must) - len(missing)}/{len(must)} forbidden={len(bad)} bad-crc={bad_crc or 'none'}")
            if bad or missing or bad_crc:
                print(f"[check] FAILED bad={bad} missing={missing} bad_crc={bad_crc}")
                return 1
            print("[check] OK")
    return 0


if __name__ == "__main__":
    sys.exit(main())