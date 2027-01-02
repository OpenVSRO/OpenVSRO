#include "CFileManagerOverride.h"
#include "GFXFileManager/JArchiveFm.h"
#include <algorithm>

// Not in the original (Phase C): see CFileManagerOverride.h. Loose handles are invented values
// in a reserved range so they can never collide with the pack manager's own handles; reads and
// seeks on them are served from the cached image. Everything else delegates to the pack.

namespace
{
    const HANDLE kLooseHandleBase = reinterpret_cast<HANDLE>(static_cast<INT_PTR>(0x7FF00000));
    const size_t kDefaultCacheBudget = 64u * 1024u * 1024u;   // 64 MiB of loose payloads
}

CFileManagerOverride::CFileManagerOverride(IFileManager* pPack)
    : m_pPack(pPack), m_nextLooseHandle(kLooseHandleBase), m_cacheBytes(0),
      m_cacheBudget(kDefaultCacheBudget), m_useClock(0), m_hits(0), m_misses(0)
{
}

CFileManagerOverride::~CFileManagerOverride()
{
    // The pack manager outlives the wrapper (CGame owns both); loose handles are plain memory.
    m_looseHandles.clear();
    m_cache.clear();
}

bool CFileManagerOverride::IsLoose(HANDLE hFile) const
{
    return m_looseHandles.find(hFile) != m_looseHandles.end();
}

// ---- identity / config (delegated) ----

int CFileManagerOverride::GetType() { return m_pPack->GetType(); }

BOOL CFileManagerOverride::SetConfig(int nKey, int nValue)
{
    // Key 3 (ours): cache budget in MiB. Keys 1/2 keep the pack's meaning.
    if (nKey == 3)
    {
        SetCacheBudgetBytes(static_cast<size_t>(nValue) * 1024u * 1024u);
        return TRUE;
    }
    return m_pPack->SetConfig(nKey, nValue);
}

BOOL CFileManagerOverride::GetConfig(int nKey, int* pnValue)
{
    if (nKey == 3)
    {
        if (pnValue)
            *pnValue = static_cast<int>(m_cacheBudget / (1024u * 1024u));
        return TRUE;
    }
    return m_pPack->GetConfig(nKey, pnValue);
}

// ---- container (delegated; the loose root is the pack's own root directory) ----

BOOL CFileManagerOverride::CreateContainer(const char* pszName, const char* pszKey)
{
    return m_pPack->CreateContainer(pszName, pszKey);
}
BOOL CFileManagerOverride::OpenContainer(const char* pszName, const char* pszKey, BYTE nMode)
{
    return m_pPack->OpenContainer(pszName, pszKey, nMode);
}
BOOL CFileManagerOverride::CloseContainer() { return m_pPack->CloseContainer(); }
BOOL CFileManagerOverride::IsOpen() { return m_pPack->IsOpen(); }

BOOL CFileManagerOverride::CloseAllFiles()
{
    for (auto& kv : m_looseHandles)
        if (kv.second.writable)
            FlushLoose(kv.second);
    m_looseHandles.clear();
    return m_pPack->CloseAllFiles();
}

int CFileManagerOverride::GetOpenFileCount()
{
    return m_pPack->GetOpenFileCount() + static_cast<int>(m_looseHandles.size());
}

HANDLE CFileManagerOverride::OpenFindData(FM_FIND_DATA* pData)
{
    return m_pPack->OpenFindData(pData);
}

// ---- loose lookup ----

std::string CFileManagerOverride::LoosePath(const char* pszName) const
{
    char szRoot[MAX_PATH] = {};
    if (!m_pPack->GetRootDirectory(szRoot) || !pszName || !*pszName)
        return std::string();
    std::string strRoot(szRoot);
    if (!strRoot.empty() && strRoot.back() != '\\' && strRoot.back() != '/')
        strRoot += '\\';
    return strRoot + pszName;
}

const std::string* CFileManagerOverride::LooseImage(const std::string& strFullPath)
{
    auto it = m_cache.find(strFullPath);
    if (it != m_cache.end())
    {
        ++m_hits;
        it->second.lastUse = ++m_useClock;
        return &it->second.data;
    }
    ++m_misses;
    HANDLE hDisk = CreateFileA(strFullPath.c_str(), GENERIC_READ, FILE_SHARE_READ, NULL,
                               OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, NULL);
    if (hDisk == INVALID_HANDLE_VALUE)
        return NULL;
    DWORD dwSize = GetFileSize(hDisk, NULL);
    if (dwSize == INVALID_FILE_SIZE)
    {
        CloseHandle(hDisk);
        return NULL;
    }
    CacheEntry entry;
    entry.data.resize(dwSize);
    DWORD dwRead = 0;
    BOOL ok = dwSize == 0 ||
              ReadFile(hDisk, &entry.data[0], dwSize, &dwRead, NULL) != FALSE;
    CloseHandle(hDisk);
    if (!ok || dwRead != dwSize)
        return NULL;
    entry.lastUse = ++m_useClock;
    // Evict least-recently-used until the new image fits (an image larger than the
    // budget is served uncached: correct, just not remembered).
    while (!m_cache.empty() && m_cacheBytes + entry.data.size() > m_cacheBudget)
    {
        auto victim = std::min_element(m_cache.begin(), m_cache.end(),
            [](const std::pair<const std::string, CacheEntry>& a,
               const std::pair<const std::string, CacheEntry>& b) {
                return a.second.lastUse < b.second.lastUse;
            });
        m_cacheBytes -= victim->second.data.size();
        m_cache.erase(victim);
    }
    if (entry.data.size() > m_cacheBudget)
    {
        // Keep it in a side slot of the caller's LooseFile instead: signal via a
        // thread_local-free path -- return NULL and let Open() read loose directly.
        return NULL;
    }
    m_cacheBytes += entry.data.size();
    auto inserted = m_cache.emplace(strFullPath, std::move(entry));
    return &inserted.first->second.data;
}

void CFileManagerOverride::SetCacheBudgetBytes(size_t nBytes)
{
    m_cacheBudget = nBytes;
    while (!m_cache.empty() && m_cacheBytes > m_cacheBudget)
    {
        auto victim = std::min_element(m_cache.begin(), m_cache.end(),
            [](const std::pair<const std::string, CacheEntry>& a,
               const std::pair<const std::string, CacheEntry>& b) {
                return a.second.lastUse < b.second.lastUse;
            });
        m_cacheBytes -= victim->second.data.size();
        m_cache.erase(victim);
    }
}

void CFileManagerOverride::FlushLoose(LooseFile& file)
{
    if (!file.writable || file.path.empty())
        return;
    HANDLE hDisk = CreateFileA(file.path.c_str(), GENERIC_WRITE, 0, NULL, CREATE_ALWAYS,
                               FILE_ATTRIBUTE_NORMAL, NULL);
    if (hDisk == INVALID_HANDLE_VALUE)
        return;
    DWORD dwWritten = 0;
    WriteFile(hDisk, file.data.data(), static_cast<DWORD>(file.data.size()), &dwWritten, NULL);
    CloseHandle(hDisk);
    // The cached image (if any) is now stale; drop it so the next open re-reads.
    auto it = m_cache.find(file.path);
    if (it != m_cache.end())
    {
        m_cacheBytes -= it->second.data.size();
        m_cache.erase(it);
    }
}

// ---- opens ----

HANDLE CFileManagerOverride::Open(const char* pszName, DWORD dwAccess, DWORD dwSize)
{
    (void)dwSize;
    const bool bWrite = (dwAccess & GENERIC_WRITE) != 0;
    const std::string strPath = LoosePath(pszName);
    if (!strPath.empty())
    {
        if (bWrite)
        {
            // Loose write: start from the existing loose image when present.
            LooseFile file;
            file.path = strPath;
            file.writable = true;
            if (const std::string* pImage = LooseImage(strPath))
                file.data = *pImage;
            HANDLE hLoose = m_nextLooseHandle;
            m_nextLooseHandle = reinterpret_cast<HANDLE>(reinterpret_cast<INT_PTR>(m_nextLooseHandle) + 1);
            m_looseHandles.emplace(hLoose, std::move(file));
            return hLoose;
        }
        if (const std::string* pImage = LooseImage(strPath))
        {
            LooseFile file;
            file.path = strPath;
            file.writable = false;
            file.data = *pImage;
            HANDLE hLoose = m_nextLooseHandle;
            m_nextLooseHandle = reinterpret_cast<HANDLE>(reinterpret_cast<INT_PTR>(m_nextLooseHandle) + 1);
            m_looseHandles.emplace(hLoose, std::move(file));
            return hLoose;
        }
    }
    return m_pPack->Open(pszName, dwAccess, dwSize);
}

BOOL CFileManagerOverride::OpenArchive(CJArchiveFm* pArchive, const char* pszName,
                                       DWORD dwAccess, DWORD dwSize)
{
    // Archives read through the buffer in CJArchiveFm, driven by Read/Seek on the handle it
    // stores. Serving a loose handle here therefore works unchanged: the archive just sees a
    // (loose) file. Writes go to the pack (archives are read-only in the client in practice).
    if ((dwAccess & GENERIC_WRITE) == 0)
    {
        HANDLE hLoose = Open(pszName, dwAccess, dwSize);
        if (hLoose != INVALID_HANDLE_VALUE && IsLoose(hLoose))
        {
            pArchive->m_pFileManager = this;
            pArchive->m_hFile = hLoose;
            pArchive->m_bWrite = false;
            pArchive->m_bOwnHandle = true;
            pArchive->m_pCur = pArchive->m_pEnd;
            return TRUE;
        }
        if (hLoose != INVALID_HANDLE_VALUE)
            m_pPack->Close(hLoose);
    }
    return m_pPack->OpenArchive(pArchive, pszName, dwAccess, dwSize);
}

HANDLE CFileManagerOverride::OpenStub() { return m_pPack->OpenStub(); }
int CFileManagerOverride::QueryStub() { return m_pPack->QueryStub(); }

BOOL CFileManagerOverride::CreateWriteArchive(CJArchiveFm* pArchive, const char* pszName,
                                              DWORD dwSize)
{
    return m_pPack->CreateWriteArchive(pArchive, pszName, dwSize);
}

HANDLE CFileManagerOverride::CreateWriteFile(const char* pszName, DWORD dwSize)
{
    // Writes always go loose (the pack is read-only for game data in the client).
    HANDLE hLoose = Open(pszName, GENERIC_WRITE, dwSize);
    return hLoose != INVALID_HANDLE_VALUE ? hLoose : m_pPack->CreateWriteFile(pszName, dwSize);
}

BOOL CFileManagerOverride::DeleteFile(const char* pszName)
{
    const std::string strPath = LoosePath(pszName);
    if (!strPath.empty() && DeleteFileA(strPath.c_str()))
        return TRUE;
    return m_pPack->DeleteFile(pszName);
}

// ---- file I/O ----

BOOL CFileManagerOverride::Close(HANDLE hFile)
{
    auto it = m_looseHandles.find(hFile);
    if (it == m_looseHandles.end())
        return m_pPack->Close(hFile);
    if (it->second.writable)
        FlushLoose(it->second);
    m_looseHandles.erase(it);
    return TRUE;
}

BOOL CFileManagerOverride::Read(HANDLE hFile, void* pBuffer, DWORD dwSize, DWORD* pdwRead)
{
    auto it = m_looseHandles.find(hFile);
    if (it == m_looseHandles.end())
        return m_pPack->Read(hFile, pBuffer, dwSize, pdwRead);
    LooseFile& file = it->second;
    const DWORD dwAvail = file.position < file.data.size()
        ? static_cast<DWORD>(file.data.size() - file.position) : 0;
    const DWORD dwCopy = dwSize < dwAvail ? dwSize : dwAvail;
    if (dwCopy)
        memcpy(pBuffer, file.data.data() + file.position, dwCopy);
    file.position += dwCopy;
    if (pdwRead)
        *pdwRead = dwCopy;
    return TRUE;
}

BOOL CFileManagerOverride::Write(HANDLE hFile, const void* pBuffer, DWORD dwSize,
                                 DWORD* pdwWritten)
{
    auto it = m_looseHandles.find(hFile);
    if (it == m_looseHandles.end())
        return m_pPack->Write(hFile, pBuffer, dwSize, pdwWritten);
    LooseFile& file = it->second;
    const size_t nEnd = static_cast<size_t>(file.position) + dwSize;
    if (nEnd > file.data.size())
        file.data.resize(nEnd);
    memcpy(&file.data[file.position], pBuffer, dwSize);
    file.position += dwSize;
    if (pdwWritten)
        *pdwWritten = dwSize;
    return TRUE;
}

const char* CFileManagerOverride::GetExeDirectory() { return m_pPack->GetExeDirectory(); }
const char* CFileManagerOverride::GetExeFileName() { return m_pPack->GetExeFileName(); }
LARGE_INTEGER* CFileManagerOverride::GetCurrentDirectoryPos(LARGE_INTEGER* pPos)
{
    return m_pPack->GetCurrentDirectoryPos(pPos);
}
BOOL CFileManagerOverride::SetCurrentDirectoryPos(LARGE_INTEGER pos)
{
    return m_pPack->SetCurrentDirectoryPos(pos);
}
BOOL CFileManagerOverride::CreateDirectory(const char* pszName) { return m_pPack->CreateDirectory(pszName); }
BOOL CFileManagerOverride::RemoveDirectory(const char* pszName) { return m_pPack->RemoveDirectory(pszName); }
BOOL CFileManagerOverride::ResetDirectory() { return m_pPack->ResetDirectory(); }
BOOL CFileManagerOverride::SetCurrentDirectory(const char* pszName) { return m_pPack->SetCurrentDirectory(pszName); }
DWORD CFileManagerOverride::GetCurrentDirectory(DWORD cchOut, char* pszOut)
{
    return m_pPack->GetCurrentDirectory(cchOut, pszOut);
}
BOOL CFileManagerOverride::SetRootDirectory(const char* pszPath)
{
    return m_pPack->SetRootDirectory(pszPath);
}
BOOL CFileManagerOverride::GetRootDirectory(char* pszOut) { return m_pPack->GetRootDirectory(pszOut); }
FM_FIND_HANDLE* CFileManagerOverride::FindFirstFile(FM_FIND_HANDLE* pHandle, const char* pszPattern,
                                                    FM_FIND_DATA* pData)
{
    return m_pPack->FindFirstFile(pHandle, pszPattern, pData);
}
BOOL CFileManagerOverride::FindNextFile(FM_FIND_HANDLE* pHandle, FM_FIND_DATA* pData)
{
    return m_pPack->FindNextFile(pHandle, pData);
}
BOOL CFileManagerOverride::FindClose(FM_FIND_HANDLE* pHandle) { return m_pPack->FindClose(pHandle); }

BOOL CFileManagerOverride::GetFileName(HANDLE hFile, char* pszOut, DWORD cchOut)
{
    auto it = m_looseHandles.find(hFile);
    if (it == m_looseHandles.end())
        return m_pPack->GetFileName(hFile, pszOut, cchOut);
    if (!pszOut || cchOut == 0)
        return FALSE;
    strncpy_s(pszOut, cchOut, it->second.path.c_str(), _TRUNCATE);
    return TRUE;
}

DWORD CFileManagerOverride::GetFileSize(HANDLE hFile, DWORD* pdwSizeHigh)
{
    auto it = m_looseHandles.find(hFile);
    if (it == m_looseHandles.end())
        return m_pPack->GetFileSize(hFile, pdwSizeHigh);
    if (pdwSizeHigh)
        *pdwSizeHigh = 0;
    return static_cast<DWORD>(it->second.data.size());
}

BOOL CFileManagerOverride::GetFileTime(HANDLE hFile, FILETIME* pftCreation, FILETIME* pftLastWrite)
{
    auto it = m_looseHandles.find(hFile);
    if (it == m_looseHandles.end())
        return m_pPack->GetFileTime(hFile, pftCreation, pftLastWrite);
    HANDLE hDisk = CreateFileA(it->second.path.c_str(), GENERIC_READ, FILE_SHARE_READ, NULL,
                               OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, NULL);
    if (hDisk == INVALID_HANDLE_VALUE)
        return FALSE;
    BOOL ok = ::GetFileTime(hDisk, pftCreation, pftLastWrite, NULL);
    CloseHandle(hDisk);
    return ok;
}

BOOL CFileManagerOverride::SetFileTime(HANDLE hFile, FILETIME* pftCreation, FILETIME* pftLastWrite)
{
    auto it = m_looseHandles.find(hFile);
    if (it == m_looseHandles.end())
        return m_pPack->SetFileTime(hFile, pftCreation, pftLastWrite);
    HANDLE hDisk = CreateFileA(it->second.path.c_str(), GENERIC_WRITE, 0, NULL, OPEN_EXISTING,
                               FILE_ATTRIBUTE_NORMAL, NULL);
    if (hDisk == INVALID_HANDLE_VALUE)
        return FALSE;
    BOOL ok = ::SetFileTime(hDisk, pftCreation, pftLastWrite, NULL);
    CloseHandle(hDisk);
    return ok;
}

DWORD CFileManagerOverride::Seek(HANDLE hFile, LONG lDistance, DWORD dwMoveMethod)
{
    auto it = m_looseHandles.find(hFile);
    if (it == m_looseHandles.end())
        return m_pPack->Seek(hFile, lDistance, dwMoveMethod);
    LooseFile& file = it->second;
    LONG nNewPos;
    switch (dwMoveMethod)
    {
    case FILE_BEGIN: nNewPos = lDistance; break;
    case FILE_CURRENT: nNewPos = static_cast<LONG>(file.position) + lDistance; break;
    case FILE_END: nNewPos = static_cast<LONG>(file.data.size()) + lDistance; break;
    default: return static_cast<DWORD>(-1);
    }
    if (nNewPos < 0)
        return static_cast<DWORD>(-1);
    file.position = static_cast<DWORD>(nNewPos);
    return file.position;
}

HWND CFileManagerOverride::GetHwnd() { return m_pPack->GetHwnd(); }
HWND CFileManagerOverride::SetHwnd(HWND hWnd) { return m_pPack->SetHwnd(hWnd); }
PFN_FM_CALLBACK CFileManagerOverride::SetCallback(PFN_FM_CALLBACK pfnCallback)
{
    return m_pPack->SetCallback(pfnCallback);
}
BOOL CFileManagerOverride::ImportDirectory(const char* pszSrcDir, const char* pszDstDir,
                                           const char* pszName, BYTE bOverwrite)
{
    return m_pPack->ImportDirectory(pszSrcDir, pszDstDir, pszName, bOverwrite);
}
BOOL CFileManagerOverride::ImportFile(const char* pszSrcDir, const char* pszDstDir,
                                      const char* pszFileName, BYTE bOverwrite)
{
    return m_pPack->ImportFile(pszSrcDir, pszDstDir, pszFileName, bOverwrite);
}
BOOL CFileManagerOverride::ExportDirectory(const char* pszSrcDir, const char* pszDstDir,
                                           const char* pszName, BYTE bOverwrite)
{
    return m_pPack->ExportDirectory(pszSrcDir, pszDstDir, pszName, bOverwrite);
}
BOOL CFileManagerOverride::ExportFile(const char* pszSrcDir, const char* pszDstDir,
                                      const char* pszFileName, BYTE bOverwrite)
{
    return m_pPack->ExportFile(pszSrcDir, pszDstDir, pszFileName, bOverwrite);
}

int CFileManagerOverride::Access(const char* pszName, int nMode)
{
    const std::string strPath = LoosePath(pszName);
    if (!strPath.empty())
    {
        DWORD dwMode = 0;
        if (nMode == 0 || nMode == 2)
            dwMode = GENERIC_READ;
        else if (nMode == 4)
            dwMode = GENERIC_WRITE;
        else if (nMode == 6)
            dwMode = GENERIC_READ | GENERIC_WRITE;
        HANDLE hDisk = CreateFileA(strPath.c_str(), dwMode, FILE_SHARE_READ | FILE_SHARE_WRITE,
                                   NULL, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, NULL);
        if (hDisk != INVALID_HANDLE_VALUE)
        {
            CloseHandle(hDisk);
            return 0;
        }
    }
    return m_pPack->Access(pszName, nMode);
}

BOOL CFileManagerOverride::RefreshCurrentDirectory() { return m_pPack->RefreshCurrentDirectory(); }
int CFileManagerOverride::OptionStub(DWORD dwOption) { return m_pPack->OptionStub(dwOption); }
BOOL CFileManagerOverride::LockDirectory(DWORD dwParam) { return m_pPack->LockDirectory(dwParam); }
BOOL CFileManagerOverride::UnlockDirectory() { return m_pPack->UnlockDirectory(); }
BOOL CFileManagerOverride::ShowFileDialog(FM_FILE_DIALOG* /*pDialog*/)
{
    return FALSE;   // the DLL's interface body (tools only); never called on the client path
}
BOOL CFileManagerOverride::TraverseDirectory(PFN_FM_TRAVERSE /*pfnTraverse*/,
                                             const char* /*pszFilter*/, void* /*pUser*/)
{
    return FALSE;
}
DWORD CFileManagerOverride::GetVersion() { return 0x1007; }
BOOL CFileManagerOverride::CheckVersion(DWORD dwVersion) { return dwVersion == 0x1007; }

// The DLL's interface bodies (IFileManager.cpp in GFXFileManager.dll), referenced by the base
// vtable whenever a derived manager is instantiated in the client. Bodies match the DLL's
// (ShowFileDialog is a tools dialog, never shown by the client; GetVersion/CheckVersion are
// the version handshake). Defined here so the client links without the DLL's objects.
BOOL IFileManager::ShowFileDialog(FM_FILE_DIALOG* /*pDialog*/) { return FALSE; }
BOOL IFileManager::TraverseDirectory(PFN_FM_TRAVERSE /*pfnTraverse*/, const char* /*pszFilter*/,
                                     void* /*pUser*/)
{
    return FALSE;
}
DWORD IFileManager::GetVersion() { return 0x1007; }
BOOL IFileManager::CheckVersion(DWORD dwVersion) { return dwVersion == 0x1007; }
