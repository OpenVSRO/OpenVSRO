#pragma once

#include "BSLib/SingletonT.h"
#include "BSLib/PoolStl.h"

class CToolBarButton;

typedef LVector<CToolBarButton*>::Type ToolBarButtonVector;

// The tool bar of the Korean service (vftable 0x496b30, 0x34 bytes), the global
// g_ToolBarManager (0x4c9040, static initialiser 0x490cf0, atexit destructor 0x4912d0).
// GetInstance returns the pointer the constructor stores at 0x4c903c. It has one button: make
// the Silkroad home page the browser's start page.
class CToolBarManager : public CSingletonT<CToolBarManager>
{
public:
    // Buttons by index (CToolBarButton::m_byIndex).
    enum
    {
        BUTTON_START_PAGE   = 0,    // the only one created
        BUTTON_HOMEPAGE     = 1,    // link 8 in Internet Explorer; never created
    };

    // 0x453290
    CToolBarManager();
    // 0x4533b0 (deleting 0x4535f0): ReleaseButtons.
    virtual ~CToolBarManager();                                             // 0

    // 0x453460: the buttons below each other from element 12 of launcher\refresources.txt.
    void Create(CWnd* pParent, const char* pszClientPath);
    // 0x4532f0: closes and deletes the buttons.
    void ReleaseButtons();
    // 0x453250: button dwIndex, NULL when out of range.
    CWnd* GetButton(DWORD dwIndex);
    // 0x453020: the action of button byIndex. FALSE for an unknown button or a missing link.
    BOOL OnButtonClicked(BYTE byIndex);

protected:
    // 0x452f70: strUrl as Internet Explorer's start page (HKEY_CURRENT_USER).
    void SetStartPage(CString strUrl);

public:
    CWnd*                   m_pParent;          // +4
    LString                 m_strClientPath;    // +8   kept, not used
    ToolBarButtonVector     m_vecButtons;       // +24
};

C_ASSERT(FIELD_OFFSET(CToolBarManager, m_strClientPath) == 8);
C_ASSERT(FIELD_OFFSET(CToolBarManager, m_vecButtons) == 0x24);
C_ASSERT(sizeof(CToolBarManager) == 0x34);

// 0x4c9040
extern CToolBarManager g_ToolBarManager;
