#pragma once

#include <windows.h>

#include "SFindPattern.h"

// FM_FIND_HANDLE.h: the find state of IFileManager::FindFirstFile / FindNextFile / FindClose
// (declared in GFXFileManager/FileManager.h; layout from the DLL, 0x390 bytes, owned by the caller).
// Pack manager: CPFileManager::FindFirstFile 0x1000490A / InitFindHandle 0x10004884 set +00..+30C
// and call FindNextFile 0x10005F89, which walks the directory blocks; plain file system manager:
// CWFileManager 0x1000C0C6 / 0x1000C12C / 0x1000C177 use only bFound and hFind.

struct FM_FIND_HANDLE
{
    BYTE                bFound;         // +000 the last FindFirst / FindNext found an entry
    // InitFindHandle sets 1, FindFirstFile 0: with 1 FindNextFile returns every entry, also the
    // empty ones (the pattern is not tested).
    BYTE                bMatchAll;      // +001
    BYTE                bChained;       // +002 FindNextFile followed a qwNextChain (cleared first)
    // +008: set to the current directory block by FindFirstFile / InitFindHandle; FindNextFile
    // 0x10005F89 does not read it (no other reader found in the dump).
    unsigned __int64    qwDirPos;       // +008
    unsigned __int64    qwBlockStart;   // +010 start of the directory block being walked
    unsigned __int64    qwCursor;       // +018 position of the next SPackObj to read
    char                szPattern[89];  // +020 the pattern text (strcpy of the argument)
    SFindPattern        pattern;        // +079 ParseFindPattern(szPattern)
    HANDLE              hFind;          // +388 plain file system: FindFirstFileA handle
};

C_ASSERT(FIELD_OFFSET(FM_FIND_HANDLE, qwDirPos) == 8);
C_ASSERT(FIELD_OFFSET(FM_FIND_HANDLE, qwBlockStart) == 16);
C_ASSERT(FIELD_OFFSET(FM_FIND_HANDLE, qwCursor) == 24);
C_ASSERT(FIELD_OFFSET(FM_FIND_HANDLE, szPattern) == 32);
C_ASSERT(FIELD_OFFSET(FM_FIND_HANDLE, pattern) == 121);
C_ASSERT(FIELD_OFFSET(FM_FIND_HANDLE, hFind) == 904);
C_ASSERT(sizeof(FM_FIND_HANDLE) == 0x390);
