#pragma once

#include <windows.h>

#include <list>
#include <string>
#include <map>
#include <vector>

#include "BSLib/ChunkAllocator.h"
#include "BSNet/Msg/Msg.h"
#include "ServerCommon/ByteStream.h"
#include "ServerCommon/RefData/InstanceRecords.h"
#include "ServerCommon/PoolObject.h"

// Guild data shared by the shard manager and the game server: the guild member, the guild with
// its members, GP history, master candidates and hostile guilds, the alliance and the guild
// manager base with the guild, alliance and guild war maps.
//
// The functions that use the shard DB or the shard manager's vote and user classes (record
// loading and release, GP history, guild war records, master vote candidates) are the shard
// manager's build of these classes: SR_ShardManager\Guild\GuildCommonShard.cpp. The rest is in
// GuildCommon.cpp.

class CUser;
class CVote;

// GuildMemberRecord_WriteToMsg (0x43f610): CharID, name, class, level, donation, permission,
// contribution, war kills / deaths, nickname, RefObjID, siege authority.
void GuildMemberRecord_WriteToMsg(CMsg* pMsg, const CInstanceGuildMember* pRecord);
// GuildMemberRecord_Serialize (0x445b90): the same fields into a byte stream.
void GuildMemberRecord_Serialize(const CInstanceGuildMember* pRecord, CByteStream* pStream);
// GuildWarRecord::SetSlotValue (game server 0x5CF790, SR_ShardManager 0x4359d0): PointGain[nIndex]
// (asserts for an index above 1).
void GuildWarRecord_SetPointGain(CInstanceGuildWar* pWar, DWORD nIndex, int nValue);
// GuildRecord_Serialize (0x445ca0) / GuildRecord_WriteToMsg (0x445db0): the fields selected by
// bFlag: 1 ID, 2 name, 4 level, 8 gathered SP, 0x10 notice title and text, 0x20 current crest
// revision, 0x40 mercenary abilities.
void GuildRecord_Serialize(CByteStream* pStream, const CInstanceGuild* pRecord, BYTE bFlag);
void GuildRecord_WriteToMsg(CMsg* pMsg, const CInstanceGuild* pRecord, BYTE bFlag);
// GuildGPHistory_WriteToMsg (0x43fa00): ID, guild ID, time (time_t), name, GP, reason.
void GuildGPHistory_WriteToMsg(const CInstanceGPHistory* pRecord, CMsg* pMsg);

// One guild member (0x14 bytes, pooled; RTTI GuildMember).
struct GuildMember
{
public:
    // GuildMember::ctor (0x43fab0)
    GuildMember()
    {
        m_dwState = (DWORD)-1;
        m_pRecord = NULL;
        m_pUser = NULL;
    }

    // GuildMember::vf00 (0x43fb40): back to the pool ("why do you about to delete already
    // deleted !!!" when it is not taken).
    virtual void Release();                                                 // 0

    // GuildMember_Alloc (0x43fae0): a member from the pool, marked as taken.
    static GuildMember* Alloc();
    // GuildMember::ReleaseRecord (0x43fb80, GuildCommonShard.cpp): clears the user and the state
    // and returns the record to the guild member table.
    void ReleaseRecord();
    // The reset of Release / GuildMember::FreePtr before the member goes back to the pool.
    void ResetForPool()
    {
        ReleaseRecord();
    }
    // GuildMember_IsOffline (0x43fc10, misnamed): TRUE when the record's member class is 0,
    // i.e. the member is the guild master; FALSE without a record.
    BOOL IsMaster() const
    {
        if (!m_pRecord)
            return FALSE;
        return m_pRecord->MemberClass == 0;
    }
    // GuildMember_GetField1C (0x43fc90): the CharID of the record (0 without one).
    DWORD GetCharID() const
    {
        if (!m_pRecord)
            return 0;
        return m_pRecord->CharID;
    }
    // sub_5D0050 (game server; member in eax): the character name of the record, NULL without
    // one.
    const char* GetCharName() const
    {
        if (!m_pRecord)
            return NULL;
        return m_pRecord->CharName.c_str();
    }
    // sub_5D0070 (game server; member in eax): the nickname of the record, NULL without one.
    const char* GetNickname() const
    {
        if (!m_pRecord)
            return NULL;
        return m_pRecord->Nickname.c_str();
    }
    // GuildMember_SetNickname (0x43fca0): record only, asserts without a record.
    void SetNickname(const std::string& strNickname);
    // sub_5D0090 (game server, ServerCommon\Guild.cpp; __thiscall member, name pushed): the
    // record's CharName (dirty group 9; the setter is sub_5D6120), asserts without a record.
    void SetCharName(const std::string& strName);
    // GuildMember_WriteToMsgWithState (0x43fbe0) / GuildMember_Serialize_43FBC0 (0x43fbc0):
    // the record and the state byte.
    void WriteToMsg(CMsg* pMsg) const;
    void Serialize(CByteStream* pStream) const;

public:
    DWORD                   m_dwState;      // +04  -1 after construction
    BYTE                    m_bInUse;       // +08  taken from the pool
    CInstanceGuildMember*   m_pRecord;      // +0C
    CUser*                  m_pUser;        // +10  set while the member is logged in

    // The guild member pool (its in-use count is dword_89A404).
    static CChunkAllocatorST<GuildMember> s_Pool;

public:
    // Former free functions (R4b, GuildMember placeholders): the address of each body,
    // "rewrite helper" where the original has no function of its own. The static ones
    // take no GuildMember.
    // GuildMember::FreePtr (0x43fb10): returns a taken member to the pool and clears the pointer.
    static void FreePtr(GuildMember*& pMember);            // 0x43FB10
    // GuildMember::GetSiegeAuthority (game server 0x5CFFE0, SR_ShardManager 0x43fc30): 0xFF
    // without record.
    BYTE GetSiegeAuthority() const;                         // 0x43FC30
    // GuildMember::SetSiegeAuthority (game server 0x5D0000, SR_ShardManager 0x43fc50): the record
    // column (update group 10).
    void SetSiegeAuthority(BYTE byAuthority);               // 0x43FC50
    // GuildMember_GetSiegeAuthority_wrap / _wrap_2 / _wrap_3 (0x5CFFB0 / 0x5CFFC0 / 0x5CFFD0, member
    // in eax; the siege code 0x633EC0 ..): the siege authority is 1 (commander) / 2 (deputy) / 4.
    BOOL IsSiegeCommander();                                // 0x5CFFB0
    BOOL IsSiegeDeputy();                                   // 0x5CFFC0
    BOOL IsSiegeAuthority4();                               // 0x5CFFD0
};

C_ASSERT(FIELD_OFFSET(GuildMember, m_dwState) == 0x04);
C_ASSERT(FIELD_OFFSET(GuildMember, m_pRecord) == 0x0C);
C_ASSERT(FIELD_OFFSET(GuildMember, m_pUser) == 0x10);
C_ASSERT(sizeof(GuildMember) == 0x14);

// An entry of the hostile guild map: the guild war and the side of this guild.
struct GUILD_HOSTILE_ENTRY
{
    DWORD               dwSide;     // +0   1 when this guild is the second guild of the war
    CInstanceGuildWar*  pWar;       // +4
};

C_ASSERT(sizeof(GUILD_HOSTILE_ENTRY) == 8);

typedef std::map<DWORD, GuildMember*> GuildMemberMap;           // CharID -> member
typedef std::map<DWORD, GUILD_HOSTILE_ENTRY> GuildHostileMap;     // guild ID -> war

// The member limit per guild level 1..5 (dword_781A88).
extern const DWORD g_adwGuildMemberLimit[5];

// Guild_GetID_45E4F0 (0x45e4f0): the ID of a guild or training camp record (the record pointer
// at +4 of its owner), 0 without a record. CGuildCommon::GetID and CTrainingCampCommon::GetID
// are this one function.
template <class TRecord>
inline DWORD Guild_GetRecordID(const TRecord* pRecord)
{
    return pRecord ? pRecord->ID : 0;
}

// The guild (0x50 bytes with CGuild, which adds no data).
class CGuildCommon
{
public:
    // CGuildCommon::ctor (0x43fd40): the lock CharID and the level statistics stay
    // uninitialised.
    CGuildCommon();
    // CGuildCommon::dtor (0x43fe90): Clear, then the containers.
    virtual ~CGuildCommon();                                                // 0

    // CGuildCommon::vf01 (0x4401f0, GuildCommonShard.cpp): binds the record, loads the members
    // and the GP history of the last 30 days (after _DeleteGPHistory).
    virtual BOOL Initialize(CInstanceGuild* pRecord);                       // 1
    // CGuildCommon::vf02 (0x43ff50, GuildCommonShard.cpp): releases members, master vote
    // candidates, hostile entries, GP history and the record (nothing without the shard DB).
    virtual void Clear();                                                   // 2
    // CGuildCommon::vf03 (0x440610): a pooled member for the record (asserts a duplicate
    // CharID and keeps the old entry), then CountMembers.
    virtual DWORD AddMember(DWORD dwState, CInstanceGuildMember* pRecord, CUser* pUser);  // 3
    // CGuildCommon::vf04 / vf05 (0x440730 / 0x4406a0): the guild record fields of bFlag, the
    // member count and every member.
    virtual void WriteToMsg(CMsg* pMsg, BYTE bFlag);                        // 4
    virtual void Serialize(CByteStream* pStream, BYTE bFlag);              // 5
    // CGuildCommon::vf06 (0x4407d0): ID, then by bMask: 1 name, 2 level, 4 master name and
    // RefObjID ("Unknown", 0 without a master), 8 member count.
    virtual void WriteInfo(CMsg* pMsg, BYTE bMask);                        // 6
    // CGuildCommon::vf07 (0x440de0): there is a hostile entry for the guild.
    virtual BOOL IsHostileGuild(DWORD dwGuildID);                          // 7

    // Guild_GetID_45E4F0 (0x45e4f0): the ID of the record, 0 without one.
    DWORD GetID() const
    {
        return Guild_GetRecordID(m_pRecord);
    }
    // Guild_GetName (0x4409a0): the name of the record into strName (unchanged without one).
    void GetName(std::string& strName) const
    {
        if (m_pRecord)
            strName.assign(m_pRecord->Name, 0, std::string::npos);
    }
    // Guild_GetLevel_4409C0 (0x4409c0)
    BYTE GetLevel() const
    {
        return m_pRecord->Lvl;
    }
    // Guild_GetAllianceID_4409D0 (0x4409d0)
    DWORD GetAllianceID() const
    {
        return m_pRecord->Alliance;
    }

    // CGuildCommon::FindMember (0x4408a0): NULL for CharID 0 or an unknown member.
    GuildMember* FindMember(DWORD dwCharID);
    // CGuildCommon::GetMemberSession (0x440a70, misnamed): TRUE when the member is the guild
    // master (FALSE when there is no such member; asserts without a record).
    BOOL IsMemberMaster(DWORD dwCharID);
    // CGuildCommon::MemberHasPermission8 (0x440aa0)
    BOOL MemberHasPermission8(DWORD dwCharID);
    // CGuildCommon::HasMasterCandidate (0x440c80)
    BOOL HasMasterCandidate(BYTE bKey);
    // Guild_PushCandidate_440C60 (0x440c60)
    void PushCandidate(CVote* pVote)
    {
        m_vecCandidate.push_back(pVote);
    }
    // GuildMemberCursor_Find (0x440910) / GuildMemberCursor_Reset (0x440930): the member that
    // holds the guild lock (permission 8).
    void SetLockMember(DWORD dwCharID);
    void ResetLockMember()
    {
        m_pLockMember = NULL;
        m_dwLockCharID = 0;
    }

    // CGuildCommon::FindMemberEntry (0x435ce0): the hostile entry of the guild, NULL when
    // there is none.
    GUILD_HOSTILE_ENTRY* FindHostileEntry(DWORD dwGuildID);

    // CGuildCommon::CountMembers (0x4409e0): the highest and the average member level; the
    // average is the member count's quotient (the map is never empty here). Returns it.
    DWORD CountMembers();
    // CGuildCommon::IsMemberCountFull (0x440ad0): level 0 asserts and counts as level 1.
    BOOL IsMemberCountFull();
    // CGuildCommon::LoadMemberRecord (0x440b10, GuildCommonShard.cpp): the member record of the
    // character from the DB, NULL when it cannot be read.
    static CInstanceGuildMember* LoadMemberRecord(DWORD dwCharID, DWORD dwGuildID);
    // CGuildCommon::RemoveMasterCandidate (0x440cd0): the first candidate vote with that ID.
    void RemoveMasterCandidate(DWORD dwVoteID);
    // CGuildCommon::AddHostileGuild / RemoveHostileGuild (0x440d30 / 0x440e00): the entry of
    // the other guild of the war. Add asserts and returns FALSE when it exists, Remove returns
    // FALSE when there is none.
    BOOL AddHostileGuild(CInstanceGuildWar* pWar);
    BOOL RemoveHostileGuild(CInstanceGuildWar* pWar);
    // CGuildCommon::AddGPHistory (0x440f00): to the front (newest) with bFront 1, else to the
    // back; FALSE (assert) for NULL.
    BOOL AddGPHistory(CInstanceGPHistory* pRecord, BYTE bFront);
    // CGuildCommon::PopGPHistory (0x440f60, GuildCommonShard.cpp): releases the bCount oldest
    // entries.
    void PopGPHistory(BYTE bCount);
    // CGuildCommon::WriteLastGPHistory (0x441030): the newest entry, nothing when empty.
    void WriteLastGPHistory(CMsg* pMsg);
    // Game server only (SR_GameServer\Guild\Guild.cpp; the entries are written by its
    // GuildGPHistory_WriteToMsgShort): sub_5D1560 (guild in eax, packet pushed; the 0xB0F6 guild
    // info answer, the siege code 0x62FE1E): the entry count (BYTE), then every entry from the
    // oldest. The callers ignore eax.
    void WriteGPHistoryList(CMsg* pMsg);

public:
    CInstanceGuild*                 m_pRecord;          // +04
    CInstanceGuildMember*           m_pMasterRecord;    // +08
    GuildMember*                   m_pLockMember;      // +0C
    std::list<CInstanceGPHistory*>  m_listGPHistory;    // +10
    GuildMemberMap                  m_mapMember;        // +1C
    DWORD                           m_dwLockCharID;     // +28
    std::vector<CVote*>             m_vecCandidate;     // +2C
    GuildHostileMap                 m_mapHostile;       // +3C
    DWORD                           m_dwMaxLevel;       // +48  CountMembers
    DWORD                           m_dwAvgLevel;       // +4C

public:
    // Former free functions (R4b, CGuildCommon placeholders): the address of each body,
    // "rewrite helper" where the original has no function of its own.
    // Guild_GetMemberSiegeAuthority (game server 0x5D12B0, SR_ShardManager 0x440e70): asserts when
    // the member is missing.
    BYTE GetMemberSiegeAuthority(DWORD dwCharID);           // 0x440E70
    // CGuildCommon::CountMembersWithSiegeAuthority (game server 0x5D12D0, SR_ShardManager 0x440e90)
    DWORD CountMembersWithSiegeAuthority(BYTE byAuthority); // 0x440E90
};

C_ASSERT(FIELD_OFFSET(CGuildCommon, m_pRecord) == 0x04);
C_ASSERT(FIELD_OFFSET(CGuildCommon, m_listGPHistory) == 0x10);
C_ASSERT(FIELD_OFFSET(CGuildCommon, m_mapMember) == 0x1C);
C_ASSERT(FIELD_OFFSET(CGuildCommon, m_dwLockCharID) == 0x28);
C_ASSERT(FIELD_OFFSET(CGuildCommon, m_vecCandidate) == 0x2C);
C_ASSERT(FIELD_OFFSET(CGuildCommon, m_mapHostile) == 0x3C);
C_ASSERT(FIELD_OFFSET(CGuildCommon, m_dwMaxLevel) == 0x48);
C_ASSERT(sizeof(CGuildCommon) == 0x50);

// An alliance (union) of up to eight guilds (8 bytes, stored by value in the alliance map).
// The DB functions are the shard manager's (SR_ShardManager\Guild\Guild.cpp) and the game server's
// (ReleaseRecord: SR_GameServer\Guild\GuildMgrCommon.cpp).
class CAlliance
{
public:
    // CAlliance::ctor (0x433f70)
    CAlliance()
    {
        m_pRecord = NULL;
    }
    // CAlliance::dtor (0x433fa0): nothing but the vtable.
    virtual ~CAlliance() {}                                                 // 0

    // CAlliance_HasGuild (0x4342e0)
    BOOL HasGuild(DWORD dwGuildID) const
    {
        for (BYTE i = 0; i < 8; ++i)
        {
            if (m_pRecord->Ally[i] == (int)dwGuildID)
                return TRUE;
        }
        return FALSE;
    }
    // CAlliance_CountGuilds (0x434300, misnamed): the first empty slot, 0 when all eight are
    // used.
    BYTE FindEmptySlot() const
    {
        for (BYTE i = 0; i < 8; ++i)
        {
            if (!m_pRecord->Ally[i])
                return i;
        }
        return 0;
    }
    // CAlliance::CountGuilds (0x434320): all used slots.
    BYTE CountGuilds() const
    {
        BYTE n = 0;
        for (int i = 0; i < 8; ++i)
        {
            if (m_pRecord->Ally[i])
                ++n;
        }
        return n;
    }
    // CAlliance_GetMasterGuildID (0x434340): slot 0, asserted.
    DWORD GetMasterGuildID() const
    {
        DWORD dwGuildID = m_pRecord->Ally[0];
        if (!dwGuildID)
            BSAssertFail();
        return dwGuildID;
    }
    // CAlliance_GetCrestField3C / 40 (0x434360 / 0x434370)
    int GetLastCrestRev() const
    {
        return m_pRecord->LastCrestRev;
    }
    int GetCurCrestRev() const
    {
        return m_pRecord->CurCrestRev;
    }

    // Shard manager (SR_ShardManager\Guild\Guild.cpp).
    void ReleaseRecord();                                   // 0x433fc0
    WORD RemoveGuildSlot(DWORD dwGuildID);                  // 0x434040
    WORD DBRemove();                                        // 0x4341e0
    WORD SetCrestRev(int nCrestRev);                        // 0x434380
    WORD AddGuild(class CGuild* pGuild, BYTE bSlot);        // 0x43bca0

    // Game server (SR_GameServer\Community\AssociationReputationMgr.cpp). The guilds of the slots are looked up in the guild
    // manager (asserted for every slot that holds a guild).
    // sub_5B8C70 (alliance in ebx; guild ID, slot pushed): the guild into an empty slot; a used
    // slot asserts and logs "Anohter Alliance guild is set in that index!! ...".
    void SetGuild(DWORD dwGuildID, BYTE bySlot);
    // sub_5B9000 (guild in ebx; alliance, mask pushed): CGuild slot 9 (the guild's info of the
    // mask) on every other guild of the alliance (nothing for no guild).
    void NotifyGuildInfo(class CGuild* pGuild, BYTE byMask);
    // sub_5B9190 (packet in eax, alliance pushed; sub_630CB0, sub_630E50): a copy of the packet
    // (opcode and payload) to the local members of every guild, then the packet is freed. A
    // failed copy allocation returns at once (the packet stays). Nothing for no packet.
    void BroadcastMsg(CMsg* pMsg);
    // sub_5B90E0 (packet in eax, alliance pushed; SR_GameServer, chunk 75): for every guild of
    // the slots (the guild manager asserted per slot that holds a guild) a copy of the packet
    // (opcode and whole payload; no NULL check of the copy) goes to the regions of the guild's
    // members (CGuild::BroadcastToMemberRegions); then the packet is released. The release's
    // result.
    BOOL BroadcastToMemberRegions(CMsg* pMsg);
    // sub_5B9350 (alliance in esi): CurCrestRev of the record, asserted (then read) without
    // one; unlike GetCurCrestRev it checks the record.
    int GetCurCrestRevChecked() const;
    // sub_5B92F0 (alliance in edi, revision in esi; sub_5CC4B0): CurCrestRev, and LastCrestRev
    // 0 with a revision of 0 (both asserted without a record, which is used anyway).
    void SetCurCrestRev(int nCrestRev);
    // sub_5B9370 (__fastcall alliance, packet; sub_5CC4B0): the guild count, then the name of
    // every guild that is found (one string reused: GetName keeps it without a record).
    void WriteGuildNames(CMsg* pMsg);
    // sub_5B8EB0 (packet in ebx, alliance in edi; CGObjPC::OnTownGuardCreated, sub_5C4550,
    // sub_5C8D40): the ID, the current crest revision, the master guild ID, the guild count,
    // then slot 6 (WriteInfo, mask 0xFF) of every guild of the slots that is found. eax: a
    // leftover; the callers ignore it.
    void WriteToMsg(CMsg* pMsg);
    // sub_5B9080 (__stdcall alliance, type, name, text; sub_5CA040): CGuild::SendChatToLocal
    // of every guild.
    void SendChatToLocal(BYTE byType, const std::string& strName, const std::string& strText);
    // sub_5B8F80 (guild in eax, alliance pushed; sub_5CA740): CGuild::NotifyAllyJoined of the
    // guild on every other guild; asserts for no guild.
    void NotifyGuildJoined(class CGuild* pGuild);
    // DB_Delete_allied (0x5B8CF0, __stdcall alliance, guild ID, reason; sub_5CD3B0): every
    // guild learns the removal (CGuild::OnAllianceGuildRemoved) and the slot of the guild is
    // cleared; FALSE (asserted, "Delete allied guild error!! ...") at the first slot whose guild
    // is not found, else TRUE (al).
    BOOL RemoveGuild(DWORD dwGuildID, BYTE byReason);
    // sub_5B8DD0 (__stdcall alliance; sub_5CD400): every slot is cleared and its guild learns
    // the end (CGuild::OnAllianceDisbanded), then ReleaseRecord. Nothing without a record.
    void Disband();
    // sub_5B9280 (alliance, guild pushed; ecx unused; sub_5C50B0): CGuild::NotifyAllyRenamed of
    // the guild on every other guild.
    void NotifyGuildRenamed(class CGuild* pGuild);

public:
    CInstanceAlliedClan*    m_pRecord;      // +4
};

C_ASSERT(sizeof(CAlliance) == 8);

typedef std::map<DWORD, CGuildCommon*> GuildMap;
typedef std::map<DWORD, CAlliance> AllianceMap;
typedef std::map<DWORD, CInstanceGuildWar*> GuildWarMap;

// The guild manager base (0x28 bytes).
class CGuildMgrCommon
{
public:
    // CGuildMgrCommon::ctor (0x441060)
    CGuildMgrCommon() {}
    // CGuildMgrCommon::dtor (0x4411f0)
    virtual ~CGuildMgrCommon() {}                                           // 0

    // CGuildMgrCommon::vf01 (0x441260, GuildCommonShard.cpp): every guild (ID <> 0), alliance
    // (ID <> 0) and guild war, then LinkGuildWars.
    virtual BOOL Load();                                                    // 1
    // CGuildMgrCommon::vf02 (0x4416e0, GuildCommonShard.cpp): clears and deletes the guilds,
    // releases alliance and war records.
    virtual void Clear();                                                   // 2
    // MgrCommon_Reset_441900 (0x441900; SR_GameServer 0x5D1E60, the base's slot 3): Clear, then
    // Load (both through the vftable); Load's result. The shard manager's CGuildManager::vf03
    // overrides it (always 1). Defined per server with Load / Clear (GuildCommonShard.cpp,
    // SR_GameServer\Guild\GuildMgrCommon.cpp).
    virtual BOOL Reset();                                                   // 3
    virtual CGuildCommon* CreateGuild(CInstanceGuild* pRecord) = 0;         // 4
    virtual BOOL AddHostileGuilds(CInstanceGuildWar* pWar) = 0;             // 5
    virtual BOOL RemoveHostileGuilds(CInstanceGuildWar* pWar) = 0;          // 6
    virtual WORD OnCombatResult(CInstanceGuildWar* pWar, GuildMember* pKiller,
                                GuildMember* pVictim, int nPoint,
                                const std::string& strKillerName,
                                const std::string& strVictimName) = 0;     // 7
    // CGuildMgrCommon::vf08 (0x441ef0): the alliance of the record's ID (a new one when there
    // is none), bound to the record.
    virtual CAlliance* AddAlliance(CInstanceAlliedClan* pRecord);           // 8
    // CGuildMgrCommon::vf09 (0x442030): NULL for ID 0 or an unknown alliance.
    virtual CAlliance* FindAlliance(DWORD dwAllianceID);                    // 9
    // CGuildMgrCommon::vf10 (0x4420f0, GuildCommonShard.cpp): releases the record and erases.
    virtual BOOL RemoveAlliance(DWORD dwAllianceID);                        // 10
    // CGuildMgrCommon::vf11 (0x442090): the alliance has the guild (FALSE when unknown).
    virtual BOOL AllianceHasGuild(DWORD dwAllianceID, DWORD dwGuildID);    // 11

    // CGuildMgrCommon::FindGuild (0x40bf10): NULL for ID 0 or an unknown guild.
    CGuildCommon* FindGuild(DWORD dwGuildID);

    // CGuildMgrCommon::LinkGuildWars (0x441920): AddHostileGuilds for every war.
    void LinkGuildWars();
    // CGuildMgrCommon::AddGuildWar (0x441990): FALSE when the war ID is known.
    BOOL AddGuildWar(CInstanceGuildWar* pWar);
    // CGuildMgrCommon::FindGuildWar (0x441a10)
    CInstanceGuildWar* FindGuildWar(DWORD dwWarID);
    // CGuildMgrCommon::RemoveGuildWar (0x441a70, GuildCommonShard.cpp): unlinks, erases and
    // releases the record.
    BOOL RemoveGuildWar(CInstanceGuildWar* pWar);
    // CGuildMgrCommon::LoadGuildById / LoadAllianceById (0x441b50 / 0x441d20,
    // GuildCommonShard.cpp): the record of a new guild / alliance from the DB, NULL on failure.
    static CInstanceGuild* LoadGuildById(DWORD dwGuildID);
    static CInstanceAlliedClan* LoadAllianceById(DWORD dwAllianceID);

public:
    GuildMap        m_mapGuild;         // +04
    AllianceMap     m_mapAlliance;      // +10
    GuildWarMap     m_mapGuildWar;      // +1C
};

C_ASSERT(FIELD_OFFSET(CGuildMgrCommon, m_mapGuild) == 0x04);
C_ASSERT(FIELD_OFFSET(CGuildMgrCommon, m_mapAlliance) == 0x10);
C_ASSERT(FIELD_OFFSET(CGuildMgrCommon, m_mapGuildWar) == 0x1C);
C_ASSERT(sizeof(CGuildMgrCommon) == 0x28);

// The points that win a guild war, by victory point index (0: none): dword_781AB0 of
// SR_ShardManager, dword_ADEBCC of SR_GameServer.
extern const DWORD g_adwGuildWarVictoryPoint[8];

// The data of a guild war request (0x0C bytes; sGuildJobData_Write 0x427e60 of SR_ShardManager,
// 0x470d40 of SR_GameServer): trs_guild_job of the shard manager, trs_wait_response +0x48 and
// trs_sm_guildjob +0x18C of the game server.
struct sGuildJobData
{
    // BYTE +0, DWORD +4, BYTE +1, DWORD +8.
    void Write(CMsg* pMsg) const;

    BYTE    m_b00;      // +0
    BYTE    m_b01;      // +1
    DWORD   m_dw04;     // +4
    DWORD   m_dw08;     // +8
};

C_ASSERT(sizeof(sGuildJobData) == 0x0C);

// The guild war request of a player (GuildWarRequest_ReadFromMsg, SR_ShardManager\Guild\Guild.h;
// checked by the game server's CGuildManager::RequestWar).
struct GUILD_WAR_REQUEST
{
    BYTE    b00;                    // +0
    BYTE    bVictoryPointIndex;     // +1
    DWORD   dwDuration;             // +4  packed: hours 10-14, days 15-19, minutes 20-25,
                                    //     seconds 26-31; 0x7FFFFFFF and above: no end
    DWORD   dwLodgedGold;           // +8  half of the stake
};

C_ASSERT(sizeof(GUILD_WAR_REQUEST) == 12);

// GuildWarRequest_ReadFromMsg (SR_ShardManager 0x43f5a0, SR_GameServer 0x51c980: the same code
// in the object of each caller, so an inline of this header): BYTE, DWORD duration, BYTE
// victory point index, DWORD gold.
inline void GuildWarRequest_ReadFromMsg(GUILD_WAR_REQUEST& request, CMsg* pMsg)
{
    *pMsg >> request.b00;
    *pMsg >> request.dwDuration;
    *pMsg >> request.bVictoryPointIndex;
    *pMsg >> request.dwLodgedGold;
}
