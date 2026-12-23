#include "SiegeFortressWindow.h"

#include <commctrl.h>

#include "Common/Framework/MassiveMsg.h"
#include "Tools/ServiceManager/Plugins/Common/PluginUtil.h"
#include "RefDataMgr.h"
#include "UserDataUtil.h"
#include "BSNet/Msg.h"

using namespace ServerFramework;

// 0x10018C70
CSiegeFortressWindow::CSiegeFortressWindow() : m_hShard(NULL), m_hFortress(NULL), m_hMemberList(NULL), m_hStructList(NULL), m_hNPCList(NULL), m_hRequestList(NULL)
{
}

// 0x10018CF0
CSiegeFortressWindow::~CSiegeFortressWindow()
{
}

// 0x10018D40
bool CSiegeFortressWindow::Create(HINSTANCE instance, CWindowBase* parent)
{
    if (!CWin32Dialog::Create(instance, 114, parent))
        return false;

    InsertMsgHandler(WM_SIZE, &CSiegeFortressWindow::OnSize);
    InsertCommandHandler(UD_QUERY, &CSiegeFortressWindow::OnQuery);
    static const UserDataColumn authoritiesColumns[] =
    {
        { "Num", 50 },
        { "Authority", 200 },
        { "Member Name", 200 },
    };
    m_hMemberList = UserDataSetupList(*this, 1121, 0x8F, LVS_EX_FULLROWSELECT | LVS_EX_GRIDLINES,
                                    authoritiesColumns, _countof(authoritiesColumns));
    static const UserDataColumn towersColumns[] =
    {
        { "Num", 50 },
        { "GuardTower Name", 200 },
        { "Current Level", 200 },
    };
    m_hStructList = UserDataSetupList(*this, 1120, 0xCF, LVS_EX_FULLROWSELECT | LVS_EX_GRIDLINES,
                                    towersColumns, _countof(towersColumns));
    static const UserDataColumn hiredColumns[] =
    {
        { "Num", 50 },
        { "Hired NPC", 400 },
    };
    m_hNPCList = UserDataSetupList(*this, 1122, 0xCF, LVS_EX_FULLROWSELECT | LVS_EX_GRIDLINES,
                                    hiredColumns, _countof(hiredColumns));
    static const UserDataColumn requestsColumns[] =
    {
        { "Num", 50 },
        { "Request Type", 100 },
        { "Request Guild Name", 300 },
    };
    m_hRequestList = UserDataSetupList(*this, 1123, 0x4F, LVS_EX_FULLROWSELECT | LVS_EX_GRIDLINES,
                                    requestsColumns, _countof(requestsColumns));
    m_hShard = GetItem(UD_SHARD);
    UserDataFillShards(m_hShard);
    m_hFortress = GetItem(1113);
    CRefDataMgr* refs = GetRefDataMgr();
    if (refs)
    {
        std::vector<RefSiegeFortress*> entries;
        refs->GetSiegeFortressList(entries);
        for (std::vector<RefSiegeFortress*>::const_iterator entry = entries.begin();
             entry != entries.end(); ++entry)
            UserDataAddComboEntry(m_hFortress, (*entry)->m_dwFortressID,
                                  (*entry)->m_strCodeName128.c_str());
    }
    SendMessageA(m_hFortress, CB_SETCURSEL, 0, 0);
    return true;
}

// 0x10019100
LRESULT CSiegeFortressWindow::OnSize(WPARAM, LPARAM)
{
    return UserDataLayout(*this);
}

// 0x10019A90
LRESULT CSiegeFortressWindow::OnQuery(WPARAM, LPARAM)
{
    const WORD shardId = (WORD)UserDataSelection(m_hShard);
    const DWORD fortress = (DWORD)UserDataSelection(m_hFortress);
    if (!shardId || !fortress)
    {
        SMLog(SM_LOG_WARNING, "please type siege fortress name or select shard");
        return 0;
    }
    const CERT_SHARD* shard = g_pSMArch->FindShard(shardId);
    if (!shard)
    {
        SMLog(SM_LOG_FATAL, "Cannot found shard : %d", shardId);
        return 0;
    }
    CMsg* request = UserDataBeginRelay(shard, UD_SIEGE_REQUEST);
    *request << BYTE(1) << fortress;
    g_pSMNet->SendMsg(request);
    UserDataEnableQuery(*this, 1113, false);
    return 0;
}

// 0x10019A50
void CSiegeFortressWindow::EnableQuery()
{
    UserDataEnableQuery(*this, 1113, true);
}

// 0x10019110
void CSiegeFortressWindow::ReadSiegeData(ServerFramework::CMassiveMsg* pMassive)
{
    CMassiveMsg& message = *pMassive;
    EnableQuery();
    SendMessageA(m_hMemberList, LVM_DELETEALLITEMS, 0, 0);
    SendMessageA(m_hStructList, LVM_DELETEALLITEMS, 0, 0);
    SendMessageA(m_hNPCList, LVM_DELETEALLITEMS, 0, 0);
    SendMessageA(m_hRequestList, LVM_DELETEALLITEMS, 0, 0);

    std::string owner;
    short ratio;
    __int64 tax;
    UserDataReadText(message, owner);
    UserDataRead(message, ratio);
    UserDataRead(message, tax);
    // The shard manager writes the introduction and its modification permission here. The original
    // page does not read them, takes the rest of the answer from the wrong place and leaves its
    // Introduction box (1193) empty. A fortress without a record has neither field
    // (AQ_SiegeDataSelector::WriteFortressData sends the text below as its owner).
    std::string introduction;
    if (owner != "(ERROR: !!!PATCH_WARNING!!!)")
    {
        BYTE modification;
        UserDataReadText(message, introduction);
        UserDataRead(message, modification);
    }
    SetItemText(1099, owner.c_str());
    SetItemInt(1114, ratio, true);
    char number[64];
    sprintf_s(number, sizeof(number), "%I64d", tax);
    SetItemText(1115, number);
    SetItemText(1193, introduction.c_str());

    DWORD members;
    UserDataRead(message, members);
    for (DWORD index = 0; index < members; ++index)
    {
        std::string member;
        BYTE authority;
        UserDataReadText(message, member);
        UserDataRead(message, authority);
        const char* role = "Unknown";
        switch (authority)
        {
        case 1: role = "Commander"; break;
        case 2: role = "Vice Commander"; break;
        case 4: role = "Officer"; break;
        case 8: role = "Manufacturer"; break;
        case 16: role = "Tamer"; break;
        case 32: role = "Engineer"; break;
        }
        const int row = UserDataAppendRow(m_hMemberList);
        ListView_SetItemTextF(m_hMemberList, row, 0, "%d", row);
        ListView_SetItemTextF(m_hMemberList, row, 1, "%s", role);
        ListView_SetItemTextF(m_hMemberList, row, 2, "%s", member.c_str());
    }

    DWORD towers;
    UserDataRead(message, towers);
    for (DWORD index = 0; index < towers; ++index)
    {
        DWORD id;
        UserDataRead(message, id);
        const int row = UserDataAppendRow(m_hStructList);
        ListView_SetItemTextF(m_hStructList, row, 0, "%d", row);
        std::string name;
        int level = 0;
        CRefDataMgr* refs = GetRefDataMgr();
        if (refs)
        {
            CRefDataMap<RefObjChar>::const_iterator it = refs->m_mapChar.find(id);
            if (it != refs->m_mapChar.end() && it->second)
            {
                name = it->second->m_strObjName128;
                level = it->second->m_dwLvl;
            }
        }
        ListView_SetItemTextF(m_hStructList, row, 1, "%s", name.c_str());
        ListView_SetItemTextF(m_hStructList, row, 2, "%d", level);
    }
    BYTE hired;
    UserDataRead(message, hired);
    static const char* const npcs[] = { "Siege Battle Manager", "Siege Smith", "Siege Tamer" };
    for (unsigned index = 0; index < _countof(npcs); ++index)
    {
        if (hired & (1 << index))
        {
            const int row = UserDataAppendRow(m_hNPCList);
            ListView_SetItemTextF(m_hNPCList, row, 0, "%d", row);
            ListView_SetItemTextF(m_hNPCList, row, 1, "%s", npcs[index]);
        }
    }

    DWORD requests;
    UserDataRead(message, requests);
    for (DWORD index = 0; index < requests; ++index)
    {
        BYTE kind;
        std::string guild;
        UserDataRead(message, kind);
        UserDataReadText(message, guild);
        const int row = UserDataAppendRow(m_hRequestList);
        ListView_SetItemTextF(m_hRequestList, row, 0, "%d", row);
        ListView_SetItemTextF(m_hRequestList, row, 1, "%s", kind ? "Defense" : "Offense");
        ListView_SetItemTextF(m_hRequestList, row, 2, "%s", guild.c_str());
    }
}
