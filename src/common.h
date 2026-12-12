// SPDX-FileCopyrightText: 2026 LexianDEV
// SPDX-License-Identifier: MIT
#define IN_EXT_VERSION2
#define COXSDK
#define MMFEXT
#define MINBUILD 243
#include "ccxhdr.h"
#include "Surface.h"
#include "main.h"
#define MAKEID(a,b,c,d) ((DWORD)(#a[0]<<24|#b[0]<<16|#c[0]<<8|#d[0]))
#define DLLExport __declspec(dllexport)
extern HINSTANCE hInstLib;
// Fusion version gate. This macro lives in the SDK example's Common.h rather
// than in sdk/Inc, so it has to be reproduced here. We build with MMFEXT, so
// use the MMFEXT variant (rejects the TGF/Home edition).
// Reference: sdk/Extensions/Template/Common.h
#define IS_COMPATIBLE(v) ((v)->mvGetVersion != NULL \
    && ((v)->mvGetVersion() & MMFBUILD_MASK) >= MINBUILD \
    && ((v)->mvGetVersion() & MMFVERSION_MASK) >= MMFVERSION_20 \
    && (((v)->mvGetVersion() & MMFVERFLAG_MASK) & MMFVERFLAG_HOME) == 0)

extern "C" short conditionsInfos[], actionsInfos[], expressionsInfos[];
extern "C" long (WINAPI *ConditionJumps[])(LPRDATA, long, long);
extern "C" short (WINAPI *ActionJumps[])(LPRDATA, long, long);
extern "C" long (WINAPI *ExpressionJumps[])(LPRDATA, long);
