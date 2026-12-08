#pragma once

#include <winsock2.h>
#include <windows.h>
#include <map>
#include <string>

#include "ServerFramework/OverlapJob.h"

namespace ServerFramework
{
class CMassiveMsg;
class CServerProcessBase;
}

// The CAS chat sessions (a chat between a GM and a user, 0x6315 relayed to the user's body and
// 0x3417 sent to the user's session). Only the static manager is built at start and destroyed
// at exit: none of the functions that open, use or close a session (0x455B20..0x4560B0, and the
// session's constructor 0x4553A0 and send functions 0x4554A0..0x4557F0) is referenced anywhere
// in the executable. They are kept by /OPT:NOREF and ported for that (CASChat.cpp); nothing of
// the rewrite calls them either.

// A chat session (0x34 bytes, operator new).
struct CASChatSession
{
    // CASChatSession_ctor (0x4553A0): state 2.
    CASChatSession(ServerFramework::CServerProcessBase* pProcess, DWORD dwChatID,
                   DWORD dwOwnerKey, WORD wTargetBody, DWORD dwSessionID,
                   const std::string& strText);

    // Obj::GetField_0x8_39 (0x455380) / Obj::GetField_0xC_2 (0x455390)
    DWORD GetChatID();
    DWORD GetOwnerKey();

    // 0x6315 {owner key, BYTE 1, chat ID, string} to the target body; state 0 (0x4554A0).
    bool SendOpen();
    // 0x3417 {BYTE 0, chat ID} to the user; state 1 (0x455540).
    void SendOpenToUser();
    // 0x3417 {BYTE 1, chat ID}; state 2 (0x4555B0).
    void SendCloseToUser();
    // 0x6315 {owner key, BYTE 3, chat ID}; state 2 (0x455620).
    bool SendClose();
    // 0x3417 {BYTE 2, chat ID}; state 2 (0x4556B0).
    void SendClosedToUser();
    // 0x6315 {owner key, BYTE 2, chat ID, WORD lstrlenA, text} (0x455720).
    bool SendTextFromGM(const std::string& strText);
    // 0x3417 {BYTE 3, chat ID, text} (0x4557F0).
    void SendTextToUser(const std::string& strText);

    ServerFramework::CServerProcessBase* pProcess;  // +0   the manager's process (relays)
    DWORD       dwState;        // +4   2 created or closed, 0 open relayed, 1 open sent
    DWORD       dwChatID;       // +8   from the manager's ID pool
    DWORD       dwOwnerKey;     // +C   key of the manager's owner map, relay context
    WORD        wTargetBody;    // +10
    DWORD       dwSessionID;    // +14  the user's session
    std::string strText;        // +18
    // CASChatSession_dtor (0x455430) is the string's destruction.
};

C_ASSERT(FIELD_OFFSET(CASChatSession, wTargetBody) == 0x10);
C_ASSERT(FIELD_OFFSET(CASChatSession, strText) == 0x18);
C_ASSERT(sizeof(CASChatSession) == 0x34);

// CASChat_Helper_40B650: WORD length, then the characters (none for an empty string).
ServerFramework::CMassiveMsg* CASChat_WriteString(ServerFramework::CMassiveMsg* pMsg,
                                                  const std::string& str);

// The manager (0x48 bytes, the static object 0x59AFD0).
class CCASChatManager
{
public:
    // CASChatMgr_DynInit (0x455870): IDs 0..999.
    CCASChatManager();
    // CASChatMgr_AtExit (0x455990): deletes the sessions.
    ~CCASChatManager();

    // Obj::SetField_0x2C (0x455B10)
    void SetProcess(ServerFramework::CServerProcessBase* pProcess);
    // CASChatMgr_Find (0x455B20): NULL (and a log line) for an unknown chat.
    CASChatSession* Find(DWORD dwChatID);
    // CASChatMgr_Create (0x455B90): new session with the next ID, in both maps.
    CASChatSession* Create(DWORD dwOwnerKey, WORD wTargetBody, DWORD dwSessionID,
                           const std::string& strText);
    // CASChatMgr_Remove (0x455C60): deletes the session, frees its ID.
    void Remove(DWORD dwChatID);
    // CASChatMgr_HasSession (0x455D70)
    bool HasOwner(DWORD dwOwnerKey);
    // CASChatMgr_GetSessionID (0x455DB0): chat ID of the owner key, -1 when none.
    DWORD FindChatID(DWORD dwOwnerKey);
    // CASChatMgr_CloseByOwner (0x455E10): closes the chats of a user session.
    void CloseAllOfSession(DWORD dwSessionID);
    // CASChatMgr_CloseBySession (0x455F20): closes the owner key's chat from the user side.
    void CloseByOwnerKey(DWORD dwOwnerKey);
    // 0x455F70: a new chat, relayed to the target body; false if the owner has one.
    bool Open(DWORD dwOwnerKey, WORD wTargetBody, DWORD dwSessionID, const std::string& strText,
              DWORD* pdwChatID);
    // 0x455FC0: tells the user the chat is open.
    bool OpenToUser(DWORD dwChatID);
    // 0x455FF0 / CASChatMgr_CloseFromGM (0x456020) / CASChatMgr_CloseFromUser (0x456050): close
    // notice (to the user, to the body, to the user as "closed"), then Remove.
    bool CloseToUser(DWORD dwChatID);
    bool CloseFromGM(DWORD dwChatID);
    bool CloseFromUser(DWORD dwChatID);
    // 0x456080: the GM's text to the target body.
    bool SendTextFromGM(DWORD dwChatID, const std::string& strText);
    // CASChatMgr_SendTextToUser (0x4560B0)
    bool SendTextToUser(DWORD dwChatID, const std::string& strText);

public:
    ServerFramework::COverlapJobIDPool      m_IDPool;       // +0
    ServerFramework::CServerProcessBase*    m_pProcess;     // +2C  never set
    std::map<DWORD, DWORD>                  m_mapOwner;     // +30  owner key -> chat ID
    std::map<DWORD, CASChatSession*>        m_mapSession;   // +3C  chat ID -> session
};

C_ASSERT(FIELD_OFFSET(CCASChatManager, m_pProcess) == 0x2C);
C_ASSERT(FIELD_OFFSET(CCASChatManager, m_mapOwner) == 0x30);
C_ASSERT(FIELD_OFFSET(CCASChatManager, m_mapSession) == 0x3C);
C_ASSERT(sizeof(CCASChatManager) == 0x48);

// 0x59AFD0
extern CCASChatManager g_CASChatManager;
