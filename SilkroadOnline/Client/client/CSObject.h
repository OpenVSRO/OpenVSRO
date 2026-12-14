#pragma once

#include <windows.h>    // BYTE, DWORD, C_ASSERT
#include <stddef.h>     // offsetof

#include "CObjChild.h"

// CSObject (RTTI .?AVCSObject@@, vftable 0xD94A18, 7 slots). Base CObjChild at +0 (nonvirtual).
// The common base of the client's "slot objects" -- the item instances (CSOItem) and the shop
// packages (CSOPackageItem) -- whose kind bits it keeps. sizeof 0x28 (CSOItem's first own field is
// at +0x28). It registers no runtime class of its own: slots 0 / 1 / 3..6 are CObjChild's, only the
// destructor (slot 2) is overridden. Obj SOItem.cpp range (0x8BA310..0x8BA3C0).
class CSObject : public CObjChild
{
public:
    // The kind bits of m_dwObjectFlags (AddObjectFlags callers).
    enum
    {
        OBJECT_FLAG_ITEM    = 0x01,     // CSOItem::Reset
        OBJECT_FLAG_PACKAGE = 0x08,     // CSOPackageItem::CSOPackageItem
    };

    // 0x8BA310: CObjChild base, both fields zero.
    CSObject();
    // 0x8BA330 (scalar deleting dtor 0x5D2A40, slot 2): nothing of its own, then ~CObjChild.
    virtual ~CSObject();
    // The copy constructor (0x5D2A10, dead in the original) is the implicit one: CObjChild's copy
    // (0x5D2890) and the two fields. CSOItem's implicit copy (0x5D2A80) inlines it.

    // 0x8BA340 (inline): m_dwObjectFlags |= dwFlags.
    void AddObjectFlags(DWORD dwFlags) { m_dwObjectFlags |= dwFlags; }
    // 0x8BA350 (inline)
    DWORD GetObjectFlags() const { return m_dwObjectFlags; }
    // 0x8BA370 (inline)
    void SetState24(BYTE byValue) { m_byState24 = byValue; }

public:
    DWORD   m_dwObjectFlags;    // +0x20 OBJECT_FLAG_* kind bits
    BYTE    m_byState24;        // +0x24 no reader in the item / package code
    BYTE    m_abyPad25[3];      // +0x25
};

C_ASSERT(offsetof(CSObject, m_dwObjectFlags) == (sizeof(void*) == 8 ? 56 : 0x20));
C_ASSERT(offsetof(CSObject, m_byState24) == (sizeof(void*) == 8 ? 60 : 0x24));
C_ASSERT(sizeof(CSObject) == (sizeof(void*) == 8 ? 64 : 0x28));
