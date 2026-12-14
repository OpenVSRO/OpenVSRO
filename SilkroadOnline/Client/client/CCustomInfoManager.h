#pragma once

#include <windows.h>
#include <stddef.h>           // offsetof
#include "BSLib/PoolStl.h"    // LVector / LList

class CIFCharacterWnd;

// CCustomInfoManager (RTTI .?AVCCustomInfoManager@@, vftable with the scalar deleting destructor
// 0x80B960; sizeof 0x100; embedded in CPSCharacterCreateEurope / China at +0x11C; source near
// IFCharacterWnd.cpp): the choices of the character creation screens. For both genders it keeps the
// usable ref objects of the chosen race (usableresobjiddata.txt) by part - the character models, three
// clothes parts, the weapon and the shield - and puts the chosen one of each part on the preview model.
class CCustomInfoManager
{
public:
    enum
    {
        GENDER_COUNT    = 2,
        PART_COUNT      = 6,
        PART_CHARACTER  = 0,    // the model (ref object of the character)
        PART_BODY       = 1,    // equipment slot 1
        PART_LEGS       = 2,    // equipment slot 4
        PART_FOOT       = 3,    // equipment slot 5
        PART_WEAPON     = 4,    // equipment slot 6
        PART_SHIELD     = 5,    // equipment slot 7 (with a one-handed weapon)
    };

    // 0x80BD00: empty lists, then the usable objects of the chosen race sorted into them (0x80B980);
    // nothing chosen, gender 0.
    CCustomInfoManager();
    // 0x80B8F0 (scalar deleting 0x80B960): release the preloaded models (0x80B860), the lists.
    virtual ~CCustomInfoManager();

    // 0x80B440: the nIndex-th (1-based, clamped to the list; 0 = none) object of part byPart for the
    // current gender. On a change the preview takes it: a new character model re-applies every part,
    // the appearance and the idle animation; clothes go to their equipment slots; a weapon also puts
    // the first shield on for a one-handed weapon.
    void SelectItem(BYTE byPart, int nIndex);
    // 0x80B6A0: the TypeID4 of the nIndex-th (1-based) object of part byPart; 0 for none.
    int  GetItemType(WORD byPart, int nIndex);
    // 0x80AD90: remember the appearance byte and hand it to the preview.
    void SetAppearance(BYTE byAppearance);
    // 0x80AD80 (inline in the callers): the gender whose lists the choices index (0 female, 1 male).
    void SetGender(BYTE byGender) { m_byGender = byGender; }

    // 0x80B980 (part of the constructor): sort the usable objects of the chosen race into the lists
    // (by gender: 0 female only, 1 male only, otherwise both) and preload their models.
    void BuildItemLists();
    // 0x80B860: release every preloaded model.
    static void ReleasePreviewResources();

    // 0x00EECA08: the models BuildItemLists preloaded (resource handles).
    static LList<void*>::Type s_listPreloadedModels;

public:
    CIFCharacterWnd*        m_pPreview;                         // +0x04 the preview window (set by the screen)
    BYTE                    m_byGender;                         // +0x08 0 / 1
    BYTE                    abReserved09[3];
    DWORD                   m_adwSelected[PART_COUNT];          // +0x0C ref id of the choice
    int                     m_anSelectedIndex[PART_COUNT];      // +0x24 its 1-based index
    LVector<DWORD>::Type    m_avecItems[GENDER_COUNT][PART_COUNT];  // +0x3C
    BYTE                    m_byAppearance;                     // +0xFC
    BYTE                    abReserved0FD[3];
};

C_ASSERT(offsetof(CCustomInfoManager, m_pPreview) == (sizeof(void*) == 8 ? 8 : 0x04));
C_ASSERT(offsetof(CCustomInfoManager, m_adwSelected) == (sizeof(void*) == 8 ? 20 : 0x0C));
C_ASSERT(offsetof(CCustomInfoManager, m_anSelectedIndex) == (sizeof(void*) == 8 ? 44 : 0x24));
C_ASSERT(offsetof(CCustomInfoManager, m_avecItems) == (sizeof(void*) == 8 ? 72 : 0x3C));
C_ASSERT(offsetof(CCustomInfoManager, m_byAppearance) == (sizeof(void*) == 8 ? 360 : 0xFC));
C_ASSERT(sizeof(CCustomInfoManager) == (sizeof(void*) == 8 ? 368 : 0x100));
