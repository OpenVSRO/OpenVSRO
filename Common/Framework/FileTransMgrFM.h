#pragma once

#include <windows.h>

#include "BSLib/PoolStl.h"
#include "ServerFramework/FileTransMgr.h"

// CAutoFileManager: the shared source (AUTOFILEMANAGER_LAUNCHER, set by the launcher build).
#include "GFXFileManager/AutoFileManager.h"

class IFile;

typedef LMap<LString, IFileManager*>::Type GFXFileManagerMap;

// Key handed to GFXFileManager.dll. Generated constants may override the launcher default;
// non-launcher builds retain the empty fallback.
#ifdef LAUNCHER_CONSTANTS
#include "Launcher/LauncherConstants.inl"
#endif
#ifndef LAUNCHER_PACK_KEY
#ifdef AUTOFILEMANAGER_LAUNCHER
#define LAUNCHER_PACK_KEY "169841"
#else
#define LAUNCHER_PACK_KEY ""
#endif
#endif

// 0x4215e0: callback handed to the DLL with every container (a shared "return 1" function).
int __cdecl PackCallback();

// The pack files of the file transfer manager: the DLL owner and the managers it created, by
// container name (pack file name, or "WINDOWS_FILE_SYSTEM"). No vftable of its own.
class CPackFileManager
{
public:
    // 0x4010e0
    CPackFileManager();
    // 0x401140: ReleaseAll; then m_Dll's destructor unloads the DLL a second time, so a
    // "Ref != 0" box can come up twice.
    ~CPackFileManager();

    // 0x4011f0: releases every manager, empties the map and unloads the DLL.
    void ReleaseAll();
    // 0x401520: the manager stored under strName, NULL when there is none.
    IFileManager* Find(const LString& strName);

public:
    CAutoFileManager    m_Dll;              // +0
    GFXFileManagerMap   m_mapManagers;      // +C
};

C_ASSERT(FIELD_OFFSET(CPackFileManager, m_mapManagers) == 0xC);
C_ASSERT(sizeof(CPackFileManager) == 0x18);

// Policies of the launcher's file transfer manager. The packer holds the pack file managers.
class CUncompZlib
{
public:
    // 0x4087e0: the received data of pFile is a DWORD with the uncompressed size and the zlib
    // stream; replaces the file's memory with the uncompressed data and stores its size in
    // pEntry. 0, or -16 (memory / buffer error), -17 (data error), -15 (other errors).
    int Uncompress(IFile* pFile, FILE_TRANS_ENTRY* pEntry);
};

class CPackerFM
{
public:
    void Reset() { m_FileManager.ReleaseAll(); }
    // 0x408e50: writes the received file into the pack file its path names (SplitPackPath).
    // TRUE when written; FALSE when the path does not split or the pack file refused it.
    BOOL Import(IFile* pFile);

public:
    CPackFileManager    m_FileManager;      // +0
};

typedef CFileTransMgr<CUncompZlib, CPackerFM> CFileTransMgrFM;

C_ASSERT(FIELD_OFFSET(CFileTransMgrFM, m_Packer) == 0x20);
C_ASSERT(sizeof(CFileTransMgrFM) == 0x38);

// Members the launcher's instance defines itself (FileTransMgrFM.cpp): the 2007 versions have
// no assertions, and a received file goes through the policies.
template <> int CFileTransMgr<CUncompZlib, CPackerFM>::StartRecv(DWORD dwSessionID,
                                                               const FileTransEntryList* pList);
template <> int CFileTransMgr<CUncompZlib, CPackerFM>::SendFrontQueuedFile();
template <> int CFileTransMgr<CUncompZlib, CPackerFM>::OnFileDone(IFile* pFile,
                                                                DWORD dwSessionID);
template <> int CFileTransMgr<CUncompZlib, CPackerFM>::OnFileFailed(DWORD dwSessionID);
template <> BOOL CFileTransMgr<CUncompZlib, CPackerFM>::CheckQueueFront(IFile* pFile);
template <> BOOL CFileTransMgr<CUncompZlib, CPackerFM>::InitializeTransferManager(const char* pszDir);
template <> FILE_TRANS_ENTRY* CFileTransMgr<CUncompZlib, CPackerFM>::GetQueueFront();

// 0x406c20: splits a client file path into the container and the path inside it. A path with a
// drive or a UNC path is a plain file: "WINDOWS_FILE_SYSTEM" and the whole path. Otherwise the
// first directory names the pack file ("<dir>.pk2") and the rest is the path inside it. FALSE
// for an empty path or an empty part.
BOOL SplitPackPath(LString strPath, LString* pstrContainer, LString* pstrInner);

// 0x4012d0: last write time of a file of a container of pMgr (creation time is read and
// dropped). Returns the manager's result, 0 when the file cannot be found or opened.
int GetPackFileTime(const char* pszPath, CPackFileManager* pMgr, FILETIME* pftLastWrite);

// Launcher 0x4088a0, sro_client 0x4CCAD0: loads GFXFileManager.dll from pszDir, opens the
// directory and every *.pk2 file in it and registers them in pManager (pack files by their
// lower-case file name). Also makes pszDir the current directory.
BOOL LoadPackFiles(const char* pszDir, CPackFileManager* pManager);
