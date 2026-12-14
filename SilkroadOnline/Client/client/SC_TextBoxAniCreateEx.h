#pragma once

#include <windows.h>
#include <stddef.h>
#include "CScriptCommandBase.h"

// SC_TextBoxAniCreateEx (RTTI .?AVSC_TextBoxAniCreateEx@@): the S_TextBoxAniCreateEx command of a CGScript:
// The S_TextBoxCreateEx arguments for a typing-animation text box (same parse and execute code).
// Parsed by CGScript::Parse_S_TextBoxAniCreateEx (0x5253E0),
// run by CGScript::Process_S_TextBoxAniCreateEx (0x51BDE0). sizeof 0x34.
class SC_TextBoxAniCreateEx : public CScriptCommandBase
{
public:
    // (constructor inline only); scalar deleting destructor 0x506310
    SC_TextBoxAniCreateEx()
        : m_byScreenAnchorX(0)
        , m_byScreenAnchorY(0)
        , m_bySelfAnchorX(0)
        , m_bySelfAnchorY(0)
        , m_nRows(0)
        , m_nRowHeight(0)
        , m_bBottomAlign(0)
    {
    }

    DWORD m_dwId;                           // +0x0C the window id (CGScript::RegisterObjectName)
    BYTE  m_byScreenAnchorX;                // +0x10 ANCHOR_*
    BYTE  m_byScreenAnchorY;                // +0x11
    BYTE  m_bySelfAnchorX;                  // +0x12
    BYTE  m_bySelfAnchorY;                  // +0x13
    int   m_nWidth;                         // +0x14
    int   m_nHeight;                        // +0x18
    int   m_nOffsetX;                       // +0x1C
    int   m_nOffsetY;                       // +0x20
    int   m_nAlign;                         // +0x24 0 left, 1 centre, 2 right
    int   m_nRows;                          // +0x28 the lines kept and shown
    int   m_nRowHeight;                     // +0x2C
    BYTE  m_bBottomAlign;                   // +0x30
};

C_ASSERT(offsetof(SC_TextBoxAniCreateEx, m_dwId) == (sizeof(void*) == 8 ? 24 : 0x0C));
C_ASSERT(offsetof(SC_TextBoxAniCreateEx, m_byScreenAnchorX) == (sizeof(void*) == 8 ? 28 : 0x10));
C_ASSERT(offsetof(SC_TextBoxAniCreateEx, m_byScreenAnchorY) == (sizeof(void*) == 8 ? 29 : 0x11));
C_ASSERT(offsetof(SC_TextBoxAniCreateEx, m_bySelfAnchorX) == (sizeof(void*) == 8 ? 30 : 0x12));
C_ASSERT(offsetof(SC_TextBoxAniCreateEx, m_bySelfAnchorY) == (sizeof(void*) == 8 ? 31 : 0x13));
C_ASSERT(offsetof(SC_TextBoxAniCreateEx, m_nWidth) == (sizeof(void*) == 8 ? 32 : 0x14));
C_ASSERT(offsetof(SC_TextBoxAniCreateEx, m_nHeight) == (sizeof(void*) == 8 ? 36 : 0x18));
C_ASSERT(offsetof(SC_TextBoxAniCreateEx, m_nOffsetX) == (sizeof(void*) == 8 ? 40 : 0x1C));
C_ASSERT(offsetof(SC_TextBoxAniCreateEx, m_nOffsetY) == (sizeof(void*) == 8 ? 44 : 0x20));
C_ASSERT(offsetof(SC_TextBoxAniCreateEx, m_nAlign) == (sizeof(void*) == 8 ? 48 : 0x24));
C_ASSERT(offsetof(SC_TextBoxAniCreateEx, m_nRows) == (sizeof(void*) == 8 ? 52 : 0x28));
C_ASSERT(offsetof(SC_TextBoxAniCreateEx, m_nRowHeight) == (sizeof(void*) == 8 ? 56 : 0x2C));
C_ASSERT(offsetof(SC_TextBoxAniCreateEx, m_bBottomAlign) == (sizeof(void*) == 8 ? 60 : 0x30));
C_ASSERT(sizeof(SC_TextBoxAniCreateEx) == (sizeof(void*) == 8 ? 64 : 0x34));
