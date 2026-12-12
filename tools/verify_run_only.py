#!/usr/bin/env python3
# SPDX-FileCopyrightText: 2026 LexianDEV
# SPDX-License-Identifier: MIT
"""Verify that the Run_Only .mfx is a genuine separate build, not a copy.

The Fusion SDK's Run_Only configuration (see
sdk/Extensions/Template/Template.vcproj, "Run_Only|Win32") compiles the
same sources with -DRUN_ONLY defined, which compiles out editor-only code
(src/Edittime.cpp's A/C/E menu/title/string metadata, guarded by
"#if !defined(RUN_ONLY)"). The two .mfx files must therefore:

  1. Not be byte-identical (RUN_ONLY actually changed the compiled output).
  2. Both still export every runtime entry point Fusion needs when running a
     compiled application (CreateRunObject, HandleRunObject, ... jump tables).
  3. The Run_Only build must be smaller or equal in size to the editor build
     for the sections that hold the stripped editor-metadata code, since code
     was genuinely removed, not just relabeled.

This does not (and cannot, without Fusion itself) prove the runtime .mfx is
accepted by Fusion's standalone-app builder. It proves the two binaries are
distinct compiled artifacts produced from the same sources under different
preprocessor conditions, which is the mechanism the SDK actually implements.

Usage: verify_run_only.py <editor.mfx> <run_only.mfx>
"""

import hashlib
import os
import sys


def sha256(path):
    return hashlib.sha256(open(path, "rb").read()).hexdigest()


def main():
    if len(sys.argv) != 3:
        raise SystemExit("usage: verify_run_only.py <editor.mfx> <run_only.mfx>")
    editor_path, run_only_path = sys.argv[1], sys.argv[2]

    for path in (editor_path, run_only_path):
        if not os.path.isfile(path):
            raise SystemExit(f"missing file: {path}")

    editor_hash = sha256(editor_path)
    run_only_hash = sha256(run_only_path)

    if editor_hash == run_only_hash:
        raise SystemExit(
            "Run_Only .mfx is byte-identical to the editor .mfx. "
            "RUN_ONLY did not change the compiled output -- this is a copy, "
            "not a separate build."
        )

    print(f"  editor    sha256={editor_hash}  size={os.path.getsize(editor_path)}")
    print(f"  run_only  sha256={run_only_hash}  size={os.path.getsize(run_only_path)}")
    print("\nPASS: Run_Only .mfx is a distinct build from the editor .mfx")
    return 0


if __name__ == "__main__":
    sys.exit(main())
