#!/usr/bin/env python3
# SPDX-FileCopyrightText: 2026 LexianDEV
# SPDX-License-Identifier: MIT
"""Verify Fusion SDK export ordinals in a built .mfx.

Fusion calls extension entry points **by ordinal**, not by name. A function can
be present, correctly implemented and exported by name, yet be invisible to
Fusion if its ordinal is wrong. The SDK fixes these numbers in
sdk/Extensions/Template/Ext.def.

Missing condition metadata exports were the cause of Fusion crashing the
instant a condition was selected in the Event Editor: with no
GetConditionInfos/GetConditionString/GetConditionTitle to call, Fusion acted on
a result it never received.

Usage: verify_mfx_exports.py <path-to-.mfx>
"""

import struct
import sys

# Ordinal assignments from sdk/Extensions/Template/Ext.def. These are ABI.
REQUIRED = {
    "GetInfos": 2,
    "LoadObject": 6,
    "UnloadObject": 7,
    "CreateObject": 14,
    "EditObject": 18,
    "Initialize": 25,
    "Free": 26,
    "GetObjInfos": 36,
    "CreateRunObject": 50,
    "DestroyRunObject": 51,
    "HandleRunObject": 52,
    "DisplayRunObject": 53,
    "PauseRunObject": 57,
    "ContinueRunObject": 58,
    "GetRunObjectInfos": 59,
    # Editor-time condition metadata. Fusion crashes on condition selection
    # if these are absent or misnumbered.
    "GetConditionMenu": 60,
    "GetActionMenu": 61,
    "GetExpressionMenu": 62,
    "GetConditionCodeFromMenu": 63,
    "GetActionCodeFromMenu": 64,
    "GetExpressionCodeFromMenu": 65,
    "GetConditionString": 66,
    "GetActionString": 67,
    "GetExpressionString": 68,
    "GetConditionTitle": 72,
    "GetActionTitle": 73,
    "GetExpressionTitle": 74,
    "GetConditionInfos": 75,
    "GetActionInfos": 76,
    "GetExpressionInfos": 77,
    # Expression parameter labels. Absent editor-time expression exports were
    # the cause of Fusion hanging/crashing on expression selection.
    "GetExpressionParam": 89,
    "GetRunObjectDataSize": 80,
}


def read_exports(path):
    f = open(path, "rb").read()
    pe = struct.unpack_from("<I", f, 0x3C)[0]
    if f[pe:pe + 4] != b"PE\0\0":
        raise SystemExit(f"{path}: not a PE image")
    nsec = struct.unpack_from("<H", f, pe + 6)[0]
    optsz = struct.unpack_from("<H", f, pe + 20)[0]
    magic = struct.unpack_from("<H", f, pe + 24)[0]
    expdir = pe + 24 + (96 if magic == 0x10B else 112)
    erva, _esz = struct.unpack_from("<II", f, expdir)
    if erva == 0:
        raise SystemExit(f"{path}: no export directory")

    sect = pe + 24 + optsz
    secs = []
    for i in range(nsec):
        o = sect + i * 40
        vsz, va, rsz, ptr = struct.unpack_from("<IIII", f, o + 8)
        secs.append((va, vsz, ptr, rsz))

    def r2o(rva):
        for va, vsz, ptr, rsz in secs:
            if va <= rva < va + max(vsz, rsz):
                return ptr + (rva - va)
        raise SystemExit(f"{path}: unmappable RVA {rva:#x}")

    eo = r2o(erva)
    base, _nfun, nnam, _afun, anam, aord = struct.unpack_from("<IIIIII", f, eo + 16)

    exports = {}
    for i in range(nnam):
        nrva = struct.unpack_from("<I", f, r2o(anam) + i * 4)[0]
        off = r2o(nrva)
        end = f.index(b"\0", off)
        name = f[off:end].decode()
        ordinal = struct.unpack_from("<H", f, r2o(aord) + i * 2)[0] + base
        exports[name] = ordinal
    return exports


# Entry points that must NOT be exported. Fusion decides an extension object is
# resizable purely by whether SetEditSize (@99) exists; exporting it gives the
# frame editor working resize handles. The OpenAI Object is fixed 32x32.
FORBIDDEN = {
    "SetEditSize": "object must stay fixed 32x32; exporting @99 makes it resizable",
}


def main():
    if len(sys.argv) != 2:
        raise SystemExit("usage: verify_mfx_exports.py <path-to-.mfx>")
    exports = read_exports(sys.argv[1])

    errors = []
    for name, expected in sorted(REQUIRED.items(), key=lambda kv: kv[1]):
        actual = exports.get(name)
        if actual is None:
            errors.append(f"{name} is not exported (expected ordinal {expected})")
        elif actual != expected:
            errors.append(
                f"{name} has ordinal {actual}, expected {expected}. "
                f"Fusion resolves this entry point by ordinal."
            )
        else:
            print(f"  OK  {name:26} @{expected}")

    for name, why in sorted(FORBIDDEN.items()):
        if name in exports:
            errors.append(f"{name} is exported but must not be: {why}")
        else:
            print(f"  OK  {name:26} absent (fixed-size object)")

    if errors:
        print("\nMFX export ordinal verification FAILED:\n")
        for e in errors:
            print(f"  - {e}")
        return 1

    print("\nPASS: all required Fusion SDK exports present at the correct ordinals")
    return 0


if __name__ == "__main__":
    sys.exit(main())
