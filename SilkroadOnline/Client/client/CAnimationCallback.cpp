#include "CAnimationCallback.h"

// Installs the vftable only; the class has no data members. The binary constructor does the same
// single vptr store, so the implicit/default body is byte-equivalent.
CAnimationCallback::CAnimationCallback()
{
}

// 0xBBD9E0
int CAnimationCallback::OnAnimationEvent(int, INT_PTR, INT_PTR)
{
    return 0;
}

// 0xBBD9F0
int CAnimationCallback::OnAnimationState()
{
    return 0;
}
