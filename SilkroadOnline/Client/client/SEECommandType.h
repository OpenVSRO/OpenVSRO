#pragma once

#include <windows.h>
#include <stddef.h>

#include "BSLib/PoolStl.h"

struct IEECommand;

// SEECommandType (no RTTI; the value of SEETypeRegistry::m_commandTypes). One command a program source
// can name ("StaticEmit", "ProgramUpdate", "SetRVelocity", ...), registered by
// SEETypeRegistry::RegisterCommand (0xCA8140) during the easy-effect start-up (0xCA0500). A source
// record binds to it by name (SEESourceRecord::BindName) and makes its commands through m_pfnCreate.
// The compiler-generated destructor is 0xC94E80 (map node teardown of SEETypeRegistry::m_commandTypes).
struct SEECommandType
{
    typedef IEECommand* (__cdecl* PFN_CreateCommand)(BYTE byOption);

    LString             m_name;             // +00 the command name (the map key again)
    BYTE                m_bUnique;          // +1C one source of this command per list (AddSource)
    BYTE                m_pad1D[3];         // +1D
    LString             m_bindingName;      // +20 global parameter the command binds first, or empty
    LString             m_parameterType;    // +3C type of the source's own parameter, or empty
    PFN_CreateCommand   m_pfnCreate;        // +58 the factory (option byte = SEESourceRecord::m_byOption)
};

C_ASSERT(offsetof(SEECommandType, m_bUnique) == (sizeof(void*) == 8 ? 32 : 0x1C));
C_ASSERT(offsetof(SEECommandType, m_bindingName) == (sizeof(void*) == 8 ? 40 : 0x20));
C_ASSERT(offsetof(SEECommandType, m_parameterType) == (sizeof(void*) == 8 ? 72 : 0x3C));
C_ASSERT(offsetof(SEECommandType, m_pfnCreate) == (sizeof(void*) == 8 ? 104 : 0x58));
C_ASSERT(sizeof(SEECommandType) == (sizeof(void*) == 8 ? 112 : 0x5C));
