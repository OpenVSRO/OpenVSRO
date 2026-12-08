#pragma once

#include <windows.h>

// FM_FILE_DIALOG.h: the parameter block of IFileManager::ShowFileDialog (slot 47; declared in
// GFXFileManager/FileManager.h; layout from the DLL, 0x18 bytes). ShowFileDialog 0x100016FC copies
// it into g_FMFile.m_param and copies the results out when the dialog ends with OK.

struct FM_FILE_DIALOG
{
    // 0x100019FB: bOpen 1, bAllowSubDir 1, byUnused16 1, the rest 0.
    FM_FILE_DIALOG();

    HWND        hOwner;         // +00 DialogBoxParamA owner
    BYTE        bOpen;          // +04 caption "Open" (1) or "Write" (0)
    const char* pszFilter;      // +08 file type edit text (NULL: "*.*")
    char*       pszOutDir;      // +0C receives the directory path (CFMFile::m_szDirPath), may be NULL
    char*       pszOutFile;     // +10 receives the file name (CFMFile::m_szFileName), may be NULL
    BYTE        bRestoreDir;    // +14 the directory position restored after OK too (always on cancel)
    BYTE        bAllowSubDir;   // +15 double click / "Up" may change the directory
    BYTE        byUnused16;     // +16 set 1 by the constructor, not read by the DLL
};

C_ASSERT(FIELD_OFFSET(FM_FILE_DIALOG, pszFilter) == 8);
C_ASSERT(FIELD_OFFSET(FM_FILE_DIALOG, pszOutDir) == 0xC);
C_ASSERT(FIELD_OFFSET(FM_FILE_DIALOG, pszOutFile) == 0x10);
C_ASSERT(FIELD_OFFSET(FM_FILE_DIALOG, bRestoreDir) == 0x14);
C_ASSERT(sizeof(FM_FILE_DIALOG) == 0x18);
