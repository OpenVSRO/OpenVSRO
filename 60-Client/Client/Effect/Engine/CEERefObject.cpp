#include "CEERefObject.h"

// 0xC85B20
CEERefObject::CEERefObject()
{
    // vptr install is implicit. The original clears the count first, then the two flag bytes; +6/+7
    // are deliberately left untouched.
    m_referenceCount = 0;
    m_retirementRequested = 0;
    m_retirementDispatched = 0;
}

// 0xC85B40 (non-deleting destructor body; scalar deleting thunk at 0xC85B90 is compiler-emitted)
CEERefObject::~CEERefObject()
{
    // Reset the vptr only; no field cleanup and no base. The compiler emits the vptr store.
}

// 0xC85B60 (vslot 1)
char CEERefObject::RequestRetirement()
{
    m_retirementRequested = 1;
    if ( m_referenceCount == 0 )
    {
        m_retirementDispatched = 1;
        // The original tail-calls OnRetirementReady (jmp through vtable slot 2) with AL already 1, so
        // its result is this call's result. Reproduced as a call + return 1 (same observable value).
        OnRetirementReady();
        return 1;
    }
    return 1;
}

// 0xC85B80 (vslot 2): empty default hook.
void CEERefObject::OnRetirementReady()
{
}
