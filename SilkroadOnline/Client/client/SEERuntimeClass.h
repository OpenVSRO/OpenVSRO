#pragma once

#include <windows.h>

class CEEObject;

// SEERuntimeClass: the 16-byte static runtime-class record of the easy-effect object hierarchy (no
// RTTI; plain .rdata data). CEEObject::GetRuntimeClass (vslot 0) and every override return the
// address of their class's record. The controller registry of CEFSystem stores these records and
// creates a controller through m_pfnCreateObject (CEFStoredObject::LoadController). Records seen:
// CEEObject 0xE0FBC0 {"CEEObject", 4, NULL, NULL}, CEFController 0xE0F8AC {"CEFController", 0x14,
// NULL (abstract), &CEEObject}, then one per CEFC* controller (0xE0F8BC..0xE0F94C, base CEFController).
struct SEERuntimeClass
{
    typedef CEEObject* (__cdecl* PFN_CreateObject)();

    const char*             m_lpszClassName;    // +00 the class name
    int                     m_nObjectSize;      // +04 sizeof the class
    PFN_CreateObject        m_pfnCreateObject;  // +08 NULL for an abstract class
    const SEERuntimeClass*  m_pBaseClass;       // +0C the base class record, NULL for CEEObject

    // 0xCC4C20: a new object of the class, NULL for an abstract class.
    CEEObject* CreateObject() const
    {
        if (!m_pfnCreateObject)
            return NULL;
        return m_pfnCreateObject();
    }
};

C_ASSERT(sizeof(SEERuntimeClass) == (sizeof(void*) == 8 ? 32 : 0x10));
