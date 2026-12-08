#include "CSimpleFTP.h"

#include <string.h>                     // memset

#include "BSLib/ChunkAllocator.h"       // NetEngineLog (0x4A17A0)

namespace
{
    const DWORD kLogFlags = 0x2000000;
}

// 0x4F9470
BOOL CSimpleFTP::Connect(const char* pszURL, BOOL bPassive)
{
    m_hInternet = InternetOpenA("SimpleFTPUploader", INTERNET_OPEN_TYPE_PRECONFIG, NULL, NULL, 0);
    if (!m_hInternet)
    {
        NetEngineLog(kLogFlags, "InternetOpen Failed (%d)\n", GetLastError());
        return FALSE;
    }
    URL_COMPONENTSA components;
    char szUserName[256];
    char szPassword[256];
    char szHostName[256];
    char szUrlPath[256];
    char szScheme[256];
    char szExtraInfo[256];
    memset(&components, 0, sizeof(components));
    components.dwStructSize      = sizeof(components);
    components.lpszScheme        = szScheme;
    components.dwSchemeLength    = 256;
    components.nScheme           = INTERNET_SCHEME_FTP;
    components.lpszHostName      = szHostName;
    components.dwHostNameLength  = 256;
    components.nPort             = 0;
    components.lpszUserName      = szUserName;
    components.dwUserNameLength  = 256;
    components.lpszPassword      = szPassword;
    components.dwPasswordLength  = 256;
    components.lpszUrlPath       = szUrlPath;
    components.dwUrlPathLength   = 256;
    components.lpszExtraInfo     = szExtraInfo;
    components.dwExtraInfoLength = 256;
    if (!InternetCrackUrlA(pszURL, lstrlenA(pszURL), 0, &components))
    {
        NetEngineLog(kLogFlags, "InternetCrackUrl Failed (%d)\n", GetLastError());
        return FALSE;
    }
    m_hConnect = InternetConnectA(m_hInternet, components.lpszHostName, components.nPort, components.lpszUserName,
                                  components.lpszPassword, INTERNET_SERVICE_FTP,
                                  bPassive ? INTERNET_FLAG_PASSIVE : 0, 0);
    if (!m_hConnect)
    {
        NetEngineLog(kLogFlags, "InternetConnect[%s] Failed (%d)\n", pszURL, GetLastError());
        return FALSE;
    }
    return TRUE;
}

// 0x4F96A0
void CSimpleFTP::Close()
{
    if (m_hConnect)
    {
        InternetCloseHandle(m_hConnect);
        m_hConnect = NULL;
    }
    if (m_hInternet)
    {
        InternetCloseHandle(m_hInternet);
        m_hInternet = NULL;
    }
}

// 0x4F9B70
BOOL CSimpleFTP::GetFile(const char* pszLocalFile, const char* pszRemoteFile, BOOL bBinary)
{
    if (!m_hConnect)
        return FALSE;
    const DWORD dwTransfer = bBinary ? FTP_TRANSFER_TYPE_BINARY : FTP_TRANSFER_TYPE_ASCII;
    if (!FtpGetFileA(m_hConnect, pszRemoteFile, pszLocalFile, FALSE, FILE_ATTRIBUTE_NORMAL,
                     dwTransfer | INTERNET_FLAG_RELOAD | INTERNET_FLAG_NO_CACHE_WRITE, 0))
    {
        NetEngineLog(kLogFlags, "FtpGetFile[Local: %s, Remote: %s] Failed (%d)\n", pszLocalFile, pszRemoteFile,
                     GetLastError());
        return FALSE;
    }
    return TRUE;
}

// 0x4FABB0 (the vtable 0xD82C94 holds only the scalar deleting destructor)
CSimpleFTP::~CSimpleFTP()
{
    Close();
}
