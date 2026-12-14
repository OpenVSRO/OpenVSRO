#pragma once

#include <windows.h>
#include <wininet.h>

// CSimpleFTP (RTTI .?AVCSimpleFTP@@, vftable 0xD82C94: the scalar deleting destructor only): the FTP client
// the picture download thread (AsyncTextureDownloadThread 0x500950) fetches the guild emblems with. The
// client's own copy of the class (sro_client 0x4F9450 .. 0x4F9B70, destructor 0x4FABB0): its Connect takes
// the passive flag and it can fetch files; the server's crest uploader keeps its own CSimpleFTP. Its other
// members (0x4F96D0 FtpSetCurrentDirectory, 0x4F9780 FtpCreateDirectory, 0x4F9830 FtpRemoveDirectory,
// 0x4F9980 FtpWriteFile) have no caller in the client and are not ported. Failures are reported through
// NetEngineLog with 0x2000000.
class CSimpleFTP
{
public:
    // 0x4F9450 (inlined by the thread): both handles NULL.
    CSimpleFTP() : m_hInternet(NULL), m_hConnect(NULL) {}
    // 0x4FABB0: Close.
    virtual ~CSimpleFTP();

    // 0x4F9470: InternetOpen ("SimpleFTPUploader"), InternetCrackUrl of the ftp:// URL pszURL (server, user,
    // password) and the FTP connection (passive with bPassive). FALSE after a logged failure.
    BOOL Connect(const char* pszURL, BOOL bPassive);
    // 0x4F96A0: close the connection, then the session.
    void Close();
    // 0x4F9B70: fetch the remote file pszRemoteFile into the local file pszLocalFile (binary with bBinary,
    // else ASCII; no cache). FALSE without a connection or after a logged failure.
    BOOL GetFile(const char* pszLocalFile, const char* pszRemoteFile, BOOL bBinary);

public:
    HINTERNET   m_hInternet;    // +4
    HINTERNET   m_hConnect;     // +8
};

C_ASSERT(sizeof(CSimpleFTP) == (sizeof(void*) == 8 ? 24 : 0x0C));
