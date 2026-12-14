#pragma once

#include "Launcher/ClientNetData.h"
#include "BSLib/PoolStl.h"

class CDownloadWindow;
class CFStream;
struct CLIENTNET_SHARED;

// A file of the download (0x32C bytes): the patch list entry and the last write time of the
// received file in the client's TempPath directory. The fields +214 .. +223 of the patch entry
// are not copied by CopyFrom.
struct DOWNLOAD_FILE : public CLIENT_PATCH_FILE
{
    DOWNLOAD_FILE()
    {
        ftReceived.dwHighDateTime = 0;
        ftReceived.dwLowDateTime = 0;
    }

    // 0x43c430
    void CopyFrom(const CLIENT_PATCH_FILE& file);

    FILETIME    ftReceived;             // +324
};

C_ASSERT(FIELD_OFFSET(DOWNLOAD_FILE, ftReceived) == 0x324);
C_ASSERT(sizeof(DOWNLOAD_FILE) == 0x32C);

// The received files by file ID.
typedef LMap<DWORD, DOWNLOAD_FILE*>::Type DownloadFileMap;

// Records of TempPath\DNINF.dat (the received files, to resume an interrupted download of the
// same version) and TempPath\Replace.pk (the plain files Replacer.exe moves into place).
enum
{
    DOWNLOAD_RECORD_BEGIN   = 1,
    DOWNLOAD_RECORD_FILE    = 2,
    DOWNLOAD_RECORD_END     = 3,
};

// Results of CDownloadMgr::Start.
enum
{
    DOWNLOAD_START_OK           = 0,
    DOWNLOAD_START_NO_DISK      = 3,        // not enough free disk space
    DOWNLOAD_START_NO_PATH      = 0xFF,
};

// Keeps track of the patch download for the main window (vftable 0x494388, 0x34 bytes): the
// progress window, the files received so far and the resume information in the client's
// TempPath directory.
class CDownloadMgr
{
public:
    // 0x43e4a0
    CDownloadMgr();
    // 0x43e220 (deleting 0x43e590): Release.
    virtual ~CDownloadMgr();                                                // 0

    // 0x43e5b0: creates the progress window over pParent, resumes the received files of an
    // interrupted download of dwNewVersion (bResume), drops them from pFiles and checks the
    // free disk space. DOWNLOAD_START_*.
    BYTE Start(CWnd* pParent, DWORD dwNewVersion, const char* pszClientPath, BOOL bResume,
               ClientPatchFileList* pFiles);
    // 0x43df70: closes the progress window, writes the resume information when files are
    // missing and forgets the files.
    void Release();
    // 0x43c4d0
    void ShowDownloadWindow();
    // 0x43c4e0
    BOOL UpdateProgress(WPARAM wParam, CLIENTNET_SHARED* pShared);
    // 0x43e0c0: records a received file (or its new time). Always 1.
    int AddReceivedFile(CLIENT_PATCH_FILE* pFile);
    // 0x43d6f0: writes TempPath\Replace.pk with the received plain files. FALSE when the file
    // cannot be created.
    BOOL FinishDownload();

protected:
    // 0x43cd50
    void Reset();
    // 0x43c660
    void CreateDownloadWindow();
    // 0x43c810: the version at the start of DNINF.dat (0 when it cannot be opened).
    int ReadInfoVersion(DWORD* pdwVersion);
    // 0x43c920
    BOOL DeleteInfoFile();
    // 0x43e310: the files of DNINF.dat whose received file is unchanged. TRUE when any.
    BOOL LoadInfo();
    // 0x43da10
    void SaveInfo();
    // 0x43cb40: last write time of the received file (a packed file through the network
    // object). 1 when found.
    int GetReceivedFileTime(const DOWNLOAD_FILE* pFile, FILETIME* pft);
    // 0x43cdb0
    BOOL IsReceivedFileTime(const DOWNLOAD_FILE* pFile, DWORD dwLow, DWORD dwHigh);
    // 0x43dfc0
    DOWNLOAD_FILE* Find(DWORD dwID);
    // 0x43e160: a copy of pFile unless its ID is known.
    BOOL AddFile(const DOWNLOAD_FILE* pFile, int nUnused);
    // 0x43e020: counts pFiles and removes (and deletes) the entries already received.
    BOOL RemoveReceived(ClientPatchFileList* pFiles);
    // 0x43d960
    void DeleteFiles();
    // 0x43dc00
    void GetTotalSize(const ClientPatchFileList* pFiles, ULONGLONG* pqwSize);
    // 0x43dc80
    BOOL CheckDiskSpace(const ClientPatchFileList* pFiles);

public:
    CWnd*               m_pParent;          // +4
    CDownloadWindow*    m_pWindow;          // +8
    CString             m_strClientPath;    // +C
    CString             m_strInfoFile;      // +10  <client>\TempPath\DNINF.dat
    DWORD               m_dwVersion;        // +14  version being downloaded
    DWORD               m_dwFileCount;      // +18  files of the patch list
    DownloadFileMap     m_mapFiles;         // +1C
    LList<CString>::Type m_listNames;       // +28  not used
};

C_ASSERT(FIELD_OFFSET(CDownloadMgr, m_strClientPath) == 0xC);
C_ASSERT(FIELD_OFFSET(CDownloadMgr, m_dwFileCount) == 0x18);
C_ASSERT(FIELD_OFFSET(CDownloadMgr, m_mapFiles) == 0x1C);
C_ASSERT(FIELD_OFFSET(CDownloadMgr, m_listNames) == 0x28);
C_ASSERT(sizeof(CDownloadMgr) == 0x34);
