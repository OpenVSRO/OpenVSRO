#pragma once

#include <windows.h>

#include "GFXFileManager/Dialog/CWin32ListCtrl.h"
#include "GFXFileManager/Dialog/FM_FILE_DIALOG.h"

class IFileManager;

// CFMFile.h: CFMFile (RTTI .?AVCFMFile@@, vftable 0x1003232C: slots 0-2 inherited, slot 3 its
// destructor; 0x294 bytes), the list control and the state of the file dialog (dialog 101). One
// global object, g_FMFile; ShowFileDialog (IFileManager.cpp) fills it, DialogFunc / FillFileList
// (FileDialog.cpp) use it.

class CFMFile : public CWin32ListCtrl
{
public:
    // 0x10001A1A
    CFMFile();
    // 0x10001A3F (scalar deleting destructor, slot 3; the body is the base's 0x1000FDF8).
    virtual ~CFMFile();

public:
    IFileManager*   m_pFM;                  // +068 0x1003B428 the manager of ShowFileDialog
    int             m_nDirCount;            // +06C 0x1003B42C directory rows (listed first)
    int             m_nFileCount;           // +070 0x1003B430 file rows
    HWND            m_hDialog;              // +074 0x1003B434 the dialog window
    BYTE            m_bOpen;                // +078 0x1003B438 FM_FILE_DIALOG::bOpen
    BYTE            m_bAllowSubDir;         // +079 0x1003B439 FM_FILE_DIALOG::bAllowSubDir
    char            m_szFileName[256];      // +07A 0x1003B43A the name edit (IDC 1002)
    char            m_szDirPath[256];       // +17A 0x1003B53A the current directory (IDC 1005)
    FM_FILE_DIALOG  m_param;                // +27C 0x1003B63C copy of the caller's block
};

C_ASSERT(FIELD_OFFSET(CFMFile, m_pFM) == 0x68);
C_ASSERT(FIELD_OFFSET(CFMFile, m_hDialog) == 0x74);
C_ASSERT(FIELD_OFFSET(CFMFile, m_bOpen) == 0x78);
C_ASSERT(FIELD_OFFSET(CFMFile, m_szFileName) == 0x7A);
C_ASSERT(FIELD_OFFSET(CFMFile, m_szDirPath) == 0x17A);
C_ASSERT(FIELD_OFFSET(CFMFile, m_param) == 0x27C);
C_ASSERT(sizeof(CFMFile) == 0x294);

// 0x1003B3C0 (constructed by the CRT initializer 0x10031069, destroyed through atexit 0x1003107F).
extern CFMFile g_FMFile;
