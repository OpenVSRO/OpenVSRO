// Not in the original: see AutoSkill.h.
#include "AutoSkill.h"
#include "CGInterface.h"                        // g_pCGInterface
#include "CGFXMainFrame.h"                      // g_pMainFrame->m_szProgramDir
#include "CIFMainPopup.h"
#include "CIFSkill.h"
#include "CIFSkillBoard.h"
#include "CIFCheckBox.h"
#include "CIFStatic.h"
#include "CICPlayer.h"                          // g_pLocalPlayer
#include "CInterfaceNetSender.h"                // g_InterfaceNetSender
#include "CGlobalDataManager.h"                 // g_GlobalDataManager
#include "SMasterySlotTable.h"
#include "SPlayerSkillLists.h"
#include "SSkillListEntry.h"
#include "Data/CSkillData.h"
#include "Data/MasteryData.h"
#include "Data/LevelData.h"                     // SLevelRecord
#include "Data/SObjectDefinition.h"             // byCountry
#include <stdio.h>                              // swprintf_s
#include <stdlib.h>                             // wcstoul

namespace AutoSkill
{
namespace
{
    // --- rules of the skill window (CIFSkillBoard::RefreshMasteryControls, CIFSkill's MasteryLevelLimit,
    // CIFSkillSlot::UpdateUpgradeButton) ---
    const BYTE  MASTERY_LEVEL_CAP   = 120;
    const BYTE  COUNTRY_CHINESE     = 0;
    const BYTE  COUNTRY_EUROPEAN    = 1;
    const int   EUROPEAN_LIMIT_MAX  = 240;
    const int   CHINESE_LIMIT       = 330;

    // --- pacing ---
    const DWORD ANSWER_TIMEOUT_MS   = 3000;     // a request without an answer is given up after this
    const DWORD PAUSE_AFTER_OK_MS   = 400;      // the character data follows the answer
    const DWORD PAUSE_AFTER_ERROR_MS = 10000;

    // --- the check boxes ---
    const int   CHECK_SIZE          = 16;       // the check mark's own size (CIFCheckBox sizes it to its texture)
    const int   CHECK_GAP           = 3;        // between a box and its label
    const int   PAIR_GAP            = 10;       // between "Auto Mastery" and the next box
    const DWORD LABEL_COLOR         = 0xFFFFFFFF;
    // Control ids under the skill board (not used by the original layouts).
    enum
    {
        CONTROL_AUTO_MASTERY = 9201,
        CONTROL_AUTO_MASTERY_LABEL,
        CONTROL_AUTO_SKILL,
        CONTROL_AUTO_SKILL_LABEL,
    };

    typedef LSet<DWORD>::Type MasterySet;

    // Every mastery has its own Auto Mastery and Auto Skill switch; any number may be on.
    struct SSettings
    {
        MasterySet  setMastery;     // masteries raised automatically
        MasterySet  setSkill;       // masteries whose skills are learned automatically
    };

    SSettings       s_settings;
    const DWORD     NO_TAB = 0xFFFFFFFF;
    DWORD           s_dwShownMastery = NO_TAB;  // the tab the skill boxes show
    LWString        s_strCharacter;             // whose settings are loaded
    bool            s_bLoaded = false;

    CIFSkill*       s_pSkillWnd     = NULL;     // the window the skill boxes were made for
    CIFCheckBox*    s_pMasteryCheck = NULL;
    CIFCheckBox*    s_pSkillCheck   = NULL;
    CIFStatic*      s_pMasteryLabel = NULL;
    CIFStatic*      s_pSkillLabel   = NULL;
    CIFWnd*         s_pHiddenName   = NULL;     // the board's mastery name, hidden while the boxes show

    bool            s_bWaiting      = false;    // a request is out
    DWORD           s_dwNextTick    = 0;        // no request before this tick

    // ------------------------------------------------------------------ settings file

    void SettingsPath(wchar_t* pszPath, size_t nSize)
    {
        swprintf_s(pszPath, nSize, L"%S\\Setting\\AutoGrowth.ini", g_pMainFrame->m_szProgramDir);
    }

    // "257,258" <-> {257, 258}
    void ReadIdList(const wchar_t* pszSection, const wchar_t* pszKey, const wchar_t* pszPath, MasterySet* pSet)
    {
        pSet->clear();
        wchar_t szValue[1024];
        GetPrivateProfileStringW(pszSection, pszKey, L"", szValue, 1024, pszPath);
        const wchar_t* p = szValue;
        while ( *p )
        {
            wchar_t* pEnd = NULL;
            const unsigned long nId = wcstoul(p, &pEnd, 10);
            if ( pEnd == p )
            {
                ++p;
                continue;
            }
            if ( nId )
                pSet->insert((DWORD)nId);
            p = pEnd;
        }
    }

    void WriteIdList(const wchar_t* pszSection, const wchar_t* pszKey, const wchar_t* pszPath, const MasterySet& set)
    {
        LWString strValue;
        wchar_t szId[16];
        for ( MasterySet::const_iterator it = set.begin(); it != set.end(); ++it )
        {
            swprintf_s(szId, 16, strValue.empty() ? L"%u" : L",%u", *it);
            strValue += szId;
        }
        WritePrivateProfileStringW(pszSection, pszKey, strValue.c_str(), pszPath);
    }

    void LoadSettings(const LWString& strCharacter)
    {
        wchar_t szPath[MAX_PATH * 2];
        SettingsPath(szPath, sizeof(szPath) / sizeof(szPath[0]));
        const wchar_t* pszSection = strCharacter.c_str();
        ReadIdList(pszSection, L"AutoMasteryIds", szPath, &s_settings.setMastery);
        ReadIdList(pszSection, L"AutoSkillIds", szPath, &s_settings.setSkill);
    }

    void SaveSettings()
    {
        if ( !s_bLoaded || s_strCharacter.empty() )
            return;
        wchar_t szPath[MAX_PATH * 2];
        SettingsPath(szPath, sizeof(szPath) / sizeof(szPath[0]));
        const wchar_t* pszSection = s_strCharacter.c_str();
        WriteIdList(pszSection, L"AutoMasteryIds", szPath, s_settings.setMastery);
        WriteIdList(pszSection, L"AutoSkillIds", szPath, s_settings.setSkill);
    }

    // ------------------------------------------------------------------ controls

    // pControl's rect {x, y, cx, cy} relative to pParent.
    RECT RelativeRect(const CGWnd* pParent, const CGWnd* pControl)
    {
        RECT rcParent;
        pParent->GetRect(&rcParent);
        RECT rc;
        pControl->GetRect(&rc);
        rc.left -= rcParent.left;
        rc.top  -= rcParent.top;
        return rc;
    }

    CIFCheckBox* CreateCheck(CGWnd* pParent, int x, int y, int nId)
    {
        const RECT rc = { x, y, CHECK_SIZE, CHECK_SIZE };
        CIFCheckBox* pCheck = static_cast<CIFCheckBox*>(CGWnd::CreateWnd(pParent, &g_CIFCheckBoxRuntimeClass, &rc, nId, 0));
        if ( pCheck )
            pCheck->SetChecked(0);      // a new box starts ticked
        return pCheck;
    }

    // A label as wide as its text; *pnWidth gets that width.
    CIFStatic* CreateLabel(CGWnd* pParent, int x, int y, int cy, int nId, const wchar_t* pszText, int* pnWidth)
    {
        const RECT rc = { x, y, 200, cy };
        CIFStatic* pLabel = static_cast<CIFStatic*>(CGWnd::CreateWnd(pParent, &g_CIFStaticRuntimeClass, &rc, nId, 0));
        *pnWidth = 0;
        if ( pLabel )
        {
            pLabel->FontTexture().SetAllColorSlots(LABEL_COLOR);
            pLabel->SetLayoutValue1(0);
            pLabel->SetText(pszText);
            *pnWidth = pLabel->FontTexture().GetTextWidth() + 2;
            pLabel->SetExtentAlias(*pnWidth, cy);
        }
        return pLabel;
    }

    // The skill boxes on the main skill window's board, where the mastery name is:
    // [icon] [ ] Auto Mastery  [ ] Auto Skill  [LEVEL UP] [Lv n]
    void EnsureSkillControls(CIFSkill* pSkillWnd)
    {
        if ( !pSkillWnd || pSkillWnd == s_pSkillWnd )
            return;
        CIFSkillBoard* pBoard = pSkillWnd->m_pSkillBoard;
        if ( !pBoard || !pBoard->m_pNameText )
            return;
        const RECT rcName = RelativeRect(pBoard, pBoard->m_pNameText);
        const int y = rcName.top + (rcName.bottom - CHECK_SIZE) / 2;
        int x = rcName.left;
        int nWidth = 0;
        s_pMasteryCheck = CreateCheck(pBoard, x, y, CONTROL_AUTO_MASTERY);
        x += CHECK_SIZE + CHECK_GAP;
        s_pMasteryLabel = CreateLabel(pBoard, x, rcName.top, rcName.bottom, CONTROL_AUTO_MASTERY_LABEL,
                                      L"Auto Mastery", &nWidth);
        x += nWidth + PAIR_GAP;
        s_pSkillCheck = CreateCheck(pBoard, x, y, CONTROL_AUTO_SKILL);
        x += CHECK_SIZE + CHECK_GAP;
        s_pSkillLabel = CreateLabel(pBoard, x, rcName.top, rcName.bottom, CONTROL_AUTO_SKILL_LABEL,
                                    L"Auto Skill", &nWidth);
        s_pHiddenName = pBoard->m_pNameText;
        s_pSkillWnd = pSkillWnd;
        s_dwShownMastery = NO_TAB;      // the boxes take the shown tab's state (ReadControls)
    }

    // The skill boxes show only on the main skill window (the same window also serves the withdrawal).
    void UpdateSkillControlsVisibility()
    {
        if ( !s_pSkillWnd )
            return;
        const unsigned char bShow = s_pSkillWnd->m_byWindowType == CIFSkill::SKILLWND_TYPE_MAIN ? 1 : 0;
        if ( s_pMasteryCheck ) s_pMasteryCheck->SetVisible(bShow);
        if ( s_pMasteryLabel ) s_pMasteryLabel->SetVisible(bShow);
        if ( s_pSkillCheck )   s_pSkillCheck->SetVisible(bShow);
        if ( s_pSkillLabel )   s_pSkillLabel->SetVisible(bShow);
        if ( s_pHiddenName )   s_pHiddenName->SetVisible(bShow ? 0 : 1);
    }

    // The skill boxes show the shown tab's switches.
    void SyncSkillChecks()
    {
        if ( s_pMasteryCheck )
            s_pMasteryCheck->SetChecked(s_settings.setMastery.count(s_dwShownMastery) ? 1 : 0);
        if ( s_pSkillCheck )
            s_pSkillCheck->SetChecked(s_settings.setSkill.count(s_dwShownMastery) ? 1 : 0);
    }

    // A click on a skill box (the shown tab did not change): that tab's switch follows the box; the
    // other tabs keep theirs.
    bool ReadSkillCheck(CIFCheckBox* pCheck, MasterySet& set)
    {
        if ( !pCheck )
            return false;
        const bool bOn = set.count(s_dwShownMastery) != 0;
        const bool bChecked = pCheck->IsChecked() != 0;
        if ( bChecked == bOn )
            return false;
        if ( bChecked )
            set.insert(s_dwShownMastery);
        else
            set.erase(s_dwShownMastery);
        return true;
    }

    // A click on a box: the settings follow.
    void ReadControls()
    {
        if ( !s_pSkillWnd )
            return;
        bool bChanged = false;
        const DWORD dwShown = s_pSkillWnd->m_dwSelectedMastery;
        if ( dwShown != s_dwShownMastery )
        {
            // Another tab: the boxes show that tab's switches.
            s_dwShownMastery = dwShown;
            SyncSkillChecks();
        }
        else if ( dwShown )
        {
            bChanged |= ReadSkillCheck(s_pMasteryCheck, s_settings.setMastery);
            bChanged |= ReadSkillCheck(s_pSkillCheck, s_settings.setSkill);
        }
        if ( bChanged )
            SaveSettings();
    }

    // The saved settings of the character in the world, once per character.
    void LoadForCharacter()
    {
        const LWString strName(g_pLocalPlayer->GetCharName());
        if ( strName.empty() || (s_bLoaded && strName == s_strCharacter) )
            return;
        s_strCharacter = strName;
        LoadSettings(s_strCharacter);
        s_bLoaded = true;
        s_dwShownMastery = NO_TAB;      // the skill boxes take the shown tab's switches (ReadControls)
    }

    // ------------------------------------------------------------------ the requests

    int MasteryLevelLimit()
    {
        const BYTE byCountry = g_pLocalPlayer->GetEffectiveReferenceData()->byCountry;
        if ( byCountry == COUNTRY_EUROPEAN )
        {
            const int nLimit = g_pLocalPlayer->m_byLevel * 2;
            return nLimit >= EUROPEAN_LIMIT_MAX ? EUROPEAN_LIMIT_MAX : nLimit;
        }
        if ( byCountry == COUNTRY_CHINESE )
            return CHINESE_LIMIT;
        return 0;
    }

    // Of the masteries switched on, the lowest that can take a level now.
    bool TryRaiseMastery(SPlayerSkillLists& lists)
    {
        if ( s_settings.setMastery.empty() || lists.GetTotalMasteryLevel() >= MasteryLevelLimit() )
            return false;
        DWORD dwBest = 0;
        BYTE  byBestLevel = 0;
        for ( MasterySet::iterator it = s_settings.setMastery.begin(); it != s_settings.setMastery.end(); ++it )
        {
            SSkillListEntry* pMastery = lists.FindMastery(*it);
            if ( !pMastery )
                continue;
            const BYTE byLevel = pMastery->byLevel;
            if ( byLevel >= g_pLocalPlayer->m_byLevel || byLevel >= MASTERY_LEVEL_CAP )
                continue;
            DWORD dwCost = 0;
            if ( byLevel )
            {
                const SLevelRecord* pLevel = g_GlobalDataManager.GetLevelData(byLevel);
                if ( !pLevel )
                    continue;
                dwCost = (DWORD)pLevel->nExp_M;
            }
            if ( g_pLocalPlayer->m_dwSkillPoints < dwCost )
                continue;
            if ( !dwBest || byLevel < byBestLevel )
            {
                dwBest = *it;
                byBestLevel = byLevel;
            }
        }
        if ( !dwBest )
            return false;
        g_InterfaceNetSender.SendMasteryLevelUp(dwBest, 1);
        return true;
    }

    // The next level of a skill line of dwMasteryId, when the character may learn it now.
    bool CanLearn(SPlayerSkillLists& lists, CSkillData* pSkill, DWORD dwMasteryId)
    {
        SSkillRecord* pRecord = pSkill->GetRecord();
        if ( !pRecord->dwReqLearnSP || pRecord->adwReqCommonMastery[0] != dwMasteryId )
            return false;
        for ( int i = 0; i < 2; ++i )
        {
            if ( !pRecord->adwReqCommonMastery[i] )
                continue;
            SSkillListEntry* pMastery = lists.FindMastery(pRecord->adwReqCommonMastery[i]);
            if ( !pMastery || pMastery->byLevel < pRecord->abyReqCommonMasteryLevel[i] )
                return false;
        }
        CSkillData::LevelList* pPrevious = pSkill->GetPreviousLevels();
        for ( CSkillData::LevelList::iterator it = pPrevious->begin(); it != pPrevious->end(); ++it )
        {
            if ( !lists.IsSkillOrHigherKnown((*it)->GetRecord()->dwID) )
                return false;
        }
        if ( g_pLocalPlayer->m_wStrength < pRecord->nReqCommonStr || g_pLocalPlayer->m_wIntellect < pRecord->nReqCommonInt )
            return false;
        return g_pLocalPlayer->m_dwSkillPoints >= pRecord->dwReqLearnSP;
    }

    // Of the skills of the masteries switched on, the cheapest that can be learned now.
    bool TryLearnSkill(SPlayerSkillLists& lists)
    {
        CSkillData* pBest = NULL;
        for ( MasterySet::iterator itMastery = s_settings.setSkill.begin(); itMastery != s_settings.setSkill.end(); ++itMastery )
        {
            SMasterySlotTable* pTable = g_GlobalDataManager.FindMasterySlotTable(*itMastery);
            if ( !pTable )
                continue;
            for ( LList<SMasterySkillSlot>::Type::iterator it = pTable->listSlots.begin(); it != pTable->listSlots.end(); ++it )
            {
                const DWORD dwLearned = lists.FindSkillByGroup(it->dwGroupID);
                BYTE byNextLevel = 1;
                if ( dwLearned )
                {
                    const SSkillRecord* pLearned = g_GlobalDataManager.GetSkillData(dwLearned);
                    if ( !pLearned )
                        continue;
                    byNextLevel = (BYTE)(pLearned->byBasicLevel + 1);
                }
                CSkillData* pNext = g_GlobalDataManager.FindSkillInGroupByLevel(it->dwGroupID, byNextLevel);
                if ( !pNext || !CanLearn(lists, pNext, *itMastery) )
                    continue;
                if ( !pBest || pNext->GetRecord()->dwReqLearnSP < pBest->GetRecord()->dwReqLearnSP )
                    pBest = pNext;
            }
        }
        if ( !pBest )
            return false;
        g_InterfaceNetSender.SendSkillLearn(pBest->GetRecord()->dwID);
        return true;
    }

    void RunNextRequest()
    {
        const DWORD dwNow = GetTickCount();
        if ( (int)(dwNow - s_dwNextTick) < 0 )
            return;
        s_bWaiting = false;     // an unanswered request has timed out

        CIFSkill* pSkillWnd = g_pCGInterface->GetMainPopup()->GetSkillWnd();
        if ( !pSkillWnd )
            return;
        bool bSent = TryRaiseMastery(pSkillWnd->m_skillLists);
        if ( !bSent )
            bSent = TryLearnSkill(pSkillWnd->m_skillLists);
        if ( bSent )
        {
            s_bWaiting = true;
            s_dwNextTick = dwNow + ANSWER_TIMEOUT_MS;
        }
    }
}

void Update()
{
    if ( !g_pLocalPlayer || !g_pCGInterface )
        return;
    CIFMainPopup* pPopup = g_pCGInterface->GetMainPopup();
    if ( !pPopup )
        return;
    EnsureSkillControls(pPopup->GetSkillWnd());
    LoadForCharacter();
    UpdateSkillControlsVisibility();
    ReadControls();
    RunNextRequest();
}

void Reset()
{
    s_pSkillWnd = NULL;
    s_pMasteryCheck = s_pSkillCheck = NULL;
    s_pMasteryLabel = s_pSkillLabel = NULL;
    s_pHiddenName = NULL;
    s_bLoaded = false;
    s_dwShownMastery = NO_TAB;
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
