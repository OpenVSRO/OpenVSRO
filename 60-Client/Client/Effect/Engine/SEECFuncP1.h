#pragma once

#include <windows.h>

#include "SEECommandP1.h"

// SEECFuncP1<T, P> (RTTI .?AU?$SEECFuncP1@VCEFUpdater@@USEFStaticEmit@@@@, bases SEECommandP1<P>,
// IEECommand; vftable 0xE0EEEC, 5 slots: BindParameter0 0xC90BA0 / GetParameter0 0xC90BC0 of
// SEECommandP1<P>, the IEECommand BindParameter1 / GetParameter1 and Execute 0xC92700; sizeof 0x14).
// A command that calls a member function of its target with its bound parameter value: the
// "StaticEmit" command (factory 0xC93170) runs CEFUpdater::StaticEmit with the SEFStaticEmit of its
// source.
template <class T, class P>
struct SEECFuncP1 : public SEECommandP1<P>
{
    typedef void (T::*PFN)(const P*);

    explicit SEECFuncP1(PFN pfn)
        : m_pfn(pfn)
    {
    }

    // 0xC92700 (vslot 4): (target->*m_pfn)(the bound value).
    virtual void Execute(void* pTarget)
    {
        (static_cast<T*>(pTarget)->*m_pfn)(this->m_pValue);
    }

    PFN m_pfn;  // +0x10
};
