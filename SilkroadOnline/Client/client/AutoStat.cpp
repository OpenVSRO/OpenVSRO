// Not in the original: see AutoStat.h.
#include "AutoStat.h"
#include "CGInterface.h"                        // g_pCGInterface
#include "CGFXMainFrame.h"                      // g_pMainFrame->m_szProgramDir
#include "CIFMainPopup.h"
#include "CIFPlayerInfo.h"
#include "CIFButton.h"
#include "CIFCheckBox.h"
#include "CICPlayer.h"                          // g_pLocalPlayer
#include <stdio.h>                              // swprintf_s

namespace AutoStat
{
namespace
{
    const int   PLAYER_INFO_WINDOW  = 75;   // CGInterface::SendStatIncrease's window id

    // The stat buttons by the ids of CIFPlayerInfo's message map, the original's: control 14 raises STR
    // (OnIncreaseStr, 0x7050), control 15 INT. (CIFPlayerInfo.h names them the other way round:
    // m_pStrengthButton is control 15, the INT row's button.)
    const int   PLAYER_INFO_STR_BUTTON = 14;
    const int   PLAYER_INFO_INT_BUTTON = 15;

    // --- pacing ---
    const DWORD ANSWER_TIMEOUT_MS   = 3000;     // a request without an answer is given up after this
    const DWORD PAUSE_AFTER_OK_MS   = 400;      // the character data follows the answer
    const DWORD PAUSE_AFTER_ERROR_MS = 10000;

    // --- the check boxes ---
    const int   CHECK_SIZE          = 16;       // the check mark's own size (CIFCheckBox sizes it to its texture)
    const int   CHECK_GAP           = 3;        // between a box and the button
    // Control ids under the player page (not used by the original layouts).
    enum
    {
        CONTROL_AUTO_STR = 9205,
        CONTROL_AUTO_INT,
    };

    enum { STAT_NONE = 0, STAT_STR = 1, STAT_INT = 2 };   // SendStatIncrease's nStat

    int             s_nStat = STAT_NONE;
    LWString        s_strCharacter;             // whose setting is loaded
    bool            s_bLoaded = false;

    CIFPlayerInfo*  s_pInfoWnd      = NULL;
    CIFCheckBox*    s_pStrCheck     = NULL;
    CIFCheckBox*    s_pIntCheck     = NULL;

    bool            s_bWaiting      = false;    // a request is out
    DWORD           s_dwNextTick    = 0;        // no request before this tick

    // ------------------------------------------------------------------ settings file

    void SettingsPath(wchar_t* pszPath, size_t nSize)
    {
        swprintf_s(pszPath, nSize, L"%S\\Setting\\AutoGrowth.ini", g_pMainFrame->m_szProgramDir);
    }

    void LoadSettings(const LWString& strCharacter)
    {
        wchar_t szPath[MAX_PATH * 2];
        SettingsPath(szPath, sizeof(szPath) / sizeof(szPath[0]));
        s_nStat = (int)GetPrivateProfileIntW(strCharacter.c_str(), L"AutoStat", STAT_NONE, szPath);
        if ( s_nStat != STAT_STR && s_nStat != STAT_INT )
            s_nStat = STAT_NONE;
    }

    void SaveSettings()
    {
        if ( !s_bLoaded || s_strCharacter.empty() )
            return;
        wchar_t szPath[MAX_PATH * 2];
        SettingsPath(szPath, sizeof(szPath) / sizeof(szPath[0]));
        wchar_t szValue[16];
        swprintf_s(szValue, 16, L"%d", s_nStat);
        WritePrivateProfileStringW(s_strCharacter.c_str(), L"AutoStat", szValue, szPath);
    }

    // ------------------------------------------------------------------ controls

    CIFCheckBox* CreateCheck(CGWnd* pParent, int x, int y, int nId)
    {
        const RECT rc = { x, y, CHECK_SIZE, CHECK_SIZE };
        CIFCheckBox* pCheck = static_cast<CIFCheckBox*>(CGWnd::CreateWnd(pParent, &g_CIFCheckBoxRuntimeClass, &rc, nId, 0));
        if ( pCheck )
            pCheck->SetChecked(0);      // a new box starts ticked
        return pCheck;
    }

    // The stat box between the row's label and its button: Str [ ] [+] 56. When the label's text reaches
    // into that place, the label moves left (as far as the page allows).
    CIFCheckBox* CreateStatCheck(CIFPlayerInfo* pInfo, CGWnd* pButton, int nId)
    {
        RECT rcInfo;
        pInfo->GetRect(&rcInfo);                    // {x, y, cx, cy} on the screen
        RECT rcButton;
        pButton->GetRect(&rcButton);
        const int xCheck = rcButton.left - CHECK_GAP - CHECK_SIZE;     // screen x
        const int yCheck = rcButton.top + (rcButton.bottom - CHECK_SIZE) / 2;

        for ( LList<CGWndBase*>::Type::iterator it = pInfo->m_children.begin(); it != pInfo->m_children.end(); ++it )
        {
            CIFWnd* pChild = static_cast<CIFWnd*>(static_cast<CGWnd*>(*it));
            if ( !pChild || pChild == static_cast<CGWnd*>(pButton) )
                continue;
            RECT rc;
            pChild->GetRect(&rc);
            const int nCenterY = rc.top + rc.bottom / 2;
            if ( rc.left >= rcButton.left || nCenterY < rcButton.top || nCenterY > rcButton.top + rcButton.bottom )
                continue;
            // A control of text left of the button on its row: the label. The whole control must end
            // before the box (its text may be centred or right-aligned in it).
            if ( pChild->FontTexture().GetTextWidth() <= 0 || rc.left + rc.right > rcButton.left + 2 )
                continue;
            int nOverlap = rc.left + rc.right - (xCheck - 2);
            const int nRoom = rc.left - rcInfo.left - 2;
            if ( nOverlap > nRoom )
                nOverlap = nRoom;
            if ( nOverlap > 0 )
                pChild->TranslateSubtree(-nOverlap, 0);
        }
        return CreateCheck(pInfo, xCheck - rcInfo.left, yCheck - rcInfo.top, nId);
    }

    // The stat boxes of the STR / INT rows of the player page.
    void EnsureStatControls(CIFPlayerInfo* pInfo)
    {
        if ( !pInfo || pInfo == s_pInfoWnd )
            return;
        CIFWnd* pStrButton = pInfo->m_resource.FindValueByKey(PLAYER_INFO_STR_BUTTON, true);
        CIFWnd* pIntButton = pInfo->m_resource.FindValueByKey(PLAYER_INFO_INT_BUTTON, true);
        if ( !pStrButton || !pIntButton )
            return;
        s_pStrCheck = CreateStatCheck(pInfo, pStrButton, CONTROL_AUTO_STR);
        s_pIntCheck = CreateStatCheck(pInfo, pIntButton, CONTROL_AUTO_INT);
        s_pInfoWnd = pInfo;
        if ( s_bLoaded )
        {
            if ( s_pStrCheck ) s_pStrCheck->SetChecked(s_nStat == STAT_STR ? 1 : 0);
            if ( s_pIntCheck ) s_pIntCheck->SetChecked(s_nStat == STAT_INT ? 1 : 0);
        }
    }

    // A click on a box: the setting follows (one stat box at a time).
    void ReadControls()
    {
        if ( !s_pStrCheck || !s_pIntCheck )
            return;
        const bool bStr = s_pStrCheck->IsChecked() != 0;
        const bool bInt = s_pIntCheck->IsChecked() != 0;
        int nStat;
        if ( bStr && bInt )
            nStat = s_nStat == STAT_STR ? STAT_INT : STAT_STR;   // the one just ticked wins
        else if ( bStr )
            nStat = STAT_STR;
        else if ( bInt )
            nStat = STAT_INT;
        else
            nStat = STAT_NONE;
        const bool bChanged = nStat != s_nStat;
        s_nStat = nStat;
        if ( (s_pStrCheck->IsChecked() != 0) != (nStat == STAT_STR) )
            s_pStrCheck->SetChecked(nStat == STAT_STR ? 1 : 0);
        if ( (s_pIntCheck->IsChecked() != 0) != (nStat == STAT_INT) )
            s_pIntCheck->SetChecked(nStat == STAT_INT ? 1 : 0);
        if ( bChanged )
            SaveSettings();
    }

    // The saved setting of the character in the world, once per character.
    void LoadForCharacter()
    {
        const LWString strName(g_pLocalPlayer->GetCharName());
        if ( strName.empty() || (s_bLoaded && strName == s_strCharacter) )
            return;
        s_strCharacter = strName;
        LoadSettings(s_strCharacter);
        s_bLoaded = true;
        if ( s_pStrCheck ) s_pStrCheck->SetChecked(s_nStat == STAT_STR ? 1 : 0);
        if ( s_pIntCheck ) s_pIntCheck->SetChecked(s_nStat == STAT_INT ? 1 : 0);
    }

    // ------------------------------------------------------------------ the requests

    void RunNextRequest()
    {
        const DWORD dwNow = GetTickCount();
        if ( (int)(dwNow - s_dwNextTick) < 0 )
            return;
        s_bWaiting = false;     // an unanswered request has timed out
        if ( s_nStat == STAT_NONE || !g_pLocalPlayer->m_wStatPoints )
            return;
        g_pCGInterface->SendStatIncrease(PLAYER_INFO_WINDOW, s_nStat, 0, 0);
        s_bWaiting = true;
        s_dwNextTick = dwNow + ANSWER_TIMEOUT_MS;
    }
}

void Update()
{
    if ( !g_pLocalPlayer || !g_pCGInterface )
        return;
    CIFMainPopup* pPopup = g_pCGInterface->GetMainPopup();
    if ( !pPopup )
        return;
    EnsureStatControls(static_cast<CIFPlayerInfo*>(pPopup->GetPlayerInfoWnd()));
    LoadForCharacter();
    ReadControls();
    RunNextRequest();
}

void Reset()
{
    s_pInfoWnd = NULL;
    s_pStrCheck = s_pIntCheck = NULL;
    s_bLoaded = false;
    s_strCharacter.clear();
    s_bWaiting = false;
    s_dwNextTick = 0;
}

void OnAnswer(bool bSuccess)
{
    if ( !s_bWaiting )
        return;         // the player's own click, not ours
    s_bWaiting = false;
    s_dwNextTick = GetTickCount() + (bSuccess ? PAUSE_AFTER_OK_MS : PAUSE_AFTER_ERROR_MS);
}
}
