#include "Launcher/StdAfx.h"

#include "ToolBarManager.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "Launcher/LauncherConfig.h"
#include "Launcher/TextStringManager.h"
#include "ToolBarButton.h"

namespace
{
    // Element of launcher\refresources.txt: rectangle of the first button (its height is the
    // step to the next one).
    enum { REF_TOOLBAR = 12 };

    // Links of launcher\reflinkurl.txt.
    enum
    {
        LINK_START_PAGE = 1,
        LINK_HOMEPAGE   = 8,
    };

    // 0x496ad0: the buttons the tool bar creates.
    const BYTE TOOLBAR_BUTTONS[] = { CToolBarManager::BUTTON_START_PAGE };
}

CToolBarManager g_ToolBarManager;

CToolBarManager::CToolBarManager()
{
    m_pParent = NULL;
}

CToolBarManager::~CToolBarManager()
{
    ReleaseButtons();
}

void CToolBarManager::Create(CWnd* pParent, const char* pszClientPath)
{
    m_pParent = pParent;
    m_strClientPath.assign(pszClientPath, strlen(pszClientPath));
    m_vecButtons.erase(m_vecButtons.begin(), m_vecButtons.end());

    REF_RECT ref = GetRefRect(REF_TOOLBAR);
    CRect rc(ref.nX, ref.nY, ref.nX + ref.nWidth, ref.nY + ref.nHeight);
    for (int i = 0; i < (int)_countof(TOOLBAR_BUTTONS); ++i)
    {
        CToolBarButton* pButton = new CToolBarButton(TOOLBAR_BUTTONS[i]);
        pButton->Create(NULL, WS_CHILD | WS_VISIBLE | BS_BITMAP | BS_OWNERDRAW, rc, m_pParent, 0);
        m_vecButtons.push_back(pButton);
        rc.top += ref.nHeight;
        rc.bottom += ref.nHeight;
    }
}

void CToolBarManager::ReleaseButtons()
{
    for (ToolBarButtonVector::iterator it = m_vecButtons.begin(); it != m_vecButtons.end(); ++it)
    {
        CToolBarButton* pButton = *it;
        ::SendMessageA(pButton->m_hWnd, WM_CLOSE, 0, 0);
        delete pButton;
    }
    m_vecButtons.erase(m_vecButtons.begin(), m_vecButtons.end());
    m_pParent = NULL;
}

CWnd* CToolBarManager::GetButton(DWORD dwIndex)
{
    if (dwIndex >= m_vecButtons.size())
        return NULL;
    return m_vecButtons.at(dwIndex);
}

BOOL CToolBarManager::OnButtonClicked(BYTE byIndex)
{
    if (byIndex == BUTTON_START_PAGE)
    {
        LString strUrl = GetRefLinkUrl(LINK_START_PAGE);
        if (strUrl.size() != 0)
        {
            // BUG(LD-085): the URL is used as the format string of sprintf.
            char szUrl[MAX_PATH];
            sprintf(szUrl, strUrl.c_str());
            SetStartPage(CString(szUrl));
            LString strMessage = g_TextStringManager.ConvertText(
                g_TextStringManager.GetText("UILM_MSG_SILKROAD_STARTING_HOME").c_str());
            MessageBoxA(m_pParent ? m_pParent->m_hWnd : NULL, strMessage.c_str(),
                        "Silkroad Online", 0);
        }
        return TRUE;
    }
    if (byIndex == BUTTON_HOMEPAGE)
    {
        char szFile[MAX_PATH];
        char szParameters[MAX_PATH];
        wsprintfA(szFile, "IEXPLORE.EXE");
        LString strUrl = GetRefLinkUrl(LINK_HOMEPAGE);
        if (strUrl.size() == 0)
            return FALSE;
        // BUG(LD-085): the URL is used as the format string of wsprintfA.
        wsprintfA(szParameters, strUrl.c_str());
        if ((int)(INT_PTR)ShellExecuteA(NULL, "open", szFile, szParameters, NULL, SW_SHOWNORMAL)
            < 32)
        {
            ::MessageBoxA(NULL, "Explorer Execute ERROR", "Silkroad Online", 0);
        }
        return TRUE;
    }
    return FALSE;
}

void CToolBarManager::SetStartPage(CString strUrl)
{
    HKEY hKey;
    if (RegOpenKeyExA(HKEY_CURRENT_USER, "Software\\Microsoft\\Internet Explorer\\Main", 0,
                      KEY_WRITE, &hKey) == ERROR_SUCCESS)
    {
        RegSetValueExA(hKey, "Start Page", 0, REG_SZ, (const BYTE*)(LPCSTR)strUrl,
                       strUrl.GetLength() + 1);
        RegCloseKey(hKey);
    }
}
