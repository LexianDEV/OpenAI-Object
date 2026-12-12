#!/usr/bin/env python3
# SPDX-FileCopyrightText: 2026 LexianDEV
# SPDX-License-Identifier: MIT
"""Verify the Action/Condition/Expression menus inside a built .mfx.

tools/check_registration.py checks the *source*. This script checks the
*binary*: it walks the PE .rsrc directory of the linked MFX, decodes the
RT_MENU resources, and asserts that each menu id carries items of the right
category.

Fusion resolves the event-editor menus by numeric resource id:

    20000 -> New Action menu
    20001 -> New Condition menu
    20002 -> Expression menu

A swapped resource.h reverses the categories in Fusion while still compiling,
linking and exporting cleanly, so only an inspection of the built resource
data can prove the shipped binary is correct.

Usage: verify_mfx_menus.py <path-to-.mfx>
"""

import struct
import sys

RT_MENU = 4

MENU_IDS = {
    20000: ("New Action", ("Set ", "Send ", "Cancel", "Add ", "Remove ", "Clear ", "Submit ", "Enable ")),
    20001: ("New Condition", ("Response ", "Tool ", "On ", "Is ")),
    20002: ("Expression", ()),
}

# Items that must never appear in the Action menu, and vice versa. These are
# the exact symptoms of the reversal bug.
ACTION_MUST_NOT_CONTAIN = ("Response started", "Response completed", "Response failed", "Tool call available")
CONDITION_MUST_NOT_CONTAIN = ("Set API key", "Send text", "Cancel", "Submit tool result")


def load_rsrc(path):
    data = open(path, "rb").read()
    pe = struct.unpack_from("<I", data, 0x3C)[0]
    if data[pe:pe + 4] != b"PE\0\0":
        raise SystemExit(f"{path}: not a PE image")
    nsec = struct.unpack_from("<H", data, pe + 6)[0]
    optsz = struct.unpack_from("<H", data, pe + 20)[0]
    sect = pe + 24 + optsz
    for i in range(nsec):
        off = sect + i * 40
        name = data[off:off + 8].rstrip(b"\0").decode(errors="replace")
        _vsz, va, rsz, ptr = struct.unpack_from("<IIII", data, off + 8)
        if name == ".rsrc":
            return data[ptr:ptr + rsz], va
    raise SystemExit(f"{path}: no .rsrc section (Ext.rc was not linked in)")


def entries(blob, off):
    n_named, n_id = struct.unpack_from("<HH", blob, off + 12)
    return [
        struct.unpack_from("<II", blob, off + 16 + i * 8)
        for i in range(n_named + n_id)
    ]


def ascii_runs(raw, minlen=4):
    """Extract readable UTF-16LE runs from raw menu resource data."""
    out = []
    i = 0
    while i < len(raw) - 1:
        if 32 <= raw[i] < 127 and raw[i + 1] == 0:
            j = i
            s = ""
            while j < len(raw) - 1 and 32 <= raw[j] < 127 and raw[j + 1] == 0:
                s += chr(raw[j])
                j += 2
            if len(s) >= minlen:
                out.append(s)
            i = j
        else:
            i += 2
    return out


def main():
    if len(sys.argv) != 2:
        raise SystemExit("usage: verify_mfx_menus.py <path-to-.mfx>")
    path = sys.argv[1]
    blob, base = load_rsrc(path)

    menus = {}
    for type_id, offs in entries(blob, 0):
        if type_id != RT_MENU or not offs & 0x80000000:
            continue
        for menu_id, sub in entries(blob, offs & 0x7FFFFFFF):
            _lang, leaf = entries(blob, sub & 0x7FFFFFFF)[0]
            rva, size = struct.unpack_from("<II", blob, leaf & 0x7FFFFFFF)
            raw = blob[rva - base: rva - base + size]
            menus[menu_id] = ascii_runs(raw)

    errors = []

    for wanted, (label, _) in MENU_IDS.items():
        if wanted not in menus:
            errors.append(f"menu id {wanted} ({label}) is missing from the binary")

    for menu_id, items in sorted(menus.items()):
        label = MENU_IDS.get(menu_id, ("unknown", ()))[0]
        print(f"  menu {menu_id} ({label}): {items[:5]}")

    action_items = menus.get(20000, [])
    condition_items = menus.get(20001, [])

    for bad in ACTION_MUST_NOT_CONTAIN:
        if bad in action_items:
            errors.append(
                f"Action menu (20000) contains condition item {bad!r} - "
                f"Action/Condition menus are reversed"
            )
    for bad in CONDITION_MUST_NOT_CONTAIN:
        if bad in condition_items:
            errors.append(
                f"Condition menu (20001) contains action item {bad!r} - "
                f"Action/Condition menus are reversed"
            )

    # Positive assertions: the categories must actually hold their own items.
    if action_items and "Set API key" not in action_items:
        errors.append("Action menu (20000) does not contain 'Set API key'")
    if condition_items and "Response started" not in condition_items:
        errors.append("Condition menu (20001) does not contain 'Response started'")

    if errors:
        print("\nMFX menu verification FAILED:\n")
        for e in errors:
            print(f"  - {e}")
        return 1

    print("\nPASS: built MFX exposes Actions under 20000 and Conditions under 20001")
    return 0


if __name__ == "__main__":
    sys.exit(main())
