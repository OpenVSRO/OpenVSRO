#pragma once

#include <windows.h>
#include <sqltypes.h>
#include <string>

// ListView_SetItemTextF (0x100175E0), ComboBox_GetCurSelData (0x10017D70), Timestamp_Format
// (0x10009720), ReadMassiveString (0x100098B0) and InsertCommandHandlerWithCode (0x1000C260),
// which other plugins carry too.
#include "Tools/ServiceManager/Plugins/Common/PluginUtil.h"

namespace ServerFramework
{
class CMassiveMsg;
}

// Helpers the two pages of SR_UserPunishment.dll share: the punishment types, the times of the
// account DB rows (TIMESTAMP_STRUCT) and the controls. Some are functions of the plugin's 2008
// window framework that the port's GdiUtil does not have; the VA is the plugin's.

// The punishment types of _Punishment.Type (1..4).
enum
{
    PUNISHMENT_TYPE_BLOCK_LOGIN             = 1,
    PUNISHMENT_TYPE_BLOCK_LOGIN_INSPECTION  = 2,
    PUNISHMENT_TYPE_BLOCK_P2P_TRADE         = 3,
    PUNISHMENT_TYPE_BLOCK_CHAT              = 4,
    PUNISHMENT_TYPE_COUNT                   = 4,
};

// 0x1001E530: the name of the type ("block login" ...) from the table 0x1008998C; an empty text
// for 0 or more than 4 (the binary reads outside the table).
const char* Punishment_GetTypeName(BYTE byType);

// 0x100096E0: the time as a SYSTEMTIME (day of the week and milliseconds 0).
SYSTEMTIME* Timestamp_ToSystemTime(SYSTEMTIME* pOut, const TIMESTAMP_STRUCT* pTime);

// Inlined where the pages show or send a time: the SYSTEMTIME as a TIMESTAMP_STRUCT (fraction 0;
// the day of the week and the milliseconds are dropped).
void SystemTime_ToTimestamp(TIMESTAMP_STRUCT* pOut, const SYSTEMTIME* pTime);

// 0x10017D60: selects the item of the combo box.
LRESULT ComboBox_SetCurSel(HWND hCombo, int nItem);

// 0x10017D90: selects the item with exactly the text, if any (CB_FINDSTRINGEXACT).
LRESULT ComboBox_SelectStringExact(HWND hCombo, const char* pszText);

// 0x10048D40: the whole file with a terminator after it in a new buffer, NULL without the file.
char* File_ReadText(const char* pszPath);

// 0x10048DB0: the same, with the buffer and the size returned through the pointers.
BOOL File_ReadAll(const char* pszPath, char** ppBuffer, DWORD* pdwSize);
