#pragma once

#include <winsock2.h>
#include <windows.h>

// Owner of the Winsock start-up (8 bytes), created by CSystem.
class CSockSystem
{
public:
    CSockSystem()
    {
        m_bStarted = FALSE;
    }

    virtual ~CSockSystem()                                              // 0
    {
        Cleanup();
    }

    // WSACleanup once WSAStartup succeeded.
    void Cleanup()
    {
        if (m_bStarted)
        {
            if (WSACleanup())
                WSAGetLastError();
            m_bStarted = FALSE;
        }
    }

    // NetIO_WSAStartupVersion: WSAStartup(MAKEWORD(bLow, bHigh)); TRUE (and started) only when
    // that exact version was granted, otherwise WSACleanup. TRUE right away when started.
    BOOL Startup(BYTE bLow, BYTE bHigh);

public:
    BOOL m_bStarted;    // +4
};

// inet_addr, then gethostbyname (IPv4 only). 0 for an empty name, INADDR_NONE when the name
// does not resolve.
ULONG ResolveHostIPv4(const char* pszHost);

// Address of the host's own name (gethostbyname("localhost"), then its h_name); optionally as
// dotted text (256 bytes).
BOOL Net_GetLocalHostAddr(in_addr* pAddr, char* pszAddr);

// Peer IPv4 address of a connected socket; optionally as dotted text (256 bytes).
BOOL Socket_GetPeerAddr(SOCKET s, DWORD* pdwAddr, char* pszAddr);

// SO_SNDBUF / SO_RCVBUF helper of the original (unused there).
int Socket_SetBufferSizeFallback(SOCKET s, int nOption, int nSize);
