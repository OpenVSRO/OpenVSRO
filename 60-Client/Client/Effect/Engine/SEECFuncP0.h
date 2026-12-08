#pragma once

#include <windows.h>

#include "IEECommand.h"

// SEECFuncP0<T> (RTTI .?AU?$SEECFuncP0@VCEFUpdater@@@@; vftable 0xE0ED90, 5 slots: the IEECommand
// defaults and Execute 0xC90B80; sizeof 0x10). A command that calls a member function of its target
// without arguments: the "ProgramUpdate" command (factory 0xC92170) runs CEFUpdater::RunUserProgram.
template <class T>
struct SEECFuncP0 : public IEECommand
{
public:
    typedef void (T::*PFN)();

    explicit SEECFuncP0(PFN pfn)
        : m_pfn(pfn)
    {
    }

    // 0xC90B80 (vslot 4): (target->*m_pfn)().
    virtual void Execute(void* pTarget)
    {
        (static_cast<T*>(pTarget)->*m_pfn)();
    }

public:
    PFN m_pfn;  // +0x0C
};
