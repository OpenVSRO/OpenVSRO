#pragma once

#include <vector>

#include "BSLib/BSDebug.h"
#include "BSLib/ChunkAllocator.h"
#include "BSLib/DB/CustomAllocator.h"
#include "BSLib/DB/Database.h"
#include "ServerCommon/ReferenceData.h"

// CDBObjectList_DetachAndClear (0x40a7e0): every record of the list back to pTable, the list
// emptied.
void CDBObjectList_DetachAndClear(CDBRecordList* pList, CDBTable* pTable);

// The table keeper of the shard DB (RTTI name CTableKeeper, 0x18 bytes): a session pool and one
// CDBTable per slot. CShardDB keeps two of them (the instance tables at +0x10, the log tables at
// +0x28); RegisterRefTables uses a local one for the _Ref tables, whose rows it hands to the
// reference data.
class CTableKeeper
{
public:
    // 0x61b630 (a __stdcall helper of the original): no session, no tables.
    CTableKeeper();
    // 0x61b5a0 (slot 0, 0x61b610): DeleteAllTables, then the vector goes.
    virtual ~CTableKeeper();                                                // 0

    // 0x61b150: require a session and an empty keeper before creating slots.
    BOOL Init(CDBSessionMgr* pSession, UINT_PTR nCount);

    // CTableKeeper::RegisterTable_<T> (one instance per record class, e.g. CRefClimate 0x532c60,
    // CInstanceUser 0x541fd0): opens the table pInfo in slot nIndex. The pool of its records is a
    // CCustomAllocator over CChunkAllocatorMT<T> for bMT == 1, CChunkAllocatorST<T> otherwise;
    // the columns are described on the keeper's session for bDescribe == 1 only. A slot out of
    // range or already taken asserts and fails; a failed open shows "DBTable Registering
    // Failed: <table>", deletes the table and fails. The body is inside a catch(...): an
    // exception shows "DBTable Registering Failed: <table> (exception catched... maybe code's
    // table define differ with DB's one)" and releases the incomplete table.
    // Not a template as in the original: pfnCreateAllocator (TableKeeper_CreateAllocator<T>) is
    // all that depends on the record class.
    typedef _record_allocator* (*PFN_CREATE_ALLOCATOR)(CDBTable* pTable, BOOL bMT);
    BOOL RegisterTable(unsigned int nIndex, CDBTableInfo* pInfo,
                       PFN_CREATE_ALLOCATOR pfnCreateAllocator, BOOL bMT, BOOL bDescribe);

    // 0x61ac50: one RefTableEntry per registered slot of vecEntries (resized to the slot count,
    // empty slots NULL), filled with SelectAll on connection 0. The first table that cannot be
    // read shows "DBTable Loading Failed: <table>" and returns FALSE (the entries made so far
    // stay in vecEntries).
    BOOL LoadAllTables(RefTableVector& vecEntries);

    // 0x61a8c0: deletes every table and empties the slot vector.
    void DeleteAllTables();

    CDBSessionMgr* GetSession() const
    {
        return m_pSession;
    }

    std::vector<CDBTable*>& GetTables()
    {
        return m_vecTables;
    }

    // CDBConnPool_GetConnAt (0x4013d0, on the instance keeper of CShardDB) and
    // CDBManager_GetSessionByIndex (0x46fd00, on the log keeper): the table of slot nIndex;
    // asserts and returns NULL when the vector is shorter.
    CDBTable* GetTable(unsigned int nIndex)
    {
        if (!m_vecTables.empty() && nIndex < m_vecTables.size())
            return m_vecTables[nIndex];
        BSAssertFail();
        return NULL;
    }

public:
    CDBSessionMgr*          m_pSession;     // +04
    std::vector<CDBTable*>  m_vecTables;    // +08
};

// TableKeeper_GetEntryNameCStr (0x4e6c00): the table name of a table's description.
inline const char* TableKeeper_GetTableName(CDBTable* pTable)
{
    return pTable->m_pInfo->m_strTable.c_str();
}

// TableRecordSetVec_DeleteAll (0x61aa60): deletes every entry of the reference data's table
// vector, empties it and clears the pointer.
void RefTableVector_DeleteAll(CReferenceData* pData);

// The record pool of a table of T (CTableKeeper::RegisterTable).
template <class T>
_record_allocator* TableKeeper_CreateAllocator(CDBTable* pTable, BOOL bMT)
{
    if (bMT == 1)
        return new CCustomAllocator<T, CChunkAllocatorMT<T> >(pTable, &T::s_TableInfo);
    return new CCustomAllocator<T, CChunkAllocatorST<T> >(pTable, &T::s_TableInfo);
}
