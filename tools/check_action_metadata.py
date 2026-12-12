#!/usr/bin/env python3
# SPDX-FileCopyrightText: 2026 LexianDEV
# SPDX-License-Identifier: MIT
"""Verify Action metadata in src/Edittime.cpp against the SDK encoding.

Fusion reads actionsInfos[] as a packed, variable-length table:

    menu, string, code, flags, nParams, [types x nParams], [titles x nParams]

Types and titles are two separate runs. EVINFO2_PARAMTITLE indexes the title
run at offset nParams past the type run, and EVINFO2_NEXT steps entries by
sizeof(eventInformations2) + nParams*2*sizeof(short). Interleaving types and
titles therefore makes Fusion read a title as a parameter type, mis-step the
whole table, and mis-describe every following action.

This checks:
  - every ACT_* code appears exactly once, in the runtime jump-table order
  - menu ids and string ids are the right ones for that action
  - parameter counts match what the runtime handler actually reads
  - parameter types are valid (never 0) and are the expected type
  - multi-parameter actions declare distinct per-parameter title strings
"""

import re
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent

PARAM_EXPSTRING = 45
PARAM_INTEGER = 5

# code -> (menu, string, [param types], needs_distinct_titles)
# Parameter counts/types below were read off the runtime handlers in
# src/Main.cpp: each parameter_string(o) call consumes one PARAM_EXPSTRING,
# and handlers taking "long p" consume one PARAM_INTEGER.
EXPECTED = {
    "ACT_SET_KEY":             ("IDMN_ACT_SETKEY",      "M_ACT_SETKEY",      [PARAM_EXPSTRING]),
    "ACT_SET_BASE":            ("IDMN_ACT_SETBASE",     "M_ACT_SETBASE",     [PARAM_EXPSTRING]),
    "ACT_SET_MODEL":           ("IDMN_ACT_SETMODEL",    "M_ACT_SETMODEL",    [PARAM_EXPSTRING]),
    "ACT_SET_INSTRUCTIONS":    ("IDMN_ACT_SETINSTR",    "M_ACT_SETINSTR",    [PARAM_EXPSTRING]),
    "ACT_SET_REASONING":       ("IDMN_ACT_SETREASON",   "M_ACT_SETREASON",   [PARAM_EXPSTRING]),
    "ACT_SET_MAXTOKENS":       ("IDMN_ACT_SETMAX",      "M_ACT_SETMAX",      [PARAM_INTEGER]),
    "ACT_SEND_TEXT":           ("IDMN_ACT_SENDTEXT",    "M_ACT_SENDTEXT",    [PARAM_EXPSTRING]),
    "ACT_SEND_RAW":            ("IDMN_ACT_SENDRAW",     "M_ACT_SENDRAW",     [PARAM_EXPSTRING]),
    "ACT_CANCEL":              ("IDMN_ACT_CANCEL",      "M_ACT_CANCEL",      []),
    "ACT_ADD_TOOL":            ("IDMN_ACT_ADDTOOL",     "M_ACT_ADDTOOL",     [PARAM_EXPSTRING] * 3),
    "ACT_REMOVE_TOOL":         ("IDMN_ACT_REMOVETOOL",  "M_ACT_REMOVETOOL",  [PARAM_EXPSTRING]),
    "ACT_CLEAR_TOOLS":         ("IDMN_ACT_CLEARTOOLS",  "M_ACT_CLEARTOOLS",  []),
    "ACT_SUBMIT_TOOL":         ("IDMN_ACT_SUBMIT",      "M_ACT_SUBMIT",      [PARAM_EXPSTRING] * 2),
    "ACT_SET_RESPONSE_SCHEMA": ("IDMN_ACT_SCHEMA",      "M_ACT_SCHEMA",      [PARAM_EXPSTRING]),
    "ACT_ENABLE_STRUCTURED":   ("IDMN_ACT_STRUCTURED",  "M_ACT_STRUCTURED",  [PARAM_INTEGER]),
    "ACT_ENABLE_HISTORY":      ("IDMN_ACT_HISTORY",     "M_ACT_HISTORY",     [PARAM_INTEGER]),
    "ACT_CLEAR_HISTORY":       ("IDMN_ACT_CLEARHISTORY", "M_ACT_CLEARHISTORY", []),
    "ACT_SET_HISTORY_LIMIT":   ("IDMN_ACT_HISTORYLIMIT", "M_ACT_HISTORYLIMIT", [PARAM_INTEGER]),
}

errors = []


def fail(msg):
    errors.append(msg)


def load_defines(path):
    text = (ROOT / path).read_text()
    return {
        m.group(1): int(m.group(2))
        for m in re.finditer(r"^#define\s+(\w+)\s+(\d+)\s*$", text, re.M)
    }


def main():
    names = load_defines("resource.h")
    names.update(load_defines("src/main.h"))
    names["PARAM_EXPSTRING"] = PARAM_EXPSTRING
    names["PARAM_INTEGER"] = PARAM_INTEGER

    src = (ROOT / "src" / "Edittime.cpp").read_text()
    m = re.search(r"short\s+actionsInfos\[\]\s*=\s*\{(.*?)\};", src, re.S)
    if not m:
        raise SystemExit("could not find actionsInfos[] in src/Edittime.cpp")

    body = re.sub(r"//[^\n]*", "", m.group(1))
    toks = [t.strip() for t in body.split(",") if t.strip()]

    vals, sym = [], []
    for t in toks:
        if re.fullmatch(r"-?\d+", t):
            vals.append(int(t))
            sym.append(t)
        elif t in names:
            vals.append(names[t])
            sym.append(t)
        else:
            raise SystemExit(f"unknown symbol in actionsInfos: {t!r}")

    # Walk the packed table exactly as EVINFO2_NEXT does.
    parsed, i = [], 0
    while i < len(vals):
        if len(vals) - i < 5:
            break  # trailing terminator
        menu, string, code, _flags, nparams = vals[i:i + 5]
        types = vals[i + 5:i + 5 + nparams]
        titles = vals[i + 5 + nparams:i + 5 + 2 * nparams]
        parsed.append({
            "menu": menu, "menu_sym": sym[i],
            "string": string, "string_sym": sym[i + 1],
            "code": code, "code_sym": sym[i + 2],
            "nparams": nparams, "types": types, "titles": titles,
        })
        i += 5 + 2 * nparams

    if len(parsed) != len(EXPECTED):
        fail(f"actionsInfos has {len(parsed)} entries, expected {len(EXPECTED)}. "
             f"A miscounted entry mis-steps every following action.")

    seen = set()
    order = list(EXPECTED.items())
    for idx, entry in enumerate(parsed):
        if idx >= len(order):
            break
        code_sym = entry["code_sym"]
        if code_sym in seen:
            fail(f"{code_sym}: duplicate action code")
        seen.add(code_sym)

        exp_code_sym, (exp_menu, exp_string, exp_types) = order[idx]
        if code_sym != exp_code_sym:
            fail(f"entry {idx}: code is {code_sym}, expected {exp_code_sym} "
                 f"(must match ActionJumps order in src/Main.cpp)")
            continue

        if entry["menu_sym"] != exp_menu:
            fail(f"{code_sym}: menu id {entry['menu_sym']}, expected {exp_menu}")
        if entry["string_sym"] != exp_string:
            fail(f"{code_sym}: string id {entry['string_sym']}, expected {exp_string}")
        if entry["nparams"] != len(exp_types):
            fail(f"{code_sym}: nParams={entry['nparams']}, expected {len(exp_types)} "
                 f"(runtime handler reads {len(exp_types)})")
            continue
        if 0 in entry["types"]:
            fail(f"{code_sym}: declares invalid parameter type 0 "
                 f"(types={entry['types']}) - types and titles are interleaved")
        if entry["types"] != exp_types:
            fail(f"{code_sym}: param types {entry['types']}, expected {exp_types}")
        if entry["nparams"] > 1:
            if any(t == 0 for t in entry["titles"]):
                fail(f"{code_sym}: has {entry['nparams']} parameters but is missing "
                     f"per-parameter title strings, so each prompt looks identical")
            elif len(set(entry["titles"])) != len(entry["titles"]):
                fail(f"{code_sym}: duplicate per-parameter title strings {entry['titles']}")

    # Editor-time entry points must exist and be exported at SDK ordinals.
    ACTION_FUNCS = {
        "GetActionMenu": 61,
        "GetActionCodeFromMenu": 64,
        "GetActionString": 67,
        "GetActionTitle": 73,
        "GetActionInfos": 76,
    }
    def_text = (ROOT / "OpenAI.def").read_text()
    def_ord = {
        mm.group(1): int(mm.group(2))
        for mm in re.finditer(r"^\s*(\w+)\s+@(\d+)\s*$", def_text, re.M)
    }
    for fn, ordinal in ACTION_FUNCS.items():
        if not re.search(r"\b" + fn + r"\s*\(", src):
            fail(f"src/Edittime.cpp: {fn} is not implemented. Without it Fusion "
                 f"cannot read action metadata and falls back to its built-in "
                 f"string table (the 'Stop torque' symptom).")
        actual = def_ord.get(fn)
        if actual is None:
            fail(f"OpenAI.def: {fn} is not exported (must be @{ordinal})")
        elif actual != ordinal:
            fail(f"OpenAI.def: {fn} is @{actual}, must be @{ordinal} "
                 f"(Fusion resolves entry points by ordinal)")

    if errors:
        print("Action metadata check FAILED:\n")
        for e in errors:
            print(f"  - {e}")
        return 1

    print(f"PASS: action metadata ({len(parsed)} actions: codes, menu ids, string ids, "
          f"param counts, param types, per-parameter titles, edit-time exports)")
    return 0


if __name__ == "__main__":
    sys.exit(main())
