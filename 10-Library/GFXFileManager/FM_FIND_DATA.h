#pragma once

#include <windows.h>

// FM_FIND_DATA.h: the find record of IFileManager::FindFirstFile / FindNextFile and of the
// TraverseDirectory callback (declared in GFXFileManager/FileManager.h; layout from the DLL, 0x1C0
// bytes). The pack manager fills +00..+7F (CPFileManager::FindNextFile 0x10005F89); the plain file
// system manager fills findData with FindFirstFileA / FindNextFileA and converts it into the same
// fields (CWFileManager::ConvertFindData 0x1000C05A). TraverseDirectory 0x10001950 and the LOCK
// callback 0x10011ADA read byType (+24) and szName (+25).

struct FM_FIND_DATA
{
    FILETIME            ftCreate;       // +00
    FILETIME            ftModify;       // +08
    // Pack: position of this entry's SPackObj; plain file system: 0.
    unsigned __int64    qwEntryPos;     // +10
    // Pack: the file data / the directory's first block; plain file system: 0.
    unsigned __int64    qwDataPos;      // +18
    DWORD               dwSize;         // +20
    BYTE                byType;         // +24 PACK_OBJ_DIRECTORY (1) / PACK_OBJ_FILE (2)
    char                szName[91];     // +25 (pack names are shorter than 0x58)
    WIN32_FIND_DATAA    findData;       // +80 plain file system only
};

C_ASSERT(FIELD_OFFSET(FM_FIND_DATA, qwEntryPos) == 0x10);
C_ASSERT(FIELD_OFFSET(FM_FIND_DATA, dwSize) == 0x20);
C_ASSERT(FIELD_OFFSET(FM_FIND_DATA, byType) == 0x24);
C_ASSERT(FIELD_OFFSET(FM_FIND_DATA, szName) == 0x25);
C_ASSERT(FIELD_OFFSET(FM_FIND_DATA, findData) == 0x80);
C_ASSERT(sizeof(FM_FIND_DATA) == 0x1C0);
