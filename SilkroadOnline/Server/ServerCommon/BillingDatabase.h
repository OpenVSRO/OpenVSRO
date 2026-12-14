#pragma once
#include "ServerCommon/ShardDB.h"
#include "ServerFramework/ServerConfig.h"
#include "ServerFramework/ServerDataExtern.h"
#include <ctype.h>
#include <stdio.h>

namespace BillingDatabase
{
inline const char* AccountDatabase()
{
    const char* name = ServerConfig_FindExtraValue("BillingAccountDatabase");
    if (!name || !*name) name = "SRO_VT_ACCOUNT";
    // Only an SQL identifier is accepted; credentials stay in the certified shard connection.
    if (strlen(name) > 128) return NULL;
    for (const char* p = name; *p; ++p)
        if (!isalnum((unsigned char)*p) && *p != '_') return NULL;
    return name;
}

inline bool Read(DWORD jid, int* own, int* gift, int* point)
{
    const char* database = AccountDatabase();
    if (!database || !jid || jid > 0x7FFFFFFF || !g_pShardDB) return false;
    SQLHSTMT statement = CDatabase::AllocStmt(g_pShardDB->GetSession(), 0);
    if (!statement) return false;
    SQLSetStmtAttr(statement, SQL_ATTR_QUERY_TIMEOUT, (SQLPOINTER)10, 0);
    char query[256];
    sprintf_s(query, "{? = CALL [%s].dbo._GetSilkDataForGameServer(?, ?, ?, ?)}", database);
    SQLINTEGER values[5] = { -1, (SQLINTEGER)jid, 0, 0, 0 };
    SQLLEN lengths[5] = { 0, 0, 0, 0, 0 };
    bool success = true;
    for (SQLUSMALLINT i = 0; i < 5 && success; ++i)
        success = SQL_SUCCEEDED(SQLBindParameter(statement, i + 1,
            i == 1 ? SQL_PARAM_INPUT : SQL_PARAM_OUTPUT, SQL_C_SLONG,
            SQL_INTEGER, 10, 0, &values[i], sizeof(values[i]), &lengths[i]));
    if (success) success = SQL_SUCCEEDED(SQLExecDirectA(statement, (SQLCHAR*)query, SQL_NTS));
    if (success)
    {
        SQLRETURN result;
        do { result = SQLMoreResults(statement); } while (SQL_SUCCEEDED(result));
        success = result == SQL_NO_DATA && values[0] == 0;
        for (int i = 2; i < 5; ++i)
            success = success && lengths[i] != SQL_NULL_DATA && values[i] >= 0;
    }
    SQLFreeHandle(SQL_HANDLE_STMT, statement);
    if (!success)
    {
        LogPrintf(0x2000000, "Internal billing read failed for JID=%lu; verify account procedure and SQL permissions", jid);
        return false;
    }
    *own = values[2]; *gift = values[3]; *point = values[4];
    return true;
}
}
