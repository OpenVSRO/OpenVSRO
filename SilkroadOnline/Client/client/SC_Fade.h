#pragma once

#include <windows.h>
#include <stddef.h>
#include "BSLib/PoolStl.h"        // LWString
#include "CScriptCommandBase.h"

// SC_Fade (RTTI .?AVSC_Fade@@): the S_Fade command of a CGScript:
// `S_TextureFade <object> <screen anchor x> <screen anchor y> <self anchor x> <self anchor y> <width>
// <height> <offset x> <offset y> <fade in> <hold> <fade out> <texture in quotes>`: a texture window that
// fades in, holds and fades out (sIFStaticFade); the anchors are POS_LEFT / POS_CENTER / POS_RIGHT.
// Parsed by CGScript::Parse_S_Fade (0x5263D0),
// run by CGScript::Process_S_Fade (0x5143B0). sizeof 0x4C.
class SC_Fade : public CScriptCommandBase
{
public:
    // 0x50B820 (inline); scalar deleting destructor 0x50C2B0; only the text is initialised
    SC_Fade() {}

    BYTE m_byScreenAnchorX;                 // +0x0C CGScript::ANCHOR_*
    BYTE m_byScreenAnchorY;                 // +0x0D
    BYTE m_bySelfAnchorX;                   // +0x0E
    BYTE m_bySelfAnchorY;                   // +0x0F
    UINT m_nWidth;                          // +0x10 800 x 600 script units
    UINT m_nHeight;                         // +0x14
    int m_nOffsetX;                         // +0x18
    int m_nOffsetY;                         // +0x1C
    float m_fFadeInSec;                     // +0x20
    float m_fHoldSec;                       // +0x24
    float m_fFadeOutSec;                    // +0x28
    DWORD m_dwObjectId;                     // +0x2C not used
    LWString m_strTexture;                  // +0x30 lower case
};
