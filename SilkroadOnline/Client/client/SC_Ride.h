#pragma once

#include <windows.h>
#include <stddef.h>
#include "CScriptCommandBase.h"

// SC_Ride (RTTI .?AVSC_Ride@@): the S_Ride command of a CGScript:
// `S_Ride <rider> <mount>`: the rider character mounts the other one (the cart animation set).
// Parsed by CGScript::Parse_S_Ride (0x527FB0),
// run by CGScript::Process_S_Ride (0x51C320). sizeof 0x14.
class SC_Ride : public CScriptCommandBase
{
public:
    // 0x503A50 (inline); scalar deleting destructor 0x5066D0
    SC_Ride()
        : m_dwRiderId(0)
        , m_dwMountId(0)
    {
    }

    DWORD m_dwRiderId;                      // +0x0C
    DWORD m_dwMountId;                      // +0x10
};

C_ASSERT(offsetof(SC_Ride, m_dwRiderId) == (sizeof(void*) == 8 ? 24 : 0x0C));
C_ASSERT(offsetof(SC_Ride, m_dwMountId) == (sizeof(void*) == 8 ? 28 : 0x10));
C_ASSERT(sizeof(SC_Ride) == (sizeof(void*) == 8 ? 32 : 0x14));
