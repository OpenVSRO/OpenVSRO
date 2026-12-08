#include "StdAfx.h"

#include "ArticleManager.h"

#include <stdio.h>

#include "BSClientDlg.h"
#include "Launcher/Net/ClientNet.h"
#include "Launcher/Controls/ImgStaticWnd.h"
#include "LauncherConfig.h"

namespace
{
    // Elements of launcher\refresources.txt.
    enum
    {
        REF_ARTICLE_WINDOW  = 3,
        REF_ARTICLE_TABS    = 5,    // the first tab; the others follow 1 pixel apart
    };

    enum
    {
        // wParam of IMGSTATIC_WM_SETSTATE
        TAB_STATE_NORMAL    = 0,
        TAB_STATE_SELECTED  = 2,
    };
}

CArticleManager::CArticleManager()
    : m_pParent(NULL)
    , m_pWindow(NULL)
    , m_byTabCount(0)
    , m_bySelected(0xFF)
{
    m_vecTabs.resize(TAB_COUNT, NULL);
}

CArticleManager::~CArticleManager()
{
    Release();
}

void CArticleManager::DestroyTabs()
{
    for (UINT i = 0; i < TAB_COUNT; ++i)
    {
        CImgStaticWnd* pTab = m_vecTabs[i];
        if (pTab && IsWindow(pTab->m_hWnd) == TRUE)
        {
            ::SendMessageA(pTab->m_hWnd, WM_CLOSE, 0, 0);
            delete pTab;
            m_vecTabs[i] = NULL;
        }
    }
}

void CArticleManager::CreateTabs()
{
    REF_RECT ref = GetRefRect(REF_ARTICLE_TABS);
    int nY = ref.nY;
    for (UINT i = 0; i < TAB_COUNT; ++i)
    {
        // A tab whose window is not created is neither kept nor deleted.
        CImgStaticWnd* pTab = new CImgStaticWnd;
        CRect rc(ref.nX, nY, ref.nX + ref.nWidth, nY + ref.nHeight);
        if (pTab->Create("", WS_CHILD | WS_VISIBLE, rc, m_pParent, i) == TRUE)
        {
            const char* pszNormal = g_byBackgroundType ? "\\Launcher_Europe\\bg_5.dat"
                                                       : "\\Launcher_Europe\\bg_4.dat";
            pTab->SetImages((BYTE)i, 0, pszNormal, "\\Launcher\\update_focus.dat",
                            "\\Launcher\\update_select.dat");
            nY += ref.nHeight + 1;
            m_vecTabs[i] = pTab;
            pTab->ShowWindow(SW_HIDE);
        }
    }
}

void CArticleManager::HideArticle(BYTE byIndex)
{
    if (byIndex >= TAB_COUNT || m_bySelected == 0xFF)
        return;
    ::SendMessageA(m_vecTabs[m_bySelected]->m_hWnd, IMGSTATIC_WM_SETSTATE, TAB_STATE_NORMAL, 0);
}

void CArticleManager::SetTabText(BYTE byIndex, LPCSTR pszText)
{
    CImgStaticWnd* pTab = m_vecTabs[byIndex];
    pTab->SetWindowText(pszText);
    pTab->ShowWindow(SW_SHOW);
}

void CArticleManager::ShowArticle(BYTE byIndex)
{
    if (byIndex >= TAB_COUNT)
        return;
    if (m_bySelected != 0xFF && m_bySelected != byIndex)
    {
        CImgStaticWnd* pOld = m_vecTabs.at(m_bySelected);
        if (pOld && IsWindow(pOld->m_hWnd))
            ::SendMessageA(pOld->m_hWnd, IMGSTATIC_WM_SETSTATE, TAB_STATE_NORMAL, 0);
    }
    ::SendMessageA(m_vecTabs[byIndex]->m_hWnd, IMGSTATIC_WM_SETSTATE, TAB_STATE_SELECTED, 0);
    if (m_bySelected == byIndex)
        return;

    m_bySelected = byIndex;
    if (!g_pClientNet->GetNotices())
        return;
    if (g_pClientNet->GetNotices()->empty())
        return;
    CLIENT_NOTICE* pNotice = g_pClientNet->GetNotices()->at(m_bySelected);
    if (pNotice)
        m_pWindow->ShowNotice(pNotice);
}

void CArticleManager::Create(CWnd* pParent)
{
    m_pParent = pParent;
    DestroyTabs();
    CreateTabs();
    REF_RECT ref = GetRefRect(REF_ARTICLE_WINDOW);
    m_pWindow = new CArticleWindow(NULL);
    m_pWindow->Create(CArticleWindow::IDD, m_pParent);
    m_pWindow->MoveWindow(ref.nX, ref.nY, ref.nWidth, ref.nHeight, TRUE);
    m_pWindow->Init();
    m_pWindow->ShowWindow(SW_HIDE);
}

// BUG(LD-145): the title is formatted into a 1024-byte stack buffer without a length check.
void CArticleManager::FormatTitle(const CLIENT_NOTICE* pNotice, CString* pstrTitle)
{
    char szTitle[1024];
    sprintf(szTitle, "%d.%d %s", pNotice->Date.wMonth, pNotice->Date.wDay,
            pNotice->strSubject.c_str());
    *pstrTitle = szTitle;
}

// BUG(LD-144): m_byTabCount is never reset; the fifth notice in total (also over several calls)
// indexes past the four tabs and the vector check throws.
void CArticleManager::SetNotices(ClientNoticeVector* pNotices)
{
    CString strTitle;
    for (ClientNoticeVector::iterator it = pNotices->begin(); it != pNotices->end(); ++it)
    {
        FormatTitle(*it, &strTitle);
        SetTabText(m_byTabCount, strTitle.GetBuffer());
        ++m_byTabCount;
    }
}

void CArticleManager::Release()
{
    DestroyTabs();
    if (m_pWindow)
    {
        ::SendMessageA(m_pWindow->m_hWnd, WM_DESTROY, 0, 0);
        if (m_pWindow)
        {
            delete m_pWindow;
            m_pWindow = NULL;
        }
    }
    m_pParent = NULL;
    m_vecTabs.erase(m_vecTabs.begin(), m_vecTabs.end());
}
