#include "VersionCheck.h"

#include <string.h>
#include "project/smc/patch_catalog.h"

// 0x10016AF0
CVersionCheck::CVersionCheck() : m_module(NULL), m_getPakName(NULL)
{
}

// 0x10016BE0, deleting destructor 0x10016B70
CVersionCheck::~CVersionCheck()
{
    Release();
}

// 0x10016C60
bool CVersionCheck::Load()
{
    typedef int (WINAPI *GetFileExtList)(int, char*, int, char*, int, int*);
    Release();
#ifndef _WIN64
    m_module = LoadLibraryA("VerData.dll");
#endif

    GetFileExtList enumerate = reinterpret_cast<GetFileExtList>(
        m_module ? GetProcAddress(m_module, "VDDLL_GetFileExtList") : NULL);
    if (m_module && !enumerate)
    {
        Release();
    }

    m_getPakName = reinterpret_cast<GetPakName>(m_module ? GetProcAddress(m_module, "VDDLL_GetPakName") : NULL);

    for (int index = 0; enumerate && index < 200; ++index)
    {
        FileGroup group = {0};
        char extension[MAX_PATH];
        if (enumerate(index, extension, MAX_PATH, group.description, MAX_PATH, &group.version) != 0)
            break;
        group.id = static_cast<DWORD>(m_groups.size() + 1);
        strcpy_s(group.extension, ".");
        strcat_s(group.extension, extension);
        _strlwr_s(group.extension);
        m_groups.push_back(group);
    }
    if (m_groups.empty())
        for (size_t i = 0; i < _countof(kNativePatchGroups); ++i)
        {
            FileGroup group = {0};
            group.id = static_cast<DWORD>(i + 1);
            strcpy_s(group.extension, kNativePatchGroups[i].extension);
            strcpy_s(group.description, kNativePatchGroups[i].description);
            group.version = kNativePatchGroups[i].version;
            m_groups.push_back(group);
        }

    FileGroup config = {0};
    config.id = static_cast<DWORD>(m_groups.size() + 1);
    strcpy_s(config.extension, ".cfg");
    strcpy_s(config.description, "SMC config file");
    config.version = 1;
    m_groups.push_back(config);

    FileGroup html = {0};
    html.id = static_cast<DWORD>(m_groups.size() + 1);
    strcpy_s(html.extension, ".html");
    strcpy_s(html.description, "SMC mail template");
    html.version = 1;
    m_groups.push_back(html);
    return true;
}

// 0x10017230
void CVersionCheck::Release()
{
    m_groups.clear();
    m_getPakName = NULL;
    if (m_module)
    {
        FreeLibrary(m_module);
        m_module = NULL;
    }
}

// 0x10017790
const CVersionCheck::FileGroup* CVersionCheck::FindGroup(const char* filename) const
{
    char extension[MAX_PATH];
    if (_splitpath_s(filename, NULL, 0, NULL, 0, NULL, 0, extension, _countof(extension)) == 0)
        for (size_t index = 0; index < m_groups.size(); ++index)
            if (_stricmp(extension, m_groups[index].extension) == 0)
                return &m_groups[index];
    return NULL;
}

// 0x100172C0
bool CVersionCheck::IsPackPath(const char* directory) const
{
    if (!directory) return false;
    while (*directory == '\\' || *directory == '/') ++directory;
    if (!m_getPakName)
    {
        for (size_t i = 0; i < _countof(kNativePatchPacks); ++i)
        {
            size_t length = strlen(kNativePatchPacks[i]);
            if (_strnicmp(directory, kNativePatchPacks[i], length) == 0 &&
                (!directory[length] || directory[length] == '\\' || directory[length] == '/')) return true;
        }
        return false;
    }
    for (int index = 0; index < 64; ++index)
    {
        char name[512] = "";
        m_getPakName(index, name, _countof(name));
        name[_countof(name) - 1] = '\0';
        if (!name[0])
            return false;
        _strlwr_s(name);
        size_t length=strlen(name);
        if (_strnicmp(directory,name,length)==0 &&
            (!directory[length] || directory[length]=='\\' || directory[length]=='/'))
            return true;
    }
    return false;
}
