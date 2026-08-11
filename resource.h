#define IDST_OBJNAME 128
#define IDST_AUTHOR 129
#define IDST_COPYRIGHT 130
#define IDST_COMMENT 131
#define IDST_HTTP 132
/* Fusion locates these menus by their NUMERIC resource id, not by name.
 * The SDK fixes the order as ACTIONS=20000, CONDITIONS=20001, EXPRESSIONS=20002
 * (see sdk/Extensions/Template/Resource.h and Simple Text/resource.h).
 * These values were previously swapped, which made Fusion show the condition
 * menu under "New Action" and vice versa. Do not reorder these. */
#define MN_ACTIONS 20000
#define MN_CONDITIONS 20001
#define MN_EXPRESSIONS 20002
#define IDMN_CND_STARTED 26000
#define IDMN_CND_COMPLETED 26001
#define IDMN_CND_FAILED 26002
#define IDMN_CND_TOOL 26003
#define IDMN_ACT_SETKEY 25000
#define IDMN_ACT_SETBASE 25001
#define IDMN_ACT_SETMODEL 25002
#define IDMN_ACT_SETINSTR 25003
#define IDMN_ACT_SETREASON 25004
#define IDMN_ACT_SETMAX 25005
#define IDMN_ACT_SENDTEXT 25006
#define IDMN_ACT_SENDRAW 25007
#define IDMN_ACT_CANCEL 25008
#define IDMN_ACT_ADDTOOL 25009
#define IDMN_ACT_REMOVETOOL 25010
#define IDMN_ACT_CLEARTOOLS 25011
#define IDMN_ACT_SUBMIT 25012
#define IDMN_ACT_SCHEMA 25013
#define IDMN_ACT_STRUCTURED 25014
#define IDMN_EXP_TEXT 27000
#define IDMN_EXP_ERROR 27001
#define IDMN_EXP_ID 27002
#define IDMN_EXP_STATUS 27003
#define IDMN_EXP_RAW 27004
#define IDMN_EXP_TOOLNAME 27005
#define IDMN_EXP_CALLID 27006
#define IDMN_EXP_ARGS 27007
#define IDMN_EXP_ARGSTRING 27008
#define IDMN_EXP_ARGNUMBER 27009
#define IDMN_EXP_ARGINT 27010
#define IDMN_EXP_ARGBOOL 27011
#define IDMN_EXP_INPUT 27012
#define IDMN_EXP_OUTPUT 27013
#define IDMN_EXP_STRUCTURED 27014
#define M_CND_STARTED 6000
#define M_CND_COMPLETED 6001
#define M_CND_FAILED 6002
#define M_CND_TOOL 6003
#define M_ACT_SETKEY 5000
#define M_ACT_SETBASE 5001
#define M_ACT_SETMODEL 5002
#define M_ACT_SETINSTR 5003
#define M_ACT_SETREASON 5004
#define M_ACT_SETMAX 5005
#define M_ACT_SENDTEXT 5006
#define M_ACT_SENDRAW 5007
#define M_ACT_CANCEL 5008
#define M_ACT_ADDTOOL 5009
#define M_ACT_REMOVETOOL 5010
#define M_ACT_CLEARTOOLS 5011
#define M_ACT_SUBMIT 5012
#define M_ACT_SCHEMA 5013
#define M_ACT_STRUCTURED 5014
#define M_EXP_TEXT 7000
#define M_EXP_ERROR 7001
#define M_EXP_ID 7002
#define M_EXP_STATUS 7003
#define M_EXP_RAW 7004
#define M_EXP_TOOLNAME 7005
#define M_EXP_CALLID 7006
#define M_EXP_ARGS 7007
#define M_EXP_ARGSTRING 7008
#define M_EXP_ARGNUMBER 7009
#define M_EXP_ARGINT 7010
#define M_EXP_ARGBOOL 7011
#define M_EXP_INPUT 7012
#define M_EXP_OUTPUT 7013
#define M_EXP_STRUCTURED 7014

// Per-parameter dialog titles. Without these, every parameter of a multi-
// parameter action is prompted with the same generic action name, so the user
// cannot tell which value is being asked for.
#define M_EXPP_ARGPATH 7100

#define M_ACTP_TOOLNAME 5100
#define M_ACTP_TOOLDESC 5101
#define M_ACTP_TOOLSCHEMA 5102
#define M_ACTP_CALLID 5103
#define M_ACTP_RESULT 5104
