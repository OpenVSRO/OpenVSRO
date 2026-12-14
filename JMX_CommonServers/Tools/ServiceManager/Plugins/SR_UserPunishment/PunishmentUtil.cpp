#include "PunishmentUtil.h"

#include <commctrl.h>
#include <stdarg.h>
#include <stdio.h>
#include <string.h>
#include <strsafe.h>

#include "Common/Framework/MassiveMsg.h"

using namespace ServerFramework;

// 0x1008998C: the names of the types 1..4.
static const char* const s_aszPunishmentType[PUNISHMENT_TYPE_COUNT] =
{
    "block login",
    "block login for inspection",
    "block p2p trade",
    "block chat",
};

// 0x1001E530
const char* Punishment_GetTypeName(BYTE byType)
{
    if (byType < 1 || byType > PUNISHMENT_TYPE_COUNT)
        return "";
    return s_aszPunishmentType[byType - 1];
}

// 0x100096E0
SYSTEMTIME* Timestamp_ToSystemTime(SYSTEMTIME* pOut, const TIMESTAMP_STRUCT* pTime)
{
    memset(pOut, 0, sizeof(*pOut));
    pOut->wYear = pTime->year;
    pOut->wMonth = pTime->month;
    pOut->wDay = pTime->day;
    pOut->wHour = pTime->hour;
    pOut->wMinute = pTime->minute;
    pOut->wSecond = pTime->second;
    return pOut;
}

void SystemTime_ToTimestamp(TIMESTAMP_STRUCT* pOut, const SYSTEMTIME* pTime)
{
    pOut->year = pTime->wYear;
    pOut->month = pTime->wMonth;
    pOut->day = pTime->wDay;
    pOut->hour = pTime->wHour;
    pOut->minute = pTime->wMinute;
    pOut->second = pTime->wSecond;
    pOut->fraction = 0;
}

// 0x10017D60
LRESULT ComboBox_SetCurSel(HWND hCombo, int nItem)
{
    return SendMessageA(hCombo, CB_SETCURSEL, nItem, 0);
}

// 0x10017D90
LRESULT ComboBox_SelectStringExact(HWND hCombo, const char* pszText)
{
    LRESULT nItem = SendMessageA(hCombo, CB_FINDSTRINGEXACT, (WPARAM)-1, (LPARAM)pszText);
    if (nItem == CB_ERR)
        return nItem;
    return ComboBox_SetCurSel(hCombo, (int)nItem);
}

// 0x10048D40
char* File_ReadText(const char* pszPath)
{
    HANDLE hFile = CreateFileA(pszPath, GENERIC_READ, FILE_SHARE_READ, NULL, OPEN_EXISTING,
                               FILE_ATTRIBUTE_NORMAL, NULL);
    if (hFile == INVALID_HANDLE_VALUE)
        return NULL;
    DWORD dwSize = GetFileSize(hFile, NULL);
    char* pBuffer = (char*)operator new(dwSize + 1);
    pBuffer[dwSize] = 0;
    ReadFile(hFile, pBuffer, dwSize, &dwSize, NULL);
    CloseHandle(hFile);
    return pBuffer;
}

// 0x10048DB0
BOOL File_ReadAll(const char* pszPath, char** ppBuffer, DWORD* pdwSize)
{
    HANDLE hFile = CreateFileA(pszPath, GENERIC_READ, FILE_SHARE_READ, NULL, OPEN_EXISTING,
                               FILE_ATTRIBUTE_NORMAL, NULL);
    if (hFile == INVALID_HANDLE_VALUE)
        return FALSE;
    DWORD dwSize = GetFileSize(hFile, NULL);
    char* pBuffer = (char*)operator new(dwSize + 1);
    pBuffer[dwSize] = 0;
    *ppBuffer = pBuffer;
    *pdwSize = dwSize;
    ReadFile(hFile, pBuffer, dwSize, &dwSize, NULL);
    CloseHandle(hFile);
    return pBuffer != NULL;
}
