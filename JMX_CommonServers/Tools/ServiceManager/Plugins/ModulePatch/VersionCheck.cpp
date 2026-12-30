#include "VersionCheck.h"

#include <string.h>

// 0x10016AF0
CVersionCheck::CVersionCheck()
    : m_module(NULL), m_getPakName(NULL), m_pfnGetFileVersion(NULL),
      m_pfnGetFileExtVersion(NULL), m_pfnGetPathName(NULL)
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
    m_module = LoadLibraryA("VerData.dll");
    if (!m_module)
        return false;

    GetFileExtList enumerate = reinterpret_cast<GetFileExtList>(
        GetProcAddress(m_module, "VDDLL_GetFileExtList"));
    if (!enumerate)
    {
        Release();
        return false;
    }

    m_getPakName = reinterpret_cast<GetPakName>(GetProcAddress(m_module, "VDDLL_GetPakName"));
    // The original Load resolves the other three entries too (and never calls them).
    m_pfnGetPathName = GetProcAddress(m_module, "VDDLL_GetPathName");
    m_pfnGetFileVersion = GetProcAddress(m_module, "VDDLL_GetFileVersion");
    m_pfnGetFileExtVersion = GetProcAddress(m_module, "VDDLL_GetFileExtVersion");

    for (int index = 0; ; ++index)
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
    if (!m_getPakName)
        return false;
    for (int index = 0; ; ++index)
    {
        char name[512] = "";
        m_getPakName(index, name, _countof(name));
        name[_countof(name) - 1] = '\0';
        if (!name[0])
            return false;
        // The name of the archive is the first folder of the path, in any case.
        const size_t length = strlen(name);
        if (_strnicmp(directory, name, length) == 0 && (!directory[length] || directory[length] == '\\'))
            return true;
    }
}
