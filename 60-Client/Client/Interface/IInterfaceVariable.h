#pragma once

// IInterfaceVariable.h: the abstract base of an interface-template variant variable (RTTI
// .?AUIInterfaceVariable@@, vftable 0xDF9F1C, 6 pure-virtual getters, NO virtual dtor). Its one
// concrete derivative is SIFTVariable. Obj: base ctor 0xB361F0 (never called standalone -- the
// derived ctor inlines it). Name of m_strName inferred from usage.

#include <windows.h>

#include "BSLib/PoolStl.h"          // LString

struct Vector2;
struct Vector3;
class Vector4;

struct IInterfaceVariable
{
    // 0xB361F0: sets the vftable, default-constructs the name, leaves m_nType uninitialised (the
    // derived ctor sets it; quirk 5).
    IInterfaceVariable();

    // The six pure-virtual getters (vtable 0xDF9F1C slots 0..5). Every concrete override returns the
    // single pooled value pointer typed to the matching variant type.
    virtual int*           GetInt() = 0;        // slot 0
    virtual float*         GetFloat() = 0;      // slot 1
    virtual Vector2*       GetVector2() = 0;    // slot 2
    virtual Vector4*       GetVector4() = 0;    // slot 3 (RECT)
    virtual unsigned long* GetColor() = 0;      // slot 4 (COLOR)
    virtual LString*       GetString() = 0;     // slot 5 (STRING)

    LString m_strName;      // +04 variable name
    int     m_nType;        // +20 pool/type index (-1 = none)
};

C_ASSERT(FIELD_OFFSET(IInterfaceVariable, m_strName) == 0x04);
C_ASSERT(FIELD_OFFSET(IInterfaceVariable, m_nType) == 0x20);
C_ASSERT(sizeof(IInterfaceVariable) == 0x24);
