#pragma once

#include "AsyncQuery_LogWriter.h"

#include <string>

class CGObjPC;

class CSiegeFortress;

class CSiegeFortressMgr;

// The statements of an AQ_Siege (m_nKind). The names follow the logs of the callers
// ("Failed To Initialize AQ_Siege::QUERY_SIEGE_..."); kinds without a log keep a number.
enum
{
    QUERY_SIEGE_TAX_RATIO                   = 0,
    QUERY_SIEGE_TAX_ACCUMULATE              = 1,
    QUERY_SIEGE_TAX_COLLECT                 = 2,
    QUERY_SIEGE_HIRED_NPC                   = 3,
    QUERY_SIEGE_TEMPORAL_OWNER              = 4,
    QUERY_SIEGE_MODIFY_GUILD_INTRODUCTION   = 5,
    QUERY_SIEGE_6                           = 6,
    QUERY_SIEGE_7                           = 7,
    QUERY_SIEGE_8                           = 8,
    QUERY_SIEGE_9                           = 9,
    QUERY_SIEGE_REQUEST_ADD                 = 10,
    QUERY_SIEGE_REQUEST_REMOVE              = 11,
    QUERY_SIEGE_ITEM_FORGE_ADD              = 12,
    QUERY_SIEGE_ITEM_FORGE_REMOVE           = 13,
    QUERY_SIEGE_ITEM_FORGE_UPDATE           = 14,
    QUERY_SIEGE_ITEM_FORGE_COLLECT          = 15,
    QUERY_SIEGE_OBJECT_ADD                  = 16,
    QUERY_SIEGE_OBJECT_REMOVE               = 17,
    QUERY_SIEGE_OBJECT_UPDATE               = 18,
    QUERY_SIEGE_STRUCT_ADD                  = 19,
    QUERY_SIEGE_STRUCT_UPDATE               = 20,
    QUERY_SIEGE_STRUCT_REMOVE               = 21,
    QUERY_SIEGE_STRUCT_UPGRADE              = 22,
    QUERY_SIEGE_BATTLE_RECORD_ADD           = 23,
    QUERY_SIEGE_24                          = 24,
    QUERY_SIEGE_BATTLE_RECORD_UPDATE        = 25,
    QUERY_SIEGE_STONE_STATE_ADD             = 26,
    QUERY_SIEGE_27                          = 27,
    QUERY_SIEGE_STONE_STATE_UPDATE          = 28,
    QUERY_SIEGE_TEMP_FINISHED               = 29,
    QUERY_SIEGE_FINISHED                    = 30,
    QUERY_SIEGE_NONE                        = 31,   // the constructor's value
};

// AQ_Siege (vftable 0xAE4684, 0x88 bytes): one statement of the siege fortress manager. The
// subject is the fortress, its struct or its object, depending on the kind; the answer goes to
// the fortress m_dwFortressID of the manager.
class AQ_Siege : public AQ_Base
{
    AQ_JOB_PARTS(AQ_Siege)
public:
    // AQ_Siege::ctor (0x456cf0): type 19, kind 31, the values 0 (+2C and +64 stay).
    AQ_Siege();
    // sub_456DA0 (deleting vf00 0x458280): the string, then the base.
    virtual ~AQ_Siege() {}                                                  // 0

    // AQ_Siege::vf02 (0x4574e0): the ID, the values (not m_dwCharID) and the statement; kind -1.
    virtual void ReleaseId();                                               // 2
    // AQ_Siege::vf06 (0x457530): the statement on connection 0 of the shard database: with the
    // procedure's return value (m_nResult, at least 1), without one, or (ITEM_FORGE_COLLECT)
    // with four outputs. false on an empty statement, an error or a bad value (logged).
    virtual bool Execute();                                                 // 6
    // AQ_Siege::vf07 (0x457890) / vf08 (0x4578f0): OnUnpost, then the fortress m_dwFortressID
    // gets the answer (sub_623280 with 1 / 0). false (asserted) for a kind above 30 or an
    // unknown fortress.
    virtual bool OnComplete();                                              // 7
    virtual bool OnFail();                                                  // 8
    // AQ_Siege::vf09 (0x457950) / vf10 (0x4579b0): for the kinds of a player the player of
    // m_dwJID is busy / free (slot 342 with 1 / 0); asserted for a kind above 30.
    virtual void OnPost();                                                  // 9
    virtual void OnUnpost();                                                // 10

    // DB_Update_SiegeFortressStruct (0x456ec0, subject in ecx, player in edx, the rest on the
    // stack, __stdcall): the owner task, the values and the statement of the kind. FALSE
    // (asserted) when the statement cannot be built; an unknown kind is asserted and TRUE.
    BOOL Init(void* pSubject, CGObjPC* pPC, int nKind, DWORD dwFortressID, __int64 nValue,
              WORD wValue);

    // sub_457A10 (job in eax): the player of m_dwJID, NULL without one.
    CGObjPC* GetPlayer();
    // sub_61CF10 (__stdcall job; CSiegeFortress::OnQueryDone; SiegeFortressCommon.cpp): the
    // forged item of the ITEM_FORGE_COLLECT answer (subject: the item forge) goes into the
    // player's inventory (the four outputs, count or durability); 1 without a player, 0 for an
    // unknown item or a stack too big; a failed insert is logged and disconnects the player.
    BOOL InsertCollectForgedItemToInventory();

public:
    int             m_nKind;        // +28 QUERY_SIEGE_*
    DWORD           m_dw2C;         // +2C not used by the code of this part
    int             m_nResult;      // +30 the return value of the procedure
    DWORD           m_dw34;         // +34 only cleared
    std::string     m_strQuery;     // +38
    DWORD           m_dwFortressID; // +54
    DWORD           m_dwJID;        // +58 the player (slot 2), 0 without one
    DWORD           m_dwCharID;     // +5C the player (slot 224), 0 without one
    void*           m_pSubject;     // +60 fortress, struct or object of the kind
    DWORD           m_dw64;         // +64 not used by the code of this part
    __int64         m_nValue;       // +68
    __int64         m_nOut2;        // +70 ITEM_FORGE_COLLECT: second output
    __int64         m_nOut3;        // +78 ITEM_FORGE_COLLECT: third output
    WORD            m_wValue;       // +80
    BYTE            m_byOut4;       // +82 ITEM_FORGE_COLLECT: fourth output
};

C_ASSERT(FIELD_OFFSET(AQ_Siege, m_nKind) == 0x28);

C_ASSERT(FIELD_OFFSET(AQ_Siege, m_strQuery) == 0x38);

C_ASSERT(FIELD_OFFSET(AQ_Siege, m_dwFortressID) == 0x54);

C_ASSERT(FIELD_OFFSET(AQ_Siege, m_pSubject) == 0x60);

C_ASSERT(FIELD_OFFSET(AQ_Siege, m_nValue) == 0x68);

C_ASSERT(FIELD_OFFSET(AQ_Siege, m_wValue) == 0x80);

C_ASSERT(FIELD_OFFSET(AQ_Siege, m_byOut4) == 0x82);

C_ASSERT(sizeof(AQ_Siege) == 0x88);

AQ_JOB_POOL_DECL(AQ_Siege);

// sub_456E20 (manager in eax): the fortress with the ID in the map at +4 of the siege
// fortress manager (MapFindValue), NULL without one. Also called by the manager and the
// game objects (CDataDrivenGameWorld::vf15, CGItemExpendable::vf330, CGObjPC::vf395, ...).
// CSiegeFortressMgr::FindFortress (SiegeFortress.h).

// Provided by GS83 / GS84 (siege fortress code). Every builder writes the statement into
// pstrQuery and returns 0 when it cannot.
// DB_Update_SiegeFortress_2 (0x61e330, kind in ecx, fortress in edx).
// CSiegeFortress::BuildQuery (SiegeFortress.h).
// sub_627CD0 (fortress in esi).
// SiegeFortressRequest::BuildAdd (SiegeFortress.h).
// DB_Delete_SiegeFortressRequest (0x627de0, query in ebx, fortress in esi).
// SiegeFortressRequest::BuildRemove (SiegeFortress.h).
// DB_Insert_SiegeFortressItemForge (0x628040, fortress in ecx, query in edx).
// SiegeFortressItemForge::BuildAdd (SiegeFortress.h).
// DB_Delete_SiegeFortressItemForge (0x628230, query in ebx, fortress in esi).
// SiegeFortressItemForge::BuildRemove (SiegeFortress.h).
// sub_628700 (subject in esi): ITEM_FORGE_UPDATE, BATTLE_RECORD_UPDATE and STONE_STATE_UPDATE.
// SiegeFortressSubRecord::BuildUpdate (SiegeFortress.h).
// sub_6282F0 (query in ebx, fortress in esi).
// SiegeFortressItemForge::BuildCollect (SiegeFortress.h).
// DB_Insert_SiegeFortressBattleRecord (0x628470, subject in ecx).
// SiegeFortressBattleRecord::BuildAdd (SiegeFortress.h).
// DB_Delete_SiegeFortressBattleRecord (0x628640, query in ebx, subject in esi).
// SiegeFortressBattleRecord::BuildRemove (SiegeFortress.h).
// DB_Insert_SiegeFortressStoneState (0x6287d0, subject in esi).
// SiegeFortressStoneState::BuildAdd (SiegeFortress.h).
// DB_Delete_SiegeFortressStoneState (0x628890, query in ebx, subject in esi).
// SiegeFortressStoneState::BuildRemove (SiegeFortress.h).
// sub_61E280 / sub_61E1D0 (query in ebx, fortress in esi).
// CSiegeFortress::BuildTempFinished (SiegeFortress.h).
// CSiegeFortress::BuildFinished (SiegeFortress.h).
// The virtual slots 406 / 407 / 409 / 408 (+0x658 / +0x65C / +0x664 / +0x660) of the object or
// struct: OBJECT_REMOVE, OBJECT_UPDATE, STRUCT_UPDATE, STRUCT_REMOVE.
// SiegeSubject_Slot406: CGObjSiegeObject::BuildDeleteQuery (slot 406, 0x4CD3F0; LINKGAP pass 3).

// SiegeSubject_Slot407: CGObjSiegeObject::BuildUpdateQuery (slot 407, 0x4CFCE0; LINKGAP pass 3).

// SiegeSubject_Slot408: CGObjSiegeStruct::BuildDeleteQuery (slot 408, 0x4CFC40; LINKGAP pass 3).

// SiegeSubject_Slot409: CGObjSiegeStruct::BuildUpdateQuery (slot 409, 0x4CFCE0; LINKGAP pass 3).
// sub_623280 (fortress in edi, job in esi): the answer of the job to the fortress.
// CSiegeFortress::OnQueryDone (SiegeFortress.h).
