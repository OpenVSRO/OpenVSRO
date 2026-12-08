#pragma once

// IInterfaceSection.h: the abstract base of an interface-template section (RTTI
// .?AUIInterfaceSection@@, vftable 0xDFA0BC, 2 pure-virtual slots, NO virtual dtor). sizeof is 4 (a
// vfptr only -- it carries no data). Its one concrete derivative is CIFTSection. Obj: base ctor
// 0xB3C270 (never called standalone; the derived ctor inlines it).

#include <windows.h>

#include "BSLib/PoolStl.h"          // LString, LList

struct IInterfaceControl;

struct IInterfaceSection
{
    // 0xB3C270
    IInterfaceSection();

    virtual void               GetControlNames(LList<LString>::Type* pOut) = 0;     // slot 0
    virtual IInterfaceControl* FindControl(const LString& strName) = 0;             // slot 1
};

C_ASSERT(sizeof(IInterfaceSection) == 4);
