#pragma once

#include <windows.h>
#include <stddef.h>
#include "CScriptCommandBase.h"

// SC_ObjectEquipSetIndex (RTTI .?AVSC_ObjectEquipSetIndex@@): the S_ObjectEquipSetIndex command of a CGScript:
// `S_ObjectEquipSetIndex <object> <level> <armor type> <weapon kind> <rare>`: random level-matching gear
// of the country and gender of a CICUser (CGScript::BuildRandomItemCodes / BuildArmorItemCodes).
// Parsed by CGScript::Parse_S_ObjectEquipSetIndex (0x522070),
// run by CGScript::Process_S_ObjectEquipSetIndex (0x5290D0). sizeof 0x20.
class SC_ObjectEquipSetIndex : public CScriptCommandBase
{
public:
    // 0x503730 (inline); scalar deleting destructor 0x5063B0; the object id is not initialised
    SC_ObjectEquipSetIndex()
        : m_nLevel(0)
        , m_nArmorType(0)
        , m_nWeaponKind(0)
        , m_bRare(0)
    {
    }

    DWORD m_dwObjectId;                     // +0x0C
    int m_nLevel;                           // +0x10 picks the item degree; also the equip plus value
    int m_nArmorType;                       // +0x14 1 clothes, 2 light, 3 heavy (others: 1)
    int m_nWeaponKind;                      // +0x18 2 .. 15 (others: 1, i.e. random)
    BYTE m_bRare;                           // +0x1C the _RARE items
};

C_ASSERT(offsetof(SC_ObjectEquipSetIndex, m_dwObjectId) == (sizeof(void*) == 8 ? 24 : 0x0C));
C_ASSERT(offsetof(SC_ObjectEquipSetIndex, m_nLevel) == (sizeof(void*) == 8 ? 28 : 0x10));
C_ASSERT(offsetof(SC_ObjectEquipSetIndex, m_nArmorType) == (sizeof(void*) == 8 ? 32 : 0x14));
C_ASSERT(offsetof(SC_ObjectEquipSetIndex, m_nWeaponKind) == (sizeof(void*) == 8 ? 36 : 0x18));
C_ASSERT(offsetof(SC_ObjectEquipSetIndex, m_bRare) == (sizeof(void*) == 8 ? 40 : 0x1C));
C_ASSERT(sizeof(SC_ObjectEquipSetIndex) == (sizeof(void*) == 8 ? 48 : 0x20));
