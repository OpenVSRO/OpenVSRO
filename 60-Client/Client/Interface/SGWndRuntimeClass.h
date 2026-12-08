#pragma once

#include <windows.h>          // DWORD
#include <stddef.h>           // offsetof

class CObj;

// Runtime-class record of the client's object/GUI class registry (rtti.cpp; the CRuntimeClass analogue).
// One static record per registered class (CObj 0x0110F8FC, CGWndBase 0x0110F630, CGWnd 0x0110F94C,
// CProcess 0x0110FA70, ... 484 in all); an object's vtable slot 0 (GetClassMetadataAddress) returns its
// class's record, slot 1 (GetClassMetadataValue) the record's base-class link. Each record is a global
// with a dynamic initialiser (one static-init stub per class, e.g. 0xD64540 for CNIFWnd) that runs the
// constructor below, which also enters the record into the registry (CRuntimeClassRegistry.h).
// The original source names a record GFX_RUNTIME_CLASS(Class) (assert text in CICharactor); here it is
// the global g_<Class>RuntimeClass.
struct SGWndRuntimeClass
{
    typedef CObj* (__cdecl* PFN_CREATE_OBJECT)();
    typedef void  (__cdecl* PFN_DESTROY_OBJECT)(CObj* pObject);

    // 0xB9C9C0 for a class with a factory pair (its static CreateObject / DestroyObject): record the
    // name, the factories, the base record and the object size, then register the record.
    template <class T>
    SGWndRuntimeClass(const char* pszClassName, T* (__cdecl* pfnCreate)(), void (__cdecl* pfnDestroy)(T*),
                      SGWndRuntimeClass* pBaseClass, int nSize, int nType)
    {
        Register(pszClassName, reinterpret_cast<PFN_CREATE_OBJECT>(pfnCreate),
                 reinterpret_cast<PFN_DESTROY_OBJECT>(pfnDestroy), pBaseClass, nSize, nType);
    }

    // 0xB9C9C0 for a class without factories (the CObj root registers NULL for both).
    SGWndRuntimeClass(const char* pszClassName, SGWndRuntimeClass* pBaseClass, int nSize, int nType)
    {
        Register(pszClassName, NULL, NULL, pBaseClass, nSize, nType);
    }

    const char*        pszName;           // +0x00 class name (registry key)
    const char*        pszName2;          // +0x04 second name string (printed by CGWnd::CreateWnd's
                                          //       parentless-window assert); the constructor never
                                          //       writes it, so it stays NULL
    int                nObjectSize;       // +0x08 sizeof the class
    SGWndRuntimeClass* pParent;           // +0x0C base-class record (NULL at the root)
    DWORD              _reserved10;       // +0x10 never written by the constructor
    int                nTypeId;           // +0x14 registered type id, -1 for none (only CIFWnd 1000 and
                                          //       CNIFWnd 1001 register one)
    PFN_CREATE_OBJECT  pfnCreateObject;   // +0x18 factory: allocate + construct
    PFN_DESTROY_OBJECT pfnDestroyObject;  // +0x1C factory: deleting destructor

    // 0xB94B40: true when pClass or one of its ancestors (the +0x0C chain) is pBase. A NULL pClass
    // is never derived.
    static bool IsDerivedFrom(const SGWndRuntimeClass* pClass, const SGWndRuntimeClass* pBase);

    // 0xB94B60 (inline thunk): IsDerivedFrom starting at the PARENT record, i.e. pBase is a strict
    // ancestor of this class.
    bool IsBaseDerivedFrom(const SGWndRuntimeClass* pBase) const
    {
        return IsDerivedFrom(pParent, pBase);
    }

private:
    // 0xB9C9C0: the constructor body.
    void Register(const char* pszClassName, PFN_CREATE_OBJECT pfnCreate, PFN_DESTROY_OBJECT pfnDestroy,
                  SGWndRuntimeClass* pBaseClass, int nSize, int nType);

    SGWndRuntimeClass(const SGWndRuntimeClass&);              // not defined
    SGWndRuntimeClass& operator=(const SGWndRuntimeClass&);   // not defined
};

C_ASSERT(offsetof(SGWndRuntimeClass, pszName)          == 0x00);
C_ASSERT(offsetof(SGWndRuntimeClass, pszName2)         == 0x04);
C_ASSERT(offsetof(SGWndRuntimeClass, nObjectSize)      == 0x08);
C_ASSERT(offsetof(SGWndRuntimeClass, pParent)          == 0x0C);
C_ASSERT(offsetof(SGWndRuntimeClass, nTypeId)          == 0x14);
C_ASSERT(offsetof(SGWndRuntimeClass, pfnCreateObject)  == 0x18);
C_ASSERT(offsetof(SGWndRuntimeClass, pfnDestroyObject) == 0x1C);
C_ASSERT(sizeof(SGWndRuntimeClass) == 0x20);
