#include "TrijobRankingWindow.h"

#include <commctrl.h>
#include <string>

#include "BSNet/Msg.h"
#include "Common/Framework/MassiveMsg.h"
#include "ServerFramework/GdiUtil.h"
#include "Tools/ServiceManager/Framework/SMLog.h"
#include "Tools/ServiceManager/Plugins/Common/PluginUtil.h"
#include "UserDataUtil.h"

using namespace ServerFramework;

// Controls of the dialog 111.
enum
{
    TR_QUERY        = 1001,
    TR_SHARD        = 1045,
    TR_JOB_TYPE     = 1046,
    TR_RANK_TYPE    = 1047,
    TR_COPY         = 1053,
    TR_CLEAR        = 1054,
    TR_LIST         = 1096,
};

// 0x1001C270: the name of a job type ("" for an unknown one); the character page has its own
// copy (0x1000F230).
static std::string TR_GetJobTypeName(BYTE byJobType)
{
    switch (byJobType)
    {
    case 0:
        return "None";
    case 1:
        return "Trader";
    case 2:
        return "Robber";
    case 3:
        return "Hunter";
    default:
        return "";
    }
}

// 0x1001BBB0
CTrijobRankingWindow::CTrijobRankingWindow()
{
}

// 0x1001BC30
CTrijobRankingWindow::~CTrijobRankingWindow()
{
}

// 0x1001BC80
bool CTrijobRankingWindow::Create(HINSTANCE hInstance, CWindowBase* pParent)
{
    if (!CWin32Dialog::Create(hInstance, 111, pParent))
        return false;

    InsertMsgHandler(WM_SIZE, &CTrijobRankingWindow::OnSize);
    InsertCommandHandler(TR_QUERY, &CTrijobRankingWindow::OnQuery);
    InsertCommandHandler(TR_CLEAR, &CTrijobRankingWindow::OnClear);
    InsertCommandHandler(TR_COPY, &CTrijobRankingWindow::OnCopy);
    m_hList = GetItem(TR_LIST);
    m_hShard = GetItem(TR_SHARD);
    m_hJobType = GetItem(TR_JOB_TYPE);
    m_hRankType = GetItem(TR_RANK_TYPE);
    AddAnchor(m_hList, 0xF);

    CertShardList* pShards = g_pSMArch->GetShardList();
    for (CertShardList::iterator it = pShards->begin(); it != pShards->end(); ++it)
    {
        ComboBox_AddStringFmtWithData(m_hShard, (*it)->wID, "%s", (*it)->szName);
    }
    ComboBox_SetCurSel(m_hShard, 0);

    ComboBox_AddStringFmtWithData(m_hJobType, 1, TR_GetJobTypeName(1).c_str());
    ComboBox_AddStringFmtWithData(m_hJobType, 2, TR_GetJobTypeName(2).c_str());
    ComboBox_AddStringFmtWithData(m_hJobType, 3, TR_GetJobTypeName(3).c_str());
    ComboBox_SetCurSel(m_hJobType, 0);

    ComboBox_AddStringFmtWithData(m_hRankType, 0, "Activity");
    ComboBox_AddStringFmtWithData(m_hRankType, 1, "Contribution");
    ComboBox_SetCurSel(m_hRankType, 0);

    ListView_InsertColumnA_2(m_hList, 0, "Rank", 100, 0);
    ListView_InsertColumnA_2(m_hList, 1, "NickName", 200, 0);
    ListView_InsertColumnA_2(m_hList, 2, "JobLvl", 100, 0);
    ListView_InsertColumnA_2(m_hList, 3, "Exp/Contribution", 150, 0);
    EnableControls(true);
    return true;
}

// 0x1001BFC0
LRESULT CTrijobRankingWindow::OnSize(WPARAM wParam, LPARAM lParam)
{
    LayoutAnchors();
    return 0;
}

// 0x1001BFD0
LRESULT CTrijobRankingWindow::OnClear(WPARAM wParam, LPARAM lParam)
{
    SendMessageA(m_hList, LVM_DELETEALLITEMS, 0, 0);
    EnableControls(true);
    return 0;
}

// 0x1001C000: request 0x400C {BYTE job type, BYTE ranking type} to the manager of the selected
// shard.
LRESULT CTrijobRankingWindow::OnQuery(WPARAM wParam, LPARAM lParam)
{
    CERT_SHARD* pShard = g_pSMArch->FindShard((WORD)ComboBox_GetCurSelData(m_hShard));
    if (!pShard)
        return 0;
    BYTE byJobType = (BYTE)ComboBox_GetCurSelData(m_hJobType);
    BYTE byRankType = (BYTE)ComboBox_GetCurSelData(m_hRankType);
    CMsg* pMsg = g_pSMNet->AllocMsg(UD_RELAY);
    WORD wOpcode = UD_RANKING_REQUEST;
    *pMsg << pShard->wManagerID << wOpcode << byJobType << byRankType;
    g_pSMNet->SendMsg(pMsg);
    EnableControls(false);
    return 0;
}

// 0x1001C0C0
void CTrijobRankingWindow::EnableQuery()
{
    EnableControls(true);
}

// 0x1001C0D0
void CTrijobRankingWindow::EnableControls(bool bEnable)
{
    EnableItem(TR_SHARD, bEnable);
    EnableItem(TR_JOB_TYPE, bEnable);
    EnableItem(TR_RANK_TYPE, bEnable);
    EnableItem(TR_QUERY, bEnable);
    EnableItem(TR_CLEAR, bEnable);
    EnableItem(TR_COPY, bEnable);
}

// 0x1001C140: {BYTE, BYTE, (BYTE 1, UD_TRIJOB_RANK_ROW)..., BYTE 0}; the first two bytes are read
// and dropped.
void CTrijobRankingWindow::ReadRankingData(CMassiveMsg* pMassive)
{
    EnableQuery();
    SendMessageA(m_hList, LVM_DELETEALLITEMS, 0, 0);

    BYTE byFlag;
    UserDataRead(*pMassive, byFlag);
    UserDataRead(*pMassive, byFlag);
    UserDataRead(*pMassive, byFlag);
    while (byFlag)
    {
        UD_TRIJOB_RANK_ROW row;
        UserDataRead(*pMassive, row);
        row.szNickName[sizeof(row.szNickName) - 1] = '\0';
        UserDataRead(*pMassive, byFlag);
        int nItem = (int)ListView_AppendItemText(m_hList, "", 0);
        ListView_SetItemTextF(m_hList, nItem, 0, "%d", row.byRank);
        ListView_SetItemTextF(m_hList, nItem, 1, "%s", row.szNickName);
        ListView_SetItemTextF(m_hList, nItem, 2, "%d", row.byJobLevel);
        ListView_SetItemTextF(m_hList, nItem, 3, "%u", row.dwValue);
    }
}

// 0x1001C340
LRESULT CTrijobRankingWindow::OnCopy(WPARAM wParam, LPARAM lParam)
{
    ListView_CopyAllToClipboard(m_hList, 4);
    SMLog(SM_LOG_NOTIFY, "result data copyed to clipboard");
    return 0;
}
