#include "SR_UserLog.h"
#include "CashLogWindow.h"

#include <commctrl.h>
#include "BSLib/Util/DateTimeUtil.h"
#include "Common/Framework/MassiveMsg.h"
#include "Tools/ServiceManager/Plugins/Common/PluginUtil.h"
#include "resource.h"

using namespace ServerFramework;

namespace
{
const WORD CashRelay = 0x7203;
const WORD CashRequest = 0x400B;
const WORD CashReply = 0x800B;
const int CashPageSize = 100;

#pragma pack(push, 1)
struct CashRow
{
    TIMESTAMP_STRUCT time;
    char szItemCode[128];
    int nUnitPrice;
    DWORD dwIP;
    BYTE abRemaining[8];
};
#pragma pack(pop)
C_ASSERT(sizeof(CashRow) == 160);

// 0x100025D0
std::string CashDate(const TIMESTAMP_STRUCT& time)
{
    char szTime[64];
    sprintf_s(szTime, "%04d-%d-%02d %02d:%02d:%02d",
              time.year, time.month, time.day, time.hour, time.minute, time.second);
    return szTime;
}

std::string CashMinute(const TIMESTAMP_STRUCT& time)
{
    char szTime[64];
    sprintf_s(szTime, "%d-%d-%d %02d:%02d", time.year, time.month, time.day, time.hour, time.minute);
    return szTime;
}
}

// 0x10001010
CCashLogWindow::CCashLogWindow() : m_bWaiting(false), m_wManagerID(0)
{
}

// 0x100011D0
CCashLogWindow::~CCashLogWindow()
{
}

// 0x10001320. CMainWindow has no published Cash tab in this executable.
bool CCashLogWindow::Create(HINSTANCE hInstance, HWND hParent)
{
    if (!CWin32Dialog::Create(hInstance, 105, hParent))
        return false;
    const HWND hList = GetItem(IDC_1026);
    const HWND hShard = GetItem(IDC_1018);
    SendMessageA(hList, LVM_SETEXTENDEDLISTVIEWSTYLE, 0, LVS_EX_FULLROWSELECT);
    AddAnchor(hList, 0xF);
    const char* const names[] = {"Date", "UserName", "ItemName", "Shard", "Count", "PriceSilk", "IP"};
    const int widths[] = {120, 150, 200, 150, 50, 50, 100};
    for (size_t i = 0; i < _countof(names); ++i)
        ListView_InsertColumnA_2(hList, (int)i, names[i], widths[i], LVCFMT_LEFT);
    const CertShardList* pShards = g_pSMArch->GetShardList();
    for (CertShardList::const_iterator it = pShards->begin(); it != pShards->end(); ++it)
    {
        const CERT_SHARD& shard = **it;
        ComboBox_AddStringFmtWithData(hShard, shard.wManagerID, "%s", shard.szName);
    }
    SendMessageA(hShard, CB_SETCURSEL, 0, 0);
    InsertMsgHandler(WM_SIZE, &CCashLogWindow::OnSize);
    InsertCommandHandler(IDC_1025, &CCashLogWindow::OnQuery);
    InsertCommandHandler(IDC_1023, &CCashLogWindow::OnMore);
    InsertCommandHandler(IDC_1024, &CCashLogWindow::OnCopy);
    return true;
}

LRESULT CCashLogWindow::OnSize(WPARAM, LPARAM)
{
    LayoutAnchors();
    return 0;
}

// 0x10001690
LRESULT CCashLogWindow::OnQuery(WPARAM, LPARAM)
{
    if (m_bWaiting)
    {
        SMLog(SM_LOG_WARNING, "blocked. wait for response");
        return 0;
    }
    m_wManagerID = (WORD)ComboBox_GetCurSelData(GetItem(IDC_1018));
    m_strUser = GetItemText(IDC_1017);
    m_strShard = GetItemText(IDC_1018);
    m_strFrom = DateTimePicker_FormatDateTimeString(GetItem(IDC_1019), GetItem(IDC_1020));
    m_strEnd = DateTimePicker_FormatDateTimeString(GetItem(IDC_1021), GetItem(IDC_1022));
    m_Purchases.clear();
    ListView_DeleteAllItems(GetItem(IDC_1026));
    SendQuery();
    return 0;
}

// 0x10001D30
LRESULT CCashLogWindow::OnMore(WPARAM, LPARAM)
{
    if (m_bWaiting)
        SMLog(SM_LOG_WARNING, "blocked. wait for response");
    else
        SendQuery();
    return 0;
}

void CCashLogWindow::SendQuery()
{
    CMsg* pRequest = g_pSMNet->AllocMsg(CashRelay);
    *pRequest << m_wManagerID << CashRequest << m_strUser << m_strFrom << m_strEnd;
    g_pSMNet->SendMsg(pRequest);
    m_bWaiting = true;
}

// 0x10001970
LRESULT CCashLogWindow::OnCopy(WPARAM, LPARAM)
{
    const HWND hList = GetItem(IDC_1026);
    if (ListView_GetItemCount(hList))
    {
        ListView_CopyAllToClipboard(hList, 7);
        SMLog(SM_LOG_NOTIFY, "log data copy to clipboard");
    }
    else
        SMLog(SM_LOG_WARNING, "there is no data to copy to clipboard");
    return 0;
}

bool CCashLogWindow::OnMsg(CMsg* pMsg, CMassiveMsg* pMassive)
{
    if (pMsg || (pMassive && pMassive->GetOpcode() != CashReply))
        return false;
    if (pMassive)
        ReadReply(*pMassive);
    return true;
}

// 0x10001E60, 0x100021C0 and 0x10002400
void CCashLogWindow::ReadReply(CMassiveMsg& reply)
{
    m_bWaiting = false;
    BYTE byStatus;
    reply >> byStatus;
    if (byStatus == 2)
    {
        SMLog(SM_LOG_FATAL, "query error : ^2db query failed");
        return;
    }
    BYTE byMore;
    int nRows = 0;
    std::string strLastMinute;
    for (reply >> byMore; byMore; reply >> byMore)
    {
        CashRow row;
        reply >> row;
        row.szItemCode[_countof(row.szItemCode) - 1] = '\0';
        strLastMinute = CashMinute(row.time);
        const Purchases::key_type key(strLastMinute, row.szItemCode);
        Purchase& purchase = m_Purchases[key];
        if (!purchase.nCount)
        {
            purchase.time = row.time;
            purchase.dwIP = row.dwIP;
        }
        ++purchase.nCount;
        purchase.nPrice = purchase.nCount * row.nUnitPrice;
        ++nRows;
    }
    const bool bHasMore = nRows >= CashPageSize && strLastMinute != m_strFrom;
    if (bHasMore)
    {
        m_strFrom = strLastMinute;
        for (Purchases::iterator it = m_Purchases.begin(); it != m_Purchases.end();)
        {
            Purchases::iterator current = it++;
            if (current->first.first == m_strFrom)
                m_Purchases.erase(current);
        }
    }
    // A repeated full page disables "Query More" (the original targets IDC_1008, which Cash Log
    // does not have).
    if (nRows >= CashPageSize && !bHasMore)
        EnableItem(IDC_1023, false);
    else
        EnableItem(IDC_1023, bHasMore);
    const HWND hList = GetItem(IDC_1026);
    ListView_DeleteAllItems(hList);
    for (Purchases::const_iterator it = m_Purchases.begin(); it != m_Purchases.end(); ++it)
    {
        const Purchase& purchase = it->second;
        const DWORD dwIP = purchase.dwIP;
        const int n = (int)ListView_AppendItemText(hList, "", 0);
        ListView_SetItemTextF(hList, n, 0, "%s", CashDate(purchase.time).c_str());
        ListView_SetItemTextF(hList, n, 1, "%s", m_strUser.c_str());
        ListView_SetItemTextF(hList, n, 2, "%s", it->first.second.c_str());
        ListView_SetItemTextF(hList, n, 3, "%s", m_strShard.c_str());
        ListView_SetItemTextF(hList, n, 4, "%d", purchase.nCount);
        ListView_SetItemTextF(hList, n, 5, "%d", purchase.nPrice);
        ListView_SetItemTextF(hList, n, 6, "%u.%u.%u.%u",
                              dwIP & 0xFF, (dwIP >> 8) & 0xFF, (dwIP >> 16) & 0xFF, dwIP >> 24);
    }
}
