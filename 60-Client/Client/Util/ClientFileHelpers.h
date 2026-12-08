#pragma once

// ClientFileHelpers.h: two file helpers of the client's crash / report writer (free functions,
// sro_client 0x4F9FD0 / 0x4FB780; no names in the binary, function names ours).

#include <windows.h>

// 0x4F9FD0 (cdecl): TRUE when the last four bytes of the file pszFile are dwExpected. FALSE when
// the file cannot be opened.
BOOL FileTailEquals(const char* pszFile, DWORD dwExpected);

// 0x4FB780 (cdecl): the directory of the executable into pszPath (cbPath bytes), made the current
// directory, the subdirectory "RD" created in it (an existing one is not an error) and "RD\" appended
// to pszPath. The HRESULT of the append; negative when pszPath does not hold a terminated string
// within cbPath bytes.
HRESULT PrepareWorkingDirectory(char* pszPath, size_t cbPath);
