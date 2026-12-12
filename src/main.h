// SPDX-FileCopyrightText: 2026 LexianDEV
// SPDX-License-Identifier: MIT
#pragma once
#define IDENTIFIER MAKEID(O,A,I2,5)
#define CND_RESPONSE_STARTED 0
#define CND_RESPONSE_COMPLETED 1
#define CND_RESPONSE_FAILED 2
#define CND_TOOL_CALL 3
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
#define ACT_SET_RESPONSE_SCHEMA 13
#define ACT_ENABLE_STRUCTURED 14
#define ACT_ENABLE_HISTORY 15
#define ACT_CLEAR_HISTORY 16
#define ACT_SET_HISTORY_LIMIT 17
#define ACT_LAST 18
#define EXP_RESPONSE 0
#define EXP_ERROR 1
#define EXP_RESPONSE_ID 2
#define EXP_STATUS 3
#define EXP_RAW 4
#define EXP_TOOL_NAME 5
#define EXP_TOOL_CALL_ID 6
#define EXP_TOOL_ARGUMENTS 7
#define EXP_TOOL_ARG_STRING 8
#define EXP_TOOL_ARG_NUMBER 9
#define EXP_TOOL_ARG_INT 10
#define EXP_TOOL_ARG_BOOL 11
#define EXP_USAGE_INPUT 12
#define EXP_USAGE_OUTPUT 13
#define EXP_STRUCTURED_JSON 14
#define EXP_HISTORY_COUNT 15
#define EXP_HISTORY_JSON 16
#define EXP_LAST 17
struct EDITDATA { extHeader eHeader; long nWidth,nHeight; TCHAR key[1]; };
#define MAX_EDITSIZE sizeof(EDITDATA)
// Product version. Keep in sync with VERSION, Ext.rc and the release
// workflow. tools/check_version.py enforces this.
#define OPENAI_OBJECT_VERSION "1.0.2"
#define KCX_CURRENT_VERSION 1
#define OEFLAGS 0
#define OEPREFS 0
#define WINDOWPROC_PRIORITY 100
struct RUNDATA { headerObject rHo; void* state; };
typedef RUNDATA* LPRDATA; typedef EDITDATA* LPEDATA;
