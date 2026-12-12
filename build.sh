#!/bin/sh
# SPDX-FileCopyrightText: 2026 LexianDEV
# SPDX-License-Identifier: MIT
set -eu
make
if command -v i686-w64-mingw32-g++ >/dev/null; then make mfx || { echo 'MFX build unavailable on this host; see LIMITATIONS.md' >&2; exit 1; }; fi
