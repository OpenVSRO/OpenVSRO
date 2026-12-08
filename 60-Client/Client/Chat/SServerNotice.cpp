#include "SServerNotice.h"

#include <stdio.h>                  // swprintf_s
#include <time.h>                   // _localtime32_s

#include "Client/CTextStringManager.h"     // g_TextStringManager (0x00EEDE90)

// 0x84A7F0
LWString FormatTimeNoticeMessage(const SServerNotice* pNotice)
{
    LWString strText(L"");
    wchar_t szText[512];
    if ( pNotice->byType == 1 || pNotice->byType == 0 || pNotice->byType == 2 )
    {
        switch ( pNotice->byKind )
        {
        case 1:
        case 2:
            {
                struct tm tmExpire;
                const __time32_t tValue = (__time32_t)pNotice->dwValue;
                _localtime32_s(&tmExpire, &tValue);
                const wchar_t* pszSecond = g_TextStringManager.GetText(L"PARAM_SECOND")->c_str();
                const wchar_t* pszMinute = g_TextStringManager.GetText(L"PARAM_MINUTE")->c_str();
                const wchar_t* pszHour   = g_TextStringManager.GetText(L"PARAM_HOUR")->c_str();
                const wchar_t* pszDay    = g_TextStringManager.GetText(L"PARAM_DAY")->c_str();
                const wchar_t* pszMonth  = g_TextStringManager.GetText(L"PARAM_MONTH")->c_str();
                const wchar_t* pszYear   = g_TextStringManager.GetText(L"PARAM_YEAR")->c_str();
                wchar_t szDate[128];
                swprintf_s(szDate, 128, L"%d%s %d%s %d%s %d%s %d%s %d%s",
                           tmExpire.tm_year + 1900, pszYear, tmExpire.tm_mon + 1, pszMonth,
                           tmExpire.tm_mday, pszDay, tmExpire.tm_hour, pszHour,
                           tmExpire.tm_min, pszMinute, tmExpire.tm_sec, pszSecond);
                swprintf_s(szText, 512,
                           g_TextStringManager.GetText(L"UIBT_BILLINGINFO_EXPIRATION_DATE")->c_str(), szDate);
                strText = szText;
            }
            break;
        case 3:
        case 4:
            swprintf_s(szText, 512, g_TextStringManager.GetText(L"UIBT_BILLINGINFO_REMAINED_POINT")->c_str(),
                       pNotice->dwValue);
            strText = szText;
            break;
        case 5:
            swprintf_s(szText, 512, L"TIME_LIMITED_FREEUSER : %d", pNotice->dwValue);
            strText = szText;
            break;
        case 6:
            swprintf_s(szText, 512, L"LEVEL_LIMITED_FREEUSER : %d", pNotice->dwValue);
            strText = szText;
            break;
        }
    }
    return strText;
}
