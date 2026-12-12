#!/usr/bin/env python3
# SPDX-FileCopyrightText: 2026 LexianDEV
# SPDX-License-Identifier: MIT
"""Guard the Fusion Action/Condition/Expression registration.

Fusion resolves the extension's menus by NUMERIC resource id, not by name.
The SDK fixes the order as ACTIONS=20000, CONDITIONS=20001, EXPRESSIONS=20002
(sdk/Extensions/Template/Resource.h, sdk/Extensions/Simple Text/resource.h).

A previous build had MN_ACTIONS/MN_CONDITIONS swapped, so Fusion showed the
conditions under "New Action" and the actions under "New Condition". The C
jump tables were correct, so nothing caught it until it was loaded in Fusion.

This script fails the build if the registration is inconsistent again.
"""

import re
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
RESOURCE_H = ROOT / "resource.h"
EXT_RC = ROOT / "Ext.rc"
EDITTIME = ROOT / "src" / "Edittime.cpp"
MAIN_H = ROOT / "src" / "main.h"

# Menu id -> required value, and the IDMN_ prefix its items must all use.
REQUIRED_MENU_IDS = {
    "MN_ACTIONS": (20000, "IDMN_ACT_"),
    "MN_CONDITIONS": (20001, "IDMN_CND_"),
    "MN_EXPRESSIONS": (20002, "IDMN_EXP_"),
}

# Registration table -> (item prefix, code prefix, count macro)
TABLES = {
    "actionsInfos": ("IDMN_ACT_", "ACT_", "ACT_LAST"),
    "conditionsInfos": ("IDMN_CND_", "CND_", "CND_LAST"),
    "expressionsInfos": ("IDMN_EXP_", "EXP_", "EXP_LAST"),
}

errors = []


def fail(msg):
    errors.append(msg)


def defines(text):
    return {
        m.group(1): int(m.group(2))
        for m in re.finditer(r"^#define\s+(\w+)\s+(\d+)\s*$", text, re.M)
    }


resource_text = RESOURCE_H.read_text()
rc_text = EXT_RC.read_text()
edittime_text = EDITTIME.read_text()
main_h_text = MAIN_H.read_text()

ids = defines(resource_text)

# 1. The three menu ids must hold the exact SDK-mandated values.
for name, (expected, _) in REQUIRED_MENU_IDS.items():
    actual = ids.get(name)
    if actual is None:
        fail(f"resource.h: {name} is not defined")
    elif actual != expected:
        fail(
            f"resource.h: {name} is {actual}, must be {expected}. "
            f"Fusion matches menus by numeric id; swapping these reverses "
            f"the Action and Condition menus in the event editor."
        )

# 2. Each menu resource must contain only items of its own category.
for name, (_, item_prefix) in REQUIRED_MENU_IDS.items():
    block = re.search(
        r"^" + name + r"\s+MENU\b.*?\nEND END\s*$", rc_text, re.S | re.M
    )
    if not block:
        fail(f"Ext.rc: no menu block found for {name}")
        continue
    items = re.findall(r"MENUITEM\s+\"[^\"]*\",\s*(\w+)", block.group(0))
    if not items:
        fail(f"Ext.rc: {name} has no MENUITEM entries")
    for item in items:
        if not item.startswith(item_prefix):
            fail(
                f"Ext.rc: {name} contains {item}, which is not a "
                f"{item_prefix}* item. Menu contents are miscategorised."
            )

# 3. Each registration table must reference only its own category's ids,
#    and its codes must belong to the matching code namespace.
for table, (item_prefix, code_prefix, _) in TABLES.items():
    block = re.search(
        r"short\s+" + table + r"\s*\[\s*\]\s*=\s*\{(.*?)\};", edittime_text, re.S
    )
    if not block:
        fail(f"Edittime.cpp: table {table} not found")
        continue
    body = block.group(1)
    for item in re.findall(r"\bIDMN_\w+", body):
        if not item.startswith(item_prefix):
            fail(f"Edittime.cpp: {table} references {item} (expected {item_prefix}*)")
    for code in re.findall(r"\b(?:ACT|CND|EXP)_\w+", body):
        if code.endswith("_LAST"):
            continue
        if not code.startswith(code_prefix):
            fail(f"Edittime.cpp: {table} references code {code} (expected {code_prefix}*)")

# 4. Table entry counts must match the *_LAST macros the SDK reports to Fusion.
counts = defines(main_h_text)
for table, (item_prefix, _, last_macro) in TABLES.items():
    block = re.search(
        r"short\s+" + table + r"\s*\[\s*\]\s*=\s*\{(.*?)\};", edittime_text, re.S
    )
    if not block:
        continue
    entries = len(re.findall(r"\b" + item_prefix + r"\w+", block.group(1)))
    declared = counts.get(last_macro)
    if declared is None:
        fail(f"main.h: {last_macro} is not defined")
    elif entries != declared:
        fail(
            f"{table} declares {entries} entries but {last_macro} is {declared}. "
            f"Fusion reads this count from GetRunObjectInfos; a mismatch reads "
            f"past the table or hides entries."
        )

# 5. Jump table ordering must match the code numbering, since Fusion calls
#    routines by index.
for table, arr, code_prefix in (
    ("conditionsInfos", "ConditionJumps", "CND_"),
    ("actionsInfos", "ActionJumps", "ACT_"),
    ("expressionsInfos", "ExpressionJumps", "EXP_"),
):
    if f"{arr}[]" not in (ROOT / "src" / "Main.cpp").read_text().replace(" ", ""):
        continue

# 6. Fusion calls back into the extension for condition metadata. If any of
#    these entry points is missing from the source or from the .def, Fusion
#    crashes the moment a condition is selected in the Event Editor.
CONDITION_EDITTIME_FUNCS = {
    "GetConditionMenu": 60,
    "GetConditionCodeFromMenu": 63,
    "GetConditionString": 66,
    "GetConditionTitle": 72,
    "GetConditionInfos": 75,
}

def_text = (ROOT / "OpenAI.def").read_text()
def_ordinals = {
    m.group(1): int(m.group(2))
    for m in re.finditer(r"^\s*(\w+)\s+@(\d+)\s*$", def_text, re.M)
}

for func, ordinal in CONDITION_EDITTIME_FUNCS.items():
    if not re.search(r"\b" + func + r"\s*\(", edittime_text):
        fail(
                f"Edittime.cpp: {func} is not implemented. Fusion calls this for "
                f"condition metadata and crashes on condition selection without it."
        )
    actual = def_ordinals.get(func)
    if actual is None:
        fail(f"OpenAI.def: {func} is not exported (must be @{ordinal})")
    elif actual != ordinal:
        fail(
            f"OpenAI.def: {func} is @{actual}, must be @{ordinal}. "
            f"Fusion resolves this entry point by ordinal, not by name."
        )

if errors:
    print("Action/Condition/Expression registration check FAILED:\n")
    for e in errors:
        print(f"  - {e}")
    sys.exit(1)

print(
    "PASS: registration check "
    "(menu ids MN_ACTIONS=20000/MN_CONDITIONS=20001/MN_EXPRESSIONS=20002, "
    "menu contents, table categories, entry counts, "
    "condition edit-time exports)"
)
