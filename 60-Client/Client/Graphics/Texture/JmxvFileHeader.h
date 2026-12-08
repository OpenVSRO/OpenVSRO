#pragma once

#include <windows.h>

#include "BSLib/BSDebug.h"                 // BSAssertDialog
#include "GFXFileManager/JArchiveFm.h"     // CJArchiveFm (ReadValue; its file manager's GetFileName / GetFileSize)

// The objengine loaders' file-header check (name ours). Each objengine file starts with a 12-byte
// signature "JMXV<tag> <version>" followed by its section table; ReadAndValidateResourceHeader
// (0xBCE3B0, ResObject.cpp), ReadAndValidateCompoundHeader (0xC27FD0, CompoundObj.cpp) and
// ReadAndValidateDofHeader (0xC209A0, DungeonObj.cpp) are three copies of the same steps with their
// own header size, tag, version and assert texts:
//   1. the file's path (file manager slot 34) for the messages;
//   2. a file shorter than the header: assert, fail;
//   3. the header is read whole (the out-of-line ReadValue COMDAT of its size);
//   4. bytes 4..7 compared big-endian with the tag ("RES ", "CPD ", "DOF "): assert, fail;
//   5. bytes 8..11 compared big-endian with the version ("0109", "0101"): assert with the expected and
//      the file's version as numbers, fail.
struct SJmxvHeaderCheck
{
    DWORD       dwTag;              // bytes 4..7, big-endian
    DWORD       dwVersion;          // bytes 8..11, big-endian
    const char* pszSourceFile;      // the assert's source file
    int         nLineShort;         // the file is shorter than the header
    const char* pszFormatShort;     //   (one %s: the path)
    int         nLineTag;           // the tag differs
    const char* pszFormatTag;       //   (one %s: the path)
    int         nLineVersion;       // the version differs
    const char* pszFormatVersion;   //   (%s the path, %d the expected version, %d the file's)
};

// The 4 signature bytes at pBytes as a big-endian number (the inlined byte swap of the checks).
inline DWORD JmxvBigEndianTag(const char* pBytes)
{
    const BYTE* p = reinterpret_cast<const BYTE*>(pBytes);
    return (DWORD(p[0]) << 24) | (DWORD(p[1]) << 16) | (DWORD(p[2]) << 8) | DWORD(p[3]);
}

// THeader begins with char szSignature[12].
template <class THeader>
BOOL ReadJmxvFileHeader(CJArchiveFm& ar, THeader& header, const SJmxvHeaderCheck& check)
{
    char szPath[1024];
    ar.m_pFileManager->GetFileName(ar.m_hFile, szPath, sizeof(szPath));
    if (ar.m_pFileManager->GetFileSize(ar.m_hFile, NULL) < sizeof(THeader))
    {
        if (!BSAssertDialog(check.nLineShort, check.pszSourceFile, check.pszFormatShort, szPath))
            __debugbreak();
        return FALSE;
    }

    ar.ReadValue(header);
    if (JmxvBigEndianTag(header.szSignature + 4) != check.dwTag)
    {
        if (!BSAssertDialog(check.nLineTag, check.pszSourceFile, check.pszFormatTag, szPath))
            __debugbreak();
        return FALSE;
    }
    DWORD dwFileVersion = JmxvBigEndianTag(header.szSignature + 8);
    if (dwFileVersion != check.dwVersion)
    {
        if (!BSAssertDialog(check.nLineVersion, check.pszSourceFile, check.pszFormatVersion, szPath,
                            check.dwVersion, dwFileVersion))
            __debugbreak();
        return FALSE;
    }
    return TRUE;
}
