#pragma once

#include <windows.h>
#include <stddef.h>
#include "BSLib/PoolStl.h"         // LWString
#include "CScriptCommandBase.h"

// SC_StaticCreate (RTTI .?AVSC_StaticCreate@@): the S_StaticCreate command of a CGScript:
// `S_StaticCreate <id> <x> <y> <width> <height> <font> <r> <g> <b> <align> "<text>"`: a text label (a
// CIFStatic window of the script) at the 800 x 600 position.
// Parsed by CGScript::Parse_S_StaticCreate (0x5232E0),
// run by CGScript::Process_S_StaticCreate (0x51B5D0). sizeof 0x48.
class SC_StaticCreate : public CScriptCommandBase
{
public:
    // (constructor inline only); scalar deleting destructor 0x50BEF0
    SC_StaticCreate()
        : m_nWidth(0)
        , m_nHeight(0)
        , m_nFont(0)
        , m_nX(0)
        , m_nY(0)
        , m_nAlign(0)
        , m_byRed(0)
        , m_byGreen(0)
        , m_byBlue(0)
    {
    }

    DWORD    m_dwId;                        // +0x0C the window id (CGScript::RegisterObjectName)
    LWString m_strText;                     // +0x10 expanded (CGScript::ExpandText)
    int      m_nWidth;                      // +0x2C
    int      m_nHeight;                     // +0x30
    int      m_nFont;                       // +0x34 CGFXMainFrame::GetFontHandle index
    int      m_nX;                          // +0x38 on the screen
    int      m_nY;                          // +0x3C
    int      m_nAlign;                      // +0x40 0 left, 1 centre, 2 right
    BYTE     m_byRed;                       // +0x44
    BYTE     m_byGreen;                     // +0x45
    BYTE     m_byBlue;                      // +0x46
};

C_ASSERT(offsetof(SC_StaticCreate, m_dwId) == (sizeof(void*) == 8 ? 24 : 0x0C));
C_ASSERT(offsetof(SC_StaticCreate, m_strText) == (sizeof(void*) == 8 ? 32 : 0x10));
C_ASSERT(offsetof(SC_StaticCreate, m_nWidth) == (sizeof(void*) == 8 ? 64 : 0x2C));
C_ASSERT(offsetof(SC_StaticCreate, m_nHeight) == (sizeof(void*) == 8 ? 68 : 0x30));
C_ASSERT(offsetof(SC_StaticCreate, m_nFont) == (sizeof(void*) == 8 ? 72 : 0x34));
C_ASSERT(offsetof(SC_StaticCreate, m_nX) == (sizeof(void*) == 8 ? 76 : 0x38));
C_ASSERT(offsetof(SC_StaticCreate, m_nY) == (sizeof(void*) == 8 ? 80 : 0x3C));
C_ASSERT(offsetof(SC_StaticCreate, m_nAlign) == (sizeof(void*) == 8 ? 84 : 0x40));
C_ASSERT(offsetof(SC_StaticCreate, m_byRed) == (sizeof(void*) == 8 ? 88 : 0x44));
C_ASSERT(offsetof(SC_StaticCreate, m_byGreen) == (sizeof(void*) == 8 ? 89 : 0x45));
C_ASSERT(offsetof(SC_StaticCreate, m_byBlue) == (sizeof(void*) == 8 ? 90 : 0x46));
C_ASSERT(sizeof(SC_StaticCreate) == (sizeof(void*) == 8 ? 96 : 0x48));
