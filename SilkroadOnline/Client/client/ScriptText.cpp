#include "client/ScriptText.h"

#include "client/StringConvert.h"       // WideToLString, MultiToWide

#include <stdlib.h>
#include <string.h>
#include <wchar.h>

// 0x4FA1C0 (CGlobalDataManager.cpp): mktime of tm with daylight saving time on.
extern __time32_t MakeDaylightTime(struct tm* pTime);

namespace
{
    // The year - 2000 bias and the field masks of the packed time.
    const DWORD kYearBias  = 16;
    const DWORD kYearMask  = 0x3F;
    const DWORD kMonthMask = 0x3C0;
    const DWORD kDayMask   = 0x7C00;
    const DWORD kHourMask  = 0xF8000;
    const DWORD kMinMask   = 0x3F00000;

    // The text between nBegin and nEnd read as a decimal number; FALSE when it is empty.
    bool ReadNumberField(const LWString& strText, size_t nBegin, size_t nEnd, WORD* pwValue)
    {
        LWString strField = strText.substr(nBegin, nEnd - nBegin);
        if (strField.empty())
            return false;
        *pwValue = (WORD)_wtol(strField.c_str());
        return true;
    }
}

// 0x4EFC00
int StripScriptComments(wchar_t* pszText)
{
    LWString strText;
    strText.assign(pszText, wcslen(pszText));
    size_t nStart = strText.find(L"/*", 0, 2);
    while (nStart != LWString::npos)
    {
        size_t nEnd = strText.find(L"*/", nStart, 2);
        if (nEnd == LWString::npos)
            return 0;
        pszText[nStart] = L'\r';
        pszText[nStart + 1] = L'\n';
        pszText[nEnd] = L'\r';
        pszText[nEnd + 1] = L'\n';
        if (nStart + 2 < nEnd)
            wmemset(&pszText[nStart + 2], L' ', nEnd - (nStart + 2));
        nStart = strText.find(L"/*", nEnd, 2);
    }

    strText.assign(pszText, wcslen(pszText));
    const size_t nTextLen = strText.size();
    size_t nComment = strText.find(L"//", 0, 2);
    while (nComment != LWString::npos)
    {
        size_t nLineEnd = strText.find(L"\r\n", nComment, 2);
        if (nLineEnd == LWString::npos)
            nLineEnd = nTextLen;
        pszText[nComment] = L'\r';
        pszText[nComment + 1] = L'\n';
        if (nComment + 2 < nLineEnd)
            wmemset(&pszText[nComment + 2], L' ', nLineEnd - (nComment + 2));
        nComment = strText.find(L"//", nLineEnd, 2);
    }
    return 1;
}

// 0x4EFDF0
int StripComments(char* pszText)
{
    LString strText;
    strText.assign(pszText, strlen(pszText));
    size_t nStart = strText.find("/*", 0, 2);
    while (nStart != LString::npos)
    {
        size_t nEnd = strText.find("*/", nStart, 2);
        if (nEnd == LString::npos)
            return 0;
        pszText[nStart] = '\r';
        pszText[nStart + 1] = '\n';
        pszText[nEnd] = '\r';
        pszText[nEnd + 1] = '\n';
        if (nStart + 2 < nEnd)
            memset(&pszText[nStart + 2], ' ', nEnd - (nStart + 2));
        nStart = strText.find("/*", nEnd, 2);
    }

    strText.assign(pszText, strlen(pszText));
    size_t nComment = strText.find("//", 0, 2);
    while (nComment != LString::npos)
    {
        // Without a CR LF the comment ends with the text, as in StripScriptComments (the original
        // takes position 0 and finds this comment again forever).
        size_t nLineEnd = strText.find("\r\n", nComment, 2);
        if (nLineEnd == LString::npos)
            nLineEnd = strText.size();
        pszText[nComment] = '\r';
        pszText[nComment + 1] = '\n';
        if (nComment + 2 < nLineEnd)
            memset(&pszText[nComment + 2], ' ', nLineEnd - (nComment + 2));
        nComment = strText.find("//", nLineEnd, 2);
    }
    return 1;
}

// 0x4EDFC0
DWORD PackSystemTimeFields(const SYSTEMTIME* pTime)
{
    DWORD dwPacked = (pTime->wYear - kYearBias) & kYearMask;
    dwPacked |= (pTime->wMonth << 6) & kMonthMask;
    dwPacked |= (pTime->wDay << 10) & kDayMask;
    dwPacked |= (pTime->wHour << 15) & kHourMask;
    dwPacked |= (pTime->wMinute << 20) & kMinMask;
    dwPacked |= pTime->wSecond << 26;
    return dwPacked;
}

// 0x4EFFD0
int ParseDateTimeStrings(DWORD* pdwPacked, const LWString& strDate, const LWString& strTime)
{
    SYSTEMTIME stTime;
    memset(&stTime, 0, sizeof(stTime));

    size_t nFirstDash = strDate.find(L"-", 0, 1);
    if (nFirstDash == LWString::npos)
        return 0;
    if (!ReadNumberField(strDate, 0, nFirstDash, &stTime.wYear))
        return 0;

    size_t nSecondDash = strDate.find(L"-", nFirstDash + 1, 1);
    if (nSecondDash == LWString::npos)
        return 0;
    if (!ReadNumberField(strDate, nFirstDash + 1, nSecondDash, &stTime.wMonth))
        return 0;
    if (!ReadNumberField(strDate, nSecondDash + 1, strDate.size(), &stTime.wDay))
        return 0;

    size_t nFirstColon = strTime.find(L":", 0);
    if (nFirstColon == LWString::npos)
        return 0;
    if (!ReadNumberField(strTime, 0, nFirstColon, &stTime.wHour))
        return 0;

    size_t nSecondColon = strTime.find(L":", nFirstColon + 1);
    if (nSecondColon == LWString::npos)
        return 0;
    if (!ReadNumberField(strTime, nFirstColon + 1, nSecondColon, &stTime.wMinute))
        return 0;
    if (!ReadNumberField(strTime, nSecondColon + 1, strTime.size(), &stTime.wSecond))
        return 0;

    *pdwPacked = PackSystemTimeFields(&stTime);
    return 1;
}

// 0x4FAC00
int ParseDateTime(CStringProcessW* pLine, __time32_t* ptOut)
{
    if (!pLine)
        return 0;

    struct tm tmTime;
    tmTime.tm_sec = 0;
    tmTime.tm_wday = 0;
    tmTime.tm_yday = 0;
    tmTime.tm_isdst = 0;

    // Every step is taken, whether the earlier ones matched or not.
    int bRead = pLine->SkipTo(L'"', true) & 1;
    tmTime.tm_year = pLine->ReadInt(NULL, true) - 1900;
    bRead &= pLine->SkipTo(L'/', true);
    tmTime.tm_mon = pLine->ReadInt(NULL, true) - 1;
    bRead &= pLine->SkipTo(L'/', true);
    tmTime.tm_mday = pLine->ReadInt(NULL, true);
    bRead &= pLine->SkipTo(L'/', true);
    tmTime.tm_hour = pLine->ReadInt(NULL, true);
    bRead &= pLine->SkipTo(L':', true);
    tmTime.tm_min = pLine->ReadInt(NULL, true);
    bRead &= pLine->SkipTo(L'"', true);
    if (bRead == 1)
        *ptOut = MakeDaylightTime(&tmTime);
    return bRead;
}

// 0x4F0350
BOOL LoadNamedFileSection(const LString& strPath, const LWString& strSection, LWString* pstrOut)
{
    HANDLE hFile = CreateFileA(strPath.c_str(), GENERIC_READ, FILE_SHARE_READ, NULL, OPEN_EXISTING,
                               FILE_ATTRIBUTE_NORMAL, NULL);
    if (hFile == INVALID_HANDLE_VALUE)
        return FALSE;
    DWORD dwFileSize = GetFileSize(hFile, NULL);
    if (!dwFileSize)
    {
        CloseHandle(hFile);
        return FALSE;
    }
    // ::operator new maps to malloc in this CRT, so the buffer is released with free.
    char* pszFile = static_cast<char*>(::operator new(dwFileSize + 1));
    pszFile[dwFileSize] = '\0';
    DWORD dwRead;
    ReadFile(hFile, pszFile, dwFileSize, &dwRead, NULL);
    CloseHandle(hFile);

    // Every line of the text is preceded by a CR LF, also the first one.
    const LString strLineEnd("\r\n", 2);
    LString strContent(strLineEnd, 0, LString::npos);
    strContent.append(pszFile, strlen(pszFile));
    free(pszFile);

    LString strMarker(strLineEnd, 0, LString::npos);
    strMarker.append("##\"", 3);
    strMarker.append(WideToLString(strSection));
    strMarker.append("\"\r\n", 3);

    const LString::size_type nMarker = strContent.find(strMarker.c_str(), 0, strMarker.size());
    if (nMarker == LString::npos)
        return FALSE;

    const LString::size_type nBegin = nMarker + strMarker.size();
    const LString::size_type nLineEnd = strContent.find(strLineEnd.c_str(), nBegin, strLineEnd.size());
    // BUG(CL-2210): without a closing CR LF the end is the marker size (not the text size), so the
    // length below wraps around; with one, the last character of the section is cut off.
    const LString::size_type nEnd = (nLineEnd == LString::npos) ? strMarker.size()
                                                                : nLineEnd - strLineEnd.size();
    MultiToWide(strContent.substr(nBegin, nEnd - nBegin + 1).c_str(), pstrOut);
    return TRUE;
}
