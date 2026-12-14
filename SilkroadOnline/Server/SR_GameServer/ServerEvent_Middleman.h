#pragma once

#include <winsock2.h>
#include <windows.h>
#include <map>
#include <set>

#include "BSLib/ChunkAllocator.h"
#include "BSLib/SingletonT.h"

// ServerEvent.h: the game server's server events (CServerEvent_Middleman: static object
// 0xD161CC built by sub_66F010, g_pServerEventMiddleman 0xD6AA00, vftable 0xB06C0C) and their
// pooled state objects (ServerEventData, RemainServerEventRewardTime). The shard manager runs
// the events; it tells the game servers the state (0x34F2, CServerEvent_Middleman::OnMsg34F2)
// and the rewards to apply (the exp / SP bonus, buffs, spawned monsters). ServerEvent.cpp holds
// the members ported so far; the others come with their chunks.

class CMsg;
class CGObjPC;
class CInstanceServerEventReward;
struct RefServerEventReward;
struct RefServerEventReward_ExpUPForPlayers;
struct RefServerEventReward_SpawnMonster;

// ---------------------------------------------------------------------------------------------
// The state of one server event (vftable 0xB06BFC, 0x14 bytes; pool CQue_ServerEventData).

struct ServerEventData
{
public:
    // 0x6734B3..B8. A partial update leaves the other value unchanged.
    ServerEventData()
        : m_dwServerEventID((DWORD)-1), m_dwValue0C((DWORD)-1), m_dwValue10((DWORD)-1)
    {
    }

    // ServerEventData::vf00 (0x66EF80): the pool release ("ServerEventData"; the values -1).
    virtual void Release();

    BYTE        m_bInUse;           // +04
    DWORD       m_dwServerEventID;  // +08
    DWORD       m_dwValue0C;        // +0C
    DWORD       m_dwValue10;        // +10

    // sub_66EF70: the allocation (PoolObject_Alloc); the pool is defined with its chunk.
    static CChunkAllocatorST<ServerEventData> s_Pool;
};

C_ASSERT(sizeof(ServerEventData) == (sizeof(void*) == 8 ? 24 : 0x14));

// ---------------------------------------------------------------------------------------------
// The remaining time of a reward of a server event (vftable 0xB06C04, 0x14 bytes; pool
// CQue_RemainServerEventRewardTime).

struct RemainServerEventRewardTime
{
public:
    // 0x6737C3..C8. Fresh entries have the same values as released entries.
    RemainServerEventRewardTime()
        : m_dwServerEventID((DWORD)-1), m_dwRewardID((DWORD)-1), m_dwRemainTime((DWORD)-1)
    {
    }

    // RemainServerEventRewardTime::vf00 (0x66EFD0): the pool release.
    virtual void Release();

    BYTE        m_bInUse;           // +04
    DWORD       m_dwServerEventID;  // +08
    DWORD       m_dwRewardID;       // +0C the key of the map
    DWORD       m_dwRemainTime;     // +10

    // sub_66EFC0: the allocation (PoolObject_Alloc); the pool is defined with its chunk.
    static CChunkAllocatorST<RemainServerEventRewardTime> s_Pool;
};

C_ASSERT(sizeof(RemainServerEventRewardTime) == (sizeof(void*) == 8 ? 24 : 0x14));

// ---------------------------------------------------------------------------------------------
// CServerEvent_Middleman (0x28 bytes)

class CServerEvent_Middleman : public CSingletonT<CServerEvent_Middleman>
{
public:
    typedef std::map<DWORD, ServerEventData*>               EventDataMap;
    typedef std::map<DWORD, RemainServerEventRewardTime*>   RemainRewardTimeMap;

    // sub_66F170 (the destructor; scalar deleting CServerEvent_Middleman::vf00 0x66F0B0):
    // Clear, the members, then g_pServerEventMiddleman NULL.
    // sub_66F010: the constructor of the static object g_ServerEventMiddleman (0xD161CC); a
    // second one asserts. Sets g_pServerEventMiddleman.
    CServerEvent_Middleman();
    virtual ~CServerEvent_Middleman();

    // sub_66F220 (__stdcall middleman; the destructor): every event state and remaining reward
    // time goes back to its pool (slot 0; a NULL entry asserts), then both maps and the set of
    // the finished targets are emptied.
    void Clear();                                                           // 0x66F220

    // sub_66F200 (middleman in esi; C111): LoadSyncData, then LoadRemainRewardTimes; 0 when
    // the first fails, else 1 when the second succeeds (neg / sbb / neg), 0 otherwise.
    BOOL Initialize();
    // sub_66F3D0 (packet in eax, middleman in ecx; the shard manager's 0x34F2): the BYTE type
    // (jump table 0x66F40A): 1 OnCompletionAndReward, 2 OnSyncData, 3 OnSyncData2, 4
    // OnRollbackReward, 5 OnEventDataChanged, 6 OnEventDataDeleted, 7 RegisterRemainRewardTime,
    // 9 OnUpdateRemainRewardTime. 1 when the handler returned non-zero; 0 (asserted) for a
    // failed handler, type 8 or another type.
    int OnMsg34F2(CMsg* pMsg);
    // The 0x34F2 handlers. The answers keep the opcode of the packet and start with the type;
    // they go to every game world (CGameWorldMgr::Broadcast, the manager asserted). A failed
    // allocation of the answer is asserted, 0.
    // ProcessingNotifyMsg_CompletionAndReward (0x66FF00; packet in ecx, middleman and type
    // pushed): {DWORD event ID, BYTE target (1 the players; 2 one player: DWORD JID, string),
    // BYTE notify type (0 none; 1 DWORD value 0C; 3 DWORDs value 0C and value 10), then every
    // reward of the event's reference rows (m_mmapServerEventRewardID): class 1 (exp up; only
    // without a remaining time: ExpUpForPlayers, SetRemainRewardTime with the apply time), 2
    // (EngageBuffForPlayer), 3 (SpawnMonsters), each with its _LogServerEvent text; a reward
    // with the flag +16 bit 0 goes into the answer with its values. Another target / notify type
    // / class, or a failed reward, is logged: 0. A missing reward row is logged and skipped. 1.
    int OnCompletionAndReward(CMsg* pMsg, BYTE byType);                    // 0x66FF00
    // ProcessingNotifyMsg_SyncData (0x670940; middleman in eax, type pushed, packet in esi):
    // {BYTE notify type, BYTE broadcast, DWORD count, count x {DWORD event ID, DWORD value 0C,
    // notify type 3: DWORD value 10}}: SetEventData for each (a failure logged and asserted);
    // the answer goes out only for broadcast 1 (else it is released). 1.
    int OnSyncData(CMsg* pMsg, BYTE byType);                               // 0x670940
    // ProcessingNotifyMsg_SyncData_2 (0x670B60; packet in eax, middleman and type pushed):
    // {DWORD event ID, BYTE kind, kind 2: DWORD value 10}: SetEventData(ID, -1, value) (-1
    // without the value; a failure logged and asserted). 1.
    int OnSyncData2(CMsg* pMsg, BYTE byType);                              // 0x670B60
    // ProcessingNotifyMsg_RollbackReward (0x670CC0; packet in eax, middleman pushed): {DWORD
    // event ID, DWORD reward ID}: an exp up reward (class 1) is rolled back and its remaining
    // time removed (a failure logged and asserted); then 0x34F2 {8, event ID, reward ID} to the
    // game worlds: 1. A missing event / reward row or another class is logged: 0 (asserted).
    int OnRollbackReward(CMsg* pMsg);                                      // 0x670CC0
    // sub_670E40 (packet in eax, middleman and type pushed; type 5): {DWORD event ID, BYTE
    // set, set 1: DWORD value 10}: the value goes to SetEventData(ID, 0, value) (value 0C 0). 1.
    int OnEventDataChanged(CMsg* pMsg, BYTE byType);                       // 0x670E40
    // sub_670F70 (packet in edi, middleman pushed; type 6): {DWORD event ID, BYTE finished,
    // finished 0: DWORD target}: RemoveEventData ("Failed to DeleteServerEventData[%d]" and
    // asserted when it fails), an unfinished target becomes finished (SetTargetFinished); the
    // answer {6, event ID}. 1.
    int OnEventDataDeleted(CMsg* pMsg);                                    // 0x670F70
    // SendServerEventDataForEnterGame (0x66F4B0) / SendServerEventRemainRewardTimeForEnterGame
    // (0x66F640): the state to an entering player (chunk 52).
    void SendServerEventDataForEnterGame(CGObjPC* pPC);
    void SendServerEventRemainRewardTimeForEnterGame(CGObjPC* pPC);

    // sub_66EF20 (middleman in eax, target pushed; the shard manager's detecting answer): 0 when
    // the target is already finished, else it joins m_setFinished: 1.
    int SetTargetFinished(DWORD dwTarget);                                  // 0x66EF20
    // sub_66F880 (middleman in eax, target pushed): the target is in m_setFinished (finished; the
    // shard manager's CServerEventMgr::OnDetectingNotify skips those).
    BOOL IsTargetFinished(DWORD dwTarget);                                  // 0x66F880
    // sub_66F8C0 / sub_66F940 (__stdcall middleman, target, value(s); the quest scripts): unless
    // the target is finished, 0x3CF1 {DWORD target, BYTE type 1, DWORD value} / {target, BYTE
    // type 2, DWORD value, DWORD count} to the shard manager (a failed allocation asserted).
    void NotifyDetecting(DWORD dwTarget, DWORD dwValue);                    // 0x66F8C0
    void NotifyDetectingCount(DWORD dwTarget, DWORD dwValue, DWORD dwCount); // 0x66F940
    // LoadSyncData (0x66F9D0, __stdcall middleman): every record of instance table 0x35
    // (_ServerEvent, SelectAll on connection 1) whose reference event has begun (tsBegin not
    // after now) and has b58 1 becomes SetEventData(ID, ProgressCount, AchievementCondition);
    // a failure is logged ("LoadSyncData()!! Failed to UpdateServerEvent[%d]") and asserted.
    // A record without its reference event is logged and goes back to the table.
    // sub_66FCE0 (__stdcall middleman): every record of table 0x36 (_ServerEventReward) whose
    // reference reward exists becomes SetRemainRewardTime(record) (a failure logged and
    // asserted); one without is logged and goes back. Both: a missing table, a failed select or
    // a NULL record is asserted; on a failure the records left go back to the table: FALSE.
    // The records kept are not returned (the list only lets them go).
    BOOL LoadSyncData();                                                    // 0x66F9D0
    BOOL LoadRemainRewardTimes();                                           // 0x66FCE0

    // sub_671500 (middleman in eax, ID pushed): the state of the event, NULL without one.
    ServerEventData* FindEventData(DWORD dwServerEventID);
    // sub_671400 (ID in eax, middleman in edi; two values pushed): the state of the event (a new
    // one from the pool joins the map); a value of -1 is not set. 1, 0 when the pool fails
    // (asserted).
    int SetEventData(DWORD dwServerEventID, DWORD dwValue0C, DWORD dwValue10);
    // sub_671480 (middleman in eax, ID pushed): the state of the event is released and erased;
    // 0 when the map holds a NULL state, else 1.
    int RemoveEventData(DWORD dwServerEventID);
    // sub_671620 (the shared std::map find of the value; middleman in eax, ID in edi): the
    // remaining time of the reward, NULL without one.
    RemainServerEventRewardTime* FindRemainRewardTime(DWORD dwRewardID);
    // sub_671560 (middleman in eax, reward ID in edi; event ID, time pushed): the remaining time
    // of the reward (a new entry from the pool joins the map with the event ID and the reward
    // ID). 1, 0 when the pool fails (asserted).
    int SetRemainRewardTime(DWORD dwRewardID, DWORD dwServerEventID, DWORD dwRemainTime);
    // sub_6715D0 (record in eax, middleman pushed; sub_66FCE0): the same from a
    // _ServerEventReward record.
    int SetRemainRewardTime(const CInstanceServerEventReward* pRecord);
    // sub_6715F0 (middleman in esi, ID pushed; ProcessingNotifyMsg_RollbackReward): the entry
    // is released and erased; 1, 0 without one.
    int RemoveRemainRewardTime(DWORD dwRewardID);
    // ProcessingNotifyMsg_UpdateRemainRewardTime (0x671230; packet in esi, middleman pushed;
    // 0x34F2 type 9): {DWORD count, count x {event ID, reward ID, time}}; a failure is logged
    // and asserted. Returns 1.
    int OnUpdateRemainRewardTime(CMsg* pMsg);
    // ProcessingNotifyMsg_RegisterRemainRewardTime (0x6710B0; middleman in eax; 0x34F2 type 7):
    // the exp / SP bonus of every reward with a remaining time (only the reward class 1,
    // ExpUPForPlayers). 1, 0 at a NULL entry or a missing event / reward (logged, asserted).
    // Only publish the rebuilt totals after validating all remaining entries.
    int RegisterRemainRewardTime(const RemainServerEventRewardTime* pExclude = NULL);

    // sub_671680: accumulate a player reward into the proposed totals, capped at 100%.
    static int ExpUpForPlayers(BYTE byTarget, const RefServerEventReward_ExpUPForPlayers* pReward,
                               DWORD dwServerEventID, float& fExp, float& fSP);
    // sub_671B50: recompute without the expiring reward before removing it.
    int RollbackExpUpForPlayers(DWORD dwServerEventID, DWORD dwRewardID);
    // sub_671740 (target in al; event ID, JID, reward pushed): target 2 (one player): the buff
    // skill of the reward (+0x10) on the player of the JID (a buff of it that is on counts as
    // done); 1 also when the player is offline. Other targets, a JID of 0, an unknown skill or a
    // failed cast are logged and asserted: 0.
    static int EngageBuffForPlayer(BYTE byTarget, DWORD dwServerEventID, DWORD dwJID,
                                   const RefServerEventReward* pReward);
    // sub_671900 (__stdcall event ID, reward): the reward's count of its monster at its place
    // in the world "INS_DEFAULT" (layer 1); 1 when done or the region is not on this server,
    // 0 on a failure (logged, asserted).
    static int SpawnMonsters(DWORD dwServerEventID, const RefServerEventReward_SpawnMonster* pReward);

public:
    // +0x00 vftable 0xB06C0C
    EventDataMap            m_mapEventData;         // +04 by server event ID
    std::set<DWORD>         m_setFinished;          // +10 the finished targets (insert sub_48F310)
    RemainRewardTimeMap     m_mapRemainRewardTime;  // +1C by reward ID
};

C_ASSERT(sizeof(CServerEvent_Middleman) == (sizeof(void*) == 8 ? 56 : 0x28));
