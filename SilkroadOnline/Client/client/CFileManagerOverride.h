#pragma once

#include "GFXFileManager/FileManager.h"
#include <map>
#include <string>

// CFileManagerOverride (Phase C, not in the original): wraps a pack IFileManager and serves a
// loose file from the pack's root directory when one exists there, falling back to the pack
// otherwise. Reads of loose files go through a bounded payload cache (LRU, byte budget) so
// repeated opens of the same loose file (textures re-read by the loader thread, retries)
// do not re-hit the disk. Pack files are untouched: their handles delegate to the pack manager.
//
// The loose root is the directory the pack manager already reports via GetRootDirectory
// (set by CGame::OpenPackFiles right after creation), so no new configuration is needed:
// drop a file under Media\/Data\/Map\/... and it overrides the packed copy.
class CFileManagerOverride : public IFileManager
{
public:
    explicit CFileManagerOverride(IFileManager* pPack);
    ~CFileManagerOverride();

    // Non-delegating identity/config: answered from the pack (or the wrapper's own cache knob).
    virtual int GetType() override;
    virtual BOOL SetConfig(int nKey, int nValue) override;
    virtual BOOL GetConfig(int nKey, int* pnValue) override;

    // Container/file opens.
    virtual BOOL CreateContainer(const char* pszName, const char* pszKey) override;
    virtual BOOL OpenContainer(const char* pszName, const char* pszKey, BYTE nMode) override;
    virtual BOOL CloseContainer() override;
    virtual BOOL IsOpen() override;
    virtual BOOL CloseAllFiles() override;
    virtual int GetOpenFileCount() override;
    virtual HANDLE OpenFindData(FM_FIND_DATA* pData) override;
    virtual BOOL OpenArchive(CJArchiveFm* pArchive, const char* pszName, DWORD dwAccess,
                             DWORD dwSize) override;
    virtual HANDLE Open(const char* pszName, DWORD dwAccess, DWORD dwSize) override;
    virtual HANDLE OpenStub() override;
    virtual int QueryStub() override;
    virtual BOOL CreateWriteArchive(CJArchiveFm* pArchive, const char* pszName,
                                    DWORD dwSize) override;
    virtual HANDLE CreateWriteFile(const char* pszName, DWORD dwSize) override;
    virtual BOOL DeleteFile(const char* pszName) override;

    // File I/O (loose handles are served from the cache image; pack handles delegate).
    virtual BOOL Close(HANDLE hFile) override;
    virtual BOOL Read(HANDLE hFile, void* pBuffer, DWORD dwSize, DWORD* pdwRead) override;
    virtual BOOL Write(HANDLE hFile, const void* pBuffer, DWORD dwSize, DWORD* pdwWritten) override;
    virtual const char* GetExeDirectory() override;
    virtual const char* GetExeFileName() override;
    virtual LARGE_INTEGER* GetCurrentDirectoryPos(LARGE_INTEGER* pPos) override;
    virtual BOOL SetCurrentDirectoryPos(LARGE_INTEGER pos) override;
    virtual BOOL CreateDirectory(const char* pszName) override;
    virtual BOOL RemoveDirectory(const char* pszName) override;
    virtual BOOL ResetDirectory() override;
    virtual BOOL SetCurrentDirectory(const char* pszName) override;
    virtual DWORD GetCurrentDirectory(DWORD cchOut, char* pszOut) override;
    virtual BOOL SetRootDirectory(const char* pszPath) override;
    virtual BOOL GetRootDirectory(char* pszOut) override;
    virtual FM_FIND_HANDLE* FindFirstFile(FM_FIND_HANDLE* pHandle, const char* pszPattern,
                                          FM_FIND_DATA* pData) override;
    virtual BOOL FindNextFile(FM_FIND_HANDLE* pHandle, FM_FIND_DATA* pData) override;
    virtual BOOL FindClose(FM_FIND_HANDLE* pHandle) override;
    virtual BOOL GetFileName(HANDLE hFile, char* pszOut, DWORD cchOut) override;
    virtual DWORD GetFileSize(HANDLE hFile, DWORD* pdwSizeHigh) override;
    virtual BOOL GetFileTime(HANDLE hFile, FILETIME* pftCreation, FILETIME* pftLastWrite) override;
    virtual BOOL SetFileTime(HANDLE hFile, FILETIME* pftCreation, FILETIME* pftLastWrite) override;
    virtual DWORD Seek(HANDLE hFile, LONG lDistance, DWORD dwMoveMethod) override;
    virtual HWND GetHwnd() override;
    virtual HWND SetHwnd(HWND hWnd) override;
    virtual PFN_FM_CALLBACK SetCallback(PFN_FM_CALLBACK pfnCallback) override;
    virtual BOOL ImportDirectory(const char* pszSrcDir, const char* pszDstDir,
                                 const char* pszName, BYTE bOverwrite) override;
    virtual BOOL ImportFile(const char* pszSrcDir, const char* pszDstDir,
                            const char* pszFileName, BYTE bOverwrite) override;
    virtual BOOL ExportDirectory(const char* pszSrcDir, const char* pszDstDir,
                                 const char* pszName, BYTE bOverwrite) override;
    virtual BOOL ExportFile(const char* pszSrcDir, const char* pszDstDir,
                            const char* pszFileName, BYTE bOverwrite) override;
    virtual int Access(const char* pszName, int nMode) override;
    virtual BOOL RefreshCurrentDirectory() override;
    virtual int OptionStub(DWORD dwOption) override;
    virtual BOOL LockDirectory(DWORD dwParam) override;
    virtual BOOL UnlockDirectory() override;
    virtual BOOL ShowFileDialog(FM_FILE_DIALOG* pDialog) override;
    virtual BOOL TraverseDirectory(PFN_FM_TRAVERSE pfnTraverse, const char* pszFilter,
                                   void* pUser) override;
    virtual DWORD GetVersion() override;
    virtual BOOL CheckVersion(DWORD dwVersion) override;

    // Cache controls (used by the diagnostics line in CGame and the tests).
    void SetCacheBudgetBytes(size_t nBytes);
    size_t CacheBytes() const { return m_cacheBytes; }
    unsigned CacheHits() const { return m_hits; }
    unsigned CacheMisses() const { return m_misses; }

private:
    struct LooseFile
    {
        std::string path;    // full loose path (root + name); empty for pack handles never stored here
        std::string data;    // whole file image (loose overrides are development assets: small)
        DWORD position = 0;  // read/seek cursor
        bool writable = false;
    };
    struct CacheEntry
    {
        std::string data;
        unsigned long long lastUse;
    };
    bool IsLoose(HANDLE hFile) const;
    void FlushLoose(LooseFile& file);
    // Returns the cached (or freshly read) loose image, or NULL when no loose file exists.
    const std::string* LooseImage(const std::string& strFullPath);
    std::string LoosePath(const char* pszName) const;

    IFileManager* m_pPack;
    std::map<HANDLE, LooseFile> m_looseHandles;
    HANDLE m_nextLooseHandle;
    std::map<std::string, CacheEntry> m_cache;
    size_t m_cacheBytes;
    size_t m_cacheBudget;
    unsigned long long m_useClock;
    unsigned m_hits;
    unsigned m_misses;
};
