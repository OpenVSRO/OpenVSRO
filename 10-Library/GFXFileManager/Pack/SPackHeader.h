#pragma once

#include <windows.h>

// SPackHeader.h: the 256-byte header at file offset 0 of a pack container (name ours). Written by
// CPFileManager::WriteNewHeader 0x1000588D and checked by ReadHeader 0x10005A01 through the raw
// page-cache I/O (WriteRaw / ReadRaw), never encrypted. The root directory block follows it at
// PACK_ROOT_DIR_POS.

enum
{
    PACK_ROOT_DIR_POS   = 0x100,        // sizeof(SPackHeader): the first directory block
    PACK_VERSION        = 0x01000002,
};

// "JoyMax File Manager!\n" (zero padded, compared with _stricmp) and the text whose encryption
// gives the key check bytes: the first 3 bytes of CBlowFish::Encode("Joymax Pak File", 16).

#pragma pack(push, 1)
struct SPackHeader
{
    char    szSignature[30];    // +00 "JoyMax File Manager!\n"
    DWORD   dwVersion;          // +1E PACK_VERSION
    BYTE    bEncrypted;         // +22 1 when the container has a key (SPackObj entries encrypted)
    BYTE    abKeyCheck[3];      // +23 first 3 bytes of the encrypted "Joymax Pak File"
    BYTE    abReserved[218];    // +26 zero
};
#pragma pack(pop)

C_ASSERT(FIELD_OFFSET(SPackHeader, dwVersion) == 30);
C_ASSERT(FIELD_OFFSET(SPackHeader, bEncrypted) == 34);
C_ASSERT(FIELD_OFFSET(SPackHeader, abKeyCheck) == 35);
C_ASSERT(sizeof(SPackHeader) == PACK_ROOT_DIR_POS);
