#pragma once

#include <windows.h>
#include <stddef.h>

#include "BSLib/PoolStl.h"
#include "SEECommandType.h"

struct IEEParameter;

// SEETypeRegistry (no RTTI; the easy-effect type registry, global object 0x01119E58 filled by the
// start-up 0xCA0500). It maps parameter type names ("Vector", "float", "StaticEmit", ...) to their
// factories and command names to their command types. Every CEEGlobalData, CEEProgramBase and
// SEESourceRecord keeps a pointer to it (CEEGlobalData::m_pRegistry is copied into the others).
// The compiler-generated constructor / destructor of g_EETypeRegistry are 0xC9F870 / 0xC9F910.
struct SEETypeRegistry
{
    typedef IEEParameter* (__cdecl* PFN_CreateParameter)(void* pReserved);

    // 0xCA8080: m_parameterTypes[name] = pfnCreate.
    void RegisterParameter(const char* name, PFN_CreateParameter pfnCreate);

    // 0xCA8140: fill m_commandTypes[name] (bindingName / parameterType only when given).
    void RegisterCommand(const char* name, bool bUnique, const char* bindingName,
                         const char* parameterType, SEECommandType::PFN_CreateCommand pfnCreate);

    // 0xCA41E0: the factory slot of a parameter type, NULL when the type is unknown.
    PFN_CreateParameter* FindParameterType(const LString& name);

    // 0xCA4180: the command type of that name, NULL when unknown.
    SEECommandType* FindCommandType(const LString& name);

    LMap<LString, PFN_CreateParameter>::Type    m_parameterTypes;   // +00
    LMap<LString, SEECommandType>::Type         m_commandTypes;     // +0C
};

C_ASSERT(offsetof(SEETypeRegistry, m_commandTypes) == (sizeof(void*) == 8 ? 16 : 0x0C));
C_ASSERT(sizeof(SEETypeRegistry) == (sizeof(void*) == 8 ? 32 : 0x18));

// 0x01119E58
extern SEETypeRegistry g_EETypeRegistry;
