#pragma once

#include <windows.h>

// CMsgHandler (RTTI .?AVCMsgHandler@@, vftable 0x00E09140, 1 slot). Abstract root interface, no base.
// A one-slot message-handler interface: CGFXMainFrame derives from CObjChild and CMsgHandler (the
// CMsgHandler sub-object sits at +0x20) and supplies the real handler body,
// CGFXMainFrame::HandleMessage 0xBA5800 (secondary vftable 0xE09188). The video object (CGFXVideo3d)
// keeps the main frame's CMsgHandler as its message sink. The sole slot is pure (__purecall 0xB436FD
// in the base table), so CMsgHandler itself only installs its vptr. The object is a bare 4-byte vptr
// with no fields.
class CMsgHandler
{
public:
    // 0x00BA3BF0: install the CMsgHandler vftable and return this. The original body is an unreferenced
    // (dead) standalone constructor; a derived class reaches it through its own base-constructor call.
    CMsgHandler();

    // vslot 0: pure (__purecall). Receives message nMsg with two parameters (`retn 0Ch` in the
    // CGFXMainFrame body); returns AL (0 = failed / not handled).
    virtual char HandleMessage(int nMsg, int wParam, int lParam) = 0;
};
