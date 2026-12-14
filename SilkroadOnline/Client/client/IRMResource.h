#pragma once

// IRMResource.h: SIRMResource, one control description of the old (CIF*) interface resource
// files, kept by CIRMManager. Member names: the keys the loader CIRMManager 0x82C1D0 reads
// ("ID", "Rect", "Text", "DDJ", ...); the loader is a later batch.

#include <windows.h>
#include <stddef.h>

#include "BSLib/PoolStl.h"              // LString / LWString
#include "EngineCommon/EngineMath.h"    // Vector2

struct SIRMAnimation;

// size 0xF8 (operator new(0xF8) in 0x82C1D0). The destructor is compiler generated (0x827C50:
// the five strings; a second copy 0x48ECD0 in the CNIRMManager code).
struct SIRMResource
{
    // Inlined in 0x82C1D0: the strings empty, m_dwStretchType and m_pAnimation 0.
    SIRMResource()
        : m_dwStretchType(0), m_pAnimation(NULL)
    {
    }

    LWString        m_wstrName;         // +00 the name of the control's section
    DWORD           m_dwID;             // +1C "ID"
    DWORD           m_dwAddID;          // +20 "ADDID" (0 without the key)
    LString         m_strClassName;     // +24 the control class of the section (compared with the
                                        //     class names before the class-specific keys)
    DWORD           m_dwStyle;          // +40 "Style" (512: a frame animation, m_pAnimation)
    DWORD           m_dwUnused44;       // +44 neither the loader nor the destructor touch it
    RECT            m_rcRect;           // +48 "Rect" (four floats, truncated to int)
    RECT            m_rcClientRect;     // +58 "ClientRect"
    DWORD           m_dwFontIndex;      // +68 "FontIndex"
    LWString        m_wstrText;         // +6C "Text" (through the text string table)
    WORD            m_wHAlign;          // +88 "HAlign"
    WORD            m_wVAlign;          // +8A "VAlign"
    DWORD           m_dwUnused8C;       // +8C neither the loader nor the destructor touch it
    DWORD           m_dwFontColor;      // +90 "FontColor" (D3DCOLOR)
    LString         m_strDDJ;           // +94 "DDJ" (texture file)
    DWORD           m_dwCommandID;      // +B0 "CommandID" (button classes)
    LWString        m_wstrHelpString;   // +B4 "HelpString" (button classes)
    Vector2         m_vUV_LT;           // +D0 "UV_LT"
    Vector2         m_vUV_RT;           // +D8 "UV_RT"
    Vector2         m_vUV_RB;           // +E0 "UV_RB"
    Vector2         m_vUV_LB;           // +E8 "UV_LB"
    DWORD           m_dwStretchType;    // +F0 "StretchType" (stretch window classes)
    SIRMAnimation*  m_pAnimation;       // +F4 only for m_dwStyle 512; deleted by CIRMManager::Clear
};

C_ASSERT(offsetof(SIRMResource, m_wstrText) == (sizeof(void*) == 8 ? 120 : 0x6C));
C_ASSERT(offsetof(SIRMResource, m_dwFontColor) == (sizeof(void*) == 8 ? 160 : 0x90));
C_ASSERT(offsetof(SIRMResource, m_wstrHelpString) == (sizeof(void*) == 8 ? 208 : 0xB4));
C_ASSERT(offsetof(SIRMResource, m_pAnimation) == (sizeof(void*) == 8 ? 280 : 0xF4));
C_ASSERT(sizeof(SIRMResource) == (sizeof(void*) == 8 ? 288 : 0xF8));
