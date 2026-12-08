#pragma once

#include <windows.h>
#include <stddef.h>   // offsetof

// SGFXMessage: the 16-byte stack record a main-frame graphics message travels in (no RTTI, name
// ours). CGFXMainFrame::SendGraphicsMessage and the CMsgHandler entry (BroadcastGraphicsEvent) build
// it and hand it to the main frame's slot 15 (OnGraphicsMessage; CGame's override is the render-event
// switch). The first dword is never written by either sender.
struct SGFXMessage
{
    DWORD dwUnused;   // +0x00 uninitialised in the original
    int   nMsg;       // +0x04 message code (CGFXMainFrame::GFXMSG_*)
    int   wParam;     // +0x08
    int   lParam;     // +0x0C
};

C_ASSERT(sizeof(SGFXMessage) == 0x10);
C_ASSERT(offsetof(SGFXMessage, nMsg)   == 0x04);
C_ASSERT(offsetof(SGFXMessage, wParam) == 0x08);
C_ASSERT(offsetof(SGFXMessage, lParam) == 0x0C);
