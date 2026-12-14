#include "GuildWindow.h"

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

// Controls of the dialog 103.
enum
{
    GW_QUERY            = 1001,
    GW_SHARD            = 1045,
    GW_GUILD_NAME_INPUT = 1065,
    GW_GUILD_ID         = 1066,
    GW_LEVEL            = 1067,
    GW_NAME             = 1068,
    GW_GATHERED_SP      = 1069,
    GW_NOTICE_TITLE     = 1070,
    GW_NOTICE           = 1071,
    GW_MEMBER_LIST      = 1072,
    GW_ALLIANCE_LIST    = 1073,
    GW_FOUNDATION_DATE  = 1074,
    GW_CUR_CREST_REV    = 1075,
    GW_LAST_CREST_REV   = 1076,
    GW_MERCENARY_ATTR   = 1077,
    GW_FORTRESS         = 1099,
};

// 0x10012E80: the permission flags of a member ("JOIN | BAN | ..."; "NONE" without any).
static void GW_GetPermissionText(std::string& str, DWORD dwPermission)
{
    str.erase();
    bool bAny = false;
    if (dwPermission & 0x01)
    {
        str.append("JOIN");
        bAny = true;
    }
    if (dwPermission & 0x02)
    {
        if (bAny)
            str.append(" | ");
        str.append("BAN");
        bAny = true;
    }
    if (dwPermission & 0x04)
    {
        if (bAny)
            str.append(" | ");
        str.append("ALIANCE_CHAT");
        bAny = true;
    }
    if (dwPermission & 0x08)
    {
        if (bAny)
            str.append(" | ");
        str.append("STORAGE");
        bAny = true;
    }
    if (dwPermission & 0x10)
    {
        if (bAny)
            str.append(" | ");
        str.append("COMMENT");
    }
    else if (!bAny)
    {
        str.assign("NONE");
    }
}

// 0x10012F70: the mercenary attributes of the guild as abilities ("Ability: Increased Defense,...").
static void GW_GetAbilityText(std::string& str, BYTE byMercenaryAttr)
{
    str.assign("Ability: ");
    if (byMercenaryAttr & 0x01)
        str.append("Increased Defense,");
    if (byMercenaryAttr & 0x02)
        str.append("Increased Offense,");
    if (byMercenaryAttr & 0x04)
        str.append("Increased Hit/Dodge Ratio,");
    if (byMercenaryAttr & 0x08)
        str.append("Increased Vitality,");
    if (byMercenaryAttr & 0x10)
        str.append("Increased Endurance");
}

// 0x10011E20
CGuildWindow::CGuildWindow()
{
}

// 0x10011EA0
CGuildWindow::~CGuildWindow()
{
}

// 0x10011EF0
bool CGuildWindow::Create(HINSTANCE hInstance, CWindowBase* pParent)
{
    if (!CWin32Dialog::Create(hInstance, 103, pParent))
        return false;

    InsertMsgHandler(WM_SIZE, &CGuildWindow::OnSize);
    InsertCommandHandler(GW_QUERY, &CGuildWindow::OnQuery);
    m_hShard = GetItem(GW_SHARD);
    m_hMemberList = GetItem(GW_MEMBER_LIST);
    m_hAllianceList = GetItem(GW_ALLIANCE_LIST);
    AddAnchor(m_hMemberList, 0x8F);
    AddAnchor(m_hAllianceList, 0x4F);
    SendMessageA(m_hMemberList, LVM_SETEXTENDEDLISTVIEWSTYLE, 0,
                 LVS_EX_GRIDLINES | LVS_EX_FULLROWSELECT);
    SendMessageA(m_hAllianceList, LVM_SETEXTENDEDLISTVIEWSTYLE, 0,
                 LVS_EX_GRIDLINES | LVS_EX_FULLROWSELECT);

    CertShardList* pShards = g_pSMArch->GetShardList();
    for (CertShardList::iterator it = pShards->begin(); it != pShards->end(); ++it)
    {
        ComboBox_AddStringFmtWithData(m_hShard, (*it)->wID, "%s", (*it)->szName);
    }
    ComboBox_SetCurSel(m_hShard, 0);

    ListView_InsertColumnA_2(m_hMemberList, 0, "Num", 50, 0);
    ListView_InsertColumnA_2(m_hMemberList, 1, "Name", 100, 0);
    ListView_InsertColumnA_2(m_hMemberList, 2, "Level", 50, 0);
    ListView_InsertColumnA_2(m_hMemberList, 3, "Donation Point", 100, 0);
    ListView_InsertColumnA_2(m_hMemberList, 4, "Join Date", 120, 0);
    ListView_InsertColumnA_2(m_hMemberList, 5, "Member Class", 100, 0);
    ListView_InsertColumnA_2(m_hMemberList, 6, "Permission", 300, 0);
    ListView_InsertColumnA_2(m_hMemberList, 7, "GuildNick", 100, 0);
    // The alliance list's columns are its subitems 0..4, which its rows fill (the original goes
    // on with the member list's numbers 8..12).
    ListView_InsertColumnA_2(m_hAllianceList, 0, "Num", 50, 0);
    ListView_InsertColumnA_2(m_hAllianceList, 1, "Name", 100, 0);
    ListView_InsertColumnA_2(m_hAllianceList, 2, "Level", 50, 0);
    ListView_InsertColumnA_2(m_hAllianceList, 3, "Foundation Date", 150, 0);
    ListView_InsertColumnA_2(m_hAllianceList, 4, "Gathered SP", 100, 0);
    return true;
}

// 0x10012170
LRESULT CGuildWindow::OnSize(WPARAM wParam, LPARAM lParam)
{
    LayoutAnchors();
    return 0;
}

// 0x10012180: {DWORD guild ID, string name, BYTE level, DWORD gathered SP, string foundation
// date, string notice title, string notice, DWORD fortress ID, DWORD current crest revision,
// DWORD last crest revision, BYTE mercenary attributes, DWORD member count, members, DWORD
// alliance count, alliance guilds}.
void CGuildWindow::ReadGuildData(CMassiveMsg* pMassive)
{
    EnableQuery();
    SendMessageA(m_hMemberList, LVM_DELETEALLITEMS, 0, 0);
    SendMessageA(m_hAllianceList, LVM_DELETEALLITEMS, 0, 0);

    char szNum[255] = { 0 };
    DWORD dwMemberCount = 0;
    DWORD dwAllianceCount = 0;
    std::string strName;
    std::string strFoundationDate;
    std::string strNoticeTitle;
    std::string strNotice;
    std::string strFortress;

    DWORD dwGuildID;
    BYTE byLevel;
    DWORD dwGatheredSP;
    DWORD dwFortressID;
    UserDataReadBytes(*pMassive, &dwGuildID, 4);
    UserDataReadText(*pMassive, strName);
    UserDataReadBytes(*pMassive, &byLevel, 1);
    UserDataReadBytes(*pMassive, &dwGatheredSP, 4);
    UserDataReadText(*pMassive, strFoundationDate);
    UserDataReadText(*pMassive, strNoticeTitle);
    UserDataReadText(*pMassive, strNotice);
    UserDataReadBytes(*pMassive, &dwFortressID, 4);

    // The code name of the fortress the guild holds.
    CRefDataMgr* pMgr = GetRefDataMgr();
    if (!pMgr)
        return;
    CRefDataMap<RefSiegeFortress>::iterator itFortress =
        pMgr->m_mapSiegeFortress.find(dwFortressID);
    if (itFortress != pMgr->m_mapSiegeFortress.end() && itFortress->second)
        strFortress = itFortress->second->m_strCodeName128;
    else
        strFortress.assign("NO HAVE");
    SetItemText(GW_FORTRESS, strFortress.c_str());
    SetItemInt(GW_GUILD_ID, dwGuildID, true);
    SetItemInt(GW_LEVEL, byLevel, true);
    SetItemInt(GW_GATHERED_SP, dwGatheredSP, true);
    SetItemText(GW_NAME, strName.c_str());
    SetItemText(GW_FOUNDATION_DATE, strFoundationDate.c_str());
    SetItemText(GW_NOTICE_TITLE, strNoticeTitle.c_str());
    SetItemText(GW_NOTICE, strNotice.c_str());

    std::string strMercenaryAttr;
    DWORD dwCurCrestRev;
    DWORD dwLastCrestRev;
    BYTE byMercenaryAttr;
    UserDataReadBytes(*pMassive, &dwCurCrestRev, 4);
    UserDataReadBytes(*pMassive, &dwLastCrestRev, 4);
    UserDataReadBytes(*pMassive, &byMercenaryAttr, 1);
    GW_GetAbilityText(strMercenaryAttr, byMercenaryAttr);
    SetItemInt(GW_CUR_CREST_REV, dwCurCrestRev, true);
    SetItemInt(GW_LAST_CREST_REV, dwLastCrestRev, true);
    SetItemText(GW_MERCENARY_ATTR, strMercenaryAttr.c_str());

    UserDataReadBytes(*pMassive, &dwMemberCount, 4);
    for (DWORD i = 0; i < dwMemberCount; ++i)
    {
        std::string strMemberName;
        std::string strJoinDate;
        BYTE byMemberLevel;
        DWORD dwDonation;
        BYTE byMemberClass;
        DWORD dwPermission;
        UserDataReadText(*pMassive, strMemberName);
        UserDataReadBytes(*pMassive, &byMemberLevel, 1);
        UserDataReadBytes(*pMassive, &dwDonation, 4);
        UserDataReadText(*pMassive, strJoinDate);
        UserDataReadBytes(*pMassive, &byMemberClass, 1);
        UserDataReadBytes(*pMassive, &dwPermission, 4);

        std::string strClass;
        if (byMemberClass == 0)
            strClass.assign("Master");
        else if (byMemberClass == 5)
            strClass.assign("Executive");
        else if (byMemberClass == 10)
            strClass.assign("Member");
        else
            strClass.assign("Unknown");
        std::string strPermission;
        GW_GetPermissionText(strPermission, dwPermission);

        _itoa_s(i, szNum, 255, 10);
        int nItem = (int)ListView_AppendItemText(m_hMemberList, szNum, 0);
        ListView_SetItemTextF(m_hMemberList, nItem, 0, "%d", nItem);
        ListView_SetItemTextF(m_hMemberList, nItem, 1, "%s", strMemberName.c_str());
        ListView_SetItemTextF(m_hMemberList, nItem, 2, "%d", byMemberLevel);
        ListView_SetItemTextF(m_hMemberList, nItem, 3, "%d", dwDonation);
        ListView_SetItemTextF(m_hMemberList, nItem, 4, "%s", strJoinDate.c_str());
        ListView_SetItemTextF(m_hMemberList, nItem, 5, "%s", strClass.c_str());
        ListView_SetItemTextF(m_hMemberList, nItem, 6, "%s", strPermission.c_str());
        {
            // The guild nick name comes last in the row and is read here.
            std::string strNickName;
            UserDataReadText(*pMassive, strNickName);
            ListView_SetItemTextF(m_hMemberList, nItem, 7, "%s", strNickName.c_str());
        }
    }

    UserDataReadBytes(*pMassive, &dwAllianceCount, 4);
    for (DWORD i = 0; i < dwAllianceCount; ++i)
    {
        std::string strAllyName;
        std::string strAllyFoundationDate;
        BYTE byAllyLevel;
        DWORD dwAllySP;
        UserDataReadText(*pMassive, strAllyName);
        UserDataReadBytes(*pMassive, &byAllyLevel, 1);
        UserDataReadText(*pMassive, strAllyFoundationDate);
        UserDataReadBytes(*pMassive, &dwAllySP, 4);

        _itoa_s(i, szNum, 255, 10);
        int nItem = (int)ListView_AppendItemText(m_hAllianceList, szNum, 0);
        ListView_SetItemTextF(m_hAllianceList, nItem, 0, "%d", nItem);
        ListView_SetItemTextF(m_hAllianceList, nItem, 1, "%s", strAllyName.c_str());
        ListView_SetItemTextF(m_hAllianceList, nItem, 2, "%d", byAllyLevel);
        ListView_SetItemTextF(m_hAllianceList, nItem, 3, "%s", strAllyFoundationDate.c_str());
        ListView_SetItemTextF(m_hAllianceList, nItem, 4, "%d", dwAllySP);
    }

    SMLog(SM_LOG_NOTIFY, "Guild [%s] has %d Members, %d Alliance", strName.c_str(),
          dwMemberCount, dwAllianceCount);
}

// 0x10012C80
void CGuildWindow::EnableQuery()
{
    EnableItem(GW_QUERY, true);
    EnableItem(GW_SHARD, true);
    EnableItem(GW_GUILD_NAME_INPUT, true);
}

// 0x10012CC0: request 0x4002 {BYTE 8, string guild name} to the manager of the selected shard
// (no length check).
LRESULT CGuildWindow::OnQuery(WPARAM wParam, LPARAM lParam)
{
    WORD wShardID = (WORD)ComboBox_GetCurSelData(m_hShard);
    std::string strName = GetItemText(GW_GUILD_NAME_INPUT);
    if (strName.size() == 0 || wShardID == 0)
    {
        SMLog(SM_LOG_WARNING, "please type guild name or select shard");
        return 0;
    }

    CERT_SHARD* pShard = g_pSMArch->FindShard(wShardID);
    CMsg* pMsg = g_pSMNet->AllocMsg(UD_RELAY);
    WORD wOpcode = UD_CHARACTER_REQUEST;
    BYTE bySelector = 8;
    *pMsg << pShard->wManagerID << wOpcode << bySelector << strName.c_str();
    g_pSMNet->SendMsg(pMsg);
    SendMessageA(m_hMemberList, LVM_DELETEALLITEMS, 0, 0);
    SendMessageA(m_hAllianceList, LVM_DELETEALLITEMS, 0, 0);
    EnableItem(GW_GUILD_NAME_INPUT, false);
    EnableItem(GW_QUERY, false);
    EnableItem(GW_SHARD, false);
    return 0;
}
