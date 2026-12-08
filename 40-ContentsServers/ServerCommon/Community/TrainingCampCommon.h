#pragma once

#include <windows.h>

#include <map>
#include <string>
#include <vector>

#include "BSNet/Msg/Msg.h"
#include "GuildCommon.h"
#include "ServerCommon/RefData/InstanceRecords.h"
#include "ServerCommon/PoolObject.h"

// Training camp (academy) classes shared with SR_GameServer: the camp with its members and the
// camp manager base (SR_ShardManager 0x455bd0..0x45ebf0). The camps live in _TrainingCamp, the
// members in _TrainingCampMember and the buffs of the members in _TrainingCampBuffStatus.

class CUser;
class CTrainingCampCommon;

// ---------------------------------------------------------------------------------------------
// The registration data of a recruit board entry (0x28 bytes): the base of the shard manager's
// TrainingCampRegData and the entry of the game server's trs_sm_trainingcampjob (+0x54;
// SR_GameServer ctor sub_471490, dtor sub_46D830).
struct TrainingCampRegInfo
{
    // Inlined in TrainingCampRegData::ctor (0x45d630) / sub_471490.
    TrainingCampRegInfo()
    {
        m_dwID = 0;
        m_dw04 = 0;
        m_byFlags = 0;
        m_strText.clear();
    }

    // 0x45d4c0 / 0x45d5d0 (SR_GameServer 0x5e2cf0 / 0x470ef0): ID, DWORD, flags, text.
    void ReadFromMsg(CMsg* pMsg);
    void WriteToMsg(CMsg* pMsg) const;

    DWORD           m_dwID;         // +00
    DWORD           m_dw04;         // +04
    BYTE            m_byFlags;      // +08 1 trainees wanted, 2 mentors wanted
    std::string     m_strText;      // +0C
};

C_ASSERT(sizeof(TrainingCampRegInfo) == 0x28);

// ---------------------------------------------------------------------------------------------
// Record setters (the guards are the tables' update flags)

// TrainingCampRecord::SetField48 (0x455bd0) / SetField52 (0x455c00) / SetString72 (0x455c30) /
// SetString100 (0x455ce0)
inline void TrainingCampRecord_SetGraduateCount(CInstanceTrainingCamp* p, int nValue)
{
    DBRecord_SetColumn(p, CInstanceTrainingCamp::s_TableInfo, p->GraduateCount, nValue, 3);
}

inline void TrainingCampRecord_SetEvaluationPoint(CInstanceTrainingCamp* p, int nValue)
{
    DBRecord_SetColumn(p, CInstanceTrainingCamp::s_TableInfo, p->EvaluationPoint, nValue, 3);
}

inline void TrainingCampRecord_SetCommentTitle(CInstanceTrainingCamp* p, std::string strValue)
{
    DBRecord_SetColumn(p, CInstanceTrainingCamp::s_TableInfo, p->CommentTitle, strValue, 4);
}

inline void TrainingCampRecord_SetComment(CInstanceTrainingCamp* p, std::string strValue)
{
    DBRecord_SetColumn(p, CInstanceTrainingCamp::s_TableInfo, p->Comment, strValue, 4);
}

// TrainingCamp_SetField20_Guarded_455D90 (0x455d90, RefObjID, no dirty group) /
// TrainingCampMemberRecord::SetByte82 (0x455db0) / SetByte83 (0x455de0) / SetField84 (0x455e10)
inline void TrainingCampMemberRecord_SetRefObjID(CInstanceTrainingCampMember* p, int nValue)
{
    DBRecord_SetColumn(p, CInstanceTrainingCampMember::s_TableInfo, p->RefObjID, nValue, 1);
}

inline void TrainingCampMemberRecord_SetCurLevel(CInstanceTrainingCampMember* p, BYTE byValue)
{
    DBRecord_SetColumn(p, CInstanceTrainingCampMember::s_TableInfo, p->CharCurLevel, byValue, 2);
}

inline void TrainingCampMemberRecord_SetMaxLevel(CInstanceTrainingCampMember* p, BYTE byValue)
{
    DBRecord_SetColumn(p, CInstanceTrainingCampMember::s_TableInfo, p->CharMaxLevel, byValue, 2);
}

inline void TrainingCampMemberRecord_SetHonorPoint(CInstanceTrainingCampMember* p, int nValue)
{
    DBRecord_SetColumn(p, CInstanceTrainingCampMember::s_TableInfo, p->HonorPoint, nValue, 3);
}

// TrainingCampMemberData::WriteToMsg (0x455e40): CampID, CharID, RefObjID, name, class, joined
// level, join date (16 bytes), current and maximum level, honor points.
void TrainingCampMemberRecord_WriteToMsg(CMsg* pMsg, const CInstanceTrainingCampMember* p);

// CTrainingCampCommon::WriteCampDataToMsg (0x45d7a0): 1 ID, 2 creation date, 4 rank, 8 comment
// title and comment.
void TrainingCampRecord_WriteToMsg(BYTE byMask, const CInstanceTrainingCamp* p, CMsg* pMsg);

// ---------------------------------------------------------------------------------------------
// Members

// One buff slot of a member (12 bytes, pooled).
struct TrainingCampMemberBuffData
{
public:
    // TrainingCampMemberBuffData::ctor (0x45d6a0)
    TrainingCampMemberBuffData()
        : m_pRecord(NULL)
    {
    }
    ~TrainingCampMemberBuffData()
    {
        DetachDBObject();
    }

    // TrainingCampMemberBuffData::vf00 (0x45d8f0)
    virtual void Release();                                                 // 0

    // 0x45d930: the record back to _TrainingCampBuffStatus.
    void DetachDBObject();
    void ResetForPool()
    {
        DetachDBObject();
    }

public:
    BYTE                                m_bInUse;   // +04
    CInstanceTrainingCampBuffStatus*    m_pRecord;  // +08

    static CChunkAllocatorST<TrainingCampMemberBuffData> s_Pool;
};

C_ASSERT(sizeof(TrainingCampMemberBuffData) == 12);

enum
{
    TRAINING_CAMP_CLASS_LEADER  = 0,
    TRAINING_CAMP_CLASS_MENTOR  = 1,
    TRAINING_CAMP_CLASS_TRAINEE = 2,
};

// One member of a camp (0x4C bytes, pooled).
struct TrainingCampMember
{
public:
    TrainingCampMember();                                                   // 0x45d6c0
    ~TrainingCampMember();                                                  // 0x45d730

    // TrainingCampMember::vf00 (0x45d9c0)
    virtual void Release();                                                 // 0

    // 0x45da00: buff slots by class, then the buff records.
    void Init(DWORD dwStatus, CUser* pUser, CInstanceTrainingCampMember* pRecord,
              CDBRecordList* pBuffs);
    // 0x45da80
    void Cleanup();
    void ResetForPool()
    {
        Cleanup();
    }
    // 0x45dad0: the record, the status byte, the DWORD and the four WORDs.
    void WriteToMsg(CMsg* pMsg);

    // TrainingCampMember_IsRank0 / _IsMentor / _IsTrainee (0x45db50 / 0x45db70 / 0x45db90)
    BOOL IsLeader() const
    {
        return m_pRecord ? m_pRecord->MemberClass == TRAINING_CAMP_CLASS_LEADER : FALSE;
    }
    BOOL IsMentor() const
    {
        return m_pRecord ? m_pRecord->MemberClass == TRAINING_CAMP_CLASS_MENTOR : FALSE;
    }
    BOOL IsTrainee() const
    {
        return m_pRecord ? m_pRecord->MemberClass == TRAINING_CAMP_CLASS_TRAINEE : FALSE;
    }
    // TrainingCampMember_GetCharID (0x45dbb0) / _GetNameCStr (0x45dbc0)
    DWORD GetCharID() const
    {
        return m_pRecord ? m_pRecord->CharID : 0;
    }
    const char* GetName() const
    {
        return m_pRecord ? m_pRecord->CharName.c_str() : NULL;
    }
    // TrainingCampMember::IsTraineeBelowLv31 (0x45dbe0): 40 - joined level for a trainee that
    // joined at level 30 or below, otherwise 0.
    int GetGraduateHonor() const;

    // 0x45dc10
    void ClearBuffs();
    // 0x45dcd0: 6 for the leader, 2 for a trainee, 0 otherwise.
    int GetBuffSlotCount() const;
    // 0x45dd00
    void LoadBuffs(CDBRecordList* pBuffs);
    // SR_GameServer 0x5e3a00 (IDA's j_STL_vector_Xran_85, member in ecx): the exp save-up buff,
    // slot 0 (checked: an empty vector throws out_of_range).
    TrainingCampMemberBuffData* GetSaveUpBuff()
    {
        return m_vecBuff.at(0);
    }
    // SR_GameServer only (SR_GameServer\Community\TrainingCamp.cpp):
    // sub_5E3A20 (member in edi): the buffs of type 4 with a donor in the slots from 1; -1
    // (logged) for a NULL buff or buff record.
    int CountDonorBuffs();
    // 0x5E3AB0 (IDA's NoOp_7, member in ecx): the save-up buff is of type 2; 0 (the NULL
    // pointer) without it.
    BOOL IsSaveUpBuffType2();
    // sub_5E38A0 (member in edi): the first buff of the slots 1 .. GetBuffSlotCount() - 1 whose
    // record has no donor (the record is not checked), NULL without one.
    TrainingCampMemberBuffData* FindFreeBuff();
    // sub_5E3900 (member in ecx): the first buff from slot 1 with a record of type 4, NULL
    // without one.
    TrainingCampMemberBuffData* FindDonorBuff();
    // sub_5E3980 (member in eax, donor in edi): the first buff from slot 1 with a record of the
    // donor, NULL without one.
    TrainingCampMemberBuffData* FindBuffByDonor(DWORD dwDonorCharID);
    // sub_5DD3F0 (member in eax; also reached through the jump sub_5DD490): a day (86400
    // seconds) has passed since the JoinDate of the record (the member may be kicked / may
    // leave); FALSE for a NULL member or no record.
    BOOL IsPastFirstDay();
    // sub_5E3760 (member in esi, offset in edx): HonorPoint of the record plus the offset; a
    // negative sum is asserted and not stored, a change sets the dirty bit 8. The HonorPoint
    // afterwards; 0 (asserted) without a record.
    int AddHonorPoint(int nOffset);

public:
    DWORD                                       m_dwStatus;     // +04 -1 when free
    DWORD                                       m_dw08;         // +08
    WORD                                        m_aw0C[4];      // +0C
    DWORD                                       m_nBuffType4;   // +14 buffs of type 4
    DWORD                                       m_dwBuffType12; // +18 1: a buff of type 1 or 2
    BYTE                                        m_pad1C[0x14];  // +1C
    BYTE                                        m_bInUse;       // +30
    CInstanceTrainingCampMember*                m_pRecord;      // +34
    CUser*                                      m_pUser;        // +38 while online
    std::vector<TrainingCampMemberBuffData*>    m_vecBuff;      // +3C

    static CChunkAllocatorST<TrainingCampMember> s_Pool;
};

C_ASSERT(FIELD_OFFSET(TrainingCampMember, m_bInUse) == 0x30);
C_ASSERT(FIELD_OFFSET(TrainingCampMember, m_vecBuff) == 0x3C);
C_ASSERT(sizeof(TrainingCampMember) == 0x4C);

// ---------------------------------------------------------------------------------------------
// Camp

typedef std::map<DWORD, TrainingCampMember*> TrainingCampMemberMap;

class CTrainingCampCommon
{
public:
    CTrainingCampCommon();                                                  // 0x45de80
    // 0x45df50 (deleting 0x45dee0): Clear, then no records.
    virtual ~CTrainingCampCommon();                                         // 0
    // 0x45e0d0: the camp record and its members (with their buffs) from the DB.
    virtual BOOL Load(CInstanceTrainingCamp* pCamp);                       // 1
    // 0x45dfc0: frees the members and the camp record.
    virtual void Clear();                                                   // 2
    // 0x45e340
    virtual void AddMember(DWORD dwStatus, CInstanceTrainingCampMember* pRecord, CUser* pUser,
                           CDBRecordList* pBuffs);                          // 3
    // 0x45e460: the camp data selected by byMask, then the members.
    virtual void WriteToMsg(CMsg* pMsg, BYTE byMask);                      // 4
    // 0x45e3d0: member count byte and the members.
    virtual void WriteMembersToMsg(CMsg* pMsg);                            // 5

    // Guild_GetID_45E4F0 (0x45e4f0, the same function as CGuildCommon::GetID)
    DWORD GetID() const
    {
        return Guild_GetRecordID(m_pCamp);
    }
    // 0x45e490: NULL for 0 or an unknown character.
    TrainingCampMember* FindMember(DWORD dwCharID);
    // CTrainingCampCommon::IsMemberFlagSet (0x45e500)
    BOOL IsMemberLeader(DWORD dwCharID);
    // 0x45e530 / 0x45e5b0
    DWORD CountMentors();
    DWORD CountTrainees();
    // TrainingCamp_IsMentorFull (0x45e5a0, 2 mentors) / TrainingCamp_IsTraineeFull (0x45e620, 5)
    BOOL IsMentorFull()
    {
        return CountMentors() >= 2;
    }
    BOOL IsTraineeFull()
    {
        return CountTrainees() >= 5;
    }

    // Game server (SR_GameServer\Community\TrainingCamp.cpp): sub_5E44E0 (camp in esi; the 0xB47A answer):
    // GraduateCount of the record, asserted (then read) without one.
    int GetGraduateCount();
    // Game server (TrainingCamp.cpp): sub_5E43A0 (camp in eax): the Rank of the record, 5 without
    // one.
    BYTE GetRank();
    // Game server (TrainingCamp.cpp): sub_5DD350 (camp in eax; CGObjPC::CheckCampLeaderRequest):
    // the seconds left until seven days (604800 seconds) after the CreationDate of the record,
    // 0 when they have passed or without a record.
    DWORD GetFirstWeekSecondsLeft();

    // The DB loads of TrainingCampCommon.obj (free functions of the original, SR_ShardManager
    // 0x45e630 / 0x45e780 / 0x45ebf0; the game server has its copies in its training camp
    // range). Static members of the shared base, so that the CTrainingCamp::DBLoad* calls of
    // both modules reach them.
    // TrainingCamp_DBLoadMember (0x45e630): the member record of dwCharID in dwCampID, NULL for
    // 0 or a failed query.
    static CInstanceTrainingCampMember* DBLoadMember(DWORD dwCharID, DWORD dwCampID);
    // TrainingCamp_DBLoadMemberBuffs (0x45e780): the buff records of a member by slot; TRUE when
    // there is at least one.
    static BOOL DBLoadMemberBuffs(DWORD dwCampID, CDBRecordList* pList, DWORD dwCharID);
    // TrainingCamp_DBLoadCamp (0x45ebf0)
    static CInstanceTrainingCamp* DBLoadCamp(DWORD dwCampID);

public:
    CInstanceTrainingCamp*          m_pCamp;        // +04
    CInstanceTrainingCampMember*    m_pLeader;      // +08
    TrainingCampMemberMap           m_mapMember;    // +0C
};

C_ASSERT(FIELD_OFFSET(CTrainingCampCommon, m_mapMember) == 0x0C);
C_ASSERT(sizeof(CTrainingCampCommon) == 0x18);

// ---------------------------------------------------------------------------------------------
// Camp manager

typedef std::map<DWORD, CTrainingCampCommon*> TrainingCampMap;

class CTrainingCampMgrCommon
{
public:
    // CTrainingCampMgrCommon::StaticCtor (0x45e830, part of the manager's static constructor)
    CTrainingCampMgrCommon() {}
    // 0x45e900 (deleting 0x45e890): the camps are not freed.
    virtual ~CTrainingCampMgrCommon() {}                                    // 0
    // 0x45e950: every camp of _TrainingCamp ("WHERE ID <> 0") through AddCamp.
    virtual BOOL Load();                                                    // 1
    // 0x45eb30: clears and deletes every camp.
    virtual void Clear();                                                   // 2
    // Reloads everything; TRUE (the shard manager's vf03 always returns 1).
    virtual BOOL Reload() = 0;                                              // 3
    virtual CTrainingCampCommon* AddCamp(CInstanceTrainingCamp* pCamp) = 0; // 4

    // MgrCommon_Reset_441900 (0x441900): Clear, then Load.
    BOOL ClearAndLoad()
    {
        Clear();
        return Load();
    }

    // CTrainingCampMgrCommon::FindCamp (0x40be70): NULL for ID 0 or an unknown camp.
    CTrainingCampCommon* FindCamp(DWORD dwCampID)
    {
        if (!dwCampID)
            return NULL;
        TrainingCampMap::iterator it = m_mapCamp.find(dwCampID);
        if (it == m_mapCamp.end())
            return NULL;
        return it->second;
    }

public:
    TrainingCampMap     m_mapCamp;      // +04
};

C_ASSERT(FIELD_OFFSET(CTrainingCampMgrCommon, m_mapCamp) == 0x04);
C_ASSERT(sizeof(CTrainingCampMgrCommon) == 0x10);

// ---------------------------------------------------------------------------------------------
// DB loads

// The instance table slots of the training camp records (CShardDB::GetTable /
// GetInstanceTables; the same slots in both modules).
enum
{
    SHARD_TABLE_TRAINING_CAMP           = 0x16,
    SHARD_TABLE_TRAINING_CAMP_MEMBER    = 0x17,
    SHARD_TABLE_TRAINING_CAMP_BUFF      = 0x19,
};

