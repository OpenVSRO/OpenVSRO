#include "SockSystem.h"

#include <string.h>



BOOL CSockSystem::Startup(BYTE bLow, BYTE bHigh)
{
    if (m_bStarted)
        return TRUE;

    WSADATA wsa;
    if (WSAStartup(MAKEWORD(bLow, bHigh), &wsa) == 0)
    {
        if (LOBYTE(wsa.wVersion) == bLow && HIBYTE(wsa.wVersion) == bHigh)
        {
            m_bStarted = TRUE;
            return TRUE;
        }
        WSACleanup();
    }
    return FALSE;
}

ULONG ResolveHostIPv4(const char* pszHost)
{
    if (!pszHost || !strlen(pszHost))
        return 0;

    ULONG ulAddr = inet_addr(pszHost);
    if (ulAddr == INADDR_NONE)
    {
        hostent* pHost = gethostbyname(pszHost);
        if (!pHost || pHost->h_length != 4)
            return INADDR_NONE;
        return *(ULONG*)pHost->h_addr_list[0];
    }
    return ulAddr;
}

BOOL Net_GetLocalHostAddr(in_addr* pAddr, char* pszAddr)
{
    hostent* pHost = gethostbyname("localhost");
    if (!pHost)
        return FALSE;
    pHost = gethostbyname(pHost->h_name);
    if (!pHost)
        return FALSE;

    in_addr addr;
    memcpy(&addr, pHost->h_addr_list[0], pHost->h_length);
    *pAddr = addr;
    if (pszAddr && strcpy_s(pszAddr, 256, inet_ntoa(addr)))
        return FALSE;
    return TRUE;
}

BOOL Socket_GetPeerAddr(SOCKET s, DWORD* pdwAddr, char* pszAddr)
{
    sockaddr_in addr;
    memset(&addr, 0, sizeof(addr));
    int nLen = sizeof(addr);
    if (getpeername(s, (sockaddr*)&addr, &nLen) == SOCKET_ERROR)
        return FALSE;

    *pdwAddr = addr.sin_addr.s_addr;
    if (pszAddr && strcpy_s(pszAddr, 256, inet_ntoa(addr.sin_addr)))
        return FALSE;
    return TRUE;
}

int Socket_SetBufferSizeFallback(SOCKET s, int nOption, int nSize)
{
    int nResult = 0;
    int nValue = nSize;
    int nLen = 0;
    if (nValue <= 1460)
        return nResult;

    // The size is halved after each failure; the first accepted size is returned.
    for (;;)
    {
        nLen = setsockopt(s, SOL_SOCKET, nOption, (const char*)&nValue, 4);
        if (nLen != SOCKET_ERROR)
            return nValue;
        nValue >>= 1;
        if (nValue <= 1460)
            break;
    }

    int nError = WSAGetLastError();
    if (nError != WSAENOPROTOOPT && nError != WSAEINVAL)
    {
        nLen = 4;
        getsockopt(s, SOL_SOCKET, nOption, (char*)&nResult, &nLen);
    }
    return nResult;
}
