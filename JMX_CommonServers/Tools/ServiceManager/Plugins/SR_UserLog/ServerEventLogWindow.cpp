#include "SR_UserLog.h"

#include <commctrl.h>
#include <set>
#include <stdlib.h>
#include "BSLib/Util/DateTimeUtil.h"
#include "Common/Framework/MassiveMsg.h"
#include "Tools/ServiceManager/Plugins/Common/PluginUtil.h"
#include "Tools/ServiceManager/Plugins/Common/RefDataParser2.h"
#include "resource.h"

using namespace ServerFramework;

namespace
{
const WORD ServerEventRelay = 0x7203;
const WORD ServerEventRequest = 0x4018;
const WORD ServerEventReply = 0x8018;
const int ServerEventPageSize = 50;

// 0x10031CF0 (file loader), 0x10030240 (numeric record), 0x10031080 (ordered enumeration).
bool PopulateEvents(HWND hCombo)
{
    CRefDataParser parser;
    if (!parser.Open("SR_GameRefData\\RefServerEventID.txt"))
        return false;

    std::set<DWORD> events;
    std::string strID;
    while (parser.Next(strID))
        events.insert((DWORD)atol(strID.c_str()));

    SMCReferenceText text;
    SMC_LoadReferenceText("SR_GameRefData\\TextDataName.txt", text);
    SMC_LoadReferenceText("SR_GameRefData\\TextUISystem.txt", text);
    SMC_LoadReferenceText("SR_GameRefData\\TextQuest.txt", text);
    for (std::set<DWORD>::const_iterator it = events.begin(); it != events.end(); ++it)
    {
        // 0x1002244D forms the localization key from the event ID.
        char szKey[64];
        sprintf_s(szKey, "SN_SERVER_EVENT_MISSION_%d", (int)*it);
        ComboBox_AddStringFmtWithData(hCombo, *it, "%s", SMC_FindReferenceText(text, szKey));
    }
    SendMessageA(hCombo, CB_SETCURSEL, 0, 0);
    return true;
}

const char* EventTypeName(BYTE byType)
{
    const char* const types[] = {"UnknownLogType", "Start!", "End!", "Completion", "Reward"};
    return types[byType < _countof(types) ? byType : 0];
}
}

// 0x10022140
CServerEventLogWindow::CServerEventLogWindow()
    : m_bWaiting(false), m_dwSentAt(0), m_dwLastID(0), m_dwEventID(0), m_wShardID(0),
      m_byCategory(0)
{
}

// 0x10022230
CServerEventLogWindow::~CServerEventLogWindow()
{
}

// 0x100222F0
bool CServerEventLogWindow::Create(HINSTANCE hInstance, HWND hParent)
{
    if (!CWin32Dialog::Create(hInstance, 107, hParent))
        return false;

    const HWND hList = GetItem(IDC_1007);
    const HWND hShard = GetItem(IDC_1038);
    const HWND hCategory = GetItem(IDC_1040);
    SendMessageA(hList, LVM_SETEXTENDEDLISTVIEWSTYLE, 0, LVS_EX_FULLROWSELECT | LVS_EX_GRIDLINES | LVS_EX_HEADERDRAGDROP);
    const CertShardList* pShards = g_pSMArch->GetShardList();
    for (CertShardList::const_iterator it = pShards->begin(); it != pShards->end(); ++it)
    {
        const CERT_SHARD& shard = **it;
        ComboBox_AddStringFmtWithData(hShard, shard.wID, "%s", shard.szName);
    }
    SendMessageA(hShard, CB_SETCURSEL, 0, 0);
    if (!PopulateEvents(GetItem(IDC_1039)))
    {
        SMLog(SM_LOG_FATAL, "CGameRefData::GetInstance NULL!!! at the ServerEventLog");
        return false;
    }
    ComboBox_AddStringFmtWithData(hCategory, 0, "%s", "Start And End");
    ComboBox_AddStringFmtWithData(hCategory, 1, "%s", "Completion");
    ComboBox_AddStringFmtWithData(hCategory, 2, "%s", "Reward");
    ComboBox_AddStringFmtWithData(hCategory, 255, "%s", "All");
    SendMessageA(hCategory, CB_SETCURSEL, 0, 0);
    ListView_InsertColumnA_2(hList, 0, "ID", 100, LVCFMT_LEFT);
    ListView_InsertColumnA_2(hList, 1, "Time", 200, LVCFMT_LEFT);
    ListView_InsertColumnA_2(hList, 2, "ServerEventID", 200, LVCFMT_LEFT);
    ListView_InsertColumnA_2(hList, 3, "LogType", 200, LVCFMT_LEFT);
    ListView_InsertColumnA_2(hList, 4, "Description", 400, LVCFMT_LEFT);
    EnableItem(IDC_1000, false);
    AddAnchor(hList, 0xF);
    InsertMsgHandler(WM_SIZE, &CServerEventLogWindow::OnSize);
    InsertCommandHandler(IDC_1041, &CServerEventLogWindow::OnQuery);
    InsertCommandHandler(IDC_1000, &CServerEventLogWindow::OnMore);
    InsertCommandHandler(IDC_1042, &CServerEventLogWindow::OnCopy);
    return true;
}

// 0x10022860
LRESULT CServerEventLogWindow::OnSize(WPARAM, LPARAM)
{
    LayoutAnchors();
    return 0;
}

// 0x10022870
LRESULT CServerEventLogWindow::OnQuery(WPARAM, LPARAM)
{
    EnableItem(IDC_1000, false);
    ListView_DeleteAllItems(GetItem(IDC_1007));
    const std::string strBegin = DateTimePicker_FormatDateTimeString(GetItem(IDC_1002), GetItem(IDC_1003));
    m_strEnd = DateTimePicker_FormatDateTimeString(GetItem(IDC_1004), GetItem(IDC_1005));
    m_byCategory = (BYTE)ComboBox_GetCurSelData(GetItem(IDC_1040));
    if (!m_bWaiting || GetTickCount() - m_dwSentAt >= 5000)
    {
        m_wShardID = (WORD)ComboBox_GetCurSelData(GetItem(IDC_1038));
        m_dwEventID = (WORD)ComboBox_GetCurSelData(GetItem(IDC_1039));
    }
    SendQuery(0, strBegin);
    return 0;
}

// 0x10022BD0
LRESULT CServerEventLogWindow::OnMore(WPARAM, LPARAM)
{
    SendQuery(m_dwLastID, m_strLastTime);
    return 0;
}

// Shared request body from 0x10022870 and 0x10022BD0.
void CServerEventLogWindow::SendQuery(DWORD dwAfterID, const std::string& strBegin)
{
    const DWORD dwElapsed = GetTickCount() - m_dwSentAt;
    if (m_bWaiting && dwElapsed < 5000)
    {
        SMLog(SM_LOG_WARNING, "blocked. wait for response or timeout[%d]", -(int)dwElapsed - 120);
        return;
    }
    m_bWaiting = false;
    EnableItem(IDC_1000, false);
    if (!m_dwEventID || !m_wShardID)
    {
        SMLog(SM_LOG_WARNING, "please type Server Event Name or select shard");
        return;
    }

    const CERT_SHARD* pShard = g_pSMArch->FindShard(m_wShardID);
    const SERVER_BODY* pManager = pShard ? g_pSMArch->FindServerBody(pShard->wManagerID) : NULL;
    if (!pManager)
    {
        SMLog(SM_LOG_FATAL, "Not found Shard[%d]", m_wShardID);
        return;
    }
    if (pManager->nState != 4 && pManager->nState != SM_BODY_STATE_RUNNING)
    {
        SMLog(SM_LOG_WARNING, "plz launch ShardManager[%d]", pShard->wManagerID);
        return;
    }
    CMsg* pRequest = g_pSMNet->AllocMsg(ServerEventRelay);
    *pRequest << pShard->wManagerID << ServerEventRequest << dwAfterID << m_dwEventID
              << m_byCategory << strBegin << m_strEnd;
    g_pSMNet->SendMsg(pRequest);
    m_bWaiting = true;
    m_dwSentAt = GetTickCount();
}

// 0x10022E00
LRESULT CServerEventLogWindow::OnCopy(WPARAM, LPARAM)
{
    ListView_CopyAllToClipboard(GetItem(IDC_1007), 5);
    SMLog(SM_LOG_NOTIFY, "log data copy to clipboard");
    return 0;
}

// 0x10022800
bool CServerEventLogWindow::OnMsg(CMsg* pMsg, CMassiveMsg* pMassive)
{
    if (pMsg || (pMassive && pMassive->GetOpcode() != ServerEventReply))
        return false;
    if (pMassive)
        ReadReply(*pMassive);
    return true;
}

// 0x10022E30 (reply), 0x100230B0 (row).
void CServerEventLogWindow::ReadReply(CMassiveMsg& reply)
{
    m_bWaiting = false;
    BYTE byStatus;
    reply >> byStatus;
    if (byStatus == 2)
    {
        SMLog(SM_LOG_WARNING, "query ServerEventLog failed");
        return;
    }

    BYTE byCategory, byCount;
    reply >> byCategory >> byCount;
    const HWND hList = GetItem(IDC_1007);
    for (unsigned i = 0; i < byCount; ++i)
    {
        TIMESTAMP_STRUCT time;
        // Not in the original (fix): the ShardManager writes ServerEventID with 4 bytes
        // (AQServerEvent.cpp) and this window sends it with 4 bytes; the original read 1, so every
        // row after the first was misread and a non-empty log ended in the MassiveMsg assertion.
        DWORD dwEventID;
        BYTE byType;
        std::string strDescription;
        reply >> m_dwLastID >> time >> dwEventID >> byType;
        ReadMassiveString(&reply, strDescription);
        const int nRow = (int)ListView_AppendItemText(hList, "", 0);
        ListView_SetItemTextF(hList, nRow, 0, "%d", (int)m_dwLastID);
        ListView_SetItemTextF(hList, nRow, 1, "%s", Timestamp_Format(&time).c_str());
        ListView_SetItemTextF(hList, nRow, 2, "%d", (int)dwEventID);
        ListView_SetItemTextF(hList, nRow, 3, "%s", EventTypeName(byType));
        ListView_SetItemTextF(hList, nRow, 4, "%s", strDescription.c_str());
    }
    if (byCount)
        ReadMassiveString(&reply, m_strLastTime);
    EnableItem(IDC_1000, byCount >= ServerEventPageSize);
    SMLog(SM_LOG_NOTIFY, "^2%d^0 log found", byCount);
}
