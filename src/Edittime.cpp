// SPDX-FileCopyrightText: 2026 LexianDEV
// SPDX-License-Identifier: MIT
#include "common.h"
#include "../resource.h"

// A/C/E metadata (conditionsInfos/actionsInfos/expressionsInfos) and the
// GetCondition*/GetAction*/GetExpression* callbacks below are exported by
// fixed ORDINAL in OpenAI.def and Fusion calls them unconditionally through
// that export table -- there is no RUN_ONLY-safe way to omit them without
// also editing the .def, which the SDK's own Run_Only config does NOT do
// (verified against sdk/Extensions/Template/Template.vcproj: the
// Run_Only|Win32 configuration defines RUN_ONLY but excludes no source file
// from the build; Edittime.cpp/Runtime.cpp and every A/C/E export stay
// compiled and exported in both configs). So these stay compiled unconditionally here
// too, matching the Template exactly.
//
// Do not re-guard this block with "#if !defined(RUN_ONLY)" -- that produced
// unresolved-export linker errors (GetActionMenu, GetConditionInfos, etc.)
// against OpenAI.def when tried, which is the direct evidence this content
// is NOT what RUN_ONLY excludes.

extern "C" {

short conditionsInfos[] = {
    IDMN_CND_STARTED, M_CND_STARTED, CND_RESPONSE_STARTED, EVFLAGS_ALWAYS, 0,
    IDMN_CND_COMPLETED, M_CND_COMPLETED, CND_RESPONSE_COMPLETED, EVFLAGS_ALWAYS, 0,
    IDMN_CND_FAILED, M_CND_FAILED, CND_RESPONSE_FAILED, EVFLAGS_ALWAYS, 0,
    IDMN_CND_TOOL, M_CND_TOOL, CND_TOOL_CALL, EVFLAGS_ALWAYS, 0,
    0, 0, 0, 0, 0
};
// SDK layout per entry:
//   menu, string, code, flags, nParams, [param types x nParams], [param titles x nParams]
// Types and titles are two separate runs. They must NOT be interleaved:
// EVINFO2_PARAMTITLE indexes titles at offset nParams past the type run, so an
// interleaved table makes Fusion read a title as a parameter type (and vice
// versa). That is why the multi-parameter actions declared type 0.
short actionsInfos[] = {
    IDMN_ACT_SETKEY, M_ACT_SETKEY, ACT_SET_KEY, 0, 1, PARAM_EXPSTRING, 0,
    IDMN_ACT_SETBASE, M_ACT_SETBASE, ACT_SET_BASE, 0, 1, PARAM_EXPSTRING, 0,
    IDMN_ACT_SETMODEL, M_ACT_SETMODEL, ACT_SET_MODEL, 0, 1, PARAM_EXPSTRING, 0,
    IDMN_ACT_SETINSTR, M_ACT_SETINSTR, ACT_SET_INSTRUCTIONS, 0, 1, PARAM_EXPSTRING, 0,
    IDMN_ACT_SETREASON, M_ACT_SETREASON, ACT_SET_REASONING, 0, 1, PARAM_EXPSTRING, 0,
    IDMN_ACT_SETMAX, M_ACT_SETMAX, ACT_SET_MAXTOKENS, 0, 1, PARAM_INTEGER, 0,
    IDMN_ACT_SENDTEXT, M_ACT_SENDTEXT, ACT_SEND_TEXT, 0, 1, PARAM_EXPSTRING, 0,
    IDMN_ACT_SENDRAW, M_ACT_SENDRAW, ACT_SEND_RAW, 0, 1, PARAM_EXPSTRING, 0,
    IDMN_ACT_CANCEL, M_ACT_CANCEL, ACT_CANCEL, 0, 0,
    IDMN_ACT_ADDTOOL, M_ACT_ADDTOOL, ACT_ADD_TOOL, 0, 3,
        PARAM_EXPSTRING, PARAM_EXPSTRING, PARAM_EXPSTRING,
        M_ACTP_TOOLNAME, M_ACTP_TOOLDESC, M_ACTP_TOOLSCHEMA,
    IDMN_ACT_REMOVETOOL, M_ACT_REMOVETOOL, ACT_REMOVE_TOOL, 0, 1, PARAM_EXPSTRING, M_ACTP_TOOLNAME,
    IDMN_ACT_CLEARTOOLS, M_ACT_CLEARTOOLS, ACT_CLEAR_TOOLS, 0, 0,
    IDMN_ACT_SUBMIT, M_ACT_SUBMIT, ACT_SUBMIT_TOOL, 0, 2,
        PARAM_EXPSTRING, PARAM_EXPSTRING,
        M_ACTP_CALLID, M_ACTP_RESULT,
    IDMN_ACT_SCHEMA, M_ACT_SCHEMA, ACT_SET_RESPONSE_SCHEMA, 0, 1, PARAM_EXPSTRING, 0,
    IDMN_ACT_STRUCTURED, M_ACT_STRUCTURED, ACT_ENABLE_STRUCTURED, 0, 1, PARAM_INTEGER, 0,
    IDMN_ACT_HISTORY, M_ACT_HISTORY, ACT_ENABLE_HISTORY, 0, 1, PARAM_INTEGER, M_ACTP_ENABLED,
    IDMN_ACT_CLEARHISTORY, M_ACT_CLEARHISTORY, ACT_CLEAR_HISTORY, 0, 0,
    IDMN_ACT_HISTORYLIMIT, M_ACT_HISTORYLIMIT, ACT_SET_HISTORY_LIMIT, 0, 1, PARAM_INTEGER, M_ACTP_HISTORYLIMIT,
    0
};
// Expression parameter types come from a DIFFERENT enum than action and
// condition parameters. Actions use PARAM_* (PARAM_EXPSTRING == 45);
// expressions use EXPPARAM_* (EXPPARAM_STRING == 3, EXPPARAM_LONG == 1).
// See sdk/Inc/Cncf.h and sdk/Extensions/Template/Main.cpp expressionsInfos[].
// Declaring PARAM_EXPSTRING here made Fusion's expression editor try to build
// a parameter control for type 45, which does not exist in the expression
// parameter space.
//
// Layout is the same packed V2 table as actions:
//   menu, string, code, flags, nParams, [types x nParams], [titles x nParams]
short expressionsInfos[] = {
    IDMN_EXP_TEXT, M_EXP_TEXT, EXP_RESPONSE, EXPFLAG_STRING, 0,
    IDMN_EXP_ERROR, M_EXP_ERROR, EXP_ERROR, EXPFLAG_STRING, 0,
    IDMN_EXP_ID, M_EXP_ID, EXP_RESPONSE_ID, EXPFLAG_STRING, 0,
    IDMN_EXP_STATUS, M_EXP_STATUS, EXP_STATUS, EXPFLAG_STRING, 0,
    IDMN_EXP_RAW, M_EXP_RAW, EXP_RAW, EXPFLAG_STRING, 0,
    IDMN_EXP_TOOLNAME, M_EXP_TOOLNAME, EXP_TOOL_NAME, EXPFLAG_STRING, 0,
    IDMN_EXP_CALLID, M_EXP_CALLID, EXP_TOOL_CALL_ID, EXPFLAG_STRING, 0,
    IDMN_EXP_ARGS, M_EXP_ARGS, EXP_TOOL_ARGUMENTS, EXPFLAG_STRING, 0,
    IDMN_EXP_ARGSTRING, M_EXP_ARGSTRING, EXP_TOOL_ARG_STRING, EXPFLAG_STRING, 1, EXPPARAM_STRING, M_EXPP_ARGPATH,
    IDMN_EXP_ARGNUMBER, M_EXP_ARGNUMBER, EXP_TOOL_ARG_NUMBER, EXPFLAG_DOUBLE, 1, EXPPARAM_STRING, M_EXPP_ARGPATH,
    IDMN_EXP_ARGINT, M_EXP_ARGINT, EXP_TOOL_ARG_INT, 0, 1, EXPPARAM_STRING, M_EXPP_ARGPATH,
    IDMN_EXP_ARGBOOL, M_EXP_ARGBOOL, EXP_TOOL_ARG_BOOL, 0, 1, EXPPARAM_STRING, M_EXPP_ARGPATH,
    IDMN_EXP_INPUT, M_EXP_INPUT, EXP_USAGE_INPUT, 0, 0,
    IDMN_EXP_OUTPUT, M_EXP_OUTPUT, EXP_USAGE_OUTPUT, 0, 0,
    IDMN_EXP_STRUCTURED, M_EXP_STRUCTURED, EXP_STRUCTURED_JSON, EXPFLAG_STRING, 0,
    IDMN_EXP_HISTORYCOUNT, M_EXP_HISTORYCOUNT, EXP_HISTORY_COUNT, 0, 0,
    IDMN_EXP_HISTORYJSON, M_EXP_HISTORYJSON, EXP_HISTORY_JSON, EXPFLAG_STRING, 0,
    0
};

// ---------------------------------------------------------------------------
// Editor-time condition support
// ---------------------------------------------------------------------------
// Fusion does not read conditionsInfos[] directly. It calls back into the
// extension for every piece of condition metadata it needs. If those entry
// points are absent, Fusion dereferences a null/garbage result the moment a
// condition is selected in the Event Editor and dies.
//
// Reference: sdk/Extensions/Template/Edittime.cpp (menucpy, GetPopupMenu,
// GetEventInformations, GetCondition*).

// Copy a menu, preserving separators and nested popups.
static void menucpy(HMENU hTargetMenu, HMENU hSourceMenu) {
    int nMn = GetMenuItemCount(hSourceMenu);
    TCHAR strBuf[80];
    for (int n = 0; n < nMn; n++) {
        int id = GetMenuItemID(hSourceMenu, n);
        if (id == 0) {
            AppendMenu(hTargetMenu, MF_SEPARATOR, 0, 0L);
        } else {
            GetMenuString(hSourceMenu, n, strBuf, 80, MF_BYPOSITION);
            if (id != -1) {
                AppendMenu(hTargetMenu, GetMenuState(hSourceMenu, n, MF_BYPOSITION), id, strBuf);
            } else {
                HMENU hSubMenu = CreatePopupMenu();
                AppendMenu(hTargetMenu, MF_POPUP | MF_STRING, (UINT_PTR)hSubMenu, strBuf);
                menucpy(hSubMenu, GetSubMenu(hSourceMenu, n));
            }
        }
    }
}

// Return the first popup of a menu resource.
static HMENU GetPopupMenu(short mn) {
    HMENU hMn, hSubMenu, hPopup = NULL;
    if ((hMn = LoadMenu(hInstLib, MAKEINTRESOURCE(mn))) != NULL) {
        if ((hSubMenu = GetSubMenu(hMn, 0)) != NULL) {
            if ((hPopup = CreatePopupMenu()) != NULL)
                menucpy(hPopup, hSubMenu);
        }
        DestroyMenu(hMn);
    }
    return hPopup;
}

// Walk a V2 event table to the entry with the given code. Entries are
// variable length, so stepping must use EVINFO2_NEXT rather than indexing.
// Bounded by the table length: the SDK version has no bounds check and walks
// off the end if Fusion ever asks for an unknown code.
static LPEVENTINFOS2 GetEventInformations(LPEVENTINFOS2 eiPtr, short code, int count) {
    for (int n = 0; n < count; n++) {
        if (eiPtr->infos.code == code)
            return eiPtr;
        eiPtr = EVINFO2_NEXT(eiPtr);
    }
    return NULL;
}

HMENU WINAPI GetConditionMenu(mv* mV, fpObjInfo, LPEDATA) {
    if (IS_COMPATIBLE(mV))
        return GetPopupMenu(MN_CONDITIONS);
    return NULL;
}

// Map a menu item id back to the condition code.
short WINAPI GetConditionCodeFromMenu(mv*, short menuId) {
    LPEVENTINFOS2 eiPtr = (LPEVENTINFOS2)conditionsInfos;
    for (int n = 0; n < CND_LAST; n++) {
        if (eiPtr->menu == menuId)
            return eiPtr->infos.code;
        eiPtr = EVINFO2_NEXT(eiPtr);
    }
    return -1;
}

// The parameter/flags block Fusion uses to build the condition.
LPINFOEVENTSV2 WINAPI GetConditionInfos(mv*, short code) {
    LPEVENTINFOS2 eiPtr = GetEventInformations((LPEVENTINFOS2)conditionsInfos, code, CND_LAST);
    return eiPtr != NULL ? &eiPtr->infos : NULL;
}

// The text shown for the condition in the event editor.
void WINAPI GetConditionString(mv* mV, short code, LPTSTR strPtr, short maxLen) {
    if (strPtr == NULL || maxLen <= 0)
        return;
    *strPtr = 0;
    if (!IS_COMPATIBLE(mV))
        return;
    LPEVENTINFOS2 eiPtr = GetEventInformations((LPEVENTINFOS2)conditionsInfos, code, CND_LAST);
    if (eiPtr != NULL)
        LoadString(hInstLib, eiPtr->string, strPtr, maxLen);
}

// Title of the parameter dialog. These conditions take no parameters, so this
// falls through to the menu text, matching the SDK behaviour.
void WINAPI GetConditionTitle(mv*, short code, short param, LPTSTR strBuf, short maxLen) {
    if (strBuf == NULL || maxLen <= 0)
        return;
    *strBuf = 0;
    LPEVENTINFOS2 eiPtr = GetEventInformations((LPEVENTINFOS2)conditionsInfos, code, CND_LAST);
    if (eiPtr == NULL)
        return;
    if (param >= 0 && param < eiPtr->infos.nParams) {
        short strID = EVINFO2_PARAMTITLE(eiPtr, param);
        if (strID != 0) {
            LoadString(hInstLib, strID, strBuf, maxLen);
            return;
        }
    }
    HMENU hMn = LoadMenu(hInstLib, MAKEINTRESOURCE(MN_CONDITIONS));
    if (hMn != NULL) {
        GetMenuString(hMn, eiPtr->menu, strBuf, maxLen, MF_BYCOMMAND);
        DestroyMenu(hMn);
    }
}

// ---------------------------------------------------------------------------
// Editor-time action support
// ---------------------------------------------------------------------------
// Same mechanism as the conditions above: Fusion asks the extension for every
// piece of action metadata. With these callbacks missing, Fusion could not
// retrieve our action names and fell back to its own internal string table,
// which is why every action displayed as the unrelated built-in "Stop torque"
// and why no action ever showed a parameter dialog.

HMENU WINAPI GetActionMenu(mv* mV, fpObjInfo, LPEDATA) {
    if (IS_COMPATIBLE(mV))
        return GetPopupMenu(MN_ACTIONS);
    return NULL;
}

// Map a menu item id back to the action code.
short WINAPI GetActionCodeFromMenu(mv*, short menuId) {
    LPEVENTINFOS2 eiPtr = (LPEVENTINFOS2)actionsInfos;
    for (int n = 0; n < ACT_LAST; n++) {
        if (eiPtr->menu == menuId)
            return eiPtr->infos.code;
        eiPtr = EVINFO2_NEXT(eiPtr);
    }
    return -1;
}

// The parameter descriptor block. This is what tells Fusion how many
// parameters to prompt for, and of which types.
LPINFOEVENTSV2 WINAPI GetActionInfos(mv*, short code) {
    LPEVENTINFOS2 eiPtr = GetEventInformations((LPEVENTINFOS2)actionsInfos, code, ACT_LAST);
    return eiPtr != NULL ? &eiPtr->infos : NULL;
}

// The text shown for the action in the event editor.
void WINAPI GetActionString(mv* mV, short code, LPTSTR strPtr, short maxLen) {
    if (strPtr == NULL || maxLen <= 0)
        return;
    *strPtr = 0;
    if (!IS_COMPATIBLE(mV))
        return;
    LPEVENTINFOS2 eiPtr = GetEventInformations((LPEVENTINFOS2)actionsInfos, code, ACT_LAST);
    if (eiPtr != NULL)
        LoadString(hInstLib, eiPtr->string, strPtr, maxLen);
}

// Title of each parameter's entry dialog. Uses the per-parameter title string
// when one is declared in actionsInfos, otherwise falls back to the menu text
// as the SDK does.
void WINAPI GetActionTitle(mv*, short code, short param, LPTSTR strBuf, short maxLen) {
    if (strBuf == NULL || maxLen <= 0)
        return;
    *strBuf = 0;
    LPEVENTINFOS2 eiPtr = GetEventInformations((LPEVENTINFOS2)actionsInfos, code, ACT_LAST);
    if (eiPtr == NULL)
        return;
    if (param >= 0 && param < eiPtr->infos.nParams) {
        short strID = EVINFO2_PARAMTITLE(eiPtr, param);
        if (strID != 0) {
            LoadString(hInstLib, strID, strBuf, maxLen);
            return;
        }
    }
    HMENU hMn = LoadMenu(hInstLib, MAKEINTRESOURCE(MN_ACTIONS));
    if (hMn != NULL) {
        GetMenuString(hMn, eiPtr->menu, strBuf, maxLen, MF_BYCOMMAND);
        DestroyMenu(hMn);
    }
}

// ---------------------------------------------------------------------------
// Editor-time expression support
// ---------------------------------------------------------------------------
// These were entirely absent. Exactly like the earlier condition crash, Fusion
// resolves expression metadata through these exports (by ORDINAL, see
// sdk/Extensions/Template/Ext.def @62/@65/@68/@74/@77/@89). With none of them
// present, selecting an OpenAI expression left Fusion acting on metadata it
// never received, so the expression editor hung or died.

HMENU WINAPI GetExpressionMenu(mv* mV, fpObjInfo, LPEDATA) {
    if (IS_COMPATIBLE(mV))
        return GetPopupMenu(MN_EXPRESSIONS);
    return NULL;
}

// Map a menu item id back to the expression code.
short WINAPI GetExpressionCodeFromMenu(mv*, short menuId) {
    LPEVENTINFOS2 eiPtr = (LPEVENTINFOS2)expressionsInfos;
    for (int n = 0; n < EXP_LAST; n++) {
        if (eiPtr->menu == menuId)
            return eiPtr->infos.code;
        eiPtr = EVINFO2_NEXT(eiPtr);
    }
    return -1;
}

// Flags (EXPFLAG_STRING/EXPFLAG_DOUBLE) and parameter descriptors. This is
// what tells Fusion the expression's RETURN TYPE and how many parameters to
// ask for.
LPINFOEVENTSV2 WINAPI GetExpressionInfos(mv*, short code) {
    LPEVENTINFOS2 eiPtr = GetEventInformations((LPEVENTINFOS2)expressionsInfos, code, EXP_LAST);
    return eiPtr != NULL ? &eiPtr->infos : NULL;
}

// The "Name$(" text inserted into the expression edit box.
void WINAPI GetExpressionString(mv* mV, short code, LPTSTR strPtr, short maxLen) {
    if (strPtr == NULL || maxLen <= 0)
        return;
    *strPtr = 0;
    if (!IS_COMPATIBLE(mV))
        return;
    LPEVENTINFOS2 eiPtr = GetEventInformations((LPEVENTINFOS2)expressionsInfos, code, EXP_LAST);
    if (eiPtr != NULL)
        LoadString(hInstLib, eiPtr->string, strPtr, maxLen);
}

// Note the signature: GetExpressionTitle has NO param index, unlike the
// action/condition variants (sdk/Extensions/Template/Edittime.cpp:1118).
void WINAPI GetExpressionTitle(mv*, short code, LPTSTR strBuf, short maxLen) {
    if (strBuf == NULL || maxLen <= 0)
        return;
    *strBuf = 0;
    LPEVENTINFOS2 eiPtr = GetEventInformations((LPEVENTINFOS2)expressionsInfos, code, EXP_LAST);
    if (eiPtr == NULL)
        return;
    if (eiPtr->infos.nParams > 0) {
        short strID = EVINFO2_PARAMTITLE(eiPtr, 0);
        if (strID != 0) {
            LoadString(hInstLib, strID, strBuf, maxLen);
            return;
        }
    }
    HMENU hMn = LoadMenu(hInstLib, MAKEINTRESOURCE(MN_EXPRESSIONS));
    if (hMn != NULL) {
        GetMenuString(hMn, eiPtr->menu, strBuf, maxLen, MF_BYCOMMAND);
        DestroyMenu(hMn);
    }
}

// Per-parameter label shown in the expression editor's parameter prompt.
void WINAPI GetExpressionParam(mv*, short code, short param, LPTSTR strBuf, short maxLen) {
    if (strBuf == NULL || maxLen <= 0)
        return;
    *strBuf = 0;
    LPEVENTINFOS2 eiPtr = GetEventInformations((LPEVENTINFOS2)expressionsInfos, code, EXP_LAST);
    if (eiPtr == NULL)
        return;
    if (param >= 0 && param < eiPtr->infos.nParams) {
        short strID = EVINFO2_PARAMTITLE(eiPtr, param);
        if (strID != 0)
            LoadString(hInstLib, strID, strBuf, maxLen);
    }
}

// The object is fixed-size. The SDK mechanism for this is simply to NOT export
// SetEditSize (@99): Fusion only offers resize handles / applies a new size when
// the extension provides that entry point (see the Template's Edittime.cpp,
// where SetEditSize and its .def line are commented out for non-resizable
// objects). Exporting it, as we briefly did, is what made the object resizable.
#define OBJ_FIXED_SIZE 32

// Fusion asks for the object's editor rectangle before drawing it. Without
// this export the frame editor falls back to a default box, so the EXO_IMAGE
// bitmap is never scaled/placed correctly. We always report 32x32 and also
// repair edPtr, so MFAs saved while the object was resizable snap back to the
// locked size on reopen instead of keeping a stale width/height.
void WINAPI GetObjectRect(mv*, RECT FAR* rc, fpLevObj, LPEDATA data) {
    data->nWidth = OBJ_FIXED_SIZE;
    data->nHeight = OBJ_FIXED_SIZE;
    rc->right = rc->left + OBJ_FIXED_SIZE;
    rc->bottom = rc->top + OBJ_FIXED_SIZE;
}
int WINAPI CreateObject(mv*, fpLevObj, LPEDATA data) { data->nWidth = OBJ_FIXED_SIZE; data->nHeight = OBJ_FIXED_SIZE; return 0; }
BOOL WINAPI EditObject(mv*, fpObjInfo, fpLevObj, LPEDATA) { return FALSE; }
void WINAPI PutObject(mv*, fpLevObj, LPEDATA, ushort) {}
void WINAPI RemoveObject(mv*, fpLevObj, LPEDATA, ushort) {}
void WINAPI GetObjInfos(mv*, LPEDATA, LPTSTR name, LPTSTR author, LPTSTR copyright, LPTSTR comment, LPTSTR url) {
    LoadString(hInstLib, IDST_OBJNAME, name, 255);
    LoadString(hInstLib, IDST_AUTHOR, author, 255);
    LoadString(hInstLib, IDST_COPYRIGHT, copyright, 255);
    LoadString(hInstLib, IDST_COMMENT, comment, 1024);
    LoadString(hInstLib, IDST_HTTP, url, 255);
}
LPCTSTR WINAPI GetHelpFileName() { return nullptr; }

} // extern "C"

// Note: nothing in this file is actually excluded by RUN_ONLY (see comment at
// top). RUN_ONLY still matters for this extension's build -- it is passed to
// the compiler so any future editor-only code (a real property dialog,
// debugger tree inspection, etc.) can be guarded the same way the SDK
// Template guards its dialog-box internals -- but today's source has no such
// code to strip, so the only present effect of the Run_Only Makefile target
// is a distinctly-flagged, separately-built binary at Data/Runtime/Unicode/,
// verified by tools/verify_run_only.py to be a genuinely different compiled
// artifact from build/OpenAI.mfx (see RUN_ONLY.md for the full writeup).
