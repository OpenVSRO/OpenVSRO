#include "FM_FILE_DIALOG.h"

// FM_FILE_DIALOG.cpp: the parameter block of IFileManager::ShowFileDialog.

// 0x100019FB
FM_FILE_DIALOG::FM_FILE_DIALOG()
    : hOwner(NULL), bOpen(1), pszFilter(NULL), pszOutDir(NULL), pszOutFile(NULL), bRestoreDir(0),
      bAllowSubDir(1), byUnused16(1)
{
}
