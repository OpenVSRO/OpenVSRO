#pragma once

#include <windows.h>
#include <stddef.h>               // offsetof
#include "BSLib/PoolStl.h"        // LHashMap, LVector, LString
#include "Client/Interface/SGWndRuntimeClass.h"

// CRuntimeClassRegistry: the table every SGWndRuntimeClass record enters when it is constructed
// (rtti.cpp; no vtable, so no RTTI name -- the name is ours). One global instance, 0x0110F890, built
// by the static initialiser 0xD78DE0 (ctor 0xB9C870) ahead of the records and destroyed at exit
// (0xD7E430 -> dtor 0xB9A3A0, the implicit member destructors).
class CRuntimeClassRegistry
{
public:
    // A registered record with the type id it asked for (8-byte element of the id table and of the
    // registration list).
    struct STypeEntry
    {
        SGWndRuntimeClass* pClass;   // +0x00
        int                nTypeId;  // +0x04

        STypeEntry() : pClass(NULL), nTypeId(0) {}
        STypeEntry(SGWndRuntimeClass* pClassIn, int nTypeIdIn) : pClass(pClassIn), nTypeId(nTypeIdIn) {}
    };

    // 0xB9C870: the three empty tables.
    CRuntimeClassRegistry() {}

    // 0xB9C8F0 (a cdecl free function over the global in the original): enter pClass under nTypeId in
    // the id table and return nTypeId; an id of 0 registers nothing and returns -1. A negative id or,
    // with bCheckDuplicate, an id already taken raises an assert dialog and is still entered.
    int RegisterTypeId(SGWndRuntimeClass* pClass, int nTypeId, bool bCheckDuplicate);

    // 0xB9B6A0 (cdecl free function over the global): the record registered under strName, or NULL.
    SGWndRuntimeClass* FindClass(const LString& strName);

    LHashMap<int, STypeEntry>::Type                m_typeIds;    // +0x00 type id -> record
    LVector<STypeEntry>::Type                      m_classes;    // +0x28 every record, in registration
                                                                 //       order, with its requested id
    LHashMap<LString, SGWndRuntimeClass*>::Type    m_classNames; // +0x38 class name -> record

private:
    CRuntimeClassRegistry(const CRuntimeClassRegistry&);              // not defined
    CRuntimeClassRegistry& operator=(const CRuntimeClassRegistry&);   // not defined
};

C_ASSERT(sizeof(CRuntimeClassRegistry::STypeEntry) == 8);
C_ASSERT(offsetof(CRuntimeClassRegistry, m_typeIds)    == 0x00);
C_ASSERT(offsetof(CRuntimeClassRegistry, m_classes)    == 0x28);
C_ASSERT(offsetof(CRuntimeClassRegistry, m_classNames) == 0x38);
C_ASSERT(sizeof(CRuntimeClassRegistry) == 0x60);

// 0x0110F890
extern CRuntimeClassRegistry g_RuntimeClassRegistry;
