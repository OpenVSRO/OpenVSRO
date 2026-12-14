#include "SkillWindow.h"

#include <stdio.h>
#include <stdlib.h>
#include <string>

#include <commctrl.h>

#include "BSNet/Msg.h"
#include "Common/Framework/MassiveMsg.h"
#include "ServerFramework/GdiUtil.h"
#include "Tools/ServiceManager/Framework/SMLog.h"
#include "Tools/ServiceManager/Plugins/Common/PluginUtil.h"
#include "RefDataMgr.h"
#include "UserDataUtil.h"

using namespace ServerFramework;

// Controls of the dialog 106.
enum
{
    SW_QUERY            = 1001,
    SW_CHAR_NAME_INPUT  = 1044,
    SW_SHARD            = 1045,
    SW_MASTERY_LIST     = 1055,
    SW_SKILL_LIST       = 1056,
};

// lParamSort of LVM_SORTITEMSEX (the list and the column).
struct SW_SORT_PARAM
{
    HWND    hList;
    int     nSubItem;
};

// 0x10019F60
CSkillWindow::CSkillWindow()
{
}

// 0x10019FE0
CSkillWindow::~CSkillWindow()
{
}

// 0x1001A030
bool CSkillWindow::Create(HINSTANCE hInstance, CWindowBase* pParent)
{
    if (!CWin32Dialog::Create(hInstance, 106, pParent))
        return false;

    m_hShard = GetItem(SW_SHARD);
    m_hMasteryList = GetItem(SW_MASTERY_LIST);
    m_hSkillList = GetItem(SW_SKILL_LIST);
    AddAnchor(m_hMasteryList, 0x8F);
    AddAnchor(m_hSkillList, 0x4F);
    SendMessageA(m_hSkillList, LVM_SETEXTENDEDLISTVIEWSTYLE, 0,
                 LVS_EX_GRIDLINES | LVS_EX_FULLROWSELECT);
    SendMessageA(m_hMasteryList, LVM_SETEXTENDEDLISTVIEWSTYLE, 0,
                 LVS_EX_GRIDLINES | LVS_EX_FULLROWSELECT);
    InsertMsgHandler(WM_SIZE, &CSkillWindow::OnSize);
    InsertCommandHandler(SW_QUERY, &CSkillWindow::OnQuery);

    CertShardList* pShards = g_pSMArch->GetShardList();
    for (CertShardList::iterator it = pShards->begin(); it != pShards->end(); ++it)
    {
        ComboBox_AddStringFmtWithData(m_hShard, (*it)->wID, "%s", (*it)->szName);
    }
    ListView_InsertColumnA_2(m_hMasteryList, 0, "Description", 300, 0);
    ListView_InsertColumnA_2(m_hSkillList, 0, "Mastery", 80, 0);
    ListView_InsertColumnA_2(m_hSkillList, 1, "Description", 400, 0);
    ComboBox_SetCurSel(m_hShard, 0);
    return true;
}

// 0x1001A1C0
LRESULT CSkillWindow::OnSize(WPARAM wParam, LPARAM lParam)
{
    LayoutAnchors();
    return 0;
}

// 0x1001A1D0: request 0x4002 {BYTE 6, string name} to the manager of the selected shard.
LRESULT CSkillWindow::OnQuery(WPARAM wParam, LPARAM lParam)
{
    WORD wShardID = (WORD)ComboBox_GetCurSelData(m_hShard);
    std::string strName = GetItemText(SW_CHAR_NAME_INPUT);
    if (strName.size() == 0 || wShardID == 0)
    {
        SMLog(SM_LOG_WARNING, "please type char name or select shard");
        return 0;
    }
    if (strName.size() > 0x20)
    {
        SMLog(SM_LOG_WARNING, "character name is under %d bytes", 0x20);
        return 0;
    }

    CERT_SHARD* pShard = g_pSMArch->FindShard(wShardID);
    CMsg* pMsg = g_pSMNet->AllocMsg(UD_RELAY);
    WORD wOpcode = UD_CHARACTER_REQUEST;
    BYTE bySelector = 6;
    *pMsg << pShard->wManagerID << wOpcode << bySelector << strName.c_str();
    g_pSMNet->SendMsg(pMsg);
    EnableItem(SW_CHAR_NAME_INPUT, false);
    EnableItem(SW_QUERY, false);
    return 0;
}

// 0x1001A380
int CALLBACK CSkillWindow::CompareItems(LPARAM lParam1, LPARAM lParam2, LPARAM lParamSort)
{
    SW_SORT_PARAM* pSort = (SW_SORT_PARAM*)lParamSort;
    long n1 = atol(ListView_GetItemTextString(pSort->hList, (int)lParam1,
                                              pSort->nSubItem).c_str());
    long n2 = atol(ListView_GetItemTextString(pSort->hList, (int)lParam2,
                                              pSort->nSubItem).c_str());
    if (n1 > n2)
        return 1;
    return (n1 >= n2) - 1;
}

// 0x1001A4C0: {WORD skill count, BYTE mastery count, skill count x (DWORD ID, BYTE level),
// mastery count x (DWORD ID, BYTE level)}. The skills go to the list 1056, sorted by ID, and the
// masteries to the list 1055.
void CSkillWindow::ReadSkillList(CMassiveMsg* pMassive)
{
    EnableQuery();
    SendMessageA(m_hMasteryList, LVM_DELETEALLITEMS, 0, 0);
    SendMessageA(m_hSkillList, LVM_DELETEALLITEMS, 0, 0);

    char szText[1024] = { 0 };
    WORD wSkillCount;
    BYTE byMasteryCount;
    UserDataReadBytes(*pMassive, &wSkillCount, 2);
    UserDataReadBytes(*pMassive, &byMasteryCount, 1);

    std::string strName;
    std::string strCodeName;
    for (int i = 0; i < wSkillCount; ++i)
    {
        DWORD dwSkillID;
        BYTE byLevel;
        UserDataReadBytes(*pMassive, &dwSkillID, 4);
        UserDataReadBytes(*pMassive, &byLevel, 1);
        strName.erase();
        strCodeName.erase();

        CRefDataMgr* pMgr = GetRefDataMgr();
        if (!pMgr)
            continue;
        CRefDataMap<RefSkill>::iterator it = pMgr->m_mapSkill.find(dwSkillID);
        RefSkill* pSkill = (it == pMgr->m_mapSkill.end()) ? NULL : it->second;
        if (pSkill)
        {
            // The text code of the name; a skill named "xxx" has its code name instead.
            const std::string* pCode = &pSkill->m_strUI_SkillName;
            if (pSkill->m_strUI_SkillName == "xxx")
                pCode = &pSkill->m_strBasic_Name;
            strCodeName = *pCode;
            if (strCodeName.size() == 0)
            {
                SMLog(SM_LOG_FATAL, "^2Cannot find skill code name !!! (Skill ID : %d)",
                      dwSkillID);
            }
            else
            {
                strName = pMgr->GetText(strCodeName.c_str());
                if (strName.size() == 0)
                    SMLog(SM_LOG_FATAL, "^2Cannot find skill name !!! (Skill Code Name : %s)",
                          strCodeName.c_str());
            }
            sprintf_s(szText, 0x400, "Level[ %02d] : %s( %s )", byLevel, strName.c_str(),
                      strCodeName.c_str());
        }
        else
        {
            // The row's text is empty (the original keeps the text of the previous row).
            szText[0] = 0;
            SMLog(SM_LOG_FATAL, "^2Cannot find skill data !!! (Skill ID : %d)", dwSkillID);
        }
        int nItem = (int)ListView_AppendItemText(m_hSkillList, szText, 0);
        ListView_SetItemTextF(m_hSkillList, nItem, 0, "%d", dwSkillID);
        ListView_SetItemTextF(m_hSkillList, nItem, 1, "%s", szText);
    }

    for (int i = 0; i < byMasteryCount; ++i)
    {
        DWORD dwMasteryID = 0;
        BYTE byLevel = 0;
        UserDataReadBytes(*pMassive, &dwMasteryID, 4);
        UserDataReadBytes(*pMassive, &byLevel, 1);

        CRefDataMgr* pMgr = GetRefDataMgr();
        if (!pMgr)
            continue;
        CRefDataMap<RefSkillMastery>::iterator it = pMgr->m_mapSkillMastery.find(dwMasteryID);
        if (it != pMgr->m_mapSkillMastery.end() && it->second)
        {
            sprintf_s(szText, 0x400, "%03d : Level[ %02d] : %s", dwMasteryID, byLevel,
                      pMgr->GetText(it->second->m_strNameCode.c_str()));
        }
        else
        {
            // An unknown mastery gets an empty text (the original repeats the previous row's).
            szText[0] = 0;
        }
        int nItem = (int)ListView_AppendItemText(m_hMasteryList, szText, 0);
        ListView_SetItemTextF(m_hMasteryList, nItem, 0, "%s", szText);
    }

    SW_SORT_PARAM sort;
    sort.hList = m_hSkillList;
    sort.nSubItem = 0;
    SendMessageA(m_hSkillList, LVM_SORTITEMSEX, (WPARAM)&sort, (LPARAM)CompareItems);
}

// 0x1001A9D0
void CSkillWindow::EnableQuery()
{
    EnableItem(SW_CHAR_NAME_INPUT, true);
    EnableItem(SW_QUERY, true);
}
