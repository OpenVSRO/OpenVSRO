#pragma once

#include <windows.h>
#include <stddef.h>   // offsetof
#include "Client/Interface/Controls/SIFUvQuad.h"
#include "SNInterfaceTextStyle.h"

// SNInterfaceFileRecord: one entry of a sriflib interface layout file (".2dt" read by
// CNInterfaceResource::ParseInterfaceFile 0x48F3D0: a DWORD count, then count records of 0x3D0 bytes,
// read raw from disk in editor mode or through the IFileManager otherwise). Each entry creates one
// window through CNInterfaceManager::CreateInterfaceWindow. Names are ours; fields without a reader in
// the client keep neutral names.
struct SNInterfaceFileRecord
{
    char  szClassName[64];      // +0x000 registered window class name (runtime-class lookup; may be empty)
    char  szFrameTexture[256];  // +0x040 frame texture base path (tile / frame / stretch windows)
    char  szTexture[256];       // +0x140 primary texture path (buttons, statics, gauges, ...)
    char  szTextKey[128];       // +0x240 text-table key of the window text
    char  szLabel[64];          // +0x2C0 second name (kept wide in the record, +0xFC)
    char  szName[64];           // +0x300 entry name (shown as the text in editor mode)
    int   nType;                // +0x340 window type (CNInterfaceManager::WND_*)
    int   nControlId;           // +0x344 control id (0 = allocate one)
    int   nParentId;            // +0x348 control id of the parent window
    int   nGrandParentId;       // +0x34C control id of the parent's parent
    DWORD dw350;                // +0x350
    DWORD dw354;                // +0x354
    DWORD dwTextColor;          // +0x358 text colour (text board +0x94, font state colour 0)
    RECT  rc;                   // +0x35C {x, y, cx, cy} relative to the parent
    SIFUvQuad uv;               // +0x36C texture coordinates (CNIFWnd::SetUVRect)
    int   nTabGroup;            // +0x38C CNIFTabButton tab group
    int   nTabParam;            // +0x390 CNIFTabButton +0x36C
    int   nRootFlag;            // +0x394 1 = a root window of the layout (returned to the loader)
    SNInterfaceTextStyle style; // +0x398 text style bytes
    DWORD dwBackColor;          // +0x39C text background colour (text board +0x98, font +0x0C)
    int   nLineHeight;          // +0x3A0 CNIFTextBox line height (0 = default 23)
    BYTE  reserved_3A4[0x3CD - 0x3A4];  // +0x3A4 .. +0x3CC (no reader)
    BYTE  byHAlign;             // +0x3CD text board layout value 1 (horizontal alignment)
    BYTE  byVAlign;             // +0x3CE text board layout value 2 (vertical alignment)
    BYTE  reserved_3CF;         // +0x3CF
};

C_ASSERT(sizeof(SNInterfaceFileRecord) == 0x3D0);
C_ASSERT(offsetof(SNInterfaceFileRecord, szFrameTexture) == 0x040);
C_ASSERT(offsetof(SNInterfaceFileRecord, szTexture)      == 0x140);
C_ASSERT(offsetof(SNInterfaceFileRecord, szTextKey)      == 0x240);
C_ASSERT(offsetof(SNInterfaceFileRecord, szLabel)        == 0x2C0);
C_ASSERT(offsetof(SNInterfaceFileRecord, szName)         == 0x300);
C_ASSERT(offsetof(SNInterfaceFileRecord, nType)          == 0x340);
C_ASSERT(offsetof(SNInterfaceFileRecord, dwTextColor)    == 0x358);
C_ASSERT(offsetof(SNInterfaceFileRecord, rc)             == 0x35C);
C_ASSERT(offsetof(SNInterfaceFileRecord, uv)             == 0x36C);
C_ASSERT(offsetof(SNInterfaceFileRecord, nTabGroup)      == 0x38C);
C_ASSERT(offsetof(SNInterfaceFileRecord, style)          == 0x398);
C_ASSERT(offsetof(SNInterfaceFileRecord, nLineHeight)    == 0x3A0);
C_ASSERT(offsetof(SNInterfaceFileRecord, byHAlign)       == 0x3CD);
