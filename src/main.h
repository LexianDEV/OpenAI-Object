#pragma once
#define IDENTIFIER MAKEID(O,A,I2,5)
#define CND_RESPONSE_READY 0
#define CND_ERROR 1
#define CND_TOOL_CALL 2
#define CND_TEXT_DELTA 3
#define CND_LAST 4
#define ACT_SET_KEY 0
#define ACT_SET_BASE 1
#define ACT_SET_MODEL 2
#define ACT_SET_INSTRUCTIONS 3
#define ACT_SET_REASONING 4
#define ACT_SET_MAXTOKENS 5
#define ACT_SEND_TEXT 6
#define ACT_SEND_RAW 7
#define ACT_CANCEL 8
#define ACT_ADD_TOOL 9
#define ACT_REMOVE_TOOL 10
#define ACT_CLEAR_TOOLS 11
#define ACT_SUBMIT_TOOL 12
#define ACT_LAST 13
#define EXP_RESPONSE 0
#define EXP_ERROR 1
#define EXP_TEXT 2
#define EXP_RESPONSE_ID 3
#define EXP_TOOL_NAME 4
#define EXP_TOOL_CALL_ID 5
#define EXP_TOOL_ARGUMENTS 6
#define EXP_TOOL_ARG_STRING 7
#define EXP_TOOL_ARG_NUMBER 8
#define EXP_TOOL_ARG_INT 9
#define EXP_TOOL_ARG_BOOL 10
#define EXP_USAGE_INPUT 11
#define EXP_USAGE_OUTPUT 12
#define EXP_RAW 13
#define EXP_STREAM 14
#define EXP_LAST 15
struct EDITDATA { extHeader eHeader; long nWidth,nHeight; TCHAR key[1]; };
#define MAX_EDITSIZE sizeof(EDITDATA)
#define KCX_CURRENT_VERSION 1
#define OEFLAGS 0
#define OEPREFS 0
#define WINDOWPROC_PRIORITY 100
struct RUNDATA { headerObject rHo; void* state; };
typedef RUNDATA* LPRDATA; typedef EDITDATA* LPEDATA;
