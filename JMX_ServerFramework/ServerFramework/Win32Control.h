#pragma once

#include <windows.h>
#include <string>

#include "ServerFramework/WindowBase.h"

namespace ServerFramework
{

// Win32 child controls as window objects (among the servers only the game server's display window
// uses them: the command line under the map is a CWin32Control_EditBox; the SMC plugin
// UserControl.dll has an edit box and two buttons).

// CWin32Control_Base (vftable 0xAFA564, 6 slots, 0x70 bytes): a child control.
class CWin32Control_Base : public CWindowBase
{
public:
    // ServerFramework::CWin32Control_Base::ctor (0x565040): the window base only.
    CWin32Control_Base();
    // sub_5650A0 (deleting CWin32Control_Base::scalar_deleting_dtor 0x5650F0): the window base.
    virtual ~CWin32Control_Base();                                              // 0

    // GS198 (0x955D00 .. 0x955DA0)
    // vf02: WM_SETFONT with the font (no redraw).
    virtual LRESULT SetFont(HFONT hFont);                                       // 2
    // vf03: the window text is the decimal number.
    virtual BOOL SetTextInt(int nValue);                                        // 3
    // vf04: SetWindowTextA.
    virtual BOOL SetText(LPCSTR pszText);                                       // 4
    // vf05: the window text (259 characters at most) into the string; returns it.
    virtual std::string* GetText(std::string* pText);                           // 5
};

// CWin32Control_EditBox (vftable 0xAFA580, the slots of CWin32Control_Base): an edit control.
class CWin32Control_EditBox : public CWin32Control_Base
{
public:
    // ServerFramework::CWin32Control_EditBox::ctor (0x564E40)
    CWin32Control_EditBox();
    // sub_564EA0 (deleting CWin32Control_EditBox::scalar_deleting_dtor 0x565020)
    virtual ~CWin32Control_EditBox();                                           // 0

    // sub_955E10 (__stdcall): the "EDIT" child (ID 100, no extended style, no text,
    // WS_CHILD | WS_VISIBLE | ES_WANTRETURN) at 0, 0 with 100 x 16 pixels.
    bool Create(HINSTANCE hInstance, HWND hParent);
};

// CWin32Control_Button (the slots of CWin32Control_Base): a push button. Only the 2008 window
// framework of the SMC plugins has it (UserControl.dll: vftable 0x1006FE80, ctor 0x10001820,
// dtor 0x10001880, deleting 0x10001980); the plugin creates the window itself.
class CWin32Control_Button : public CWin32Control_Base
{
public:
    CWin32Control_Button();
    virtual ~CWin32Control_Button();                                            // 0
};

} // namespace ServerFramework
