#include "ClientFileHelpers.h"

#include <strsafe.h>

#include "Client/client.h"      // GetExecutableDirectory

// 0x4F9FD0
BOOL FileTailEquals(const char* pszFile, DWORD dwExpected)
{
    HANDLE hFile = CreateFileA(pszFile, GENERIC_READ, 0, NULL, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, NULL);
    if (hFile == INVALID_HANDLE_VALUE)
        return FALSE;

    DWORD dwTail = 0;
    DWORD dwRead;
    SetFilePointer(hFile, -4, NULL, FILE_END);
    ReadFile(hFile, &dwTail, 4, &dwRead, NULL);
    CloseHandle(hFile);
    return dwTail == dwExpected;
}

// 0x4FB780
HRESULT PrepareWorkingDirectory(char* pszPath, size_t cbPath)
{
    GetExecutableDirectory(pszPath, cbPath);
    SetCurrentDirectoryA(pszPath);
    BOOL bCreated = CreateDirectoryA("RD", NULL);
    if (cbPath > STRSAFE_MAX_CCH)
        return bCreated;    // (the original hands this BOOL back as the result)

    size_t cchPath;
    HRESULT hr = StringCchLengthA(pszPath, cbPath, &cchPath);
    if (FAILED(hr))
        return hr;
    return StringCchCopyA(pszPath + cchPath, cbPath - cchPath, "RD\\");
}
