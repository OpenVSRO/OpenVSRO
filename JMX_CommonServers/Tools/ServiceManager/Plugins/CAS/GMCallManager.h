#pragma once

#include <windows.h>
#include <map>
#include <string>

class CMsg;
class CGMCallDlg;

namespace ServerFramework
{
class CMassiveMsg;
}

typedef std::map<DWORD, CGMCallDlg*> GMCallDlgMap;

// The GM calls of the console (0x18 bytes, no RTTI; the static object 0x10114238, its pointer
// 0x101143E0): their chat dialogs, waiting for the user's answer (by the character's JID) and
// registered (by the session of the division manager). The process page and the direct GM call
// page invite a user (Invite, 0x7416 {0}); the answers 0xB416 and the notifications 0x3417 open,
// feed and close the dialogs; when a session ends its chat is saved (0x7418).
class CGMCallManager;

// Its lifetime encloses the two maps. The base has no instance fields.
class CGMCallManagerRegistration
{
protected:
    CGMCallManagerRegistration();
    ~CGMCallManagerRegistration();

public:
    static CGMCallManager* s_pInstance;     // 0x101143E0
};

class CGMCallManager : public CGMCallManagerRegistration
{
public:
    // 0x10005190 (the dynamic initializer of the static object): keeps itself in s_pInstance.
    CGMCallManager();
    // 0x10005260 (registered with atexit): Clear, and s_pInstance 0.
    ~CGMCallManager();

    // 0x10002170
    static CGMCallManager* GetInstance();

    // 0x100052F0: deletes every dialog, waiting or registered.
    void Clear();
    // 0x10005570: the dialog of the session, NULL when there is none.
    CGMCallDlg* Find(DWORD dwSessionID);
    // 0x100055C0: the dialog of the session, if any, says that the session has ended and closes.
    void Close(DWORD dwSessionID);
    // 0x10005610: deletes the dialog of the session (CAS_WM_REMOVE_GMCALL of a destroyed
    // dialog).
    void Remove(DWORD dwSessionID);
    // 0x100058A0: a new waiting dialog for the character and the invitation 0x7416 {0, JID}.
    bool Invite(const std::string& strCharName, WORD wShardID, HINSTANCE hInstance,
                DWORD dwCASSerial, DWORD dwJID);
    // 0x10005920: a new dialog waiting for the answer of the character dwJID; false (and a log
    // line) when the character already has one.
    bool AddWaiting(HINSTANCE hInstance, DWORD dwCASSerial, WORD wShardID,
                    const std::string& strCharName, DWORD dwJID);

    // 0x10005BF0: 0xB416 {BYTE operation, BYTE result, ...}.
    void OnGMCallAck(CMsg* pMsg);
    // 0x10005F00: 0x3417 {BYTE event, DWORD session, [string text]}.
    void OnGMCallNotify(CMsg* pMsg);

    // 0x10005480: the log line of a failed operation of 0xB416.
    static void LogFailure(BYTE byOperation);
    // 0x10005680: the chat of the dialog (its lines, 4000 characters at most) to the division
    // manager: the massive 0x7418 {DWORD CAS serial, WORD shard, string character, string chat}.
    static void SaveChatLog(CGMCallDlg* pDlg);
    // 0x10005A50: 0xB418 {BYTE result, WORD shard, string character} (massive).
    static void OnSaveChatLogAck(ServerFramework::CMassiveMsg* pMassive);

public:
    GMCallDlgMap    m_mapSession;   // +0   registered, by session
    GMCallDlgMap    m_mapWaiting;   // +C   waiting for the user, by JID
};

C_ASSERT(FIELD_OFFSET(CGMCallManager, m_mapWaiting) == 0xC);
C_ASSERT(sizeof(CGMCallManager) == 0x18);
