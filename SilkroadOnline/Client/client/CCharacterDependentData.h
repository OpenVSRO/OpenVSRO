#pragma once

#include <windows.h>
#include <stddef.h>           // offsetof
#include "BSLib/PoolStl.h"    // LList, LMap, LSet, LVector, LWString
#include "CObjChild.h"
#include "CPartyRegDataMgr.h"
#include "SPartyInfo.h"
#include "CMentorRegDataMgr.h"
#include "SGuildInfo.h"
#include "SCharacterDerivedStats.h"
#include "SFriend.h"
#include "SStoredEntry.h"
#include "SInvitation.h"
#include "STrainingCampInfo.h"
#include "STrainingCampValue.h"
#include "SGuildPositionRecord.h"
#include "SGuildWarDef.h"
#include "SPartyMemberPacket.h"

class CIGIDObject;
class CMsgStreamBuffer;

// CCharacterDependentData: the data of the logged-in character that the server streams after the
// character select (party, party matching, guild, alliance, hostile guilds, votes, friends, stored
// entries, invitations, training camp, guild positions, reference flags). RTTI
// .?AVCCharacterDependentData@@, base CObjChild, vftable 0xDE1594 (CObjChild's seven slots; only the
// scalar deleting destructor 0x99C3C0 is its own). Source CharacterDependentData.cpp. One static
// instance g_charDependentData (0xEEEBD8, 0x33C bytes; constructed by the CRT initialiser 0xD75D85,
// destroyed by 0xD7CD30).
class CCharacterDependentData : public CObjChild
{
public:
    // 0x99C1C0
    CCharacterDependentData();
    // 0x99BAF0 (scalar deleting destructor 0x99C3C0)
    virtual ~CCharacterDependentData();

    // --- inlined accessors (they take the global as ECX) -------------------------------------
    SPartyInfo*              GetParty()                 { return &m_party; }            // 0x986F50
    // 0x986F60: a new party: the three setting bits, active, no members yet; by0C set unless the
    // local character's object kind is the default one.
    void                     SetPartySettings(BYTE bySetting1, BYTE bySetting2, BYTE bySetting4);
    BYTE                     SetLocalPartyLeader(BYTE bLeader) { m_party.bLocalIsLeader = bLeader; return bLeader; } // 0x986FB0
    // 0x987050: the party is full: 4 members in a party keeping its experience (dw00 0), 8 in one
    // sharing it (dw00 1).
    bool                     IsPartyFull() const        { return (m_party.dw00 == 0 && m_party.nMemberCount == 4)
                                                                 || (m_party.dw00 == 1 && m_party.nMemberCount == 8); }
    bool                     IsPartyActive() const      { return m_party.bActive != 0; } // 0x987070
    bool                     IsLocalPartyLeader() const { return m_party.bLocalIsLeader != 0; } // 0x987080
    SCharacterDerivedStats*  GetDerivedStats()          { return &m_derivedStats; }     // 0x987090
    SGuildInfo*              GetGuild()                 { return &m_guild; }            // 0x9870D0
    LWString*                GetLocalName()             { return &m_strLocalName; }     // 0x9870F0
    DWORD                    GetAllianceMasterGuildId() const { return m_dwAllianceMasterGuildId; } // 0x987110
    STrainingCampInfo*       GetTrainingCamp()          { return &m_camp; }             // 0x987130
    // 0x987140: the local player has a training camp (its +0x20 byte).
    bool                     HasTrainingCamp()          { return GetTrainingCamp()->byValue20 != 0; }
    void                     SetTrainingCampHonorLevel(BYTE byLevel) { m_camp.byValue34 = byLevel; } // 0x987150
    // 0x987180: the fortress state byte of the fortress answer (kinds 3 / 4).
    void                     SetDw310(BYTE byValue)     { m_dw310 = byValue; }
    // 0x9870E0: the guild's +0x04 byte (CNIFHostileGuild enables its buttons only when set).
    bool                     IsGuildByte04Set()         { return GetGuild()->by04 != 0; }
    // 0x988A50: the guild belongs to an alliance (mapAllianceGuilds not empty).
    bool                     HasAllianceGuilds()        { return GetGuild()->mapAllianceGuilds.size() != 0; }
    // 0x988A70: the guild has guild wars (mapHostileGuilds not empty).
    bool                     HasHostileGuilds()         { return GetGuild()->mapHostileGuilds.size() != 0; }
    // 0x989CE0: strName is the guild master's name.
    bool                     IsGuildMaster(const LWString& strName) { return GetGuild()->strMasterName == strName; }
    // 0x989D20 (inlined by most callers): strName is the training camp master's name (the camp carries it).
    bool                     IsTrainingCampMaster(const LWString& strName) { return GetTrainingCamp()->strName == strName; }
    DWORD                    GetSiegeGuildCount() const { return (DWORD)m_setSiegeGuilds.size(); } // 0x988A90

    // 0x98C8E0: assign the local character name.
    void SetLocalName(const wchar_t* pszName);
    // 0x99A290: reset all the character data (logout / character select).
    void ResetCharacterData();
    // 0x986FC0: the default orbit of the game camera (CGInterface::OnCreate on a fresh login):
    // field of view 60, focus (0, 0, 80), pitch 0.19, yaw 3.14, roll 0, distance 40. The receiver is
    // unused; the main frame's camera is written.
    void SetDefaultCameraParameters();

    // --- party -----------------------------------------------------------------------------
    // 0x998BE0: free every member's name label, empty the member list, reset the leader / count.
    void          ClearPartyMembers();
    // 0x991E80 / 0x991EF0 / 0x991F60 / 0x992020 / 0x9920A0 / 0x992160: update the member dwPlayerId.
    void          SetPartyMemberModelId(DWORD dwPlayerId, DWORD dwModelId);
    void          SetPartyMemberLevel(DWORD dwPlayerId, DWORD dwLevel);
    void          SetPartyMemberVitals(DWORD dwPlayerId, int nHealth, int nMaxHealth, int nMana, int nMaxMana);
    void          SetPartyMemberGuildName(DWORD dwPlayerId, const LWString& strGuildName);
    void          SetPartyMemberPosition(DWORD dwPlayerId, short nRegionId, short nX, short nY, short nZ,
                                         DWORD dwExtra);
    void          SetPartyMemberState(DWORD dwPlayerId, DWORD dwState1, DWORD dwState2);
    // 0x9921E0 / 0x992260 / 0x992380: the member with that player id / name / window slot, or NULL.
    SPartyMember* FindPartyPlayerById(DWORD dwPlayerId);
    SPartyMember* FindPartyPlayerByName(const LWString& strName);
    SPartyMember* FindPartyPlayerByIndex(int nSlotIndex);
    // 0x992400: the nIndex-th member in list order, or NULL.
    SPartyMember* GetPartyMemberByIndex(int nIndex);
    // 0x992710: the window slot of the member named strName, -1 when there is none.
    int           FindPartyMemberIndexByName(LWString strName);
    // 0x9928F0 / 0x992940: whether the active party has that member.
    bool          HasPartyMember(DWORD dwPlayerId);
    bool          HasPartyMemberNamed(const LWString& strName);
    // 0x9958A0: set the party master and move its member to the front of the list.
    void          SetPartyLeader(DWORD dwLeaderId);
    // 0x99A2E0: append a member (window slot = the old member count) with its name label and its
    // id -> name entry. The label shows "*" + name while SPartyInfo::by0C is set. nMaxHealth /
    // nMaxMana: the gauge steps of the packet's health / mana nibbles (the handlers pass 10, 10).
    void          AddPartyMember(SPartyMemberPacket packet, int nMaxHealth, int nMaxMana);
    // 0x998CB0: remove the member dwPlayerId (its label too) and close the window-slot gap.
    void          RemovePartyMember(DWORD dwPlayerId);
    // 0x992490: swap the window slots of two members; false when either is missing.
    bool          SwapPartyMemberSlots(DWORD dwPlayerId1, DWORD dwPlayerId2);
    // 0x998F70: the game objects of the named members that are alive or down (life state 3 / 2).
    void          CollectPartyObjects(LVector<CIGIDObject*>::Type* pOut);

    // --- friends -----------------------------------------------------------------------------
    void          ClearFriends();                                                       // 0x9970E0
    void          AddFriend(DWORD dwFriendId, const LWString& strName, DWORD dwRefObjId, BYTE byStatus); // 0x9971C0
    void          RemoveFriend(DWORD dwFriendId);                                       // 0x997290
    void          SetFriendStatus(DWORD dwFriendId, BYTE byStatus);                     // 0x997350
    bool          HasFriendName(const LWString& strName);                               // 0x997410
    SFriend*      FindFriend(DWORD dwFriendId);                                         // 0x997510
    void          CopyFriends(LMap<DWORD, SFriend*>::Type& mapOut);                     // 0x997570

    // --- stored entries ------------------------------------------------------------------------
    void          ClearStoredEntries();                                                 // 0x992C10
    void          AddStoredEntry(const LWString& strSender, DWORD dwValue1C, DWORD dwPackedTime, BYTE byReadState); // 0x992CA0
    SStoredEntry* GetStoredEntry(BYTE byIndex);                                         // 0x992E00
    bool          AreStoredEntriesLoaded() const { return m_bStoredEntriesLoaded != 0; }   // 0x987120 (inline)
    void          CopyStoredEntries(LList<SStoredEntry*>::Type& listOut);               // 0x992E50
    void          SetStoredEntryText(BYTE byIndex, const LWString& strText);            // 0x997840 (marks it read)
    void          RemoveStoredEntry(BYTE byIndex);                                      // 0x997870

    // --- invitations ---------------------------------------------------------------------------
    void          AddInvitation(DWORD dwValue00, BYTE byValue04, LWString strName, BYTE byValue24,
                                BYTE byValue25, DWORD dwValue28, LWString strText);     // 0x993230
    void          ClearInvitations();                                                   // 0x993360
    void          CopyInvitations(LList<SInvitation*>::Type& listOut);                  // 0x9933E0

    // --- guild ---------------------------------------------------------------------------------
    void          RefreshAllianceGuildDisplay();                                        // 0x995BC0
    void          ClearAllianceData();                                                  // 0x996C50
    void          ClearAllGuildData();                                                  // 0x9990F0
    DWORD         FindGuildMemberWithRole16();                                          // 0x995D00
    DWORD         FindGuildMemberWithRole8();                                           // 0x995D70
    void          CopyGuildMembers(LMap<DWORD, SGuildMember*>::Type& mapOut);           // 0x995DE0
    bool          HasGuildMemberName(const LWString& strName);                          // 0x995ED0
    LWString*     GetGuildMemberName(DWORD dwMemberId);                                 // 0x995FD0
    SGuildMember* FindGuildMember(DWORD dwMemberId);                                    // 0x996040
    SGuildMember* FindGuildMemberByName(const LWString& strName);                       // 0x9960A0
    void          RemoveGuildMember(DWORD dwMemberId);                                  // 0x996540
    // 0x996C20: member dwMemberId becomes the guild master (its name is the master name).
    void          SetGuildMaster(DWORD dwMemberId);
    // 0x9961A0: add a member record (byAuthority picks the fortress role title text); an existing id
    // keeps its record (the new one leaks, as in the original).
    void          AddGuildMember(DWORD dwMemberId, const LWString& strName, DWORD dwRefObjId, BYTE by24,
                                 BYTE by25, DWORD dw28, DWORD dw2C, BYTE by26, DWORD dwDonatedPoints,
                                 DWORD dw34, DWORD dw38, LWString strNickName, BYTE byAuthority);
    // 0x99C3E0: rank the members by dwDonatedPoints (most points rank 1, equal points share a
    // rank, the next distinct value is the previous rank + 1).
    void          RecomputeGuildMemberRanks();
    bool          IsGuildMemberWithRole1(const LWString& strName);                      // 0x997EA0
    bool          IsGuildMemberWithRole2(const LWString& strName);                      // 0x997ED0
    bool          IsGuildMemberWithRole4(const LWString& strName);                      // 0x997F00
    bool          IsGuildMemberWithRole8(const LWString& strName);                      // 0x997F30
    bool          IsGuildMemberWithRole16(const LWString& strName);                     // 0x997F60
    bool          IsGuildMemberWithRole32(const LWString& strName);                     // 0x997F90
    int           CountGuildMembersWithRole2()  { return CountGuildMembersWithRole(2); }   // 0x997FC0
    int           CountGuildMembersWithRole4()  { return CountGuildMembersWithRole(4); }   // 0x998030
    int           CountGuildMembersWithRole8()  { return CountGuildMembersWithRole(8); }   // 0x9980A0
    int           CountGuildMembersWithRole16() { return CountGuildMembersWithRole(16); }  // 0x998110
    int           CountGuildMembersWithRole32() { return CountGuildMembersWithRole(32); }  // 0x998180
    // The shared body of the five counters above (each original is its own copy).
    int           CountGuildMembersWithRole(BYTE byRole);

    void            AddAllianceGuild(DWORD dwGuildId, BYTE byLevel, const LWString& strName,
                                     const LWString& strMasterName, DWORD dwMasterRefObjId, BYTE byMemberCount); // 0x999120
    void            RemoveAllianceGuild(DWORD dwGuildId);                               // 0x996C70
    bool            IsAllianceGuild(DWORD dwGuildId);                                   // 0x996D10
    bool            IsAllianceGuildName(const LWString& strName);                       // 0x996D60
    SAllianceGuild* FindAllianceGuild(DWORD dwGuildId);                                 // 0x996E70
    SAllianceGuild* FindAllianceMasterGuild();                                          // 0x996ED0
    // 0x996F30: the master name of the alliance guild dwGuildId; false when there is none.
    bool            SetAllianceGuildMasterName(DWORD dwGuildId, const LWString& strMasterName);
    bool            SetAllianceGuildLevel(DWORD dwGuildId, BYTE byLevel);               // 0x996F60
    bool            SetAllianceGuildMemberCount(DWORD dwGuildId, BYTE byCount);         // 0x996F80

    void               AddHostileGuild(const SGuildWarDef& def, const LWString& strName); // 0x999260
    void               RemoveHostileGuild(DWORD dwWarId);                               // 0x996FA0
    bool               IsHostileGuild(DWORD dwWarId);                                   // 0x997030
    SHostileGuildInfo* FindHostileGuild(DWORD dwWarId);                                 // 0x997080
    SHostileGuildInfo* FindHostileGuildById(DWORD dwGuildId);                           // 0x992BA0
    bool               IsHostileGuildName(const LWString& strName);                     // 0x992A90

    // 0x98B200 (index lib): the siege guild set is emptied (packet 0x385F kind 16).
    void          ClearSiegeGuilds();
    // 0x9981F0 (index lib): dwGuildId joins the siege guild set; false (and nothing) for 0.
    bool          AddSiegeGuild(DWORD dwGuildId);
    // 0x998230: whether dwGuildId is in the siege guild set (+0x304; 0 never).
    bool          IsSiegeGuild(DWORD dwGuildId);
    // 0x998280: the relation code of a guild to the local character: 0xCD no fortress war, 0xC8 no
    // guild, 0xC9 both siege, 0xCA only it, 0xCB ally / own, 0xCC other.
    int           GetGuildRelationshipCode(DWORD dwGuildId);

    // --- guild votes ---------------------------------------------------------------------------
    SGuildVote*   FindVoteByType(BYTE byType);                                          // 0x99D640
    void          AddVote(DWORD dwVoteId, BYTE byType, DWORD dwValue0C);                // 0x99D7E0
    void          RemoveVote(DWORD dwVoteId);                                           // 0x99D8A0
    DWORD         GetPendingVoteValue();                                                // 0x99DA70
    SGuildVote*   FindVote(DWORD dwVoteId);                                             // 0x99DA90
    char          ChangeVoteChoice(DWORD dwVoteId, char nOldIndex, char nNewIndex);     // 0x99DAF0 (the new count)
    SGuildVote*   SetVoteValue0C(DWORD dwVoteId, DWORD dwValue);                        // 0x99DB20

    // --- guild positions ------------------------------------------------------------------------
    SGuildPositionRecord* FindLocalGuildPosition();                                     // 0x998480
    LVector<SGuildPositionRecord*>::Type GetRankedPositions() const { return m_vecRankedPositions; } // 0x998560 (a copy)
    // 0x99C5B0: rank the position records by dwValue (ascending; equal values share the rank of the
    // first, the next value skips the shared places) and list them in that order (by name within
    // a value) in m_vecRankedPositions. Returns true.
    bool          RankGuildPositions();

    // --- reference flags (a bit vector per key) -------------------------------------------------
    void          ClearReferenceFlags();                                                // 0x998640
    bool          TestReferenceFlag(DWORD dwKey, DWORD nFlag);                          // 0x998590
    void          AppendReferenceFlagWord(DWORD dwKey, DWORD dwWord);                   // 0x99BFF0
    bool          SetReferenceFlags(DWORD dwKey, DWORD nWordIndex, DWORD dwBits);       // 0x99C130

    // --- training camp ---------------------------------------------------------------------------
    void          ClearTrainingCampValueMap();                                          // 0x98B1C0
    void          ClearTrainingCampMembers();                                           // 0x992EC0
    void          ResetTrainingCampState();                                             // 0x992FE0
    bool          IsCategoryFull(BYTE byGrade);                                         // 0x993040
    STrainingCampMember* FindTrainingCampMemberByName(const LWString& strName);         // 0x993120
    STrainingCampMember* FindTrainingCampMemberByKey(DWORD dwMemberId);                 // 0x997AC0
    void          AddTrainingCampMember(DWORD dwValue00, DWORD dwMemberId, DWORD dwValue08,
                                        const LWString& strName, BYTE byValue44, BYTE byValue46,
                                        DWORD dwValue48, DWORD dwValue4C, DWORD dwValue50,
                                        DWORD dwValue54, BYTE byValue58, BYTE byValue59,
                                        DWORD dwValue5C, BYTE byValue74, DWORD dwValue78,
                                        WORD wValue7C, WORD wValue7E, WORD wValue80, WORD wValue82,
                                        const LWString& strText);                       // 0x997900
    void          UpdateTrainingCampMember(DWORD dwMemberId, LWString strText, WORD wValue7C,
                                           WORD wValue7E, WORD wValue80, WORD wValue82,
                                           DWORD dwValue78);                            // 0x997B20
    void          RemoveTrainingCampMember(DWORD dwMemberId);                           // 0x997C10
    bool          SetTrainingCampMemberValue(DWORD dwKey, DWORD dwValue);               // 0x997CA0
    void          EraseTrainingCampValue(DWORD dwKey);                                  // 0x997D30
    void          CopyTrainingCampValues(LMap<DWORD, STrainingCampValue*>::Type& mapOut); // 0x997DB0
    STrainingCampValue* FindTrainingCampValue(DWORD dwKey);                             // 0x997E40
    void          AddTrainingCampMemberValue(DWORD dwKey, DWORD dwValue);               // 0x999960
    // 0x98CB60: assign the camp name (m_camp.strName) from a member name.
    void          SetTrainingCampName(const LWString& strName);
    // 0x98CBB0: the camp notice: its title (m_camp.strText38) and text (m_camp.strText54).
    void          SetTrainingCampNotice(const LWString& strTitle, const LWString& strText);
    // 0x98E120 (index name ComputeRankFromValue): the member's rank from its grade (byValue44) and
    // level (byValue59): grade 0 at level 60+ is rank 7 and names the camp after the member; grade 1
    // at 40..49 / 50+ is 5 / 6; grade 2 at 1..10 / 11..20 / 21..30 / 31+ is 1 / 2 / 3 / 4.
    void          ComputeRankFromValue(STrainingCampMember* pMember);

    // --- packet readers (the strings arrive narrow and are converted) -----------------------------
    // 0x9965E0: the guild header (id, name, the texts +0x50 / +0x6C, ...), its members (the member
    // whose by25 is 0 also names the guild master) and its votes.
    void          ReadGuildData(CMsgStreamBuffer* pMsg);
    // 0x9993B0: the friend list (count byte, then id / name / model / status).
    void          ReadFriends(CMsgStreamBuffer* pMsg);
    // 0x9976A0: the stored entries; sets m_bStoredEntriesLoaded.
    void          ReadStoredEntries(CMsgStreamBuffer* pMsg);
    // 0x99A810: the union ids (+0x248 / +0x244), the alliance master and the alliance guilds (their
    // emblems registered with the guild manager).
    void          ReadAllianceGuilds(CMsgStreamBuffer* pMsg);
    // 0x99AB20: the hostile guild wars (an empty war record is skipped).
    void          ReadHostileGuilds(CMsgStreamBuffer* pMsg);
    // 0x999550: the training camp members (at most 8).
    void          ReadTrainingCampMembers(CMsgStreamBuffer* pMsg);
    // 0x99ACE0: the training camp header, then its members.
    void          ReadTrainingCampData(CMsgStreamBuffer* pMsg);
    // 0x99D920: the result of a guild vote (its choices appended).
    void          ReadVoteResult(CMsgStreamBuffer* pMsg);
    // 0x987100
    void          SetAllianceMasterGuildId(DWORD dwGuildId) { m_dwAllianceMasterGuildId = dwGuildId; }

public:
    SPartyInfo                                      m_party;                   // +0x020
    CPartyRegDataMgr                                m_partyReg;                // +0x080 (global 0xEEEC58)
    CMentorRegDataMgr                               m_mentorReg;               // +0x0DC (global 0xEEECB4)
    SGuildInfo                                      m_guild;                   // +0x148
    SCharacterDerivedStats                          m_derivedStats;            // +0x200 (uninitialised by
                                                                               //   the original; zeroed)
    LWString                                        m_strLocalName;            // +0x224
    DWORD                                           m_dwAllianceMasterGuildId; // +0x240 FindAllianceMasterGuild key
                                                                               //   (CNIFAllianceSlot: orange row)
    DWORD                                           m_dwAllianceId;            // +0x244 (cleared with +0x240)
    DWORD                                           m_dw248;                   // +0x248
    LMap<DWORD, SFriend*>::Type                     m_mapFriends;              // +0x24C
    BYTE                                            m_bStoredEntriesLoaded;    // +0x258
    BYTE                                            m_abyReserved259[3];
    LList<SStoredEntry*>::Type                      m_listStoredEntries;       // +0x25C
    STrainingCampInfo                               m_camp;                    // +0x268
    LList<SInvitation*>::Type                       m_listInvitations;         // +0x2E4
    DWORD                                           m_dw2F0;                   // +0x2F0 (not accessed)
    LMap<DWORD, STrainingCampValue*>::Type          m_mapCampValues;           // +0x2F4
    DWORD                                           m_dw300;                   // +0x300
    LSet<DWORD>::Type                               m_setSiegeGuilds;          // +0x304
    DWORD                                           m_dw310;                   // +0x310
    LMap<LWString, SGuildPositionRecord*>::Type     m_mapGuildPositions;       // +0x314 keyed by the member name
    LVector<SGuildPositionRecord*>::Type            m_vecRankedPositions;      // +0x320 RankGuildPositions
    LMap<DWORD, LVector<DWORD>::Type>::Type         m_mapReferenceFlags;       // +0x330

};


C_ASSERT(sizeof(CCharacterDependentData) == (sizeof(void*) == 8 ? 1048 : 0x33C));
C_ASSERT(offsetof(CCharacterDependentData, m_party) == (sizeof(void*) == 8 ? 56 : 0x020));
C_ASSERT(offsetof(CCharacterDependentData, m_partyReg) == (sizeof(void*) == 8 ? 192 : 0x080));
C_ASSERT(offsetof(CCharacterDependentData, m_mentorReg) == (sizeof(void*) == 8 ? 304 : 0x0DC));
C_ASSERT(offsetof(CCharacterDependentData, m_guild) == (sizeof(void*) == 8 ? 432 : 0x148));
C_ASSERT(offsetof(CCharacterDependentData, m_derivedStats) == (sizeof(void*) == 8 ? 648 : 0x200));
C_ASSERT(offsetof(CCharacterDependentData, m_strLocalName) == (sizeof(void*) == 8 ? 688 : 0x224));
C_ASSERT(offsetof(CCharacterDependentData, m_dwAllianceMasterGuildId) == (sizeof(void*) == 8 ? 720 : 0x240));
C_ASSERT(offsetof(CCharacterDependentData, m_mapFriends) == (sizeof(void*) == 8 ? 736 : 0x24C));
C_ASSERT(offsetof(CCharacterDependentData, m_bStoredEntriesLoaded) == (sizeof(void*) == 8 ? 752 : 0x258));
C_ASSERT(offsetof(CCharacterDependentData, m_listStoredEntries) == (sizeof(void*) == 8 ? 760 : 0x25C));
C_ASSERT(offsetof(CCharacterDependentData, m_camp) == (sizeof(void*) == 8 ? 776 : 0x268));
C_ASSERT(offsetof(CCharacterDependentData, m_listInvitations) == (sizeof(void*) == 8 ? 920 : 0x2E4));
C_ASSERT(offsetof(CCharacterDependentData, m_mapCampValues) == (sizeof(void*) == 8 ? 944 : 0x2F4));
C_ASSERT(offsetof(CCharacterDependentData, m_setSiegeGuilds) == (sizeof(void*) == 8 ? 968 : 0x304));
C_ASSERT(offsetof(CCharacterDependentData, m_mapGuildPositions) == (sizeof(void*) == 8 ? 992 : 0x314));
C_ASSERT(offsetof(CCharacterDependentData, m_vecRankedPositions)      == (sizeof(void*) == 8 ? 1008 : 0x320));
C_ASSERT(offsetof(CCharacterDependentData, m_mapReferenceFlags) == (sizeof(void*) == 8 ? 1032 : 0x330));

extern CCharacterDependentData g_charDependentData;   // 0x00EEEBD8

// 0x00EEDC04: the ids of the guilds at war with the local guild (ReadHostileGuilds inserts the local
// guild; CICUser keeps it current; CICharactor colours the names of their members). Owner unresolved.
extern LSet<DWORD>::Type g_guildWarMap;

// 0x98CAA0 (free, cdecl, returns by value): the kindred icon of a country (0 China, 1 Europe; an
// empty path otherwise); bSmall picks the 16-pixel icon.
LString GetKindredIconPath(BYTE byCountry, BOOL bSmall);
