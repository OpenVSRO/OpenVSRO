#pragma once

#include <winsock2.h>
#include <windows.h>
#include <list>
#include <map>
#include <string>
#include <vector>

#include "BSLib/BSDebug.h"
#include "BSLib/Util/TimeSpan.h"
#include "BSLib/DB/Database.h"
#include "ServerCommon/RefData/InstanceRecords.h"
#include "ServerCommon/Community/PartyInfo.h"
#include "ServerCommon/GameWorldCommon.h"

class CGameWorld;
class CMsg;
class CUser;
struct sCharCreateData;

// The login data of a user (376 bytes, CUser + 0x78): filled by the agent's 0x6204 request,
// sent to the game server in 0x7802 (sUserLoginInfo_Write). The copy assignment
// (sUserLoginInfo_Assign 0x429a70) is the implicit one.
struct sUserLoginInfo
{
    // sUserLoginInfo_Init (0x404260): the fields of Reset, the two strings, +0x170 / +0x174.
    sUserLoginInfo();
    // sUserLoginInfo_dtor (0x4048c0)
    ~sUserLoginInfo();
    // sUserLoginInfo_Reset (0x404310): every field except the account ID string and +0x170 /
    // +0x174 / +0x172; the character name is cleared.
    void Reset();

    DWORD       dwJID;              // +000 CUser + 0x78
    DWORD       dwCharID;           // +004 CUser + 0x7C
    WORD        wAgentBodyID;       // +008 CUser + 0x80
    WORD        w00A;               // +00A
    DWORD       dwAgentSessionID;   // +00C CUser + 0x84 session of the agent server
    DWORD       dwClientSessionID;  // +010 CUser + 0x88 the client's session at the agent
    BYTE        b014;               // +014
    BYTE        b015;               // +015 the GM level of the account
    BYTE        b016;               // +016
    BYTE        b017;               // +017
    DWORD       dw018;              // +018 CUser + 0x90 (logged with the character events)
    BYTE        ab01C[0x110];       // +01C not touched by Init / Reset
    std::string strCharName;        // +12C CUser + 0x1A4
    WORD        wGameServerBodyID;  // +148 CUser + 0x1C0
    WORD        w14A;               // +14A
    DWORD       dwGameServerSession;// +14C CUser + 0x1C4
    DWORD       dw150;              // +150 CUser + 0x1C8 session of the previous game server
    std::string strAccountID;       // +154 CUser + 0x1CC
    DWORD       dw170;              // +170 (+0x170 .. +0x175: one 6-byte block of the user
    WORD        w174;               // +174  list of SerializeUserList)
    WORD        wPlayTime;          // +176 CUser + 0x1EE play time in seconds
};

C_ASSERT(FIELD_OFFSET(sUserLoginInfo, strCharName) == 0x12C);
C_ASSERT(FIELD_OFFSET(sUserLoginInfo, wGameServerBodyID) == 0x148);
C_ASSERT(FIELD_OFFSET(sUserLoginInfo, strAccountID) == 0x154);
C_ASSERT(FIELD_OFFSET(sUserLoginInfo, wPlayTime) == 0x176);
C_ASSERT(sizeof(sUserLoginInfo) == 376);

// The context of a user (GameWorldContextEX).
struct GameWorldContextEX : public GameWorldContext
{
public:
    // GameWorldContextEX::ctor (0x429210)
    GameWorldContextEX();

    // GameWorldContext_Reset (0x4294d0): world and layer 1, the rest 0, no game world.
    void Reset();

public:
    CGameWorld* m_pGameWorld;   // +24 set by CGameWorld::EnterLayer
};

C_ASSERT(sizeof(GameWorldContextEX) == 0x28);

// The transactions a user waits for (COverlappedJobProxy, 0x18 bytes): one entry per (other
// user, request opcode).
class COverlappedJobProxy
{
public:
    struct PENDING_JOB
    {
        DWORD   dwJID;          // +0
        WORD    wOpcode;        // +4
    };

    // COverlappedJobProxy::ctor (0x428900)
    COverlappedJobProxy() : m_nCurrent(-1) {}
    // COverlappedJobProxy::dtor (deleting destructor vf00 0x428960)
    virtual ~COverlappedJobProxy() {}

    // COverlappedJobProxy::AddPending (0x4289f0): false while an entry is current or when the
    // pair is listed already.
    bool AddPending(DWORD dwJID, WORD wOpcode);
    // COverlappedJobProxy::RemovePending (0x428a60)
    void RemovePending(DWORD dwJID, WORD wOpcode);
    // COverlappedJobProxy::HasPendingOpcode (0x428b10)
    int HasPendingOpcode(WORD wOpcode) const;

public:
    std::vector<PENDING_JOB>    m_vecPending;   // +04
    int                         m_nCurrent;     // +14 index of the current entry, -1 for none
};

C_ASSERT(sizeof(COverlappedJobProxy) == 0x18);

// A character of the account (CCharacter, 0x68 bytes; pooled by the client manager). The DB
// records belong to the tables of the shard DB.
class CCharacter
{
public:
    typedef std::map<__int64, CDBRecord*> BindingOptionMap;

    // CCharacter::ctor (0x42adf0)
    CCharacter();
    // CCharacter::dtor (0x42aed0)
    virtual ~CCharacter();

    // CCharacter::DBLoad (0x42b270, SM_main4): loads the records of dwCharID (non-zero on
    // success).
    BOOL DBLoad(DWORD dwCharID);
    // CCharacter::ReleaseDBRecords (0x42af90): every record back to its table.
    void ReleaseDBRecords();
    // CCharacter::SetDeleteState (0x4293b0): the deleted flag; 1 stamps the deletion time,
    // anything else invalidates it.
    void SetDeleteState(BYTE byState);
    // DB_Select_Inventory (0x42b630) / DB_Select_InventoryForAvatar (0x42b980): the items of
    // the lobby list (CCharacter::DBLoad); FALSE when a query fails.
    BOOL SelectInventory();
    BOOL SelectInventoryForAvatar();
    // CCharacter::WriteLobbyInfo (0x42bcb0): the character in the lobby list (0xB007).
    void WriteLobbyInfo(CMsg* pMsg);
    // CCharacter::ApplyRename (0x42c1a0): the new name of a shard integration rename.
    void ApplyRename(const std::string& strName);
    // CharSlot_GetNameCStr_429390
    const char* GetName() const;

public:
    CInstancePC*                    m_pRecord;          // +04 _Char (table 1)
    std::vector<CDBRecord*>         m_vecItem;          // +08 table 0x1A
    CCharInstanceGameWorldData*     m_pWorldPos;        // +18
    CDBRecordList                   m_lstInventory;     // +1C at most 9 items (table 4)
    CDBRecordList                   m_lstAvatar;        // +28 at most 5 items (table 4)
    CDateTime                       m_DeleteTime;       // +34 m_time -1 when not deleted
    BindingOptionMap                m_mapBindingOption; // +5C table 0x33, by item ID64

public:
    // Former free functions (R4b2, CCharacter placeholders): the address of each body,
    // "rewrite helper" where the original has no function of its own.
    // CCharacter::GetTrainingCampID (0x42c270, CUser::SelectCharacter): the training camp of the
    // character's CharID, 0 without one.
    DWORD GetTrainingCampID();                              // rewrite helper
};

C_ASSERT(FIELD_OFFSET(CCharacter, m_vecItem) == 0x08);
C_ASSERT(FIELD_OFFSET(CCharacter, m_pWorldPos) == 0x18);
C_ASSERT(FIELD_OFFSET(CCharacter, m_lstInventory) == 0x1C);
C_ASSERT(FIELD_OFFSET(CCharacter, m_lstAvatar) == 0x28);
C_ASSERT(FIELD_OFFSET(CCharacter, m_DeleteTime) == 0x34);
C_ASSERT(FIELD_OFFSET(CCharacter, m_mapBindingOption) == 0x5C);
C_ASSERT(sizeof(CCharacter) == 0x68);

// CCharacter_DBAddNewChar (0x429c80): the new character row of the user's create data; its
// CharID, 0 or less on failure.
int CCharacter_DBAddNewChar(CUser* pUser);

struct RefObjCommon;
// CharCreate_GetStartPosition (0x42bb20, CCharacter_DBAddNewChar): the town gate teleport object
// of the country of pRefObj, the region and position of one of three start spots.
void CharCreate_GetStartPosition(DWORD* pdwTeleportObjID, WORD* pwRegionID,
                                 const RefObjCommon* pRefObj, float* pfPos);

// User states (LOWORD of CUser::m_dwState); the HIWORD is the step of the login sequence.
enum
{
    USER_STATE_LOBBY        = 0,
    USER_STATE_ENTERING     = 1,
    USER_STATE_IN_GAME      = 2,
    USER_STATE_RESTORING    = 5,

    USER_STEP_PREPARE       = MAKELONG(1, 1),   // 0x7802 sent, waiting for 0xB002
    USER_STEP_ENTER         = MAKELONG(1, 2),   // waiting for 0xB003
    USER_STEP_SWITCH        = MAKELONG(1, 4),   // 0x6207 sent to the agent
    USER_STEP_RESTORE       = MAKELONG(0, 5),   // 0x380E restore posted
};

// A user (account) of the shard (CUser, 0x270 bytes; pooled by the client manager).
class CUser
{
public:
    typedef std::list<CCharacter*> CharacterList;

    // CUser::ctor (0x429500)
    CUser();
    // CUser::dtor (0x4295f0, vector deleting destructor 0x408890)
    virtual ~CUser();

    // CUser::Reset (0x4296f0): the user leaves its party, training camp, guild, game world and
    // messenger; every value cleared, the characters released.
    void Reset();

    // CUser::LoadCharacters (0x429950): the login info and every character of the CharID
    // records; FALSE when a record has no CharID or a character does not load.
    BOOL LoadCharacters(const CDBRecordList& lstCharID, const sUserLoginInfo& Info);
    // CUser::CreateCharacter (0x429b70)
    BOOL CreateCharacter();
    // CUser::FindCharacterByName (0x42a2f0)
    CCharacter* FindCharacterByName(const char* pszName);
    // CUser::WriteCharList (0x42a3c0)
    void WriteCharList(CMsg* pMsg);
    // CUser::RemoveCharacterByID (0x42a460): the name of the removed character.
    int RemoveCharacterByID(DWORD dwCharID, std::string& strName);
    // CUser::CancelCharDeletion (0x42a560)
    void CancelCharDeletion(DWORD dwCharID);
    // CUser::ReleaseAllCharacters (0x42a5d0)
    void ReleaseAllCharacters();
    // CUser::DeleteCharTemporal (0x42a6a0)
    BOOL DeleteCharTemporal(const char* pszCharName);
    // CUser::SelectCharacter (0x42a7d0): the character of the 0x7802 enter (mode 1) or the
    // context of a switch (modes 2, 3); *pwResult on failure.
    BOOL SelectCharacter(const char* pszCharName, CMsg* pExtra, BYTE byMode, WORD* pwResult);

    // CUser_AddPendingJob (0x42abc0) / CUser_RemovePendingJob (0x42abd0) /
    // CUser_HasPendingJob (0x42abf0): the pending transactions (m_JobProxy).
    bool AddPendingJob(DWORD dwJID, WORD wOpcode)
    {
        return m_JobProxy.AddPending(dwJID, wOpcode);
    }
    void RemovePendingJob(WORD wOpcode, DWORD dwJID)
    {
        m_JobProxy.RemovePending(dwJID, wOpcode);
    }
    int HasPendingJob(WORD wOpcode) const
    {
        return m_JobProxy.HasPendingOpcode(wOpcode);
    }

    // CUser::NotifyStartPlayTime_2320 (0x42ad50) / SendPlayTime_3122 (0x42acd0), in
    // ClientManagerWorld1.cpp.
    void NotifyStartPlayTime();
    BYTE SendPlayTime();
    // CUser_SetPlayTimeFlagAndSend (0x42ac00)
    BYTE SetPlayTimeFlagAndSend(WORD wFlag)
    {
        m_LoginInfo.wPlayTime = wFlag;
        return SendPlayTime();
    }

    // CUser::GetStateTimeoutMs (0x4298b0): ms the user may stay in its state, -1 for no limit.
    int GetStateTimeoutMs() const;
    // CUser::AddPlayTime (0x42ac20): in game only; 0x3122 when the meter rate level changes.
    void AddPlayTime(BYTE bySeconds);

    WORD GetState() const               { return LOWORD(m_dwState); }
    // Obj::GetField_0x244 (0x42a2e0)
    DWORD GetCharCount() const          { return (DWORD)m_lstChar.size(); }

    // The fields as the social and world code reads them (inlined in the original).
    sPartyMemberInfo& GetPartyMemberInfo()          { return m_PartyMember; }
    DWORD GetGuildID() const                        { return m_dwGuildID; }
    void SetGuildID(DWORD dwGuildID)                { m_dwGuildID = dwGuildID; }
    DWORD GetTrainingCampID() const                 { return m_dwTrainingCampID; }
    void SetTrainingCampID(DWORD dwCampID)          { m_dwTrainingCampID = dwCampID; }
    DWORD GetCampRegID() const                      { return m_dwCampRegID; }
    void SetCampRegID(DWORD dwRegID)                { m_dwCampRegID = dwRegID; }
    DWORD GetJID() const                            { return m_LoginInfo.dwJID; }
    DWORD GetCharID() const                         { return m_LoginInfo.dwCharID; }
    const std::string& GetCharNameStr() const       { return m_LoginInfo.strCharName; }
    // Character_GetNameCStr_404360
    const char* GetCharName() const                 { return m_LoginInfo.strCharName.c_str(); }
    // The session of the game server (+0x1C4) and of the previous one (+0x1C8).
    DWORD GetSessionID() const                      { return m_LoginInfo.dwGameServerSession; }
    DWORD GetPrevSessionID() const                  { return m_LoginInfo.dw150; }
    DWORD GetRefObjID() const                       { return m_dwRefObjID; }
    DWORD GetMatchEntryID() const                   { return m_dwMatchEntryID; }
    void SetMatchEntryID(DWORD dwID)                { m_dwMatchEntryID = dwID; }
    BYTE GetCountry() const                         { return m_byCountry; }
    const std::string& GetMatchName() const         { return m_strMatchName; }
    void SetMatchName(const std::string& strName)   { m_strMatchName = strName; }

public:
    sCharCreateData*    m_pCreateData;      // +004 pending 0x7007 create request
    sPartyMemberInfo    m_PartyMember;      // +008 (party ID +0x68)
    DWORD               m_dwGuildID;        // +06C
    DWORD               m_dwTrainingCampID; // +070
    DWORD               m_dwCampRegID;      // +074 training camp application
    sUserLoginInfo      m_LoginInfo;        // +078
    GameWorldContextEX  m_GameWorld;        // +1F0
    COverlappedJobProxy m_JobProxy;         // +218
    DWORD               m_dwStateTime;      // +230 ms in the state (TickUserTimeouts)
    DWORD               m_dwState;          // +234 LOWORD state, HIWORD step
    DWORD               m_dwLoginTime;      // +238 small date time of the login
    CharacterList       m_lstChar;          // +23C (count +0x244)
    DWORD               m_dwRefObjID;       // +248 of the selected character
    DWORD               m_dwMatchEntryID;   // +24C party matching entry (CPartyManager::OnCharLogout)
    BYTE                m_byCountry;        // +250 of the selected character's object
    std::string         m_strMatchName;     // +254 the name a user without party matches with

public:
    // Former free functions (R4b, CUser placeholders): the address of each body,
    // "rewrite helper" where the original has no function of its own.
    // ShardMgr8A894C_CheckByte141 (0x42ab90): the GM level check of the user's byte +141 on the GM
    // level manager (g_pGMLevelManager, asserted).
    BOOL HasGMLevelForIP();                                 // 0x42AB90

public:
    // Former free functions (R4b2, CUser placeholders): the address of each body,
    // "rewrite helper" where the original has no function of its own.
    DWORD GetGameWorldID() const;                           // rewrite helper
};

C_ASSERT(FIELD_OFFSET(CUser, m_PartyMember) == 0x08);
C_ASSERT(FIELD_OFFSET(CUser, m_dwGuildID) == 0x6C);
C_ASSERT(FIELD_OFFSET(CUser, m_LoginInfo) == 0x78);
C_ASSERT(FIELD_OFFSET(CUser, m_GameWorld) == 0x1F0);
C_ASSERT(FIELD_OFFSET(CUser, m_JobProxy) == 0x218);
C_ASSERT(FIELD_OFFSET(CUser, m_dwState) == 0x234);
C_ASSERT(FIELD_OFFSET(CUser, m_lstChar) == 0x23C);
C_ASSERT(FIELD_OFFSET(CUser, m_dwMatchEntryID) == 0x24C);
C_ASSERT(FIELD_OFFSET(CUser, m_strMatchName) == 0x254);
C_ASSERT(sizeof(CUser) == 0x270);

// The world and layer of the user as one DWORD (+0x1F4).
inline DWORD CUser::GetGameWorldID() const
{
    return MAKELONG(m_GameWorld.m_wWorldID, m_GameWorld.m_wLayerID);
}
