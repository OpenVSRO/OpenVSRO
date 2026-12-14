// Direct statements on the shard DB that belong to no class: the character name of a CharID
// (the shard maintainer), the fortress status for the web page (the siege schedule job), the
// _User rows of an account, the character name check and the character log.

#include <winsock2.h>
#include <windows.h>
#include <string.h>
#include <string>

#include "BSLib/BSDebug.h"
#include "BSLib/DB/DBQuery.h"
#include "BSLib/DB/Database.h"
#include "ServerFramework/ServerDataExtern.h"
#include "SR_ShardManager/AQDBLoaders.h"         // AQ_EscapeSqlQuotes
#include "SR_ShardManager/MainProcess.h"
#include "SR_ShardManager/ShardDBQueries.h"
#include "SR_ShardManager/ShardExtern.h"

// DB_Select_Char (0x484ee0, CShardMaintainer::DeleteCharPermanently): the name of nCharID, empty
// when the query fails, the name is empty or fills the whole 64-byte buffer.
std::string DB_Select_Char(int nCharID)
{
    std::string strName;
    if (!nCharID)
        return strName;
    char szName[65];
    memset(szName, 0, sizeof(szName));
    CDBQuery Query;
    memset(&Query, 0, sizeof(Query));
    Query.m_pSession = GetSingleton_CShardDB()->GetSession();
    Query.m_pTrigger = NULL;
    // The original also sets the DWORD after the query object (+0x2824) to 1.
    Query.m_nSession = 3;
    Query.m_pBuffer = (BYTE*)szName;
    Query.m_nBufferSize = 64;
    Query.m_nRowSize = 64;
    char szFormat[0xC00];
    StringCchPrintfA_wrap(szFormat, 0xC00, "SELECT CharName16 FROM _Char WHERE CharID=%d",
                          nCharID);
    if (Query.ExecuteFormat(szFormat) < 0)
    {
        LogPrintf(0x2000000, "failed to select character name of [CharID: %d]", nCharID);
        return strName;
    }
    size_t nLen = 0;
    while (nLen < 64 && szName[nLen])
        ++nLen;
    if (nLen == 0 || nLen == 64)
        return strName;
    strName.assign(szName, strlen(szName));
    return strName;
}

// DB_SiegeFortressStatusUpdateForWeb (0x668e30, CShardSJ_SiegeFortressStatusUpdate::OnBegin)
void DB_SiegeFortressStatusUpdateForWeb()
{
    int nResult = CDatabase::ExecDirectWithReturnValue(
        GetSingleton_CShardDB()->GetSession(), 7,
        "EXEC _SiegeFortressStatusUpdateForWeb", 1, NULL);
    if (nResult & ~1)
        LogPrintf(0x1000000, "SIEGE FORTRESS: Failed to update fortress status for WEB");
}

// ---------------------------------------------------------------------------------------------
// User and character rows (SM_main4)

// CUser_DBBindRecord (0x404970): the _User rows (CharIDs) of dwJID from instance table 0, by
// key, appended to the empty list pList; their count.
int CUser_DBBindRecord(CDBRecordList* pList, DWORD dwJID)
{
    if (pList->size())
        BSAssertFail();
    CDBTable* pTable = GetSingleton_CShardDB()->GetTable(0);
    pTable->SelectByKey(1, pList, 1, 1, dwJID);
    return (int)pList->size();
}

// DB_AddNewUser (0x4049f0): _AddNewUser for a JID without _User rows, then the rows of the JID
// (CUser_DBBindRecord). 0 when the account ID is missing or the procedure fails. The account ID
// goes in with its quotes doubled (the original puts it in as it is).
int DB_AddNewUser(DWORD dwJID, const char* pszAccountID, CDBRecordList* pList)
{
    if (!pszAccountID)
    {
        LogPrintf(0x2000000, "User ID is null");
        return 0;
    }
    if (!lstrlenA(pszAccountID))
    {
        LogPrintf(0x2000000, "UserID is empty string");
        return 0;
    }
    char szSql[0xC00];
    if (StringCchPrintfA_wrap(szSql, 0xC00, "{?=CALL _AddNewUser (%d,'%s')}", dwJID,
                              AQ_EscapeSqlQuotes(pszAccountID).c_str()))
    {
        BSAssertFail();
        return 0;
    }
    __int64 nReturn = 0;
    if (CDatabase::ExecDirectWithReturnValue(GetSingleton_CShardDB()->GetSession(), 1,
                                             szSql, 3, &nReturn) & ~1)
        return 0;
    if ((int)nReturn < 0)
    {
        LogPrintf(0x2000000, "Failed to insert new user [user id: %s, jid: %d, return: %d]",
                  pszAccountID, dwJID, (int)nReturn);
        return 0;
    }
    return CUser_DBBindRecord(pList, dwJID);
}

// DB_IsExistingCharName (0x404d90, CheckCharNameAvailable): _IsExistingCharName; FALSE also
// when the statement cannot be built or fails.
BOOL DB_IsExistingCharName(const char* pszName)
{
    if (!pszName || !lstrlenA(pszName))
        BSAssertFail();
    char szSql[0xC00];
    if (StringCchPrintfA_wrap(szSql, 0xC00, "{?=CALL _IsExistingCharName ('%s')}", pszName))
    {
        BSAssertFail();
        return FALSE;
    }
    __int64 nReturn = 0;
    if (CDatabase::ExecDirectWithReturnValue(GetSingleton_CShardDB()->GetSession(), 1,
                                             szSql, 3, &nReturn) & ~1)
        return FALSE;
    return (int)nReturn != 0;
}

// DB_AddLogChar (0x412310): a _AddLogChar row on the log session (CShardDB + 0xC); nothing for
// CharID 0. The name is passed only when it is not empty; the result is not checked.
void DB_AddLogChar(int nCharID, int nJID, const char* pszCharName, BYTE byEventID, int nData)
{
    if (!nCharID)
        return;
    char szSql[0xC00];
    if (pszCharName && lstrlenA(pszCharName) > 0)
        StringCchPrintfA_wrap(szSql, 0xC00, "{CALL _AddLogChar (%d,%d,%d,%d,'','%s')}", nCharID,
                              byEventID, nJID, nData, pszCharName);
    else
        StringCchPrintfA_wrap(szSql, 0xC00, "{CALL _AddLogChar (%d,%d,%d,%d,'','')}", nCharID,
                              byEventID, nJID, nData);
    CDatabase::ExecDirectWithReturnValue(GetSingleton_CShardDB()->GetLogSession(), 0,
                                         szSql, 0, NULL);
}
