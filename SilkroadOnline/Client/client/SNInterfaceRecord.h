#pragma once

#include <windows.h>
#include <stddef.h>          // offsetof
#include "BSLib/PoolStl.h"   // LString / LWString
#include "SNInterfaceTextStyle.h"

class CNIFWnd;

// SNInterfaceRecord: the interface manager's record of one window created from a sriflib layout entry
// (CNInterfaceManager::CreateInterfaceWindow allocates it with new(0x120); m_listRecords owns it and
// deletes it with the window). No vftable. The ctor (0x4897D0) and dtor (0x48B5A0, the five narrow
// and three wide string tidies) are the compiler-generated member ctors/dtors plus the zeroed fields
// below; the remaining fields are written by the creator.
struct SNInterfaceRecord
{
    // 0x4897D0
    SNInterfaceRecord()
        : pWnd(NULL), dw90(0), dw94(0), dw98(0), dw9C(0), dwTextColor(0xFFFFFFFF), textStyle(),
          dwBackColor(0), bRootFlag(0), by11D(0)
    {
    }

    CNIFWnd* pWnd;               // +0x000 the created window
    LString  strName;            // +0x004 entry name (layout szName, <= 62 chars)
    LString  strTexture;         // +0x020 primary texture path (default per window type)
    LString  strFrameTexture;    // +0x03C frame texture base path (default per window type)
    LString  strTypeName;        // +0x058 sriflib class name of the window type ("CNIFButton", ...)
    LString  str74;              // +0x074 (never written)
    DWORD    dw90;               // +0x090
    DWORD    dw94;               // +0x094
    DWORD    dw98;               // +0x098
    DWORD    dw9C;               // +0x09C
    int      nControlId;         // +0x0A0
    int      nParentId;          // +0x0A4 the parent's control id
    int      nType;              // +0x0A8 window type (CNInterfaceManager::WND_*)
    DWORD    dwTextColor;        // +0x0AC layout text colour (ctor -1)
    SNInterfaceTextStyle textStyle; // +0x0B0 the layout's text style bytes (zeroed by the ctor)
    DWORD    dwBackColor;        // +0x0B4 layout text background colour
    BYTE     byHAlign;           // +0x0B8
    BYTE     byVAlign;           // +0x0B9
    BYTE     pad_0BA[2];         // +0x0BA
    int      nTextureWidth;      // +0x0BC level-0 size of the primary texture (editor mode)
    int      nTextureHeight;     // +0x0C0
    LWString wstrClassName;      // +0x0C4 registered class name of the layout entry
    LWString wstrTextKey;        // +0x0E0 text-table key
    LWString wstrLabel;          // +0x0FC layout szLabel (<= 62 chars, else empty)
    DWORD    dw118;              // +0x118
    BYTE     bRootFlag;          // +0x11C layout nRootFlag != 0
    BYTE     by11D;              // +0x11D
    BYTE     pad_11E[2];         // +0x11E
};

C_ASSERT(sizeof(SNInterfaceRecord) == (sizeof(void*) == 8 ? 328 : 0x120));
C_ASSERT(offsetof(SNInterfaceRecord, strName) == (sizeof(void*) == 8 ? 8 : 0x004));
C_ASSERT(offsetof(SNInterfaceRecord, strTexture) == (sizeof(void*) == 8 ? 40 : 0x020));
C_ASSERT(offsetof(SNInterfaceRecord, strFrameTexture) == (sizeof(void*) == 8 ? 72 : 0x03C));
C_ASSERT(offsetof(SNInterfaceRecord, strTypeName) == (sizeof(void*) == 8 ? 104 : 0x058));
C_ASSERT(offsetof(SNInterfaceRecord, dw90) == (sizeof(void*) == 8 ? 168 : 0x090));
C_ASSERT(offsetof(SNInterfaceRecord, nControlId) == (sizeof(void*) == 8 ? 184 : 0x0A0));
C_ASSERT(offsetof(SNInterfaceRecord, dwTextColor) == (sizeof(void*) == 8 ? 196 : 0x0AC));
C_ASSERT(offsetof(SNInterfaceRecord, byHAlign) == (sizeof(void*) == 8 ? 208 : 0x0B8));
C_ASSERT(offsetof(SNInterfaceRecord, nTextureWidth) == (sizeof(void*) == 8 ? 212 : 0x0BC));
C_ASSERT(offsetof(SNInterfaceRecord, wstrClassName) == (sizeof(void*) == 8 ? 224 : 0x0C4));
C_ASSERT(offsetof(SNInterfaceRecord, wstrTextKey) == (sizeof(void*) == 8 ? 256 : 0x0E0));
C_ASSERT(offsetof(SNInterfaceRecord, wstrLabel) == (sizeof(void*) == 8 ? 288 : 0x0FC));
C_ASSERT(offsetof(SNInterfaceRecord, dw118) == (sizeof(void*) == 8 ? 320 : 0x118));
C_ASSERT(offsetof(SNInterfaceRecord, bRootFlag) == (sizeof(void*) == 8 ? 324 : 0x11C));
