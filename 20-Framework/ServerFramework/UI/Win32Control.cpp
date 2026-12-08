#include "Win32Control.h"

#include <stdlib.h>
#include <string.h>

namespace ServerFramework
{

CWin32Control_Base::CWin32Control_Base()
{
}

CWin32Control_Base::~CWin32Control_Base()
{
}

// ServerFramework::CWin32Control_Base::vf02 (0x955D00)
LRESULT CWin32Control_Base::SetFont(HFONT hFont)
{
    return SendMessageA(m_hWnd, WM_SETFONT, (WPARAM)hFont, 0);
}

// ServerFramework::CWin32Control_Base::vf03 (0x955D40)
BOOL CWin32Control_Base::SetTextInt(int nValue)
{
    char szBuffer[260];
    _itoa_s(nValue, szBuffer, sizeof(szBuffer), 10);
    return SetWindowTextA(m_hWnd, szBuffer);
}

// ServerFramework::CWin32Control_Base::vf04 (0x955D20)
BOOL CWin32Control_Base::SetText(LPCSTR pszText)
{
    return SetWindowTextA(m_hWnd, pszText);
}

// ServerFramework::CWin32Control_Base::vf05 (0x955DA0)
std::string* CWin32Control_Base::GetText(std::string* pText)
{
    char szText[260];
    GetWindowTextA(m_hWnd, szText, 260);
    return &pText->assign(szText, strlen(szText));
}

CWin32Control_EditBox::CWin32Control_EditBox()
{
}

CWin32Control_EditBox::~CWin32Control_EditBox()
{
}

// sub_955E10 (chunk 69; the files plan puts the address at the start of the MassiveMsg.cpp
// range, but the body is this class's).
bool CWin32Control_EditBox::Create(HINSTANCE hInstance, HWND hParent)
{
    RECT rc;
    rc.left = 0;
    rc.top = 0;
    rc.right = 100;
    rc.bottom = 16;
    return CreateWin32Window(0, "EDIT", "", WS_CHILD | WS_VISIBLE | ES_WANTRETURN, hParent,
                             hInstance, rc, (HMENU)100);
}

} // namespace ServerFramework
