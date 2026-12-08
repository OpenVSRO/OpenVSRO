#pragma once

#include "Launcher/Dialogs/ArticleWindow.h"
#include "Launcher/Net/ClientNetData.h"
#include "BSLib/PoolStl.h"

class CImgStaticWnd;

// The notices of the main window (vftable 0x495760, 0x20 bytes, member of CBSClientDlg): four
// tabs (CImgStaticWnd, "<month>.<day> <subject>") and the notice panel (CArticleWindow). A
// clicked tab sends LAUNCHER_WM_SHOW_ARTICLE to the main window, which calls ShowArticle.
class CArticleManager
{
public:
    enum { TAB_COUNT = 4 };

    // 0x44a720
    CArticleManager();
    // 0x44a790 (deleting 0x44a810)
    virtual ~CArticleManager();

    // 0x44a390: creates the tabs and the (hidden) panel as children of pParent.
    void Create(CWnd* pParent);
    // 0x44a6b0: destroys the tabs and the panel.
    void Release();
    // 0x44a4e0: one tab per notice, numbered on from the tabs already used.
    void SetNotices(ClientNoticeVector* pNotices);
    // 0x44a2a0: selects tab byIndex and shows its notice.
    void ShowArticle(BYTE byIndex);
    // 0x44a210: the selected tab is drawn unselected again (byIndex is only range checked).
    void HideArticle(BYTE byIndex);

    // 0x40e810 (shared with other one-line getters)
    CArticleWindow* GetWindow()
    {
        return m_pWindow;
    }

protected:
    // 0x44a030: closes and deletes the tabs that have a window.
    void DestroyTabs();
    // 0x44a0b0: the four tabs below each other at element 5 of launcher\refresources.txt.
    void CreateTabs();
    // 0x44a260: text of tab byIndex; the tab is shown.
    void SetTabText(BYTE byIndex, LPCSTR pszText);
    // 0x449af0: "<month>.<day> <subject>" of pNotice.
    void FormatTitle(const CLIENT_NOTICE* pNotice, CString* pstrTitle);

    CWnd*                               m_pParent;      // +4
    CArticleWindow*                     m_pWindow;      // +8
    BYTE                                m_byTabCount;   // +C  tabs given a notice (never reset)
    BYTE                                m_bySelected;   // +D  0xFF: none
    LVector<CImgStaticWnd*>::Type       m_vecTabs;      // +10 TAB_COUNT entries
};

C_ASSERT(sizeof(CArticleManager) == 0x20);
