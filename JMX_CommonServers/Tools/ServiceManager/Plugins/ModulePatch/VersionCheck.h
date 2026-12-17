#pragma once

#include <windows.h>
#include <string>
#include <vector>

// ModulePatch.dll, vftable 0x1008A5C4.
class CVersionCheck
{
public:
    struct FileGroup
    {
        DWORD id;
        char extension[MAX_PATH];
        char description[MAX_PATH];
        int version;
    };

    CVersionCheck();
    virtual ~CVersionCheck();
    bool Load();
    void Release();
    const FileGroup* FindGroup(const char* filename) const;
    bool IsPackPath(const char* directory) const;

private:
    typedef int (WINAPI *GetPakName)(int, char*, int);
    HMODULE m_module;
    GetPakName m_getPakName;
    // Resolved by the original's Load (all five VDDLL entries) but never called.
    FARPROC m_pfnGetFileVersion;
    FARPROC m_pfnGetFileExtVersion;
    FARPROC m_pfnGetPathName;
    std::vector<FileGroup> m_groups;
};
