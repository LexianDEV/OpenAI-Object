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
extern "C" short conditionsInfos[], actionsInfos[], expressionsInfos[];
extern "C" long (WINAPI *ConditionJumps[])(LPRDATA, long, long);
extern "C" short (WINAPI *ActionJumps[])(LPRDATA, long, long);
extern "C" long (WINAPI *ExpressionJumps[])(LPRDATA, long);
