#pragma once

#include <windows.h>
#include <stddef.h>
#include "CScriptCommandBase.h"

// SC_ObjectEquipSet (RTTI .?AVSC_ObjectEquipSet@@): the S_ObjectEquipSet command of a CGScript:
// `S_ObjectEquipSet <object> <item code name> <plus>`: show the item on the character (a CICUser).
// Parsed by CGScript::Parse_S_ObjectEquipSet (0x526E50),
// run by CGScript::Process_S_ObjectEquipSet (0x51B000). sizeof 0x18.
class SC_ObjectEquipSet : public CScriptCommandBase
{
public:
    // 0x5039C0 (inline); scalar deleting destructor 0x506670
    SC_ObjectEquipSet()
        : m_byPlus(1)
    {
    }

    DWORD m_dwObjectId;                     // +0x0C
    DWORD m_dwItemId;                       // +0x10 CGlobalDataManager::GetItemIdByWideName
    BYTE  m_byPlus;                         // +0x14
};

C_ASSERT(offsetof(SC_ObjectEquipSet, m_dwObjectId) == (sizeof(void*) == 8 ? 24 : 0x0C));
C_ASSERT(offsetof(SC_ObjectEquipSet, m_dwItemId) == (sizeof(void*) == 8 ? 28 : 0x10));
C_ASSERT(offsetof(SC_ObjectEquipSet, m_byPlus) == (sizeof(void*) == 8 ? 32 : 0x14));
C_ASSERT(sizeof(SC_ObjectEquipSet) == (sizeof(void*) == 8 ? 40 : 0x18));
