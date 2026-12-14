#include "QuestWindow.h"

#include <commctrl.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "BSNet/Msg.h"
#include "Common/Framework/MassiveMsg.h"
#include "ServerFramework/GdiUtil.h"
#include "Tools/ServiceManager/Framework/SMLog.h"
#include "Tools/ServiceManager/Plugins/Common/PluginUtil.h"
#include "RefDataMgr.h"
#include "UserDataUtil.h"

using namespace ServerFramework;

// Controls of the dialog 105.
enum
{
    QW_QUERY            = 1001,
    QW_CHAR_NAME_INPUT  = 1044,
    QW_SHARD            = 1045,
    QW_QUEST_LIST       = 1075,
};

// 0x10018080
CQuestWindow::CQuestWindow()
{
}

// 0x10018110
CQuestWindow::~CQuestWindow()
{
}

// 0x100181A0
bool CQuestWindow::Create(HINSTANCE hInstance, CWindowBase* pParent)
{
    if (!CWin32Dialog::Create(hInstance, 105, pParent))
        return false;

    InsertMsgHandler(WM_SIZE, &CQuestWindow::OnSize);
    InsertCommandHandler(QW_QUERY, &CQuestWindow::OnQuery);
    m_hShard = GetItem(QW_SHARD);
    m_hList = GetItem(QW_QUEST_LIST);
    AddAnchor(m_hList, 0x4F);

    CertShardList* pShards = g_pSMArch->GetShardList();
    for (CertShardList::iterator it = pShards->begin(); it != pShards->end(); ++it)
    {
        ComboBox_AddStringFmtWithData(m_hShard, (*it)->wID, "%s", (*it)->szName);
    }
    ComboBox_SetCurSel(m_hShard, 0);

    ListView_InsertColumnA_2(m_hList, 0, "Count", 80, 0);
    ListView_InsertColumnA_2(m_hList, 1, "Quest Name", 200, 0);
    ListView_InsertColumnA_2(m_hList, 2, "Status", 100, 0);
    ListView_InsertColumnA_2(m_hList, 3, "Achivement Count", 50, 0);
    ListView_InsertColumnA_2(m_hList, 4, "Start Time", 200, 0);
    ListView_InsertColumnA_2(m_hList, 5, "End Time", 200, 0);
    return true;
}

// 0x10018320
LRESULT CQuestWindow::OnSize(WPARAM wParam, LPARAM lParam)
{
    LayoutAnchors();
    return 0;
}

// 0x10018330: WORD count, then per quest DWORD quest ID, BYTE status, WORD achievement count,
// string start time, string end time. Quest 1 is not listed; the first column is the position
// in the answer.
void CQuestWindow::ReadQuestList(CMassiveMsg* pMassive)
{
    EnableQuery();
    SendMessageA(m_hList, LVM_DELETEALLITEMS, 0, 0);
    WORD wCount = 0;
    UserDataReadBytes(*pMassive, &wCount, 2);
    std::string strStartTime;
    std::string strEndTime;
    char szIndex[16] = { 0 };
    for (int i = 0; (WORD)i < wCount; ++i)
    {
        DWORD dwQuestID;
        BYTE byStatus;
        WORD wAchievementCount;
        UserDataReadBytes(*pMassive, &dwQuestID, 4);
        UserDataReadBytes(*pMassive, &byStatus, 1);
        UserDataReadBytes(*pMassive, &wAchievementCount, 2);
        UserDataReadText(*pMassive, strStartTime);
        UserDataReadText(*pMassive, strEndTime);
        if (dwQuestID == 1)
            continue;

        CRefDataMgr* pMgr = GetRefDataMgr();
        if (!pMgr)
            continue;
        CRefDataMap<RefQuest>::iterator it = pMgr->m_mapQuest.find(dwQuestID);
        RefQuest* pQuest = (it == pMgr->m_mapQuest.end()) ? NULL : it->second;
        std::string strName;
        char szUnknown[128] = { 0 };
        if (!pQuest)
        {
            sprintf_s(szUnknown, 0x80, "Unknown Quest (ID : %d)", dwQuestID);
            strName = szUnknown;
            SMLog(SM_LOG_WARNING, "There are no Quest Data ( ID : %d )", dwQuestID);
        }
        else
        {
            strName = pMgr->GetText(pQuest->m_strNameString.c_str());
            if (strName.size() == 0)
            {
                char szName[128] = { 0 };
                sprintf_s(szName, 0x80, "Unknown Quest (ID : %d)", dwQuestID);
                strName = szName;
                // The quest ID is passed although the text has no field for it.
                SMLog(SM_LOG_WARNING, "Please patch the file.(TextQuest.txt)", dwQuestID);
            }
        }

        _itoa_s((WORD)i, szIndex, 0x10, 10);
        int nItem = (int)ListView_AppendItemText(m_hList, szIndex, 0);
        ListView_SetItemTextF(m_hList, nItem, 1, "%s", strName.c_str());
        ListView_SetItemTextF(m_hList, nItem, 2, "%s",
                              GetStatusText(byStatus, wAchievementCount));
        ListView_SetItemTextF(m_hList, nItem, 3, "%d", wAchievementCount);
        ListView_SetItemTextF(m_hList, nItem, 4, "%s", strStartTime.c_str());
        ListView_SetItemTextF(m_hList, nItem, 5, "%s", strEndTime.c_str());
    }
}

// 0x100187C0
const char* CQuestWindow::GetStatusText(BYTE byStatus, WORD wAchievementCount)
{
    m_strStatus.erase();
    switch (byStatus)
    {
    case 1:
        m_strStatus = "Quest Initialized";
        break;
    case 2:
        m_strStatus = "Quest Completed, but not Supplied";
        break;
    case 3:
    case 4:
        m_strStatus = "Quest Completed";
        break;
    case 5:
        m_strStatus = "Quest Unavailable";
        break;
    case 6:
        m_strStatus = "Quest Canceled";
        break;
    case 7:
        m_strStatus = "Quest Started by User";
        break;
    case 8:
        m_strStatus = "Quest Completed by User, but not Supplied";
        break;
    }
    char szCount[16];
    _itoa_s(wAchievementCount, szCount, 0x10, 10);
    if (byStatus == 4)
    {
        m_strStatus += " ";
        m_strStatus += szCount;
        m_strStatus += " Times";
    }
    return m_strStatus.c_str();
}

// 0x100188D0
void CQuestWindow::EnableQuery()
{
    EnableItem(QW_CHAR_NAME_INPUT, true);
    EnableItem(QW_QUERY, true);
    EnableItem(QW_SHARD, true);
}

// 0x10018910: request 0x4002 {BYTE 5, string name} to the manager of the selected shard (no
// length check); the list is emptied.
LRESULT CQuestWindow::OnQuery(WPARAM wParam, LPARAM lParam)
{
    WORD wShardID = (WORD)ComboBox_GetCurSelData(m_hShard);
    std::string strName = GetItemText(QW_CHAR_NAME_INPUT);
    if (strName.size() == 0 || wShardID == 0)
    {
        // The text says "guild name" (original text); the field is the character's name.
        SMLog(SM_LOG_WARNING, "please type guild name or select shard");
        return 0;
    }

    CERT_SHARD* pShard = g_pSMArch->FindShard(wShardID);
    CMsg* pMsg = g_pSMNet->AllocMsg(UD_RELAY);
    WORD wOpcode = UD_CHARACTER_REQUEST;
    BYTE byKind = 5;
    *pMsg << pShard->wManagerID << wOpcode << byKind << strName.c_str();
    g_pSMNet->SendMsg(pMsg);
    SendMessageA(m_hList, LVM_DELETEALLITEMS, 0, 0);
    EnableItem(QW_CHAR_NAME_INPUT, false);
    EnableItem(QW_QUERY, false);
    EnableItem(QW_SHARD, false);
    return 0;
}
