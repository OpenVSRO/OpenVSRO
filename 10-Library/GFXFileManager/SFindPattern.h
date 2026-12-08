#pragma once

#include <windows.h>

// SFindPattern.h: a file name split for wildcard matching (name ours). Filled by ParseFindPattern
// 0x1001268D (PackPath.h) from a find pattern or an entry name, compared by MatchFindPattern
// 0x100127AD; part of FM_FIND_HANDLE (+121).

struct SFindPattern
{
    char    szFull[260];    // +000 the whole name
    char    szName[260];    // +104 before the last '.' (the whole name when it has no extension)
    char    szExt[260];     // +208 after the last '.'
    BYTE    bAnyName;       // +30C szName is "*" and szExt is not empty ("*.ext")
    BYTE    bAnyExt;        // +30D szExt is "*" and szName is not empty ("name.*")
};

C_ASSERT(FIELD_OFFSET(SFindPattern, szName) == 260);
C_ASSERT(FIELD_OFFSET(SFindPattern, szExt) == 520);
C_ASSERT(FIELD_OFFSET(SFindPattern, bAnyName) == 780);
C_ASSERT(FIELD_OFFSET(SFindPattern, bAnyExt) == 781);
C_ASSERT(sizeof(SFindPattern) == 0x30E);
