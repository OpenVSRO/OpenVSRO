#include "IIBDynamicW.h"

// 0xBBDD90
IIBDynamicW::IIBDynamicW()
{
    // Only the vftable store at +0x00 (mov [ecx], &IIBDynamicW::`vftable'; mov eax, ecx; ret). No members.
}

// 0xBBDDA0
IIBDynamicW::~IIBDynamicW()
{
    // Re-install the vftable only (mov [ecx], &IIBDynamicW::`vftable'). No field cleanup, no free.
}
