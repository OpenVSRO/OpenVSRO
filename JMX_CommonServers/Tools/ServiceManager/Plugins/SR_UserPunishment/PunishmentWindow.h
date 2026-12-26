#pragma once

#include <windows.h>
#include <sqltypes.h>
#include <list>
#include <string>

#include "ServerFramework/ServerBody.h"
#include "ServerFramework/Win32Dialog.h"
#include "PunishmentMail.h"
#include "PunishmentTemplateList.h"

class CMsg;

namespace ServerFramework
{
class CMassiveMsg;
}

// Opcodes of the punishment page's conversation with the division manager.
enum
{
    UP_OP_QUERY_PUNISHMENT_REQ  = 0x7407,   // string user ID
    UP_OP_PUNISHMENT_JOB_REQ    = 0x7408,   // massive, sent to the division manager's session
    UP_OP_QUERY_PUNISHMENT_ACK  = 0xB407,   // massive
    UP_OP_PUNISHMENT_JOB_ACK    = 0xB408,
};

// The job of 0x7408.
enum
{
    UP_PUNISHMENT_JOB_REGISTER  = 0,
    UP_PUNISHMENT_JOB_UPDATE    = 1,
};

// _Punishment.Status.
enum
{
    UP_PUNISHMENT_EXECUTING         = 0,
    UP_PUNISHMENT_DELETED_FOR_UPDATE = 1,
    UP_PUNISHMENT_UPDATED           = 2,
    UP_PUNISHMENT_EXPIRED           = 4,
};

// The states of the page's buttons (SetState).
enum
{
    UP_STATE_INITIAL            = 0,
    UP_STATE_QUERYING           = 1,
    UP_STATE_QUERY_OK           = 2,
    UP_STATE_QUERY_FAILED       = 3,
    UP_STATE_NEW                = 4,
    UP_STATE_REGISTERING        = 5,
    UP_STATE_REGISTERED         = 6,
    UP_STATE_REGISTER_FAILED    = 7,
    UP_STATE_UPDATING           = 8,
    UP_STATE_UPDATED            = 9,
    UP_STATE_UPDATE_FAILED      = 10,
    UP_STATE_EDIT               = 11,   // a row that can be updated is selected
    UP_STATE_VIEW               = 12,   // another row is selected
    UP_STATE_NO_ROW             = 13,
    UP_STATE_INVALID_JOB        = 14,
};

#pragma pack(push, 1)
// A row of _Punishment as 0xB407 sends it (0x84C bytes, operator new; the item data of its log
// row).
struct UP_PUNISHMENT_ROW
{
    DWORD               dwSerialNo;         // +0
    DWORD               dwUserJID;          // +4
    BYTE                byType;             // +8
    char                szExecutor[128];    // +9
    WORD                wShardID;           // +89
    char                szCharName[64];     // +8B
    char                szCharInfo[256];    // +CB
    char                szPosInfo[64];      // +1CB
    char                szGuide[512];       // +20B
    char                szDescription[1024];// +40B
    TIMESTAMP_STRUCT    RaiseTime;          // +80B
    TIMESTAMP_STRUCT    BlockStartTime;     // +81B
    TIMESTAMP_STRUCT    BlockEndTime;       // +82B
    TIMESTAMP_STRUCT    PunishTime;         // +83B
    BYTE                byStatus;           // +84B
};
#pragma pack(pop)

typedef std::list<UP_PUNISHMENT_ROW*> UPPunishmentRowList;

class __single_inheritance CPunishmentWindow;

// Handler of a division manager message: pMsg, or pMassive (pMsg NULL) for a massive message.
typedef void (CPunishmentWindow::*PFN_UP_PUNISHMENT_HANDLER)(CMsg* pMsg,
                                                             ServerFramework::CMassiveMsg* pMassive);

// The page "Punishment" (vftable 0x10078074, 18 slots, 0x40118 bytes): the dialog 102 with the
// account (JID, name, phones, mail), the punishment fields, the log of the account's punishments,
// the duration helpers and the mail. It replaces only the destructor of CWin32Dialog. Every
// second the executor (the logged-in user) and the sentence time (now) are refreshed.
class CPunishmentWindow : public ServerFramework::CWin32Dialog
{
public:
    // 0x10003DB0
    CPunishmentWindow();
    // 0x10003EB0 (deleting 0x10003E90)
    virtual ~CPunishmentWindow();

    // 0x10003F70: the dialog (owner: hParent), its handlers, the log columns, the types and
    // shards, the timer, the mail and its templates.
    bool Create(HINSTANCE hInstance, HWND hParent);
    // 0x10004340: calls the handler of the opcode. False when it has none.
    bool OnMsg(CMsg* pMsg, ServerFramework::CMassiveMsg* pMassive);

    LRESULT OnSize(WPARAM wParam, LPARAM lParam);           // 0x10004390 WM_SIZE
    LRESULT OnQuery(WPARAM wParam, LPARAM lParam);          // 0x100043A0 "Query"
    LRESULT OnNew(WPARAM wParam, LPARAM lParam);            // 0x10005440 "New"
    LRESULT OnRegister(WPARAM wParam, LPARAM lParam);       // 0x10005480 "Register"
    LRESULT OnUpdate(WPARAM wParam, LPARAM lParam);         // 0x10005AE0 "Update"
    LRESULT OnTimer(WPARAM wParam, LPARAM lParam);          // 0x100062C0 WM_TIMER
    LRESULT OnNotify(WPARAM wParam, LPARAM lParam);         // 0x100064B0 WM_NOTIFY
    LRESULT OnSetDuration(WPARAM wParam, LPARAM lParam);    // 0x10006550 "Set Duration"
    LRESULT OnSetInfiniteDuration(WPARAM wParam, LPARAM lParam);    // 0x10006610
    LRESULT OnSendMail(WPARAM wParam, LPARAM lParam);       // 0x10006680 "Send EMail"
    LRESULT OnTemplateChange(WPARAM wParam, LPARAM lParam); // 0x10006AD0 template (hidden)

    // 0x10004510: massive {BYTE result; 1: DWORD JID (-1: no account); 5 strings, (BYTE 1, the
    // row)..., BYTE 0}.
    void OnQueryPunishmentAck(CMsg* pMsg, ServerFramework::CMassiveMsg* pMassive);
    // 0x10006310: {BYTE result, BYTE job; 2: BYTE error}.
    void OnPunishmentJobAck(CMsg* pMsg, ServerFramework::CMassiveMsg* pMassive);

private:
    // 0x10004CC0: frees the rows, empties the log and the fields.
    void ClearPunishments();
    // 0x10004DA0: empties the punishment fields.
    void ClearFields();
    // 0x10004ED0: the row into the fields.
    void ShowPunishment(const UP_PUNISHMENT_ROW* pRow);
    // 0x10005200: the buttons for the state (UP_STATE_*).
    void SetState(int nState);
    // 0x10005300: the punishment fields on or off.
    void EnableFields(BOOL bEnable);
    // 0x100064E0: the selected log row into the fields.
    int OnSelectPunishment();
    // Inlined in OnRegister and OnUpdate: the massive 0x7408 of the fields to the division
    // manager.
    void SendPunishmentJob(BYTE byJob, DWORD dwSerialNo, DWORD dwUserJID, BYTE byType,
                           CERT_SHARD* pShard);

public:
    HWND                        m_hType;            // +7C  1004
    HWND                        m_hShard;           // +80  1014
    HWND                        m_hLog;             // +84  1002
    HWND                        m_hMailTemplate;    // +88  1041
    PFN_UP_PUNISHMENT_HANDLER   m_aHandler[0xFFFF]; // +8C
    UPPunishmentRowList         m_listRow;          // +40088
    std::string                 m_strUserID;        // +40094 of the last query
    DWORD                       m_dw400B0;          // +400B0 set to 0, never read
    DWORD                       m_bNew;             // +400B4 "New" was pressed
    CPunishmentMail             m_Mail;             // +400B8
    HWND                        m_hTemplate;        // +400F8 1052, never set
    CPunishmentTemplateList     m_TemplateList;     // +400FC
};
