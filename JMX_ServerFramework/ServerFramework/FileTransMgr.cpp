#include "FileTransMgr.h"

#include <string.h>
#include <strsafe.h>

#include "BSLib/BSDebug.h"
#include "BSLib/file/IFile.h"
#include "BSNet/IBSNet.h"
#include "BSNet/Msg.h"
#include "Common/Framework/MassiveMsg.h"
#include "ServerFramework/ServerConfig.h"

CFileTransMgrDefault g_FileTransMgr;
FileTransEntryList g_FileTransPendingList;
std::string g_strFileTransDir;

namespace
{
void ReleasePaths(FileTransEntryList& files)
{
    for (FileTransEntryList::iterator it = files.begin(); it != files.end(); ++it)
        delete[] it->pszPath;
    files.clear();
}

struct PendingFiles
{
    FileTransEntryList files;
    ~PendingFiles() { ReleasePaths(files); }
};

bool AppendPathPart(char* path, const char* part)
{
    if (!part || !*part)
        return true;
    if (*path && FAILED(StringCchCatA(path, MAX_PATH, "\\")))
        return false;
    return SUCCEEDED(StringCchCatA(path, MAX_PATH, part));
}
}

void FileXfer_ClearPendingFiles()
{
    // Queue entries borrow their paths from the pending list.
    g_FileTransMgr.m_RecvQueue.clear();
    g_FileTransMgr.m_dwServerSession = 0;
    ReleasePaths(g_FileTransPendingList);
}

template <class TUncomp, class TPacker>
BOOL CFileTransMgr<TUncomp, TPacker>::Init()
{
    IBSNet* pEngine = g_pBSNet;
    if (!pEngine)
        BSAssertFail();
    m_pEngine = pEngine;
    m_dwFlags = FILETRANS_FLAG_SEND | FILETRANS_FLAG_RECV;
    return TRUE;
}

template <class TUncomp, class TPacker>
int CFileTransMgr<TUncomp, TPacker>::OnFileDone(IFile* pFile, DWORD dwSessionID)
{
    if (!pFile)
        return -1;
    int nResult = -1;
    DWORD dwFileHandle = pFile->GetFileHandle();

    switch (pFile->GetMode())
    {
    case 0:
        if (m_dwFlags & FILETRANS_FLAG_SEND)
        {
            // The local send completed even if the acknowledgement cannot be allocated.
            nResult = 0;
            if (m_pEngine->GetSessionSocketState(dwSessionID) != -1)
            {
                CMsg* pMsg = m_pEngine->AllocMsg(FALSE);
                if (!pMsg)
                    break; // Release the completion reference below.
                pMsg->SetOpcode(FILETRANS_OPCODE_ACK);
                BYTE bDone = 1;
                pMsg->WriteBytes(&bDone, 1);
                m_pEngine->SendMsg(dwSessionID, pMsg);
                m_pEngine->ReleaseMsg(pMsg);
            }
        }
        break;
    case 1:
        if ((m_dwFlags & FILETRANS_FLAG_RECV) && dwSessionID == m_dwServerSession &&
            CheckQueueFront(pFile))
        {
            m_RecvQueue.pop_front();
            nResult = (int)m_RecvQueue.size();
        }
        break;
    }

    m_pEngine->CloseSessionTransferFile(0, dwFileHandle);
    return nResult;
}

template <class TUncomp, class TPacker>
int CFileTransMgr<TUncomp, TPacker>::OnFileFailed(DWORD dwSessionID)
{
    m_RecvQueue.clear();
    return m_pEngine->DisconnectSession(dwSessionID, 1);
}

template <class TUncomp, class TPacker>
BOOL CFileTransMgr<TUncomp, TPacker>::BuildRecvQueueAndStart(DWORD dwSessionID,
                                                             const char* pszSubDir,
                                                             const ModuleVersionFileList* pFiles)
{
    if (!pFiles || pFiles->empty() || !dwSessionID || !(m_dwFlags & FILETRANS_FLAG_RECV))
        return FALSE;

    PendingFiles pending;
    for (ModuleVersionFileList::const_iterator it = pFiles->begin(); it != pFiles->end(); ++it)
    {
        const MODULE_VERSION_FILE* pSource = *it;
        if (!pSource)
            return FALSE;
        FILE_TRANS_ENTRY entry = {};
        entry.dwFileID = pSource->dwID;
        entry.dwSize = pSource->dwSize;
        entry.pSource = pSource;
        pending.files.push_back(entry);
        char* path = new char[MAX_PATH];
        pending.files.back().pszPath = path;
        if (!path || FAILED(StringCchCopyA(path, MAX_PATH, g_ServerGlobals.szModuleDir)) ||
            !AppendPathPart(path, g_strFileTransDir.c_str()) || !AppendPathPart(path, pszSubDir) ||
            !AppendPathPart(path, pSource->szPath) || !AppendPathPart(path, pSource->szName))
            return FALSE;
    }

    m_RecvQueue.clear();
    g_FileTransPendingList.swap(pending.files);
    return StartRecv(dwSessionID) != -1;
}

template <class TUncomp, class TPacker>
int CFileTransMgr<TUncomp, TPacker>::StartRecv(DWORD dwSessionID)
{
    m_dwServerSession = 0;
    if (m_RecvQueue.size())
        m_RecvQueue.clear();
    if (!(m_dwFlags & FILETRANS_FLAG_RECV) || !dwSessionID || !g_FileTransPendingList.size())
    {
        BSAssertFail();
        return -1;
    }
    m_dwServerSession = dwSessionID;
    // FileXfer_CopyPendingListTo (0x45af70) is this assignment
    m_RecvQueue = g_FileTransPendingList;
    return SendFrontQueuedFile();
}

template <class TUncomp, class TPacker>
int CFileTransMgr<TUncomp, TPacker>::SendNextQueuedFile()
{
    if (m_RecvQueue.size())
        return SendFrontQueuedFile();
    return 0;
}

template <class TUncomp, class TPacker>
int CFileTransMgr<TUncomp, TPacker>::SendFrontQueuedFile()
{
    int nCount = (int)m_RecvQueue.size();
    if (!nCount)
        return 0;

    FILE_TRANS_ENTRY& entry = m_RecvQueue.front();
    CMsg* pMsg = m_pEngine->AllocMsg(FALSE);
    if (!pMsg)
        return -1;
    if (m_pEngine->BeginSessionFileTransfer(m_dwServerSession, std::string(entry.pszPath),
                                            entry.dwSize, entry.dwOffset, -1) != 1)
    {
        m_pEngine->ReleaseMsg(pMsg);
        return -1;
    }
    pMsg->SetOpcode(FILETRANS_OPCODE_REQ);
    pMsg->WriteBytes(&entry.dwFileID, 4);
    pMsg->WriteBytes(&entry.dwOffset, 4);
    int result = m_pEngine->SendMsg(m_dwServerSession, pMsg);
    m_pEngine->ReleaseMsg(pMsg);
    return (result & 0x8000) ? -1 : nCount;
}

template <class TUncomp, class TPacker>
BOOL CFileTransMgr<TUncomp, TPacker>::CheckQueueFront(IFile* pFile)
{
    if (pFile->GetMode() == -1)
        BSAssertFail();
    if (pFile->GetMode() == 1 && m_RecvQueue.empty())
        return FALSE;
    return TRUE;
}

template class CFileTransMgr<CUncompDummy, CPackerDummy>;

C_ASSERT(FIELD_OFFSET(CFileTransMgrDefault, m_pEngine) == (sizeof(void*) == 8 ? 8 : 0x4));
C_ASSERT(FIELD_OFFSET(CFileTransMgrDefault, m_RecvQueue) == (sizeof(void*) == 8 ? 24 : 0xC));
C_ASSERT(FIELD_OFFSET(CFileTransMgrDefault, m_dwServerSession) == (sizeof(void*) == 8 ? 40 : 0x18));
C_ASSERT(sizeof(CFileTransMgrDefault) == (sizeof(void*) == 8 ? 48 : 0x20));

BOOL FileXfer_InitEngineAndName(const char* pszDir)
{
    g_FileTransMgr.Init();
    g_strFileTransDir.assign(pszDir, strlen(pszDir));
    return TRUE;
}

void FileXfer_ResetQueueAndState_Global()
{
    FileXfer_ClearPendingFiles();
    g_FileTransMgr.Reset();
}
