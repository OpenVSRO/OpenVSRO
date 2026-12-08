#include "IIBStaticW.h"

// 0xBBDDB0
IIBStaticW::IIBStaticW()
{
    // mov eax,ecx; mov [eax], &IIBStaticW::`vftable'; ret. Only the vptr is installed; EAX = this.
}

// 0xBBDDC0
IIBStaticW::~IIBStaticW()
{
    // mov [ecx], &IIBStaticW::`vftable'; ret. The destructor only restores the interface vptr; it frees
    // nothing and leaves EAX untouched (it is not a deleting destructor).
}
