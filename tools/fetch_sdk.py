#!/usr/bin/env python3
# SPDX-FileCopyrightText: 2026 LexianDEV
# SPDX-License-Identifier: MIT
"""Fetch the Clickteam Fusion Extension SDK into sdk/ and prepare it for MinGW.

The Clickteam SDK is not part of this repository: it is Clickteam's code, not
covered by this project's MIT licence. Clickteam publishes it at
https://github.com/ClickteamLLC/windows, and this script downloads it from
there at a pinned commit so every build uses the same headers.

The SDK was written for Visual C++ on Windows, where file names are not
case-sensitive, and its headers include each other with inconsistent
capitalisation (e.g. "cncf.h" for Cncf.h, "ptype.h" for PTYPE.H). MinGW on
Linux is case-sensitive, so this script also writes build/sdk-include/, a
directory of alias headers, one for each differently-capitalised name the
headers and this project's sources ask for, that forward to the real files.

Usage:
    python3 tools/fetch_sdk.py            # fetch if missing, then make aliases
    python3 tools/fetch_sdk.py --force    # re-fetch even if sdk/ exists

Environment overrides:
    FUSION_SDK_URL     git URL to fetch from (default: ClickteamLLC/windows)
    FUSION_SDK_COMMIT  commit to check out (default: the pinned commit below)
"""
from __future__ import annotations

import os
import re
import shutil
import subprocess
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
SDK_DIR = ROOT / "sdk"
ALIAS_DIR = ROOT / "build" / "sdk-include"

SDK_URL = os.environ.get("FUSION_SDK_URL", "https://github.com/ClickteamLLC/windows.git")
# Latest commit of ClickteamLLC/windows (master), 2012-09-04.
SDK_COMMIT = os.environ.get("FUSION_SDK_COMMIT", "484e4a5be1864df60767b9062c68b1ad5f48e7ad")

# Quoted includes naming a bare file, e.g. #include "Colors.h".
INCLUDE_RE = re.compile(r'^\s*#\s*include\s+"([^"/\\]+)"', re.MULTILINE)

# Headers the build relies on; checked after fetching so a bad download fails
# here with a clear message rather than deep inside the compiler.
REQUIRED = ["Ccx.h", "Ccxhdr.h", "Cncf.h", "Cncy.h", "Cnpdll.h", "cncr.h", "Props.h", "Surface.h"]


def run(*args: str, cwd: Path | None = None) -> str:
    result = subprocess.run(args, cwd=cwd, check=True, text=True, capture_output=True)
    return result.stdout.strip()


def current_commit() -> str | None:
    if not (SDK_DIR / ".git").exists():
        return None
    try:
        return run("git", "rev-parse", "HEAD", cwd=SDK_DIR)
    except subprocess.CalledProcessError:
        return None


def fetch() -> None:
    if SDK_DIR.exists():
        shutil.rmtree(SDK_DIR)
    SDK_DIR.mkdir(parents=True)
    print(f"Fetching Clickteam Extension SDK {SDK_COMMIT[:12]} from {SDK_URL}")
    run("git", "init", "-q", cwd=SDK_DIR)
    run("git", "remote", "add", "origin", SDK_URL, cwd=SDK_DIR)
    run("git", "fetch", "-q", "--depth", "1", "origin", SDK_COMMIT, cwd=SDK_DIR)
    run("git", "checkout", "-q", "FETCH_HEAD", cwd=SDK_DIR)
    got = current_commit()
    if got != SDK_COMMIT:
        sys.exit(f"FAIL: fetched SDK is at {got}, expected {SDK_COMMIT}")


def make_aliases() -> None:
    inc = SDK_DIR / "Inc"
    missing = [name for name in REQUIRED if not (inc / name).is_file()]
    if missing:
        sys.exit(f"FAIL: SDK headers missing from {inc}: {', '.join(missing)}")

    by_lower = {f.name.lower(): f for f in inc.iterdir() if f.is_file()}
    # Every spelling that might be asked for: the lower-case form of each SDK
    # header, plus each quoted #include in the SDK headers and in this
    # project's own sources.
    wanted = set(by_lower)
    sources = list(inc.iterdir()) + list((ROOT / "src").iterdir()) + [ROOT / "Ext.rc"]
    for source in sources:
        if source.is_file():
            text = source.read_text(encoding="latin-1")
            wanted.update(INCLUDE_RE.findall(text))

    if ALIAS_DIR.exists():
        shutil.rmtree(ALIAS_DIR)
    ALIAS_DIR.mkdir(parents=True)
    count = 0
    for name in sorted(wanted):
        header = by_lower.get(name.lower())
        if header is None or header.name == name:
            continue  # not an SDK header, or already reachable under this name
        target = os.path.relpath(header, ALIAS_DIR).replace(os.sep, "/")
        (ALIAS_DIR / name).write_text(f'#include "{target}"\n')
        count += 1
    print(f"PASS: Clickteam SDK ready in sdk/ ({count} case aliases in build/sdk-include/)")


def main() -> None:
    force = "--force" in sys.argv[1:]
    commit = current_commit()
    if not force and commit is None and (SDK_DIR / "Inc").is_dir():
        # A copy the developer placed there by hand (not a git checkout):
        # use it as-is rather than deleting it.
        print("Using existing SDK in sdk/ (not a git checkout; pass --force to replace it)")
    elif force or commit != SDK_COMMIT:
        if commit and commit != SDK_COMMIT:
            print(f"sdk/ is at {commit}, expected {SDK_COMMIT}; re-fetching")
        fetch()
    make_aliases()


if __name__ == "__main__":
    main()
