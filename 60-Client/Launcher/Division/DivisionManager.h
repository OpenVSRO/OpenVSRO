#pragma once

#include "BSLib/SingletonT.h"
#include "DivisionInfo.h"

class CDivisionWindow;

// Owner of the division window (vftable 0x4965c4), the global g_DivisionManager (0x4b9018,
// static initialiser 0x490cd0, atexit destructor 0x4912c0). GetInstance returns the pointer the
// constructor stores at 0x4b9014.
class CDivisionManager : public CSingletonT<CDivisionManager>
{
public:
    // 0x44ff70
    CDivisionManager();
    // 0x44ffe0 (deleting 0x4501b0): Release.
    virtual ~CDivisionManager();                                            // 0

    // 0x450050: creates the (hidden) division window for pDivisions at element 9 of
    // launcher\refresources.txt.
    void Create(CWnd* pParent, DivisionVector* pDivisions);
    // 0x44ff20: destroys the window.
    void Release();
    // 0x450140: shows the window and starts pinging, unless there is exactly one division.
    void Show();
    // 0x450180: stops pinging when the window is visible (the window stays visible).
    void Hide();
    // 0x4502c0: a division was clicked: stops pinging, redraws, saves the division in the
    // registry and posts LAUNCHER_WM_DIVISION_SELECTED to the main window.
    void SelectDivision();

protected:
    // 0x4501d0: g_byDivision as the Division value of the launcher's registry key. A free
    // function in the original.
    static void SaveDivision();

    // A member without data whose constructor (0x4527e0) and destructor do nothing.
    struct EMPTY_MEMBER
    {
        EMPTY_MEMBER()
        {
        }
        ~EMPTY_MEMBER()
        {
        }
    };

public:
    CWnd*               m_pParent;          // +4   main window
    CDivisionWindow*    m_pWindow;          // +8
    DivisionVector*     m_pDivisions;       // +C   CBSClientDlg's
    EMPTY_MEMBER        m_Empty;            // +10
};

C_ASSERT(FIELD_OFFSET(CDivisionManager, m_pParent) == 4);
C_ASSERT(FIELD_OFFSET(CDivisionManager, m_pDivisions) == 0xC);
C_ASSERT(FIELD_OFFSET(CDivisionManager, m_Empty) == 0x10);

// 0x4b9018
extern CDivisionManager g_DivisionManager;
