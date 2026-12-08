#pragma once

#include <windows.h>

// SFMInfo.h: one entry of the cross-process registry of open containers (name ours; 0x138 bytes,
// the .shared section table g_FMInfo, FMInfo.h). Filled by RegisterFMInfo 0x10001B61, copied out by
// the GFXFMInfo export 0x10001B25.

struct SFMInfo
{
    BYTE        bUsed;              // +000 entry in use (UnregisterFMInfo clears only this)
    DWORD       nIndex;             // +004 own index in g_FMInfo
    DWORD       nOpenFiles;         // +008 ++ on every open file, -- on Close
    char        szName[260];        // +00C the container name (CreateContainer / OpenContainer)
    DWORD       adwReserved[2];     // +110 zeroed by RegisterFMInfo, never read
    // +118 zeroed by RegisterFMInfo; CWFileManager::Read / Write 0x1000DAFA / 0x1000DBC4 add the
    // bytes moved (the pack manager does not count).
    unsigned __int64 qwBytesTransferred;
    SYSTEMTIME  stOpened;           // +120 GetLocalTime at registration
    DWORD       dwProcessId;        // +130 GetCurrentProcessId at registration
    DWORD       dwReserved134;      // +134 never written by the DLL
};

C_ASSERT(FIELD_OFFSET(SFMInfo, nOpenFiles) == 8);
C_ASSERT(FIELD_OFFSET(SFMInfo, szName) == 0xC);
C_ASSERT(FIELD_OFFSET(SFMInfo, adwReserved) == 0x110);
C_ASSERT(FIELD_OFFSET(SFMInfo, qwBytesTransferred) == 0x118);
C_ASSERT(FIELD_OFFSET(SFMInfo, stOpened) == 0x120);
C_ASSERT(FIELD_OFFSET(SFMInfo, dwProcessId) == 0x130);
C_ASSERT(sizeof(SFMInfo) == 0x138);
