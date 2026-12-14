#pragma once

// LogViewerMgr.h: CLogViewerMgr, the owner of the debug log windows (CLogViewer, LogViewer.h)
// of the gfxmainframe library (sro_client 0xBB8D40..0xBB95FD; file name from the class, no
// path string). Each window gets a handle (1, 2, ...; 0 means failure) that the other calls
// take. Never constructed in sro_client (dead code, see LogViewer.h).

#include <windows.h>

#include "BSLib/PoolStl.h"          // the client's containers use the pooled allocator

class CLogViewer;

// The windows by handle (tree node 0x18).
typedef LMap<DWORD, CLogViewer*>::Type CLogViewerMap;

// CLogViewerMgr (vftable 0xE0A9CC, 1 slot), size 0x14.
class CLogViewerMgr
{
public:
    // 0xBB9540
    CLogViewerMgr();
    // 0xBB9500 (scalar deleting dtor 0xBB95E0): the windows are neither closed nor deleted.
    virtual ~CLogViewerMgr();                                                   // 0

    // 0xBB9270: creates a log window and writes its handle, the menu state and the log folder
    // into it. Returns the new handle; 0 when 10000 windows exist or the window fails (the
    // object is deleted again, the handle stays used up).
    DWORD Create(BOOL bEnableSave, int nWidth, int nHeight, const char* szName,
                 const char* szLogFolder);
    // 0xBB8D40: forgets the window and deletes its object (the WM_DESTROY handler calls it).
    // Returns dwHandle, 0 for an unknown handle.
    DWORD Remove(DWORD dwHandle);
    // 0xBB8DC0: CLogViewer::Close of the window. Returns its result, 0 for an unknown handle.
    BOOL Close(DWORD dwHandle);
    // 0xBB8E20: CLogViewer::ClearLog. Returns its result, 0 for an unknown handle.
    BOOL ClearLog(DWORD dwHandle);
    // 0xBB8E80: CLogViewer::AddLog. Returns its result, 0 for an unknown handle.
    BOOL AddLog(DWORD dwHandle, const char* szText);
    // 0xBB8EE0
    BOOL IsExist(DWORD dwHandle);
    // 0xBB8F20: closes every window. Returns 1.
    BOOL CloseAll();

public:
    DWORD           m_dwLastHandle;     // +04 the last handle given out
    CLogViewerMap   m_mapViewer;        // +08
};

C_ASSERT(sizeof(CLogViewerMgr) == (sizeof(void*) == 8 ? 32 : 0x14));
