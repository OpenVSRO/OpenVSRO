#include "ServerCommon/TableKeeper.h"

#include "ServerCommon/RecordT.h"

void CDBObjectList_DetachAndClear(CDBRecordList* pList, CDBTable* pTable)
{
    for (CDBRecordList::iterator it = pList->begin(); it != pList->end(); ++it)
        pTable->FreeRecord(*it);
    pList->clear();
}

CTableKeeper::CTableKeeper()
    : m_pSession(NULL)
{
}

CTableKeeper::~CTableKeeper()
{
    DeleteAllTables();
}

BOOL CTableKeeper::Init(CDBSessionMgr* pSession, UINT_PTR nCount)
{
    if (!pSession || !m_vecTables.empty())
        return FALSE;
    m_pSession = pSession;
    m_vecTables.resize(nCount);
    for (std::vector<CDBTable*>::iterator it = m_vecTables.begin(); it != m_vecTables.end(); ++it)
        *it = NULL;
    return TRUE;
}

BOOL CTableKeeper::LoadAllTables(RefTableVector& vecEntries)
{
    vecEntries.resize(m_vecTables.size());
    for (RefTableVector::iterator it = vecEntries.begin(); it != vecEntries.end(); ++it)
        *it = NULL;

    for (unsigned int i = 0; i < m_vecTables.size(); ++i)
    {
        if (!m_vecTables[i])
            continue;
        // 0x82912c: each table's load is inside a catch(...) of its own (0x8291e3): the
        // exception text names the table, then the function fails like a failed read.
        try
        {
            RefTableEntry* pEntry = new RefTableEntry;
            pEntry->m_pTable = m_vecTables.at(i);
            vecEntries.at(i) = pEntry;
            if (!m_vecTables.at(i)->SelectAll(0, &vecEntries.at(i)->m_listRows))
            {
                BSMessageBoxPrintf("DBTable Loading Failed: %s",
                                   TableKeeper_GetTableName(m_vecTables.at(i)));
                return FALSE;
            }
        }
        catch (...)
        {
            BSMessageBoxPrintf("DBTable Loading Failed: %s(exception catched)",
                               TableKeeper_GetTableName(m_vecTables.at(i)));
            return FALSE;
        }
    }
    return TRUE;
}

void CTableKeeper::DeleteAllTables()
{
    for (unsigned int i = 0; i < m_vecTables.size(); ++i)
    {
        if (m_vecTables[i])
        {
            delete m_vecTables.at(i);
            m_vecTables.at(i) = NULL;
        }
    }
    m_vecTables.clear();
}

void RefTableEntry::Delete()
{
    if (m_listRows.size())
    {
        CDBObjectList_DetachAndClear(&m_listRows, m_pTable);
        if (m_listRows.size())
            BSAssertFail();
    }
    delete this;
}

void RefTableVector_DeleteAll(CReferenceData* pData)
{
    RefTableVector& vecEntries = *pData->m_pTables;
    for (unsigned int i = 0; i < vecEntries.size(); ++i)
    {
        if (vecEntries.at(i))
        {
            RefTableEntry* pEntry = vecEntries.at(i);
            if (pEntry)
                pEntry->Delete();
        }
    }
    vecEntries.clear();
    pData->m_pTables = NULL;
}

BOOL CTableKeeper::RegisterTable(unsigned int nIndex, CDBTableInfo* pInfo,
                                 PFN_CREATE_ALLOCATOR pfnCreateAllocator, BOOL bMT, BOOL bDescribe)
{
    CDBTable* pTable = NULL;
    try
    {
        if (m_vecTables.empty() || m_vecTables.size() <= nIndex || m_vecTables[nIndex] != NULL)
        {
            BSAssertFail();
            return FALSE;
        }
        if (!m_pSession)
            return FALSE;

        pTable = new CDBTable;
        if (!pTable)
            return FALSE;
        CDBSessionMgr* pSession = (bDescribe == 1) ? m_pSession : NULL;
        _record_allocator* pAllocator = pfnCreateAllocator(pTable, bMT);
        if (!pAllocator || !pTable->Open(pInfo, pSession, pAllocator))
        {
            BSMessageBoxPrintf("DBTable Registering Failed: %s", pInfo->m_strTable.c_str());
            if (pTable)
                delete pTable;
            return FALSE;
        }
        m_vecTables[nIndex] = pTable;
        return TRUE;
    }
    catch (...)
    {
        delete pTable;
        BSMessageBoxPrintf("DBTable Registering Failed: %s (exception catched... maybe code's "
                           "table define differ with DB's one)", pInfo->m_strTable.c_str());
    }
    return FALSE;
}

void DBRecord_FillTableInfo(CDBTableInfo& info, const char* pszTable, DWORD dwFlags,
                            const DBRecordColumnDef* pColumns, int nColumns,
                            CRuntimeClass* pRecordClass, int nDataOffset)
{
    info.m_strTable.assign(pszTable, strlen(pszTable));
    info.m_dwFlags = dwFlags;
    for (int nGroup = DBGROUP_KEY; nGroup <= DBGROUP_ALL; ++nGroup)
    {
        DB_FIELD_GROUP group;
        info.m_mapGroups.insert(DBFieldGroupMap::value_type(nGroup, group));
    }
    DBColumnInfo column;
    for (int i = 0; i < nColumns; ++i)
    {
        const DBRecordColumnDef& def = pColumns[i];
        if (def.nIndex > 0)
        {
            char szIndex[0x200];
            _itoa_s(def.nIndex, szIndex, sizeof(szIndex), 10);
            column.strName.assign(def.pszName, strlen(def.pszName));
            column.strName.append(szIndex, strlen(szIndex));
        }
        else
        {
            column.strName.assign(def.pszName, strlen(def.pszName));
        }
        column.nOffset = def.nOffset;
        if (def.nSize != 0)
            column.nSize = def.nSize;
        info.m_mapGroups[def.nGroup].vecColumns.push_back(column);
    }
    info.m_pRecordClass = pRecordClass;
    info.m_nDataOffset = nDataOffset;
    for (DBFieldGroupMap::iterator it = info.m_mapGroups.begin(); it != info.m_mapGroups.end();
         ++it)
    {
        DBColumnVector& columns = it->second.vecColumns;
        for (DBColumnVector::iterator col = columns.begin(); col != columns.end(); ++col)
            col->nOffset -= info.m_nDataOffset;
    }
}
