#pragma once

// IInterfaceControl.h: the abstract base of an interface-template control (RTTI
// .?AUIInterfaceControl@@, vftable 0xDFA044, 5 pure-virtual slots, NO virtual dtor). Its one
// concrete derivative is CIFTControl. Obj: base ctor 0xB3A400 (never called standalone -- the
// derived ctor inlines it). The two strings are the "name:typename" pair of the .ift file line.

#include <windows.h>

#include "BSLib/PoolStl.h"          // LString, LList

class Vector4;
struct IInterfaceVariable;

struct IInterfaceControl
{
    // 0xB3A400: both strings default-construct.
    IInterfaceControl();
    // 0xB3A430 (non-virtual; the CIFTControl dtor calls it): both strings tear themselves down.
    ~IInterfaceControl();

    virtual Vector4*            GetRect() = 0;          // slot 0
    virtual unsigned long*      GetColor() = 0;         // slot 1
    virtual LString*            GetSubSection() = 0;    // slot 2
    virtual void                GetVariableNames(LList<LString>::Type* pOut) = 0;        // slot 3
    virtual IInterfaceVariable* FindVariable(const LString& strName) = 0;                // slot 4

    LString m_strName;      // +04 control instance name (text before ':' in the .ift line)
    LString m_strTypeName;  // +20 text after ':' (type/class label)
};

C_ASSERT(FIELD_OFFSET(IInterfaceControl, m_strName) == 0x04);
C_ASSERT(FIELD_OFFSET(IInterfaceControl, m_strTypeName) == 0x20);
C_ASSERT(sizeof(IInterfaceControl) == 0x3C);
