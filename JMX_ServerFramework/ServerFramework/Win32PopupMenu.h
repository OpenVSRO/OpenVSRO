#pragma once

#include <windows.h>
#include <list>

namespace ServerFramework
{

// Popup menu that owns its submenus.
class CWin32Control_PopupMenu
{
public:
    CWin32Control_PopupMenu();
    virtual ~CWin32Control_PopupMenu();

    // Appends a submenu with the formatted text (asserts beyond 259 characters).
    CWin32Control_PopupMenu* AppendSubMenuF(const char* pszFormat, ...);
    // Menu_AppendItemF (0x465b90, not referenced): AppendMenuA with the formatted text (asserts
    // beyond 259 characters).
    BOOL AppendItemF(UINT uFlags, UINT_PTR uID, const char* pszFormat, ...);
    // A separator (ServerControl.dll 0x10013D10, 2009 framework; inline so that it is not in the
    // servers, which do not have it).
    BOOL AppendSeparator() { return AppendMenuA(m_hMenu, MF_SEPARATOR, 0, NULL); }
    // PopupMenu_TrackAtCursor (0x465c50): returns the chosen command (TPM_RETURNCMD)
    BOOL TrackAtCursor(HWND hOwner);

public:
    HMENU                                   m_hMenu;        // +4
    std::list<CWin32Control_PopupMenu*>     m_listSubMenu;  // +8
};

} // namespace ServerFramework
