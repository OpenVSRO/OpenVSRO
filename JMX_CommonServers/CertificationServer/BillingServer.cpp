#include "BillingServer.h"

#include <process.h>
#include <string.h>
#include <vector>

#include <winsock2.h>
#include <ws2tcpip.h>
#include <strsafe.h>

#include "BSNet/security/MD5.h"
#include "BSLib/DB/Database.h"
#include "CertDB.h"
#include "CertificationServer.h"
#include "ServerFramework/ServerDataExtern.h"

namespace
{

SOCKET g_sockBillingListener = INVALID_SOCKET;
HANDLE g_hBillingThread = NULL;
volatile BOOL g_bBillingRunning = FALSE;
CRITICAL_SECTION g_csSilkQuery;
std::string g_strSilkHashKey;
std::vector<std::string> g_vecWhitelistIPs;
std::vector<std::string> g_vecWhitelistHosts;

void SplitCommaList(const char* pszText, std::vector<std::string>* pList)
{
    if (!pszText)
        return;
    std::string strText(pszText);
    size_t nPos = 0;
    while (nPos <= strText.size())
    {
        const size_t nComma = strText.find(',', nPos);
        std::string strItem = strText.substr(
            nPos, nComma == std::string::npos ? std::string::npos : nComma - nPos);
        const size_t nBegin = strItem.find_first_not_of(" \t");
        const size_t nEnd = strItem.find_last_not_of(" \t");
        if (nBegin != std::string::npos)
            pList->push_back(strItem.substr(nBegin, nEnd - nBegin + 1));
        if (nComma == std::string::npos)
            break;
        nPos = nComma + 1;
    }
}

bool IsWhitelisted(const char* pszIP)
{
    for (size_t i = 0; i < g_vecWhitelistIPs.size(); ++i)
    {
        if (strcmp(g_vecWhitelistIPs[i].c_str(), pszIP) == 0)
            return true;
    }
    for (size_t i = 0; i < g_vecWhitelistHosts.size(); ++i)
    {
        struct hostent* pHost = gethostbyname(g_vecWhitelistHosts[i].c_str());
        if (!pHost || pHost->h_addrtype != AF_INET)
            continue;
        for (int n = 0; pHost->h_addr_list[n] != NULL; ++n)
        {
            const char* pszAddr = inet_ntoa(*(struct in_addr*)pHost->h_addr_list[n]);
            if (pszAddr && strcmp(pszAddr, pszIP) == 0)
                return true;
        }
    }
    return false;
}

std::string UrlDecode(const char* pszText, size_t nLength)
{
    std::string strOut;
    for (size_t i = 0; i < nLength; ++i)
    {
        const char c = pszText[i];
        const int nHexHigh = i + 2 < nLength ? pszText[i + 1] : 0;
        const int nHexLow = i + 2 < nLength ? pszText[i + 2] : 0;
        const bool bHex = (nHexHigh >= '0' && nHexHigh <= '9') || (nHexHigh >= 'a' && nHexHigh <= 'f')
            || (nHexHigh >= 'A' && nHexHigh <= 'F');
        const bool bHex2 = (nHexLow >= '0' && nHexLow <= '9') || (nHexLow >= 'a' && nHexLow <= 'f')
            || (nHexLow >= 'A' && nHexLow <= 'F');
        if (c == '%' && bHex && bHex2)
        {
            const int nHigh = nHexHigh >= 'a' ? nHexHigh - 'a' + 10
                : nHexHigh >= 'A'                                 ? nHexHigh - 'A' + 10
                                                                  : nHexHigh - '0';
            const int nLow = nHexLow >= 'a' ? nHexLow - 'a' + 10
                : nHexLow >= 'A'                                 ? nHexLow - 'A' + 10
                                                                  : nHexLow - '0';
            strOut += (char)(nHigh * 16 + nLow);
            i += 2;
        }
        else if (c == '+')
        {
            strOut += ' ';
        }
        else
        {
            strOut += c;
        }
    }
    return strOut;
}

bool ParseJID(const char* pszText, int& nJID)
{
    if (!pszText || !*pszText)
        return false;
    const char* p = pszText;
    bool bNegative = false;
    if (*p == '+' || *p == '-')
    {
        bNegative = *p == '-';
        ++p;
    }
    __int64 nValue = 0;
    for (; *p; ++p)
    {
        if (*p < '0' || *p > '9')
            return false;
        nValue = nValue * 10 + (*p - '0');
        if (nValue > 3000000000LL)
            return false;
    }
    if (p == pszText)
        return false;
    nJID = (int)(bNegative ? -nValue : nValue);
    return true;
}

void SendHttpResponse(SOCKET sock, int nStatus, const char* pszReason, const char* pszBody,
                      bool bHeadOnly)
{
    char szHeader[256];
    StringCchPrintfA(szHeader, sizeof(szHeader),
                     "HTTP/1.1 %d %s\r\nContent-Type: text/html; charset=utf-8\r\n"
                     "Content-Length: %d\r\nConnection: close\r\n\r\n",
                     nStatus, pszReason, (int)strlen(pszBody));
    send(sock, szHeader, (int)strlen(szHeader), 0);
    if (!bHeadOnly && pszBody[0])
        send(sock, pszBody, (int)strlen(pszBody), 0);
}

unsigned __stdcall BillingConnectionThread(void* pParam)
{
    SOCKET sock = (SOCKET)pParam;
    char szBuffer[16384];
    int nLength = 0;
    // Request head only (the pages are GET requests without a body).
    while (nLength < (int)sizeof(szBuffer) - 1)
    {
        const int nRead = recv(sock, szBuffer + nLength, 1024, 0);
        if (nRead <= 0)
        {
            closesocket(sock);
            return 0;
        }
        nLength += nRead;
        szBuffer[nLength] = '\0';
        if (strstr(szBuffer, "\r\n\r\n") != NULL || strstr(szBuffer, "\n\n") != NULL)
            break;
    }
    if (nLength >= (int)sizeof(szBuffer) - 1)
    {
        closesocket(sock);
        return 0;
    }

    sockaddr_in addrPeer;
    int nAddrSize = sizeof(addrPeer);
    getpeername(sock, (sockaddr*)&addrPeer, &nAddrSize);
    const char* pszPeerIP = inet_ntoa(addrPeer.sin_addr);

    char szMethod[32] = "";
    char szTarget[4096] = "";
    sscanf(szBuffer, "%31s %4095s", szMethod, szTarget);
    const bool bHeadOnly = _stricmp(szMethod, "HEAD") == 0;
    const bool bMethodOk = _stricmp(szMethod, "GET") == 0 || _stricmp(szMethod, "POST") == 0
        || _stricmp(szMethod, "HEAD") == 0;
    if (!bMethodOk)
    {
        SendHttpResponse(sock, 405, "Method Not Allowed", "", bHeadOnly);
        closesocket(sock);
        return 0;
    }

    char* pszPath = szTarget;
    const char* pszScheme = strstr(szTarget, "://");
    if (pszScheme)
    {
        pszPath = const_cast<char*>(strchr(pszScheme + 3, '/'));
        if (!pszPath)
        {
            szTarget[0] = '/';
            szTarget[1] = '\0';
            pszPath = szTarget;
        }
        else
        {
            memmove(szTarget, pszPath, strlen(pszPath) + 1);
            pszPath = szTarget;
        }
    }
    char* pszQuery = strchr(pszPath, '?');
    std::string strQuery;
    if (pszQuery)
    {
        strQuery = pszQuery + 1;
        *pszQuery = '\0';
    }
    std::string strPath = UrlDecode(pszPath, strlen(pszPath));
    for (size_t i = 0; i < strPath.size(); ++i)
    {
        if (strPath[i] >= 'A' && strPath[i] <= 'Z')
            strPath[i] = strPath[i] - 'A' + 'a';
    }

    if (!IsWhitelisted(pszPeerIP))
    {
        LogPrintf(0x2000000, "Access Denied: %s from %s", szTarget, pszPeerIP);
        SendHttpResponse(sock, 403, "Access denied", "<HTML><BODY>Access denied</BODY></HTML>",
                         bHeadOnly);
        closesocket(sock);
        return 0;
    }

    if (strPath == "/billing_serverstate.asp")
    {
        SendHttpResponse(sock, 200, "OK", "1", bHeadOnly);
    }
    else if (strPath == "/billing_silkdatacall.asp")
    {
        // JID=<n> (key compared ignoring case, value percent-decoded and trimmed).
        std::string strJID;
        const char* pszPair = strQuery.c_str();
        while (pszPair && *pszPair)
        {
            const char* pszAmp = strchr(pszPair, '&');
            const size_t nLength2 = pszAmp ? (size_t)(pszAmp - pszPair) : strlen(pszPair);
            const char* pszEq = strchr(pszPair, '=');
            if (pszEq && pszEq < pszPair + nLength2
                && _strnicmp(pszPair, "JID", 3) == 0 && pszEq == pszPair + 3)
            {
                strJID = UrlDecode(pszEq + 1, (size_t)(pszPair + nLength2 - (pszEq + 1)));
                break;
            }
            pszPair = pszAmp ? pszAmp + 1 : NULL;
        }
        int nJID = 0;
        if (!ParseJID(strJID.c_str(), nJID))
        {
            LogPrintf(0x1000000, "Handle: Invalid JID format");
            SendHttpResponse(sock, 200, "OK", "-2", bHeadOnly);
        }
        else if (g_strSilkHashKey.empty())
        {
            LogPrintf(0x2000000, "silk data for JID %d: no silk hash key configured", nJID);
            SendHttpResponse(sock, 200, "OK", "-5", bHeadOnly);
        }
        else if (!g_pAccountDBSession)
        {
            LogPrintf(0x2000000, "account DB connection failed: no account session");
            SendHttpResponse(sock, 200, "OK", "-1", bHeadOnly);
        }
        else
        {
            int anValues[4] = {0, 0, 0, 0};
            int nResult;
            EnterCriticalSection(&g_csSilkQuery);
            nResult = CertDB_GetSilkData(g_pAccountDBSession, nJID, anValues);
            LeaveCriticalSection(&g_csSilkQuery);
            if (nResult < 0)
            {
                LogPrintf(0x2000000, "_GetSilkDataForGameServer (%d) failed: %d", nJID, nResult);
                SendHttpResponse(sock, 200, "OK", "-3", bHeadOnly);
            }
            else if (nResult > 0 || anValues[0] != 0)
            {
                LogPrintf(0x1000000, "_GetSilkDataForGameServer (%d): user not found", nJID);
                SendHttpResponse(sock, 200, "OK", "-4", bHeadOnly);
            }
            else
            {
                char szPlain[128];
                StringCchPrintfA(szPlain, sizeof(szPlain), "%d.%d.%d.%d.%s", nJID, anValues[1],
                                 anValues[2], anValues[3], g_strSilkHashKey.c_str());
                CMD5 md5;
                char szBody[128] = "";
                if (md5.Compute(szPlain) && md5.GetHexDigest())
                    StringCchPrintfA(szBody, sizeof(szBody), "1:%d,%d,%d,%s", anValues[1],
                                     anValues[2], anValues[3], md5.GetHexDigest());
                else
                    StringCchCopyA(szBody, sizeof(szBody), "-5");
                SendHttpResponse(sock, 200, "OK", szBody, bHeadOnly);
            }
        }
    }
    else
    {
        LogPrintf(0x2000000, "Unhandled Request");
        SendHttpResponse(sock, 500, "Internal Server error",
                         "<HTML><BODY>Unhandled Request</BODY></HTML>", bHeadOnly);
    }

    shutdown(sock, SD_SEND);
    closesocket(sock);
    return 0;
}

unsigned __stdcall BillingAcceptThread(void*)
{
    while (g_bBillingRunning)
    {
        const SOCKET sock = accept(g_sockBillingListener, NULL, NULL);
        if (sock == INVALID_SOCKET)
            break;
        _beginthreadex(NULL, 0, BillingConnectionThread, (void*)sock, 0, NULL);
    }
    return 0;
}

} // namespace

bool BillingServer_Start()
{
    const char* pszPort = CCertificationServer::FindConfigValue("BillingPort");
    if (!pszPort)
    {
        LogPrintf(0, "billing pages disabled (no BillingPort)");
        return true;
    }
    const char* pszIP = CCertificationServer::FindConfigValue("BillingIP");
    const int nPort = atoi(pszPort);
    if (!pszIP)
        pszIP = "127.0.0.1";
    const char* pszKey = CCertificationServer::FindConfigValue("SilkDataHashKey");
    g_strSilkHashKey = pszKey ? pszKey : "";
    SplitCommaList(CCertificationServer::FindConfigValue("BillingWhitelistIPs"),
                   &g_vecWhitelistIPs);
    SplitCommaList(CCertificationServer::FindConfigValue("BillingWhitelistHosts"),
                   &g_vecWhitelistHosts);
    if (g_vecWhitelistIPs.empty() && g_vecWhitelistHosts.empty())
        g_vecWhitelistIPs.push_back("127.0.0.1");

    WSADATA wsa;
    if (WSAStartup(MAKEWORD(2, 2), &wsa) != 0)
    {
        LogPrintf(0x2000000, "billing: WSAStartup failed");
        return false;
    }
    g_sockBillingListener = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
    if (g_sockBillingListener == INVALID_SOCKET)
        return false;
    sockaddr_in addr;
    memset(&addr, 0, sizeof(addr));
    addr.sin_family = AF_INET;
    addr.sin_port = htons((u_short)nPort);
    addr.sin_addr.s_addr = inet_addr(pszIP);
    if (addr.sin_addr.s_addr == INADDR_NONE || bind(g_sockBillingListener, (sockaddr*)&addr, sizeof(addr)) != 0
        || listen(g_sockBillingListener, SOMAXCONN) != 0)
    {
        LogPrintf(0x2000000, "cannot listen on %s:%d (billing)", pszIP, nPort);
        closesocket(g_sockBillingListener);
        g_sockBillingListener = INVALID_SOCKET;
        return false;
    }
    InitializeCriticalSection(&g_csSilkQuery);
    g_bBillingRunning = TRUE;
    g_hBillingThread = (HANDLE)_beginthreadex(NULL, 0, BillingAcceptThread, NULL, 0, NULL);
    LogPrintf(0, "Listening on http://%s:%d/", pszIP, nPort);
    return true;
}

void BillingServer_Stop()
{
    if (g_sockBillingListener == INVALID_SOCKET)
        return;
    g_bBillingRunning = FALSE;
    closesocket(g_sockBillingListener);
    g_sockBillingListener = INVALID_SOCKET;
    if (g_hBillingThread)
    {
        WaitForSingleObject(g_hBillingThread, 2000);
        CloseHandle(g_hBillingThread);
        g_hBillingThread = NULL;
    }
    DeleteCriticalSection(&g_csSilkQuery);
}
