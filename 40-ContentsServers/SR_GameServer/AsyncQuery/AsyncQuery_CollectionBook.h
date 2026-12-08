#pragma once
#include "AsyncQuery_LogWriter.h"


// AQ_CollectionBook (vftable 0xAE3930, 0xCBC bytes): registers an item in a theme of the
// player's collection book (_AddCollectionBook_Item). The answer (slot 373, job type 31) takes
// the item name back (GetItemName).
class AQ_CollectionBook : public AQ_Base
{
    AQ_JOB_PARTS(AQ_CollectionBook)
public:
    // AQ_CollectionBook::ctor (0x44cfe0): the type and the four values (the buffers stay).
    AQ_CollectionBook();
    // sub_44D060 (deleting vf00 0x44da30): ReleaseId.
    virtual ~AQ_CollectionBook();                                           // 0

    // AQ_CollectionBook::vf02 (0x44d1a0): both buffers and the values cleared.
    virtual void ReleaseId();                                               // 2
    // sub_44D270 (shared with AQ_SkillManager slot 6): AQ_ExecuteQuery28(m_szQuery).
    virtual bool Execute();                                                 // 6
    // AQ_CollectionBook::vf07 (0x44d1f0) / vf08 (0x44d230): the player m_dwOwnerID (slot 7)
    // gets the answer (slot 373). Always true.
    virtual bool OnComplete();                                              // 7
    virtual bool OnFail();                                                  // 8
    // nullsub_1 (0x66b100)
    virtual void OnPost() {}                                                // 9
    virtual void OnUnpost() {}                                              // 10

    // DB_AddCollectionBook_Item (0x44d0c0, job in esi, __stdcall; sub_69E790): the owner task,
    // the values, the item name (truncated to 0x80 characters) and the statement. FALSE when
    // the name or the statement does not fit.
    BOOL Init(DWORD dwOwnerID, DWORD dwCharID, DWORD dwThemeID, DWORD dwSlot,
              const char* pszItemName);

    // Obj::FieldPtr_0xC28 of the analysis (0x44d2d0, job in eax; sub_4E73D0).
    char* GetItemName();

public:
    char        m_szQuery[0xC00];   // +028
    char        m_szItemName[0x81]; // +C28
    DWORD       m_dwOwnerID;        // +CAC the object ID of the player
    DWORD       m_dwCharID;         // +CB0
    DWORD       m_dwThemeID;        // +CB4
    DWORD       m_dwSlot;           // +CB8 the position of the item in its theme
};

C_ASSERT(FIELD_OFFSET(AQ_CollectionBook, m_szQuery) == 0x28);

C_ASSERT(FIELD_OFFSET(AQ_CollectionBook, m_szItemName) == 0xC28);

C_ASSERT(FIELD_OFFSET(AQ_CollectionBook, m_dwOwnerID) == 0xCAC);

C_ASSERT(FIELD_OFFSET(AQ_CollectionBook, m_dwSlot) == 0xCB8);

C_ASSERT(sizeof(AQ_CollectionBook) == 0xCBC);

AQ_JOB_POOL_DECL(AQ_CollectionBook);

// sub_44D270 (slot 6 of AQ_CollectionBook and AQ_SkillManager, both with the statement at +28):
// the statement on connection 0 without a return value; false (logged) on a database error.
bool AQ_ExecuteQuery28(char* pszQuery);
