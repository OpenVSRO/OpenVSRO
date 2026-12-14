#pragma once

#include <windows.h>
#include <stddef.h>
#include "BSLib/PoolStl.h"         // LWString
#include "CScriptCommandBase.h"

// SC_StaticCreateEx (RTTI .?AVSC_StaticCreateEx@@): the S_StaticCreateEx command of a CGScript:
// `S_StaticCreateEx <id> <screen h> <screen v> <self h> <self v> <width> <height> <x> <y> <align h>
// <align v> <r> <g> <b> <font> "<text>"`: a text label anchored to the screen (POS_LEFT / POS_CENTER /
// POS_RIGHT, POS_TOP / POS_CENTER / POS_BOTTOM; CGScript::CalcAnchoredPosition).
// Parsed by CGScript::Parse_S_StaticCreateEx (0x523700),
// run by CGScript::Process_S_StaticCreateEx (0x51B6C0). sizeof 0x48.
class SC_StaticCreateEx : public CScriptCommandBase
{
public:
    // (constructor inline only); scalar deleting destructor 0x50BEA0
    SC_StaticCreateEx()
        : m_byScreenAnchorX(0)
        , m_byScreenAnchorY(0)
        , m_bySelfAnchorX(0)
        , m_bySelfAnchorY(0)
        , m_nWidth(0)
        , m_nHeight(0)
        , m_nOffsetX(0)
        , m_nOffsetY(0)
        , m_byAlignX(0)
        , m_byAlignY(0)
        , m_byRed(0)
        , m_byGreen(0)
        , m_byBlue(0)
        , m_byFont(0)
    {
    }

    DWORD    m_dwId;                        // +0x0C the window id (CGScript::RegisterObjectName)
    LWString m_strText;                     // +0x10 expanded (CGScript::ExpandText)
    BYTE     m_byScreenAnchorX;             // +0x2C ANCHOR_*
    BYTE     m_byScreenAnchorY;             // +0x2D
    BYTE     m_bySelfAnchorX;               // +0x2E
    BYTE     m_bySelfAnchorY;               // +0x2F
    int      m_nWidth;                      // +0x30
    int      m_nHeight;                     // +0x34
    int      m_nOffsetX;                    // +0x38
    int      m_nOffsetY;                    // +0x3C
    BYTE     m_byAlignX;                    // +0x40 0 left, 1 centre, 2 right
    BYTE     m_byAlignY;                    // +0x41 0 top, 1 centre, 2 bottom
    BYTE     m_byRed;                       // +0x42
    BYTE     m_byGreen;                     // +0x43
    BYTE     m_byBlue;                      // +0x44
    BYTE     m_byFont;                      // +0x45 CGFXMainFrame::GetFontHandle index
};

C_ASSERT(offsetof(SC_StaticCreateEx, m_dwId) == (sizeof(void*) == 8 ? 24 : 0x0C));
C_ASSERT(offsetof(SC_StaticCreateEx, m_strText) == (sizeof(void*) == 8 ? 32 : 0x10));
C_ASSERT(offsetof(SC_StaticCreateEx, m_byScreenAnchorX) == (sizeof(void*) == 8 ? 64 : 0x2C));
C_ASSERT(offsetof(SC_StaticCreateEx, m_byScreenAnchorY) == (sizeof(void*) == 8 ? 65 : 0x2D));
C_ASSERT(offsetof(SC_StaticCreateEx, m_bySelfAnchorX) == (sizeof(void*) == 8 ? 66 : 0x2E));
C_ASSERT(offsetof(SC_StaticCreateEx, m_bySelfAnchorY) == (sizeof(void*) == 8 ? 67 : 0x2F));
C_ASSERT(offsetof(SC_StaticCreateEx, m_nWidth) == (sizeof(void*) == 8 ? 68 : 0x30));
C_ASSERT(offsetof(SC_StaticCreateEx, m_nHeight) == (sizeof(void*) == 8 ? 72 : 0x34));
C_ASSERT(offsetof(SC_StaticCreateEx, m_nOffsetX) == (sizeof(void*) == 8 ? 76 : 0x38));
C_ASSERT(offsetof(SC_StaticCreateEx, m_nOffsetY) == (sizeof(void*) == 8 ? 80 : 0x3C));
C_ASSERT(offsetof(SC_StaticCreateEx, m_byAlignX) == (sizeof(void*) == 8 ? 84 : 0x40));
C_ASSERT(offsetof(SC_StaticCreateEx, m_byAlignY) == (sizeof(void*) == 8 ? 85 : 0x41));
C_ASSERT(offsetof(SC_StaticCreateEx, m_byRed) == (sizeof(void*) == 8 ? 86 : 0x42));
C_ASSERT(offsetof(SC_StaticCreateEx, m_byGreen) == (sizeof(void*) == 8 ? 87 : 0x43));
C_ASSERT(offsetof(SC_StaticCreateEx, m_byBlue) == (sizeof(void*) == 8 ? 88 : 0x44));
C_ASSERT(offsetof(SC_StaticCreateEx, m_byFont) == (sizeof(void*) == 8 ? 89 : 0x45));
C_ASSERT(sizeof(SC_StaticCreateEx) == (sizeof(void*) == 8 ? 96 : 0x48));
