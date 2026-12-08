#include "CgiCallForMuiltiFarmMgr.h"

#include <stdlib.h>
#include <string.h>
#include <strsafe.h>
#include <wininet.h>

#include "BSLib/BSDebug.h"
#include "BSNet/security/MD5.h"
#include "ServerFramework/ServerDataExtern.h"   // LogPrintf
#include "ServerFramework/ServerConfig.h"       // ServerConfig_FindExtraValue

// CgiCallForMuiltiFarmMgr.cpp: the billing calls of the game server's CCgiCallForMuiltiFarmMgr
// (0x6A1090 .. 0x6A1750), the singleton object, its constructor and destructor (chunk 111). The
// base URL setter (0x6A1060, C111).

// The key the binary appends to the silk data hash ("%d.%d.%d.%d.%s"). The original has it
// compiled in (the string pushed at 0x6A19CE); it is a secret shared with the billing side and is
// not part of this repository. Not in the original: the rewrite reads it from the SilkDataHashKey
// line of the module's Server.cfg block (50-Tools\gen_silk_constants.py writes it from your own
// SR_GameServer.exe). Without it every silk answer fails the MD5 check.
static const char* SilkDataHashKey()
{
    const char* pszKey = ServerConfig_FindExtraValue("SilkDataHashKey");
    return pszKey ? pszKey : "";
}

// sub_6A1090
BOOL CCgiCallForMuiltiFarmMgr::HttpGet(const char* pszURL, char* pBuffer, DWORD* pdwElapsed)
{
    if (lstrlenA(pszURL) < 1 || !pBuffer)
        return FALSE;
    if (pdwElapsed)
        *pdwElapsed = 0;

    DWORD dwStart = GetTickCount();
    HINTERNET hInternet = InternetOpenA("SR_GameServer", INTERNET_OPEN_TYPE_DIRECT, NULL, NULL,
                                        0);
    if (!hInternet)
        return FALSE;
    DWORD dwFlags = INTERNET_FLAG_RELOAD | INTERNET_FLAG_EXISTING_CONNECT;   // 0xA0000000
    if (strstr(pszURL, "https"))
        dwFlags = INTERNET_FLAG_RELOAD | INTERNET_FLAG_EXISTING_CONNECT
                  | INTERNET_FLAG_SECURE;                                   // 0xA0800000
    HINTERNET hURL = InternetOpenUrlA(hInternet, pszURL, NULL, 0, dwFlags, 0);
    if (!hURL)
    {
        InternetCloseHandle(hInternet);
        return FALSE;
    }

    DWORD dwAvailable = 0;
    DWORD dwRead = 0;
    DWORD dwTotal = 0;
    do
    {
        InternetQueryDataAvailable(hURL, &dwAvailable, 0, 0);
        if (dwTotal + dwAvailable >= 0x100)
        {
            InternetCloseHandle(hURL);
            InternetCloseHandle(hInternet);
            return FALSE;
        }
        InternetReadFile(hURL, pBuffer + dwTotal, dwAvailable, &dwRead);
        dwTotal += dwRead;
    }
    while (dwRead);
    InternetCloseHandle(hURL);
    InternetCloseHandle(hInternet);
    pBuffer[dwTotal] = 0;
    if (!dwTotal)
        return FALSE;
    if (pdwElapsed)
        *pdwElapsed = GetTickCount() - dwStart;
    return TRUE;
}

// sub_6A11E0
BOOL CCgiCallForMuiltiFarmMgr::CheckBillingServerState()
{
    if (!m_strBaseURL.size())
    {
        LogPrintf(0x2000000, "Failed to getting silk data: Empty URL!!!");
        return FALSE;
    }
    char szURL[260];
    StringCchPrintfA(szURL, 0xFF, "%sbilling_serverstate.asp", m_strBaseURL.c_str());
    DWORD dwElapsed;
    char szAnswer[256];
    if (!HttpGet(szURL, szAnswer, &dwElapsed))
    {
        LogPrintf(0x2000000, "Failed to initialize billing server: can't open URL!");
        return FALSE;
    }
    if (!lstrlenA(szAnswer))
    {
        LogPrintf(0x2000000, "Failed to initialize billing server: return value is empty!");
        return FALSE;
    }
    long nState = atol(szAnswer);
    if (nState != 1)
    {
        LogPrintf(0x2000000, "Failed to initialize billing server: invalid return value (%d)",
                  nState);
        return FALSE;
    }
    return TRUE;
}

// sub_6A1330
BOOL CCgiCallForMuiltiFarmMgr::SplitAt(const std::string& strText, char chDelim,
                                       std::string& strLeft, std::string& strRight)
{
    std::string::size_type nPos = strText.find(chDelim, 0);
    if (nPos == std::string::npos)
        return FALSE;
    strLeft.assign(std::string(strText, 0, nPos), 0, std::string::npos);
    strRight.assign(std::string(strText, nPos + 1, strText.size()), 0, std::string::npos);
    return TRUE;
}

// sub_6A1450
BOOL CCgiCallForMuiltiFarmMgr::ParseResult(std::string& strText, int* anValues,
                                           const char* pszWhat)
{
    std::string strOriginal;
    strOriginal.assign(strText, 0, std::string::npos);
    std::string strCode;
    std::string strValue;
    SplitAt(strText, ':', strCode, strText);
    if (strCode.compare("1") != 0)
    {
        LogPrintf(0x2000000, "Failed to %s: unknown success code (%s)", pszWhat,
                  strCode.c_str());
        return FALSE;
    }
    int nIndex = 0;
    for (;;)
    {
        if (nIndex == 2)
        {
            strValue.assign(strText, 0, std::string::npos);
        }
        else if (!SplitAt(strText, ',', strValue, strText))
        {
            LogPrintf(0x2000000, "Failed to %s: failed to parse result string [%s]", pszWhat,
                      strOriginal.c_str());
            return FALSE;
        }
        anValues[nIndex++] = atol(strValue.c_str());
        if (nIndex >= 3)
            return TRUE;
    }
}

// sub_6A1750
BOOL CCgiCallForMuiltiFarmMgr::GetSilkData(DWORD dwJID, int* pnSilk, int* pnSilkGift,
                                           int* pnSilkPoint)
{
    *pnSilkPoint = 0;
    *pnSilkGift = 0;
    *pnSilk = 0;

    char szURL[1024];
    StringCchPrintfA(szURL, 0x400, "%sbilling_silkdatacall.asp?JID=%d", m_strBaseURL.c_str(),
                     dwJID);
    DWORD dwElapsed = 0;
    char szAnswer[256];
    if (!HttpGet(szURL, szAnswer, &dwElapsed))
    {
        LogPrintf(0x2000000, "Failed to getting silk data: can't open URL!");
        return FALSE;
    }
    if (!lstrlenA(szAnswer))
    {
        LogPrintf(0x2000000, "Failed to getting silk data: return value is empty!");
        return FALSE;
    }
    if (dwElapsed > 500)
        LogPrintf(0x2000000, "It takes time more than 0.5 sec [%d ms]", dwElapsed);

    if (szAnswer[0] == '-')
    {
        long nError = atol(szAnswer);
        switch (nError)
        {
        case -5:
            LogPrintf(0x2000000, "Failed to getting silk data: MD5 hashing error");
            break;
        case -4:
            LogPrintf(0x2000000, "Failed to getting silk data: can't find the user [JID: %d]",
                      dwJID);
            break;
        case -3:
            LogPrintf(0x2000000, "Failed to getting silk data: query failed");
            break;
        case -2:
            LogPrintf(0x2000000, "Failed to getting silk data: JID field is missing");
            break;
        case -1:
            LogPrintf(0x2000000, "Failed to getting silk data: DB Connection Failed");
            break;
        default:
            LogPrintf(0x2000000, "Failed to getting silk data: invalid error code (%d)", nError);
            break;
        }
        return FALSE;
    }

    std::string strAnswer(szAnswer);
    std::string strCopy;                    // a copy the binary keeps and never reads
    strCopy.assign(strAnswer, 0, std::string::npos);
    std::string strThird;
    int anValues[3];
    anValues[1] = 0;
    anValues[2] = 0;
    anValues[0] = 0;
    if (!ParseResult(strAnswer, anValues, "getting silk data"))
        return FALSE;
    // "<third>,<md5>": the MD5 is what remains after the third value.
    SplitAt(strAnswer, ',', strThird, strAnswer);
    char szHashText[1024];
    StringCchPrintfA(szHashText, 0x400, "%d.%d.%d.%d.%s", dwJID, anValues[0], anValues[1],
                     anValues[2], SilkDataHashKey());
    CMD5 md5;
    md5.Compute(szHashText);
    std::string strHash(md5.GetHexDigest());
    if (strHash.compare(strAnswer) == 0)
    {
        *pnSilk = anValues[0];
        *pnSilkGift = anValues[1];
        *pnSilkPoint = anValues[2];
        return TRUE;
    }
    // BUG(GS-2490): "recv" shows the text of the third value, not the received MD5.
    LogPrintf(0x2000000,
              "Failed to getting silk data: received md5 string is invalid [recv: %s, gen: %s]",
              strThird.c_str(), strHash.c_str());
    return FALSE;
}

// ---------------------------------------------------------------------------------------------
// The singleton (chunk 111)

// 0xD6AA04

// sub_6A0F30
CCgiCallForMuiltiFarmMgr::CCgiCallForMuiltiFarmMgr()
{
}

// CCgiCallForMuiltiFarmMgr::dtor (0x6A0FE0)
CCgiCallForMuiltiFarmMgr::~CCgiCallForMuiltiFarmMgr()
{
    m_strBaseURL.clear();
}

// 0xD16C2C
CCgiCallForMuiltiFarmMgr g_CgiCallForMuiltiFarmMgr;

// sub_6A1060
BOOL CCgiCallForMuiltiFarmMgr::SetBaseURL(const char* pszURL)
{
    m_strBaseURL.assign(pszURL, strlen(pszURL));
    return 1;
}
