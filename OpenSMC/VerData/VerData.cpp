#include <windows.h>
#include <string.h>
#include <stdio.h>

namespace
{
    struct sExtEntry
    {
        const char* pszExt;
        const char* pszDesc;
        DWORD       dwVersion;
    };

    const char* const s_apszPakNames[5] =
    {
        "Data",
        "Map",
        "Media",
        "Music",
        "Particles"
    };

    const sExtEntry s_aExtTable[32] =
    {
        { "ban", "Animation(*.ban)",           808529970 },
        { "bmt", "Material(*.bmt)",            808529970 },
        { "bms", "Mesh(*.bms)",                808530224 },
        { "bsk", "Skeleton(*.bsk)",            808529969 },
        { "bsr", "Resource(*.bsr)",            808529977 },
        { "cpd", "Compound(*.cpd)",            808529969 },
        { "efp", "Particle(*.efp)",            808464432 },
        { "ddj", "Texture(*.ddj)",             825241648 },
        { "m",   "MapMesh(*.m)",               825241648 },
        { "o",   "MapObject(*.o)",             825241649 },
        { "t",   "MapTexture(*.t)",            825241649 },
        { "ifo", "Map Info Files(*.ifo)",      0 },
        { "mfo", "Map Project Info(*.mfo)",    0 },
        { "nvm", "Nav Mesh File(*.nvm)",       825241648 },
        { "2dt", "Nav Mesh File(*.2dt)",       825241648 },
        { "skd", "Skill Data(*.skd)",          0 },
        { "txt", "Text(*.txt)",                0 },
        { "vsh", "Vertex Shader(*.vsh)",       0 },
        { "psh", "Pixel Shader(*.psh)",        0 },
        { "c",   "Shader(*.c)",                0 },
        { "wav", "Wave(*.wav)",                0 },
        { "mp3", "Mp3(*.mp3)",                 0 },
        { "dll", "Dll(*.dll)",                 0 },
        { "exe", "Exe(*.exe)",                 0 },
        { "ttf", "True Type Font(*.ttf)",      0 },
        { "pdb", "Program Debug Info(*.pdb)",  0 },
        { "ogg", "Ogg File(*.ogg)",            0 },
        { "dof", "Dungeon File(*.dof)",        808529969 },
        { "o2",  "MapObject(*.o2)",            825241649 },
        { "dat", "Data File(*.dat)",           0 },
        { "des", "NProtect DES File(*.des)",   0 },
        { "ini", "NProtect INI File(*.ini)",   0 }
    };
}

extern "C" __declspec(dllexport) int __cdecl VDDLL_GetFileExtList(
    unsigned int nIndex, char* pszExtOut, unsigned int nExtMax,
    char* pszDescOut, unsigned int nDescMax, DWORD* pdwVersion)
{
    if ((int)nExtMax < 2)
        return 1;
    *pszExtOut = '\0';
    if ((int)nDescMax < 2)
        return 1;
    *pszDescOut = '\0';
    if (nIndex >= 32)
        return 1;

    const char* pszExt  = s_aExtTable[nIndex].pszExt;
    const char* pszDesc = s_aExtTable[nIndex].pszDesc;
    if (strlen(pszDesc) >= nDescMax || strlen(pszExt) >= nExtMax)
        return 1;

    strcpy_s(pszDescOut, nDescMax, pszDesc);
    strcpy_s(pszExtOut, nExtMax, pszExt);
    if (pdwVersion)
        *pdwVersion = s_aExtTable[nIndex].dwVersion;
    return 0;
}

extern "C" __declspec(dllexport) int __cdecl VDDLL_GetFileExtVersion(
    const char* pszExt, char* pszDescOut, unsigned int nDescMax, DWORD* pdwVersion)
{
    if ((int)nDescMax < 2)
        return 1;
    *pszDescOut = '\0';

    for (unsigned int i = 0; i < 32; ++i)
    {
        if (_stricmp(pszExt, s_aExtTable[i].pszExt) == 0)
        {
            if (strlen(s_aExtTable[i].pszDesc) >= nDescMax)
                return 1;
            strcpy_s(pszDescOut, nDescMax, s_aExtTable[i].pszDesc);
            if (pdwVersion)
                *pdwVersion = s_aExtTable[i].dwVersion;
            return 0;
        }
    }
    return 1;
}

extern "C" __declspec(dllexport) int __cdecl VDDLL_GetFileVersion(
    const char* pszFilePath, char* pszDescOut, unsigned int nDescMax, DWORD* pdwVersion)
{
    if (!pszFilePath || !pdwVersion)
        return 1;

    const char* pDot = strrchr(pszFilePath, '.');
    const char* pszExt = pDot ? (pDot + 1) : "";

    int nRes = VDDLL_GetFileExtVersion(pszExt, pszDescOut, nDescMax, pdwVersion);
    if (nRes != 0)
        return nRes;

    if (*pdwVersion != 0)
    {
        HANDLE hFile = CreateFileA(pszFilePath, GENERIC_READ, FILE_SHARE_READ, NULL, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, NULL);
        if (hFile == INVALID_HANDLE_VALUE)
            return 1;

        BYTE abHeader[12] = { 0 };
        DWORD dwRead = 0;
        BOOL bOk = ReadFile(hFile, abHeader, sizeof(abHeader), &dwRead, NULL);
        CloseHandle(hFile);
        if (!bOk || dwRead != sizeof(abHeader))
            return 2;

        // "JMXV" signature (big-endian 0x4A4D5856 / little-endian "JMXV")
        if (memcmp(abHeader, "JMXV", 4) != 0)
            return 3;

        DWORD dwVer = ((DWORD)abHeader[8] << 24) | ((DWORD)abHeader[9] << 16) |
                      ((DWORD)abHeader[10] << 8) | (DWORD)abHeader[11];
        *pdwVersion = dwVer;
    }
    return 0;
}

extern "C" __declspec(dllexport) int __cdecl VDDLL_GetPakName(
    unsigned int nIndex, char* pszOut, unsigned int nMaxLen)
{
    if ((int)nMaxLen < 2)
        return 1;
    *pszOut = '\0';
    if (nIndex < 5)
    {
        if (strlen(s_apszPakNames[nIndex]) >= nMaxLen)
            return 1;
        strcpy_s(pszOut, nMaxLen, s_apszPakNames[nIndex]);
    }
    return 0;
}

extern "C" __declspec(dllexport) int __cdecl VDDLL_GetPathName()
{
    return 1;
}
