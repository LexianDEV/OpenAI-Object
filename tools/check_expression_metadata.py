#!/usr/bin/env python3
# SPDX-FileCopyrightText: 2026 LexianDEV
# SPDX-License-Identifier: MIT
"""Verify Expression metadata in src/Edittime.cpp against the SDK encoding.

Expressions are a separate namespace from actions/conditions in the Fusion SDK
and they have their own traps:

1. Parameter types come from the EXPPARAM_* enum (EXPPARAM_LONG=1,
   EXPPARAM_STRING=3), NOT the PARAM_* enum used by actions
   (PARAM_EXPSTRING=45). Declaring PARAM_EXPSTRING in expressionsInfos[] makes
   the expression editor try to build a parameter control for a type that does
   not exist in the expression parameter space.

2. The return type is carried in the flags field: EXPFLAG_STRING for a string,
   EXPFLAG_DOUBLE for a float, 0 for an integer. It must agree with what the
   runtime handler actually returns / which HOF_ flag it raises.

3. Fusion reads expression metadata through dedicated editor-time exports
   resolved BY ORDINAL (sdk/Extensions/Template/Ext.def). If they are missing,
   Fusion acts on metadata it never received and the expression editor hangs or
   crashes the moment an expression is selected. This was the actual bug.

4. GetExpressionTitle has a different signature from GetAction/ConditionTitle:
   no param index.

Table layout is the same packed V2 encoding as actions:
    menu, string, code, flags, nParams, [types x nParams], [titles x nParams]
"""

import re
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent

EXPPARAM_LONG = 1
EXPPARAM_STRING = 3
EXPFLAG_STRING = 0x0001
EXPFLAG_DOUBLE = 0x0002

STR = EXPFLAG_STRING
DBL = EXPFLAG_DOUBLE
INT = 0

def function_body(src, fn):
    """Return the brace-balanced body of `long WINAPI fn(LPRDATA ...)`, or ''."""
    m = re.search(r"long\s+WINAPI\s+" + fn + r"\s*\(LPRDATA[^)]*\)\s*\{", src)
    if not m:
        return ""
    depth, i = 1, m.end()
    while i < len(src) and depth:
        depth += {"{": 1, "}": -1}.get(src[i], 0)
        i += 1
    return src[m.end():i - 1]


# code -> (menu, string, flags, [param types])
# Order must match ExpressionJumps[] in src/Main.cpp, because Fusion indexes the
# runtime jump table by expression code.
EXPECTED = {
    "EXP_RESPONSE":         ("IDMN_EXP_TEXT",      "M_EXP_TEXT",       STR, []),
    "EXP_ERROR":            ("IDMN_EXP_ERROR",     "M_EXP_ERROR",      STR, []),
    "EXP_RESPONSE_ID":      ("IDMN_EXP_ID",        "M_EXP_ID",         STR, []),
    "EXP_STATUS":           ("IDMN_EXP_STATUS",    "M_EXP_STATUS",     STR, []),
    "EXP_RAW":              ("IDMN_EXP_RAW",       "M_EXP_RAW",        STR, []),
    "EXP_TOOL_NAME":        ("IDMN_EXP_TOOLNAME",  "M_EXP_TOOLNAME",   STR, []),
    "EXP_TOOL_CALL_ID":     ("IDMN_EXP_CALLID",    "M_EXP_CALLID",     STR, []),
    "EXP_TOOL_ARGUMENTS":   ("IDMN_EXP_ARGS",      "M_EXP_ARGS",       STR, []),
    "EXP_TOOL_ARG_STRING":  ("IDMN_EXP_ARGSTRING", "M_EXP_ARGSTRING",  STR, [EXPPARAM_STRING]),
    "EXP_TOOL_ARG_NUMBER":  ("IDMN_EXP_ARGNUMBER", "M_EXP_ARGNUMBER",  DBL, [EXPPARAM_STRING]),
    "EXP_TOOL_ARG_INT":     ("IDMN_EXP_ARGINT",    "M_EXP_ARGINT",     INT, [EXPPARAM_STRING]),
    "EXP_TOOL_ARG_BOOL":    ("IDMN_EXP_ARGBOOL",   "M_EXP_ARGBOOL",    INT, [EXPPARAM_STRING]),
    "EXP_USAGE_INPUT":      ("IDMN_EXP_INPUT",     "M_EXP_INPUT",      INT, []),
    "EXP_USAGE_OUTPUT":     ("IDMN_EXP_OUTPUT",    "M_EXP_OUTPUT",     INT, []),
    "EXP_STRUCTURED_JSON":  ("IDMN_EXP_STRUCTURED", "M_EXP_STRUCTURED", STR, []),
    "EXP_HISTORY_COUNT":    ("IDMN_EXP_HISTORYCOUNT", "M_EXP_HISTORYCOUNT", INT, []),
    "EXP_HISTORY_JSON":     ("IDMN_EXP_HISTORYJSON", "M_EXP_HISTORYJSON", STR, []),
}

# Runtime handlers, in ExpressionJumps[] order, and whether each returns a
# string (must raise HOF_STRING and be declared EXPFLAG_STRING).
JUMPS = [
    ("ExpResponseText", True), ("ExpError", True), ("ExpResponseId", True),
    ("ExpStatus", True), ("ExpRaw", True), ("ExpToolName", True),
    ("ExpToolCallId", True), ("ExpToolArguments", True),
    ("ExpToolArgumentString", True), ("ExpToolArgumentNumber", False),
    ("ExpToolArgumentInt", False), ("ExpToolArgumentBool", False),
    ("ExpUsageInput", False), ("ExpUsageOutput", False),
    ("ExpStructuredJson", True),
    ("ExpHistoryCount", False), ("ExpHistoryJson", True),
]

# Editor-time expression exports and their SDK ordinals.
EXPRESSION_FUNCS = {
    "GetExpressionMenu": 62,
    "GetExpressionCodeFromMenu": 65,
    "GetExpressionString": 68,
    "GetExpressionTitle": 74,
    "GetExpressionInfos": 77,
    "GetExpressionParam": 89,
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
    names["EXPPARAM_LONG"] = EXPPARAM_LONG
    names["EXPPARAM_STRING"] = EXPPARAM_STRING
    names["EXPFLAG_STRING"] = EXPFLAG_STRING
    names["EXPFLAG_DOUBLE"] = EXPFLAG_DOUBLE
    # Action parameter type, deliberately known so we can reject it below.
    names["PARAM_EXPSTRING"] = 45

    src = (ROOT / "src" / "Edittime.cpp").read_text()
    main_src = (ROOT / "src" / "Main.cpp").read_text()

    m = re.search(r"short\s+expressionsInfos\[\]\s*=\s*\{(.*?)\};", src, re.S)
    if not m:
        raise SystemExit("could not find expressionsInfos[] in src/Edittime.cpp")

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
            raise SystemExit(f"unknown symbol in expressionsInfos: {t!r}")

    parsed, i = [], 0
    while i < len(vals):
        if len(vals) - i < 5:
            break  # trailing terminator
        menu, string, code, flags, nparams = vals[i:i + 5]
        types = vals[i + 5:i + 5 + nparams]
        type_syms = sym[i + 5:i + 5 + nparams]
        titles = vals[i + 5 + nparams:i + 5 + 2 * nparams]
        parsed.append({
            "menu_sym": sym[i], "string_sym": sym[i + 1], "code_sym": sym[i + 2],
            "flags": flags, "nparams": nparams,
            "types": types, "type_syms": type_syms, "titles": titles,
        })
        i += 5 + 2 * nparams

    if len(parsed) != len(EXPECTED):
        fail(f"expressionsInfos has {len(parsed)} entries, expected {len(EXPECTED)}. "
             f"A miscounted entry mis-steps every following expression.")

    exp_last = names.get("EXP_LAST")
    if exp_last != len(EXPECTED):
        fail(f"EXP_LAST is {exp_last}, expected {len(EXPECTED)}")

    order = list(EXPECTED.items())
    seen = set()
    for idx, entry in enumerate(parsed):
        if idx >= len(order):
            break
        code_sym = entry["code_sym"]
        if code_sym in seen:
            fail(f"{code_sym}: duplicate expression code")
        seen.add(code_sym)

        exp_code_sym, (exp_menu, exp_string, exp_flags, exp_types) = order[idx]
        if code_sym != exp_code_sym:
            fail(f"entry {idx}: code is {code_sym}, expected {exp_code_sym} "
                 f"(must match ExpressionJumps order in src/Main.cpp)")
            continue
        if entry["menu_sym"] != exp_menu:
            fail(f"{code_sym}: menu id {entry['menu_sym']}, expected {exp_menu}")
        if entry["string_sym"] != exp_string:
            fail(f"{code_sym}: string id {entry['string_sym']}, expected {exp_string}")
        if entry["flags"] != exp_flags:
            fail(f"{code_sym}: flags {entry['flags']:#x}, expected {exp_flags:#x} "
                 f"(flags carry the expression RETURN TYPE)")
        if entry["nparams"] != len(exp_types):
            fail(f"{code_sym}: nParams={entry['nparams']}, expected {len(exp_types)}")
            continue
        for ts in entry["type_syms"]:
            if ts.startswith("PARAM_"):
                fail(f"{code_sym}: uses action parameter type {ts}. Expressions must "
                     f"use EXPPARAM_* (see sdk/Inc/Cncf.h); PARAM_* values are not "
                     f"valid expression parameter types and break the expression editor.")
        if 0 in entry["types"]:
            fail(f"{code_sym}: declares invalid parameter type 0 "
                 f"(types={entry['types']}) - types and titles are interleaved")
        if entry["types"] != exp_types:
            fail(f"{code_sym}: param types {entry['types']}, expected {exp_types}")
        for t in entry["titles"]:
            if t == 0:
                fail(f"{code_sym}: parameter has no title string, so the expression "
                     f"editor prompts with an empty label")

    # Return type must agree with the runtime handler.
    jm = re.search(r"ExpressionJumps\[\]\s*\)\s*\(LPRDATA,\s*long\)\s*=\s*\{(.*?)\};",
                   main_src, re.S)
    if not jm:
        raise SystemExit("could not find ExpressionJumps[] in src/Main.cpp")
    jump_names = [t.strip() for t in re.sub(r"//[^\n]*", "", jm.group(1)).split(",") if t.strip()]
    if jump_names[-1] in ("nullptr", "NULL", "0"):
        jump_names = jump_names[:-1]
    if jump_names != [n for n, _ in JUMPS]:
        fail(f"ExpressionJumps order is {jump_names}, expected {[n for n, _ in JUMPS]}")
    else:
        for idx, (fn, returns_string) in enumerate(JUMPS):
            declared_string = parsed[idx]["flags"] & EXPFLAG_STRING if idx < len(parsed) else None
            if returns_string and not declared_string:
                fail(f"{fn} returns a string but its entry lacks EXPFLAG_STRING")
            if not returns_string and declared_string:
                fail(f"{fn} returns a number but its entry declares EXPFLAG_STRING")
            # A float is returned as its raw bits and only reads correctly if
            # the handler raises HOF_FLOAT; an integer must not raise it.
            declared_double = parsed[idx]["flags"] & EXPFLAG_DOUBLE if idx < len(parsed) else None
            sets_float = "HOF_FLOAT" in function_body(main_src, fn)
            if declared_double and not sets_float:
                fail(f"{fn} is declared EXPFLAG_DOUBLE but does not set HOF_FLOAT")
            if sets_float and not declared_double:
                fail(f"{fn} sets HOF_FLOAT but its entry lacks EXPFLAG_DOUBLE")

    # Expression parameters must be read with the expression accessors, not the
    # action-parameter macro.
    for fn, _ in JUMPS:
        m2 = re.search(r"long\s+WINAPI\s+" + fn + r"\s*\(LPRDATA[^)]*\)\s*\{(.*?)\n?\}",
                       main_src, re.S)
        if not m2:
            fail(f"src/Main.cpp: runtime handler {fn} not found")
            continue
        if "parameter_string(" in m2.group(1):
            fail(f"{fn}: uses parameter_string()/CNC_GetStringParameter, which is the "
                 f"ACTION parameter accessor. Expressions must use "
                 f"CNC_GetFirstExpressionParameter/CNC_GetNextExpressionParameter.")

    # Editor-time entry points must exist and be exported at SDK ordinals.
    def_text = (ROOT / "OpenAI.def").read_text()
    def_ord = {
        mm.group(1): int(mm.group(2))
        for mm in re.finditer(r"^\s*(\w+)\s+@(\d+)\s*$", def_text, re.M)
    }
    for fn, ordinal in EXPRESSION_FUNCS.items():
        if not re.search(r"\b" + fn + r"\s*\(", src):
            fail(f"src/Edittime.cpp: {fn} is not implemented. Without it Fusion cannot "
                 f"read expression metadata and the expression editor hangs or crashes "
                 f"when an OpenAI expression is selected.")
        actual = def_ord.get(fn)
        if actual is None:
            fail(f"OpenAI.def: {fn} is not exported (must be @{ordinal})")
        elif actual != ordinal:
            fail(f"OpenAI.def: {fn} is @{actual}, must be @{ordinal} "
                 f"(Fusion resolves entry points by ordinal)")

    # GetExpressionTitle takes no param index, unlike the action/condition form.
    tm = re.search(r"void\s+WINAPI\s+GetExpressionTitle\s*\(([^)]*)\)", src)
    if tm and len(tm.group(1).split(",")) != 4:
        fail("GetExpressionTitle must be (mv*, short code, LPTSTR, short maxLen); "
             "it has no per-parameter index (sdk/Extensions/Template/Edittime.cpp).")

    if errors:
        print("Expression metadata check FAILED:\n")
        for e in errors:
            print(f"  - {e}")
        return 1

    print(f"PASS: expression metadata ({len(parsed)} expressions: codes, menu ids, "
          f"string ids, return-type flags, param counts, EXPPARAM types, param titles, "
          f"runtime accessors, edit-time exports)")
    return 0


if __name__ == "__main__":
    sys.exit(main())
