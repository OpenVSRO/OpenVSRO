#pragma once

#include <windows.h>
#include <stddef.h>                 // offsetof
#include "CPSCharacterSelect.h"
#include "CCObjCharacter.h"
#include "CGFontTexture.h"
#include "BlendVariable.h"
#include "SCharacterListEntry.h"

// CPSCharacterSelect::SCharacterInfo (RTTI .?AUSCharacterInfo@CPSCharacterSelect@@, vftable 0xDD7C14;
// sizeof 0x358, operator new in ReadCharacterList): a character of the select screen - its model
// (base CCObjCharacter), its list entry, the model and name-label fades and the bars of its
// information window.
struct CPSCharacterSelect::SCharacterInfo : public CCObjCharacter
{
    // 0x85A430: the entry, the model without an owner, the fades, the name label.
    SCharacterInfo();
    // body 0x85A4E0 (the label, the fades, the model, the entry); scalar deleting 0x85A560 (CRT free).
    virtual ~SCharacterInfo();

    // 0x85A580: build the model from the entry: the name label, the rename flags ('@' in the names),
    // the ref object, the worn items and avatars, the idle (or the waiting-for-deletion) animation,
    // the body shape; the model fades in (to 204 while waiting for deletion); the HP / MP bars and the
    // experience percent (at most 99.99). nIndex is not used.
    void InitializeDisplay(int nIndex);

    DWORD                       m_dwReserved1A4;     // +0x1A4 not touched
    SCharacterListEntry         m_entry;             // +0x1A8
    BYTE                        m_bVisible;          // +0x290 set when the list is read
    BYTE                        abReserved291[3];
    BlendVariable<BYTE>         m_modelAlpha;        // +0x294 the model's opacity
    BlendVariable<BYTE>         m_labelAlpha;        // +0x2B8 the name label's opacity
    CGFontTexture               m_nameLabel;         // +0x2DC
    float                       m_fHpRatio;          // +0x344 HP / (10 * STR)
    float                       m_fMpRatio;          // +0x348 MP / (10 * INT)
    float                       m_fExpPercent;       // +0x34C
    BOOL                        m_bMustRename;       // +0x350 '@' in the character name
    BOOL                        m_bGuildMustRename;  // +0x354 '@' in the guild name
};

C_ASSERT(offsetof(CPSCharacterSelect::SCharacterInfo, m_entry) == (sizeof(void*) == 8 ? 520 : 0x1A8));
C_ASSERT(offsetof(CPSCharacterSelect::SCharacterInfo, m_bVisible) == (sizeof(void*) == 8 ? 776 : 0x290));
C_ASSERT(offsetof(CPSCharacterSelect::SCharacterInfo, m_modelAlpha) == (sizeof(void*) == 8 ? 784 : 0x294));
C_ASSERT(offsetof(CPSCharacterSelect::SCharacterInfo, m_labelAlpha) == (sizeof(void*) == 8 ? 824 : 0x2B8));
C_ASSERT(offsetof(CPSCharacterSelect::SCharacterInfo, m_nameLabel) == (sizeof(void*) == 8 ? 864 : 0x2DC));
C_ASSERT(offsetof(CPSCharacterSelect::SCharacterInfo, m_fHpRatio) == (sizeof(void*) == 8 ? 984 : 0x344));
C_ASSERT(offsetof(CPSCharacterSelect::SCharacterInfo, m_bMustRename) == (sizeof(void*) == 8 ? 996 : 0x350));
C_ASSERT(sizeof(CPSCharacterSelect::SCharacterInfo) == (sizeof(void*) == 8 ? 1008 : 0x358));
