#include "CharacterWindow.h"

#include <stdlib.h>
#include <string.h>
#include <string>

#include "BSNet/Msg.h"
#include "Common/Framework/MassiveMsg.h"
#include "ServerFramework/GdiUtil.h"
#include "Tools/ServiceManager/Framework/SMLog.h"
#include "Tools/ServiceManager/Plugins/Common/PluginUtil.h"
#include "UserDataUtil.h"

using namespace ServerFramework;

// Controls of the dialog 108.
enum
{
    CW_QUERY            = 1001,
    CW_DELETED          = 1007,
    CW_CODE_NAME        = 1008,
    CW_NICKNAME         = 1009,
    CW_LEVEL            = 1010,
    CW_MAX_LEVEL        = 1011,
    CW_EXP_OFFSET       = 1012,
    CW_SKILL_EXP_OFFSET = 1013,
    CW_STRENGTH         = 1014,
    CW_INTELLECT        = 1015,
    CW_GOLD             = 1016,
    CW_SKILL_POINT      = 1017,
    CW_STAT_POINT       = 1018,
    CW_HWAN_COUNT       = 1019,
    CW_HP               = 1020,
    CW_MP               = 1021,
    CW_POSITION         = 1022,
    CW_REGION           = 1023,
    CW_POS_X            = 1024,
    CW_POS_Y            = 1025,
    CW_POS_Z            = 1026,
    CW_DAILY_PK         = 1029,
    CW_PK_LEVEL         = 1030,
    CW_PK_PENALTY       = 1031,
    CW_LAST_LOGOUT      = 1041,
    CW_COS_CODE_NAME    = 1042,
    CW_GUILD_NAME       = 1043,
    CW_CHAR_NAME_INPUT  = 1044,
    CW_SHARD            = 1045,
    CW_JOB_TYPE         = 1046,
    CW_CONTRIBUTION     = 1047,
    CW_JOB_EXP          = 1048,
    CW_JOB_LEVEL        = 1049,
    CW_REWARD           = 1050,
};

// 0x1000F230: the name of a job type ("" for an unknown one). The trijob ranking page has its
// own copy (0x1001C270).
static std::string CW_GetJobTypeName(BYTE byJobType)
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

// 0x1000E690
CCharacterWindow::CCharacterWindow()
    : m_nShardID(-1)
{
}

// 0x1000E710
CCharacterWindow::~CCharacterWindow()
{
}

// 0x1000E760
bool CCharacterWindow::Create(HINSTANCE hInstance, CWindowBase* pParent)
{
    if (!CWin32Dialog::Create(hInstance, 108, pParent))
        return false;

    InsertMsgHandler(WM_SIZE, &CCharacterWindow::OnSize);
    InsertCommandHandler(CW_QUERY, &CCharacterWindow::OnQuery);
    m_hShard = GetItem(CW_SHARD);

    CertShardList* pShards = g_pSMArch->GetShardList();
    for (CertShardList::iterator it = pShards->begin(); it != pShards->end(); ++it)
    {
        ComboBox_AddStringFmtWithData(m_hShard, (*it)->wID, "%s", (*it)->szName);
    }
    ComboBox_SetCurSel(m_hShard, 0);
    return true;
}

// 0x1000E830
LRESULT CCharacterWindow::OnSize(WPARAM wParam, LPARAM lParam)
{
    LayoutAnchors();
    return 0;
}

// 0x1000E840: request 0x4002 {BYTE 1, string name} to the manager of the selected shard.
LRESULT CCharacterWindow::OnQuery(WPARAM wParam, LPARAM lParam)
{
    m_nShardID = (WORD)ComboBox_GetCurSelData(m_hShard);
    std::string strName = GetItemText(CW_CHAR_NAME_INPUT);
    if (strName.size() == 0 || m_nShardID == 0)
    {
        SMLog(SM_LOG_WARNING, "please type char name or select shard");
        return 0;
    }
    if (strName.size() > 0x20)
    {
        SMLog(SM_LOG_WARNING, "character name is under %d bytes", 0x20);
        return 0;
    }

    CERT_SHARD* pShard = g_pSMArch->FindShard((WORD)m_nShardID);
    CMsg* pMsg = g_pSMNet->AllocMsg(UD_RELAY);
    WORD wOpcode = UD_CHARACTER_REQUEST;
    BYTE bySelector = 1;
    *pMsg << pShard->wManagerID << wOpcode << bySelector << strName.c_str();
    g_pSMNet->SendMsg(pMsg);

    EnableItem(CW_CHAR_NAME_INPUT, false);
    EnableItem(CW_QUERY, false);
    EnableItem(CW_SHARD, false);
    return 0;
}

// 0x1000EA20
void CCharacterWindow::EnableQuery()
{
    EnableItem(CW_CHAR_NAME_INPUT, true);
    EnableItem(CW_QUERY, true);
    EnableItem(CW_SHARD, true);
}

// 0x1000EA60
void CCharacterWindow::ReadCharData(CMassiveMsg* pMassive)
{
    EnableQuery();

    std::string strName;
    std::string strNickName;
    std::string strPosition;
    std::string strLastLogout;
    std::string strCOSCodeName;
    std::string strGuildName;

    BYTE byDeleted;
    BYTE byLevel;
    BYTE byMaxLevel;
    __int64 nExpOffset;
    DWORD dwSkillExpOffset;
    WORD wStrength;
    WORD wIntellect;
    __int64 nGold;
    DWORD dwSkillPoint;
    WORD wStatPoint;
    BYTE byHwanCount;
    DWORD dwHP;
    DWORD dwMP;
    WORD wRegion;
    float fPosX;
    float fPosY;
    float fPosZ;
    BYTE byDailyPK;
    WORD wPKLevel;
    DWORD dwPKPenalty;
    BYTE byJobType;
    BYTE byJobLevel;
    DWORD dwJobExp;
    DWORD dwContribution;
    DWORD dwReward;

    UserDataRead(*pMassive, byDeleted);
    UserDataReadText(*pMassive, strName);
    UserDataReadText(*pMassive, strNickName);
    UserDataRead(*pMassive, byLevel);
    UserDataRead(*pMassive, byMaxLevel);
    UserDataRead(*pMassive, nExpOffset);
    UserDataRead(*pMassive, dwSkillExpOffset);
    UserDataRead(*pMassive, wStrength);
    UserDataRead(*pMassive, wIntellect);
    UserDataRead(*pMassive, nGold);
    UserDataRead(*pMassive, dwSkillPoint);
    UserDataRead(*pMassive, wStatPoint);
    UserDataRead(*pMassive, byHwanCount);
    UserDataRead(*pMassive, dwHP);
    UserDataRead(*pMassive, dwMP);
    UserDataReadText(*pMassive, strPosition);
    UserDataRead(*pMassive, wRegion);
    UserDataRead(*pMassive, fPosX);
    UserDataRead(*pMassive, fPosY);
    UserDataRead(*pMassive, fPosZ);
    UserDataRead(*pMassive, byDailyPK);
    UserDataRead(*pMassive, wPKLevel);
    UserDataRead(*pMassive, dwPKPenalty);
    UserDataReadText(*pMassive, strLastLogout);
    UserDataReadText(*pMassive, strCOSCodeName);
    UserDataReadText(*pMassive, strGuildName);
    UserDataRead(*pMassive, byJobType);
    UserDataRead(*pMassive, byJobLevel);
    UserDataRead(*pMassive, dwJobExp);
    UserDataRead(*pMassive, dwContribution);
    UserDataRead(*pMassive, dwReward);

    SetItemInt(CW_DELETED, byDeleted, true);
    SetItemText(CW_CODE_NAME, strName.c_str());
    SetItemText(CW_NICKNAME, strNickName.c_str());
    SetItemInt(CW_LEVEL, byLevel, true);
    SetItemInt(CW_MAX_LEVEL, byMaxLevel, true);
    char szExpOffset[260] = { 0 };
    _i64toa_s(nExpOffset, szExpOffset, 260, 10);
    SetItemText(CW_EXP_OFFSET, szExpOffset);
    SetItemInt(CW_SKILL_EXP_OFFSET, dwSkillExpOffset, true);
    SetItemInt(CW_STRENGTH, wStrength, true);
    SetItemInt(CW_INTELLECT, wIntellect, true);
    char szGold[256] = { 0 };
    _i64toa_s(nGold, szGold, 256, 10);
    SetItemText(CW_GOLD, szGold);
    SetItemInt(CW_SKILL_POINT, dwSkillPoint, true);
    SetItemInt(CW_STAT_POINT, wStatPoint, true);
    SetItemInt(CW_HWAN_COUNT, byHwanCount, true);
    SetItemInt(CW_HP, dwHP, true);
    SetItemInt(CW_MP, dwMP, true);
    SetItemText(CW_POSITION, strPosition.c_str());
    SetItemInt(CW_REGION, wRegion, true);
    SetItemFloat(CW_POS_X, fPosX);
    SetItemFloat(CW_POS_Y, fPosY);
    SetItemFloat(CW_POS_Z, fPosZ);
    SetItemInt(CW_DAILY_PK, byDailyPK, true);
    SetItemInt(CW_PK_LEVEL, wPKLevel, true);
    SetItemInt(CW_PK_PENALTY, dwPKPenalty, true);
    SetItemText(CW_LAST_LOGOUT, strLastLogout.c_str());
    SetItemText(CW_COS_CODE_NAME, strCOSCodeName.c_str());
    SetItemText(CW_GUILD_NAME, strGuildName.c_str());
    SetItemText(CW_JOB_TYPE, CW_GetJobTypeName(byJobType).c_str());
    SetItemInt(CW_JOB_LEVEL, byJobLevel, true);
    SetItemInt(CW_JOB_EXP, dwJobExp, true);
    SetItemInt(CW_CONTRIBUTION, dwContribution, true);
    SetItemInt(CW_REWARD, dwReward, true);
}
