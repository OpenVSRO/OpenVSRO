#pragma once

#include <windows.h>
#include <commctrl.h>
#include <sqltypes.h>
#include <map>
#include <string>

#include "ServerFramework/WindowBase.h"

class CMsg;

namespace ServerFramework
{
class CMassiveMsg;
}

// What the pages of CAS.dll share: the CAS items (the GM calls the users raise in the game,
// "Customer Assistance Service"), their texts, the times and the controls. Some are functions of
// the plugin's 2008 window framework that the port's GdiUtil does not have; the VA is the
// plugin's.

// The opcodes of the conversation with the division manager. 0x7413..0x741B are requests of the
// console, 0xB413..0xB41B their answers; 0x3414 is a massive request (to the division manager's
// session) and 0x3415 / 0x3417 are notifications.
enum
{
    CAS_OP_RELAY_TO_BODY        = 0x7203,   // WORD body, WORD opcode, the body's message
    CAS_OP_QUERY_WAIT_LIST_REQ  = 0x7413,   // BYTE 0
    CAS_OP_QUERY_WAIT_LIST_ACK  = 0xB413,   // massive
    CAS_OP_UPDATE_ITEM_REQ      = 0x3414,   // massive {BYTE update, DWORD serial, ...}
    CAS_OP_UPDATE_ITEM_NOTIFY   = 0x3415,   // massive {BYTE update, BYTE result, ...}
    CAS_OP_GMCALL_REQ           = 0x7416,   // BYTE operation, DWORD JID or session, [text]
    CAS_OP_GMCALL_ACK           = 0xB416,   // BYTE operation, BYTE result, ...
    CAS_OP_GMCALL_NOTIFY        = 0x3417,   // BYTE event, DWORD session, [text]
    CAS_OP_SAVE_CHAT_LOG_REQ    = 0x7418,   // massive
    CAS_OP_SAVE_CHAT_LOG_ACK    = 0xB418,   // BYTE result, WORD shard, string character
    CAS_OP_SEARCH_REQ           = 0x7419,
    CAS_OP_SEARCH_ACK           = 0xB419,   // massive
    CAS_OP_STATISTICS_REQ       = 0x741A,
    CAS_OP_STATISTICS_ACK       = 0xB41A,   // massive
    CAS_OP_GMCALL_SEARCH_REQ    = 0x741B,
    CAS_OP_GMCALL_SEARCH_ACK    = 0xB41B,   // massive
    CAS_OP_RELAYED              = 0xB203,   // skipped
    // Messages of the shard manager, sent through 0x7203 to the body that manages the shard,
    // whose massive answers the console passes on.
    CAS_OP_CHAR_ONLINE_STATUS_REQ   = 0x4009,   // string character
    CAS_OP_CHAR_ONLINE_STATUS_ACK   = 0x8009,   // massive {string character, BYTE online}
    CAS_OP_ONLINE_CHAR_JID_REQ      = 0x400A,   // BYTE who asks, string character
    CAS_OP_ONLINE_CHAR_JID_ACK      = 0x800A,   // massive {BYTE who asks, string, DWORD JID}
};

// Who asks the shard manager for an online character's JID (0x400A / 0x800A).
enum
{
    CAS_JID_FOR_PROCESS     = 1,    // "Talk" of the process page
    CAS_JID_FOR_DIRECT_CALL = 2,    // "Create GM Call" of the direct GM call page
};

// The updates of a CAS item (0x3414 / 0x3415).
enum
{
    CAS_UPDATE_ADD_ITEM     = 0,
    CAS_UPDATE_CATEGORY     = 1,
    CAS_UPDATE_TAKE_CHARGE  = 2,
    CAS_UPDATE_DROP_CHARGE  = 3,
    CAS_UPDATE_UNABLE       = 4,
    CAS_UPDATE_PROCESSED    = 5,
};

// The results of the answers.
enum
{
    CAS_RESULT_OK   = 1,
    CAS_RESULT_FAIL = 2,
};

// The state of a CAS item (CAS_ITEM::byStatus).
enum
{
    CAS_STATUS_ISSUED       = 0,
    CAS_STATUS_PROCESSING   = 1,
    CAS_STATUS_COMPLETED    = 2,
    CAS_STATUS_UNABLE       = 3,
};

// Lengths of the fields of a CAS item, terminator included.
enum
{
    CAS_CHAR_NAME_LEN   = 64,
    CAS_ACCOUNT_LEN     = 40,
    CAS_STATEMENT_LEN   = 512,
    CAS_GM_NAME_LEN     = 20,
    CAS_MEMO_LEN        = 128,
    CAS_ANSWER_LEN      = 1024,
    CAS_CHAT_LOG_LEN    = 4000,
};

#pragma pack(push, 1)
// A CAS item as the lists of the process page and the search page keep it (0x1709 bytes; the
// value of their maps, by serial).
struct CAS_ITEM
{
    DWORD               dwSerial;                       // +0
    BYTE                byCategory;                     // +4   CAS_GetCategoryName
    TIMESTAMP_STRUCT    timeIssued;                     // +5
    WORD                wShardID;                       // +21
    DWORD               dw23;                           // +23  read, never used
    char                szReporter[CAS_CHAR_NAME_LEN];  // +27  the character that called
    char                szTarget[CAS_CHAR_NAME_LEN];    // +91  the character reported
    char                szAccount[CAS_ACCOUNT_LEN];     // +155 read, never shown
    char                szStatement[CAS_STATEMENT_LEN]; // +195
    BYTE                byStatus;                       // +707 CAS_STATUS_*
    TIMESTAMP_STRUCT    timeCharge;                     // +708 when a GM took charge
    char                szGM[CAS_GM_NAME_LEN];          // +724 the GM in charge
    char                szMemo[CAS_MEMO_LEN];           // +744
    char                szAnswer[CAS_ANSWER_LEN];       // +872
    BYTE                byUserDeleted;                  // +1896
    char                szChatLog[CAS_CHAT_LOG_LEN];    // +1897

    // 0x1000F880 (CAS_FormatItemDelay): the delay of the item: issued, from its issue to now; in
    // process, from the charge to now; completed or unable, from its issue to the charge (the
    // time the state changed); another state, "-".
    std::string FormatDelay() const;
};
#pragma pack(pop)

// The node of these maps is 0x1720 bytes (0x1000F380).
typedef std::map<DWORD, CAS_ITEM> CasItemMap;

// 0x100028D0: WORD length and the characters of a massive message.
void ReadMassiveString(ServerFramework::CMassiveMsg* pMassive, std::string& str);

// 0x10007760: WORD length (lstrlenA) and the characters of the text into a massive message.
void WriteMassiveString(ServerFramework::CMassiveMsg* pMassive, const char* pszText);

// 0x1000F620: WORD length (the string's size) and its characters into a massive message.
void WriteMassiveStdString(ServerFramework::CMassiveMsg* pMassive, const std::string& str);

// 0x1000A050: "UnableToMove", "Bad-Mannered", "Advertising", "Account-Related", "Bug",
// "Bot/Hack Program", "Others" (0..6) or "Unknown".
std::string CAS_GetCategoryName(BYTE byCategory);

// 0x1000F7B0: "^2Issued^0", "^1Processing^0", "^4Completed^0", "^8UnableToProcess^0" or
// "Unknown".
std::string CAS_GetStatusName(BYTE byStatus);

// 0x10002EC0: the name of the console's shard (CERT_SHARD +4), "Unknown" if it has none.
std::string CAS_GetShardName(WORD wShardID);

// 0x10001C00: the body that manages the shard (CERT_SHARD::wManagerID), 0 if there is no shard.
WORD CAS_GetShardManagerID(WORD wShardID);

// 0x1000F680 and 0x10004D40 (two copies): "%d-%02d-%02d %02d:%02d:%02d" of the time
// (StringCchPrintfA into 260 characters). Defined in Plugins\Common\PluginUtil.cpp.
std::string Timestamp_Format(const TIMESTAMP_STRUCT* pTime);

// 0x10004EE0: the SYSTEMTIME as a TIMESTAMP_STRUCT (fraction 0).
void SystemTime_ToTimestamp(TIMESTAMP_STRUCT* pOut, const SYSTEMTIME* pTime);

// 0x1000A280: the minutes from pBegin to pEnd (0 when negative), "%d", "^1%d^0" from 60 and
// "^2%d^0" from 120.
std::string CAS_FormatDelay(const TIMESTAMP_STRUCT* pBegin, const TIMESTAMP_STRUCT* pEnd);

// 0x1000A4D0: CAS_FormatDelay from pBegin to the local time.
std::string CAS_FormatDelayFromNow(const TIMESTAMP_STRUCT* pBegin);

// 0x1000A160: the text without the colour codes "^<digit>" (4 KB at most).
std::string CAS_StripColorCodes(const char* pszText);

// 0x1000F180 (int) and 0x1000F230 (DWORD): the decimal number of the text. Not numeric: false and
// the log line "%s - Not Numeric!"; "0" gives 0 and true; any other text atol and whether it is
// not 0.
bool StringToNumber(const std::string& str, int* pnValue);
bool StringToNumber(const std::string& str, DWORD* pdwValue);

// 0x10021410 (the plugin's CDateTime of 2008, constructor without checks): the local time of
// the fields through _mktime32 (normalised: day 0 is the last day of the previous month).
__time32_t DateTime_Make(int nYear, int nMonth, int nDay, int nHour, int nMin, int nSec,
                         int nDST);

// The handler of a command ID and a notification code: the plugin's 2008 InsertCommandHandler
// (0x100163C0) takes the code, which the port's does not.
void InsertCommandHandlerWithCode(ServerFramework::CWindowBase* pWindow, WORD wID, WORD wCode,
                                  ServerFramework::PFN_WINDOW_HANDLER pfn);

// The cell colours of the lists' custom drawing.
enum
{
    CAS_CELL_NORMAL     = 0xFFFFFF,
    CAS_CELL_SELECTED   = 0xC8FFFF,
};

// The custom drawing of a list of the pages, the same code in each of them (0x10008540,
// 0x1000C4C0, 0x10011170, 0x10012570): every cell is filled white (light yellow when
// selected) and its text drawn with the colour codes; but in the column 1 the text carries the
// colour code of the high byte of the row's item data. The result goes to DWL_MSGRESULT of the
// dialog.
LRESULT CAS_ListCustomDraw(HWND hDlg, NMLVCUSTOMDRAW* pDraw);
