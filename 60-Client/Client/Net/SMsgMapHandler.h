#pragma once

#include <windows.h>
#include <stddef.h>   // offsetof

// SMsgMapHandler: the handler of a message-map entry (SMsgMapEntry +0x18), 16 bytes: a member-function
// pointer in MSVC's general (unknown-inheritance) form. The original framework declared the entry's
// member pointer that way, which is why every map's handlers are stored by a CRT dynamic initializer
// (e.g. CIFWnd 0xD6B1C0): {code address, this adjustment, vbptr offset, vbtable index}. A non-null
// handler of these maps always has vbptr offset 0 and vbtable index 0; the null member pointer is
// {NULL, 0, 0, -1}. CObjChild's dispatcher (InvokeMessageHandler 0xB92540) uses only the code address
// and the this adjustment. Struct and member names are ours.
struct SMsgMapHandler
{
    void*   pfn;            // +0x00 member function code address (NULL: handled, nothing called)
    int     nThisAdjust;    // +0x04 added to the target object
    int     nVbPtrOffset;   // +0x08 virtual-base fields of the member pointer (not used)
    int     nVbIndex;       // +0x0C
};

C_ASSERT(sizeof(SMsgMapHandler) == 0x10);
C_ASSERT(offsetof(SMsgMapHandler, nThisAdjust) == 0x04);
C_ASSERT(offsetof(SMsgMapHandler, nVbIndex)    == 0x0C);
