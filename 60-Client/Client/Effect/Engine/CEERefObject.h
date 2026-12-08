#pragma once

#include <windows.h>
#include <stddef.h>

// CEERefObject (RTTI .?AVCEERefObject@@, vftable 0xE0EBAC, 3 slots). Polymorphic root, no base.
// A lightweight reference-counted base for the effect system: derived CEFChunkRefObj<...> classes
// reuse its retirement protocol. Object layout is a vptr plus two byte flags and a reference count.
class CEERefObject
{
public:
    // 0xC85B20: install the vftable and clear the reference count and both flags.
    CEERefObject();

    // 0xC85B40 is the non-deleting destructor body (vptr reset only); vftable slot 0 (0xC85B90) is the
    // compiler-emitted scalar deleting destructor thunk that also frees through operator delete when its
    // flags bit 0 is set. Declaring the destructor virtual reproduces both.
    virtual ~CEERefObject();

    // 0xC85B60 (vslot 1): mark retirement requested; if the reference count is already zero, mark it
    // dispatched and invoke OnRetirementReady. Always returns 1.
    virtual char RequestRetirement();

    // 0xC85B80 (vslot 2): default retirement-ready hook; empty body (overridden by derived classes).
    virtual void OnRetirementReady();

public:
    unsigned char m_retirementRequested;   // +0x04: set to 1 by RequestRetirement
    unsigned char m_retirementDispatched;  // +0x05: set to 1 when the zero-count path fires
    unsigned char m_pad06;                 // +0x06: untouched padding (ctor does not write it)
    unsigned char m_pad07;                 // +0x07
    unsigned int  m_referenceCount;        // +0x08: compared with zero by RequestRetirement
};

C_ASSERT(offsetof(CEERefObject, m_retirementRequested)  == 0x04);
C_ASSERT(offsetof(CEERefObject, m_retirementDispatched) == 0x05);
C_ASSERT(offsetof(CEERefObject, m_referenceCount)       == 0x08);
C_ASSERT(sizeof(CEERefObject) == 0x0C);
