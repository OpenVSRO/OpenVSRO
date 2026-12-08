#include "Launcher/StdAfx.h"

#include "DlgSelectHomePage.h"

#include <shellapi.h>

#include "Launcher/LauncherConfig.h"
#include "Launcher/TextStringManager.h"

namespace
{
    // URLs of launcher\reflinkurl.txt.
    enum
    {
        LINK_CHANNEL_1  = 1,
        LINK_CHANNEL_2  = 7,
    };
}

IMPLEMENT_DYNAMIC(CDlgSelectHomePage, CDialog)

CDlgSelectHomePage::CDlgSelectHomePage(CWnd* pParent)
    : CDialog(CDlgSelectHomePage::IDD, pParent)
{
}

void CDlgSelectHomePage::DoDataExchange(CDataExchange* pDX)
{
    DDX_Control(pDX, IDC_HOMEPAGE_CHANNEL_1, m_btnChannel1);
    DDX_Control(pDX, IDC_HOMEPAGE_CHANNEL_2, m_btnChannel2);
}

BEGIN_MESSAGE_MAP(CDlgSelectHomePage, CDialog)
    ON_BN_CLICKED(IDC_HOMEPAGE_CHANNEL_1, &CDlgSelectHomePage::OnBnClickedChannel1)
    ON_BN_CLICKED(IDC_HOMEPAGE_CHANNEL_2, &CDlgSelectHomePage::OnBnClickedChannel2)
    ON_WM_DESTROY()
END_MESSAGE_MAP()

BOOL CDlgSelectHomePage::OnInitDialog()
{
    CDialog::OnInitDialog();
    m_btnChannel1.SetWindowText(g_TextStringManager.GetText("UILM_STT_CHANNEL_01").c_str());
    m_btnChannel2.SetWindowText(g_TextStringManager.GetText("UILM_STT_CHANNEL_02").c_str());
    return TRUE;
}

// BUG(LD-102): the URL is used as the format string of wsprintfA, into a 256-byte buffer.
void CDlgSelectHomePage::OpenLink(int nLink)
{
    char szFile[MAX_PATH];
    char szParameters[256];
    wsprintfA(szFile, "IEXPLORE.EXE");
    LString strUrl = GetRefLinkUrl(nLink);
    if (strUrl.size() == 0)
        return;
    wsprintfA(szParameters, strUrl.c_str());
    if ((int)(INT_PTR)ShellExecuteA(NULL, "open", szFile, szParameters, NULL, SW_SHOWNORMAL) < 32)
        ::MessageBoxA(NULL, "Explorer Execute ERROR", "Silkroad Online", 0);
}

void CDlgSelectHomePage::OnBnClickedChannel1()
{
    OpenLink(LINK_CHANNEL_1);
    EndDialog(0);
}

void CDlgSelectHomePage::OnBnClickedChannel2()
{
    OpenLink(LINK_CHANNEL_2);
    EndDialog(0);
}

void CDlgSelectHomePage::OnDestroy()
{
    CDialog::OnDestroy();
}
