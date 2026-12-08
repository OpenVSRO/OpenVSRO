#pragma once

#include <windows.h>

// SPackObj.h: one entry of a pack directory block (name ours; the assert texts call it SPackObj:
// "dwRead == sizeof(SPackObj)" / "dwWrite == sizeof(SPackObj)"). 128 bytes on disk, read and written
// whole through CPFileManager::m_pfnReadObj / m_pfnWriteObj (encrypted as 16 Blowfish blocks when
// the container has a key). A directory block is PACK_DIR_ENTRIES consecutive entries; entry 0 of a
// directory is ".", entry 1 ".." (the root has only "."). Evidence: WriteNewHeader 0x1000588D (root
// "." entry), OpenFile 0x1000B30B (new file entry), FindNextFile 0x10005F89, CreateDirectory
// 0x1000B899, GetFileTime / SetFileTime 0x100083C8 / 0x100084D9.

enum
{
    PACK_OBJ_EMPTY      = 0,        // free entry
    PACK_OBJ_DIRECTORY  = 1,
    PACK_OBJ_FILE       = 2,
};

enum
{
    PACK_NAME_MAX       = 0x58,     // the code refuses names with strlen >= 0x58
    PACK_DIR_ENTRIES    = 20,       // entries of one directory block
    PACK_DIR_BLOCK_SIZE = 0xA00,    // PACK_DIR_ENTRIES * sizeof(SPackObj)
};

#pragma pack(push, 1)
struct SPackObj
{
    BYTE                byType;         // +00 PACK_OBJ_*
    char                szName[89];     // +01
    FILETIME            ftCreate;       // +5A
    FILETIME            ftModify;       // +62
    // Directory: its first block; file: the position of its data.
    unsigned __int64    qwPos;          // +6A
    DWORD               dwSize;         // +72 file size (0 for directories)
    // Only meaningful in the last entry of a block: the next block of the same directory (0 = none).
    unsigned __int64    qwNextChain;    // +76
    BYTE                abReserved[2];  // +7E
};
#pragma pack(pop)

C_ASSERT(FIELD_OFFSET(SPackObj, ftCreate) == 90);
C_ASSERT(FIELD_OFFSET(SPackObj, ftModify) == 98);
C_ASSERT(FIELD_OFFSET(SPackObj, qwPos) == 106);
C_ASSERT(FIELD_OFFSET(SPackObj, dwSize) == 114);
C_ASSERT(FIELD_OFFSET(SPackObj, qwNextChain) == 118);
C_ASSERT(sizeof(SPackObj) == 128);
C_ASSERT(PACK_DIR_ENTRIES * sizeof(SPackObj) == PACK_DIR_BLOCK_SIZE);
