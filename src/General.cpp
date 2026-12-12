// SPDX-FileCopyrightText: 2026 LexianDEV
// SPDX-License-Identifier: MIT
#include "common.h"
HINSTANCE hInstLib;
BOOL WINAPI DllMain(HINSTANCE h,DWORD reason,LPVOID){if(reason==DLL_PROCESS_ATTACH)hInstLib=h;return TRUE;}
extern "C" int WINAPI Initialize(mv*,int){return 0;} extern "C" int WINAPI Free(mv*){return 0;}
extern "C" DWORD WINAPI GetInfos(int i){switch(i){case KGI_VERSION:return EXT_VERSION2;case KGI_PLUGIN:return EXT_PLUGIN_VERSION1;case KGI_PRODUCT:return PRODUCT_VERSION_STANDARD;case KGI_BUILD:return MINBUILD;default:return 0;}}
extern "C" {
short WINAPI GetRunObjectInfos(mv*,fpKpxRunInfos p){p->conditions=(LPBYTE)ConditionJumps;p->actions=(LPBYTE)ActionJumps;p->expressions=(LPBYTE)ExpressionJumps;p->numOfConditions=CND_LAST;p->numOfActions=ACT_LAST;p->numOfExpressions=EXP_LAST;p->editDataSize=MAX_EDITSIZE;p->editFlags=OEFLAGS;p->windowProcPriority=100;p->editPrefs=OEPREFS;p->identifier=IDENTIFIER;p->version=KCX_CURRENT_VERSION;return TRUE;}
LPCTSTR* WINAPI GetDependencies(){return 0;}
int WINAPI LoadObject(mv*, OI*, LPBYTE, int) { return 0; }
void WINAPI UnloadObject(mv*, LPBYTE, int) {}
} // extern "C"
