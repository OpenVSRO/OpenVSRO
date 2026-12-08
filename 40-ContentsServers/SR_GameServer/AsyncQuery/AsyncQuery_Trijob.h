#pragma once

#include <string>
#include "AsyncQuery_LogWriter.h"


class CGObjPC;

class CDBRecord;

// The kinds of an AQ_Trijob (Init / Execute switch over 0..7).
enum
{
    TRIJOB_QUERY_OLD_INFO           = 0,    // _QueryOldTrijobInfo: three outputs
    TRIJOB_CAN_ASSIGN_NICKNAME      = 1,    // _CanAssignThisNickName: return value
    TRIJOB_ASSIGN_NICKNAME          = 2,    // _AssignNickName: return value
    TRIJOB_ADD_REWARD               = 3,    // _AddTrijobReward
    TRIJOB_DELETE_OLD_DATA          = 4,    // _DeleteOldTrijobData
    TRIJOB_GET_OLD_DATA             = 5,    // _GetOldTrijobData: seven outputs
    TRIJOB_INSERT_SAFE_TRADE        = 6,    // _InsertCharTrijobSafeTradeData: return value >= 0
    TRIJOB_DELETE_SAFE_TRADE        = 7,    // _DeleteCharTrijobSafeTradeData: return value >= 0
};

// The 64 bytes the caller passes by value (copied to AQ_Trijob +30). Its meaning depends on the
// kind: the job type (kinds 0, 6, 7: byte 0), the nick name (kinds 1, 2) or the reward value
// (kind 3: DWORD 0).
union TRIJOB_JOB_DATA
{
    BYTE    byValue;
    DWORD   dwValue;
    char    szName[0x40];
};

C_ASSERT(sizeof(TRIJOB_JOB_DATA) == 0x40);

// One old job of _GetOldTrijobData (kind 5); kind 0 fills the first one.
struct TRIJOB_OLD_JOB
{
    BYTE    byValue;        // +0 TINYINT output
    int     nValue;         // +4 INT output
};

C_ASSERT(sizeof(TRIJOB_OLD_JOB) == 8);

// AQ_Trijob (vftable 0xAE59F0, 0xB0 bytes): the job (trader / thief / hunter) statements of a
// player (AQ_TYPE_TRIJOB). It has no Init slot (Init is sub_465440, a member of the player in
// the original).
class AQ_Trijob : public AQ_Base
{
    AQ_JOB_PARTS(AQ_Trijob)
public:
    // AQ_Trijob::ctor (0x464e70)
    AQ_Trijob();
    // AQ_Trijob::dtor (0x464f30, deleting vf00 0x466890): the members only.
    virtual ~AQ_Trijob() {}                                                 // 0

    // AQ_Trijob::vf02 (0x465610)
    virtual void ReleaseId();                                               // 2
    // AQ_Trijob::vf06 (0x465d90): the statement of the kind; false without a JID or a
    // statement and for an unknown kind.
    virtual bool Execute();                                                 // 6
    // sub_451150 / sub_44F3F0 (shared with AQ_MutatedItem, AQ_ItemQuotation): the player of
    // the JID gets the answer (slot 373). Always true.
    virtual bool OnComplete();                                              // 7
    virtual bool OnFail();                                                  // 8
    // sub_451180 (shared with AQ_ItemQuotation): the player of the JID is busy (slot 342
    // with 1).
    virtual void OnPost();                                                  // 9
    // sub_465670 (shared with AQ_MutatedItem, AQ_ItemQuotation): slot 342 with 0.
    virtual void OnUnpost();                                                // 10

    // sub_465440 (player in ecx; job, kind and the data by value pushed; sub_4E73D0,
    // sub_5120F0, sub_5122B0, sub_512540, sub_513190, sub_6194E0): the values and the
    // statement of the kind, then the owner task. FALSE (asserted) without a player, a CharID
    // or a trijob record; FALSE for an unknown kind or a statement that cannot be built.
    BOOL Init(CGObjPC* pPC, int nKind, TRIJOB_JOB_DATA data);

private:
    // The statements (record in esi, string in ebx, as far as the original passes registers);
    // FALSE (asserted) when the input does not fit or the text does not fit 0xC00 bytes.
    // sub_465000: job type 1..3.
    static BOOL BuildQueryOldInfo(CDBRecord* pTrijob, std::string* pstrQuery,
                                  const TRIJOB_JOB_DATA& data);
    // sub_4650B0: a non-empty name.
    static BOOL BuildCanAssignNickName(std::string* pstrQuery, const char* pszName);
    // sub_465160: a non-empty name.
    static BOOL BuildAssignNickName(CDBRecord* pTrijob, std::string* pstrQuery,
                                    const char* pszName);
    // DB_AddTrijobReward (0x465220): job type 1 gives 3, job type 2 gives 2.
    static BOOL BuildAddReward(const TRIJOB_JOB_DATA& data, std::string* pstrQuery,
                               CDBRecord* pTrijob);
    // DB_DeleteOldTrijobData (0x4652e0)
    static BOOL BuildDeleteOldData(std::string* pstrQuery, CDBRecord* pTrijob);
    // sub_465390
    static BOOL BuildGetOldData(std::string* pstrQuery, CDBRecord* pTrijob);
    // sub_465E50: byte 1 of the data and no safe trade record yet.
    static BOOL BuildInsertSafeTrade(std::string* pstrQuery, CDBRecord* pTrijob,
                                     const TRIJOB_JOB_DATA& data, CDBRecord* pSafeTrade);
    // sub_465F20: byte 1 of the data and a safe trade record.
    static BOOL BuildDeleteSafeTrade(std::string* pstrQuery, CDBRecord* pTrijob,
                                     const TRIJOB_JOB_DATA& data, CDBRecord* pSafeTrade);

    // sub_465710 (kind 0): connection 1, three outputs (INT, TINYINT, INT).
    bool ExecQueryOldInfo();
    // sub_465690 (kinds 1, 2): connection 0, the return value into m_nResult.
    bool ExecReturnValue();
    // sub_4659C0 (kinds 3, 4): connection 0, no return value.
    bool ExecPlain();
    // sub_465A40 (kind 5): connection 1, seven outputs (the count, then three TINYINT / INT
    // pairs, read only when the count is above 0).
    bool ExecGetOldData();
    // sub_465FE0 (kind 6, connection 0) / sub_466060 (kind 7, connection 1): the return value
    // into m_nResult; true when it is not negative.
    bool ExecSafeTrade(int nConn);

public:
    BYTE            m_byKind;       // +28 TRIJOB_* (-1 when free)
    DWORD           m_dwJID;        // +2C the player (slot 2)
    TRIJOB_JOB_DATA m_Data;         // +30
    std::string     m_strQuery;     // +70
    __int64         m_nResult;      // +90 return value / first output / count of old jobs (the
                                    //     low DWORD; +8C is alignment)
    TRIJOB_OLD_JOB  m_aOldJob[3];   // +98
};

C_ASSERT(FIELD_OFFSET(AQ_Trijob, m_byKind) == 0x28);

C_ASSERT(FIELD_OFFSET(AQ_Trijob, m_dwJID) == 0x2C);

C_ASSERT(FIELD_OFFSET(AQ_Trijob, m_Data) == 0x30);

C_ASSERT(FIELD_OFFSET(AQ_Trijob, m_strQuery) == 0x70);

C_ASSERT(FIELD_OFFSET(AQ_Trijob, m_nResult) == 0x90);

C_ASSERT(FIELD_OFFSET(AQ_Trijob, m_aOldJob) == 0x98);

C_ASSERT(sizeof(AQ_Trijob) == 0xB0);

AQ_JOB_POOL_DECL(AQ_Trijob);

// ---------------------------------------------------------------------------------------------
// Defined by GS34 / GS36 (CGObjPC): the trijob records of the character data.

