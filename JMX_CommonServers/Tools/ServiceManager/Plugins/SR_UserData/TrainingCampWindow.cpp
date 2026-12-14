#include "TrainingCampWindow.h"

#include <commctrl.h>
#include <stdlib.h>
#include <string>

#include "BSNet/Msg.h"
#include "Common/Framework/MassiveMsg.h"
#include "ServerFramework/GdiUtil.h"
#include "Tools/ServiceManager/Framework/SMLog.h"
#include "Tools/ServiceManager/Plugins/Common/PluginUtil.h"
#include "UserDataUtil.h"

using namespace ServerFramework;

// Controls of the dialog 113.
enum
{
    TC_QUERY                = 1001,
    TC_SHARD                = 1045,
    TC_GRADUATE_COUNT       = 1068,
    TC_MASTER_COMMENT_TITLE = 1070,
    TC_MASTER_COMMENT       = 1071,
    TC_FOUNDATION_DATE      = 1074,
    TC_LATEST_EVAL_DATE     = 1075,
    TC_MEMBER_LIST          = 1102,
    TC_CHAR_NAME_INPUT      = 1103,
    TC_EVALUATION_POINT     = 1104,
    TC_CAMP_ID              = 1105,
    TC_BUFF_RANK            = 1106,
    TC_BUFF_LIST            = 1107,
};

// 0x1001ABB0
CTrainingCampWindow::CTrainingCampWindow()
{
}

// 0x1001AC30
CTrainingCampWindow::~CTrainingCampWindow()
{
}

// 0x1001AC80
bool CTrainingCampWindow::Create(HINSTANCE hInstance, CWindowBase* pParent)
{
    if (!CWin32Dialog::Create(hInstance, 113, pParent))
        return false;

    InsertMsgHandler(WM_SIZE, &CTrainingCampWindow::OnSize);
    InsertCommandHandler(TC_QUERY, &CTrainingCampWindow::OnQuery);
    m_hShard = GetItem(TC_SHARD);
    m_hMemberList = GetItem(TC_MEMBER_LIST);
    m_hBuffList = GetItem(TC_BUFF_LIST);
    AddAnchor(m_hMemberList, 0x8F);
    AddAnchor(m_hBuffList, 0x4F);
    SendMessageA(m_hMemberList, LVM_SETEXTENDEDLISTVIEWSTYLE, 0,
                 LVS_EX_GRIDLINES | LVS_EX_FULLROWSELECT);
    SendMessageA(m_hBuffList, LVM_SETEXTENDEDLISTVIEWSTYLE, 0,
                 LVS_EX_GRIDLINES | LVS_EX_FULLROWSELECT);

    CertShardList* pShards = g_pSMArch->GetShardList();
    for (CertShardList::iterator it = pShards->begin(); it != pShards->end(); ++it)
    {
        ComboBox_AddStringFmtWithData(m_hShard, (*it)->wID, "%s", (*it)->szName);
    }
    ComboBox_SetCurSel(m_hShard, 0);

    ListView_InsertColumnA_2(m_hMemberList, 0, "Num", 50, 0);
    ListView_InsertColumnA_2(m_hMemberList, 1, "Name", 100, 0);
    ListView_InsertColumnA_2(m_hMemberList, 2, "Join Date", 120, 0);
    ListView_InsertColumnA_2(m_hMemberList, 3, "Join Level", 70, 0);
    ListView_InsertColumnA_2(m_hMemberList, 4, "Member Class", 100, 0);
    ListView_InsertColumnA_2(m_hMemberList, 5, "CurLevel", 50, 0);
    ListView_InsertColumnA_2(m_hMemberList, 6, "MaxLevel", 50, 0);
    ListView_InsertColumnA_2(m_hMemberList, 7, "HonorPoint", 100, 0);

    ListView_InsertColumnA_2(m_hBuffList, 0, "Num", 50, 0);
    ListView_InsertColumnA_2(m_hBuffList, 1, "Recipient", 100, 0);
    ListView_InsertColumnA_2(m_hBuffList, 2, "Donor", 100, 0);
    ListView_InsertColumnA_2(m_hBuffList, 3, "StartingTime", 120, 0);
    ListView_InsertColumnA_2(m_hBuffList, 4, "RemainBuffPoint", 130, 0);
    ListView_InsertColumnA_2(m_hBuffList, 5, "BuffType", 180, 0);
    return true;
}

// 0x1001AF20
LRESULT CTrainingCampWindow::OnSize(WPARAM wParam, LPARAM lParam)
{
    LayoutAnchors();
    return 0;
}

// 0x1001AF30: {DWORD camp ID, string foundation date, BYTE buff rank, DWORD graduate count,
// DWORD evaluation point, string latest evaluation date, string master comment title, string
// master comment, DWORD member count, member rows, DWORD buff row count, buff rows}.
void CTrainingCampWindow::ReadTrainingCampData(CMassiveMsg* pMassive)
{
    EnableQuery();
    SendMessageA(m_hMemberList, LVM_DELETEALLITEMS, 0, 0);
    SendMessageA(m_hBuffList, LVM_DELETEALLITEMS, 0, 0);

    char szNum[255] = { 0 };
    DWORD dwMemberCount = 0;
    DWORD dwBuffCount = 0;
    std::string strFoundationDate;
    std::string strLatestEvalDate;
    std::string strCommentTitle;
    std::string strComment;

    DWORD dwCampID;
    BYTE byBuffRank;
    DWORD dwGraduateCount;
    DWORD dwEvaluationPoint;
    UserDataRead(*pMassive, dwCampID);
    UserDataReadText(*pMassive, strFoundationDate);
    UserDataRead(*pMassive, byBuffRank);
    UserDataRead(*pMassive, dwGraduateCount);
    UserDataRead(*pMassive, dwEvaluationPoint);
    UserDataReadText(*pMassive, strLatestEvalDate);
    UserDataReadText(*pMassive, strCommentTitle);
    UserDataReadText(*pMassive, strComment);

    SetItemInt(TC_CAMP_ID, dwCampID, true);
    SetItemInt(TC_BUFF_RANK, byBuffRank, true);
    SetItemInt(TC_GRADUATE_COUNT, dwGraduateCount, true);
    SetItemInt(TC_EVALUATION_POINT, dwEvaluationPoint, true);
    SetItemText(TC_FOUNDATION_DATE, strFoundationDate.c_str());
    SetItemText(TC_LATEST_EVAL_DATE, strLatestEvalDate.c_str());
    SetItemText(TC_MASTER_COMMENT_TITLE, strCommentTitle.c_str());
    SetItemText(TC_MASTER_COMMENT, strComment.c_str());

    UserDataRead(*pMassive, dwMemberCount);
    for (DWORD i = 0; i < dwMemberCount; ++i)
    {
        std::string strName;
        std::string strJoinDate;
        std::string strUnused;      // constructed and destroyed, never read
        BYTE byMemberClass;
        BYTE byJoinLevel;
        BYTE byCurLevel;
        BYTE byMaxLevel;
        DWORD dwHonorPoint;
        UserDataReadText(*pMassive, strName);
        UserDataReadText(*pMassive, strJoinDate);
        UserDataRead(*pMassive, byMemberClass);
        UserDataRead(*pMassive, byJoinLevel);
        UserDataRead(*pMassive, byCurLevel);
        UserDataRead(*pMassive, byMaxLevel);
        UserDataRead(*pMassive, dwHonorPoint);

        std::string strClass;
        if (byMemberClass == 0)
            strClass = "Mentor";
        else if (byMemberClass == 1)
            strClass = "SubMentor";
        else if (byMemberClass == 2)
            strClass = "Apprentice";
        else
            strClass = "Unknown";

        _itoa_s(i, szNum, 255, 10);
        int nItem = (int)ListView_AppendItemText(m_hMemberList, szNum, 0);
        ListView_SetItemTextF(m_hMemberList, nItem, 0, "%d", nItem);
        ListView_SetItemTextF(m_hMemberList, nItem, 1, "%s", strName.c_str());
        ListView_SetItemTextF(m_hMemberList, nItem, 2, "%s", strJoinDate.c_str());
        ListView_SetItemTextF(m_hMemberList, nItem, 3, "%d", byJoinLevel);
        ListView_SetItemTextF(m_hMemberList, nItem, 4, "%s", strClass.c_str());
        ListView_SetItemTextF(m_hMemberList, nItem, 5, "%d", byCurLevel);
        ListView_SetItemTextF(m_hMemberList, nItem, 6, "%d", byMaxLevel);
        ListView_SetItemTextF(m_hMemberList, nItem, 7, "%d", dwHonorPoint);
    }

    UserDataRead(*pMassive, dwBuffCount);
    DWORD dwBuffShown = 0;
    for (DWORD i = 0; i < dwBuffCount; ++i)
    {
        std::string strRecipient;
        std::string strDonor;
        std::string strStartingTime;
        DWORD dwRemainBuffPoint;
        BYTE byBuffType;
        UserDataReadText(*pMassive, strRecipient);
        UserDataReadText(*pMassive, strDonor);
        UserDataReadText(*pMassive, strStartingTime);
        UserDataRead(*pMassive, dwRemainBuffPoint);
        UserDataRead(*pMassive, byBuffType);
        // A row without donor is read and not shown.
        if (strDonor.size() == 0)
            continue;

        std::string strType;
        switch (byBuffType)
        {
        case 0:
            strType = "None (SaveUpData)";
            break;
        case 1:
            strType = "ExpSaveUp Activated";
            break;
        case 2:
            strType = "ExpSaveUp Deactivated";
            break;
        case 3:
            strType = "None (ExpBuffData)";
            break;
        case 4:
            strType = "ExpBuff Activated";
            break;
        default:
            strType = "Unknown";
            break;
        }

        _itoa_s(i, szNum, 255, 10);
        int nItem = (int)ListView_AppendItemText(m_hBuffList, szNum, 0);
        ListView_SetItemTextF(m_hBuffList, nItem, 0, "%d", nItem);
        ListView_SetItemTextF(m_hBuffList, nItem, 1, "%s", strRecipient.c_str());
        ListView_SetItemTextF(m_hBuffList, nItem, 2, "%s", strDonor.c_str());
        ListView_SetItemTextF(m_hBuffList, nItem, 3, "%s", strStartingTime.c_str());
        ListView_SetItemTextF(m_hBuffList, nItem, 4, "%d", dwRemainBuffPoint);
        ListView_SetItemTextF(m_hBuffList, nItem, 5, "%s", strType.c_str());
        ++dwBuffShown;
    }

    SMLog(SM_LOG_NOTIFY, "TrainingCamp [%d] has %d Members", dwCampID, dwMemberCount);
    SMLog(SM_LOG_NOTIFY, "TrainingCamp [%d] has %d/%d Buff Status Info", dwCampID, dwBuffShown,
          dwBuffCount);
}

// 0x1001B9B0
void CTrainingCampWindow::EnableQuery()
{
    EnableItem(TC_QUERY, true);
    EnableItem(TC_SHARD, true);
    EnableItem(TC_CHAR_NAME_INPUT, true);
}

// 0x1001B9F0: request 0x4002 {BYTE 12, string name} to the manager of the selected shard.
LRESULT CTrainingCampWindow::OnQuery(WPARAM wParam, LPARAM lParam)
{
    WORD wShardID = (WORD)ComboBox_GetCurSelData(m_hShard);
    std::string strName = GetItemText(TC_CHAR_NAME_INPUT);
    if (strName.size() != 0 && wShardID != 0)
    {
        CERT_SHARD* pShard = g_pSMArch->FindShard(wShardID);
        CMsg* pMsg = g_pSMNet->AllocMsg(UD_RELAY);
        WORD wOpcode = UD_CHARACTER_REQUEST;
        BYTE bySelector = 12;
        *pMsg << pShard->wManagerID << wOpcode << bySelector << strName.c_str();
        g_pSMNet->SendMsg(pMsg);
        SendMessageA(m_hMemberList, LVM_DELETEALLITEMS, 0, 0);
        SendMessageA(m_hBuffList, LVM_DELETEALLITEMS, 0, 0);
        EnableItem(TC_CHAR_NAME_INPUT, false);
        EnableItem(TC_QUERY, false);
        EnableItem(TC_SHARD, false);
    }
    else
    {
        // The text speaks of a guild name; the field is the character name.
        SMLog(SM_LOG_WARNING, "please type guild name or select shard");
    }
    return 0;
}
