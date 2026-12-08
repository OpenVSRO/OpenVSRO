#pragma once

#include <winsock2.h>
#include <windows.h>
#include <string>

#include "BSLib/DB/Database.h"

// Direct statements on the shard DB that belong to no class (ShardDBQueries.cpp).

// DB_Select_Char (0x484ee0): the name of the character, empty when the query fails.
std::string DB_Select_Char(int nCharID);
// DB_SiegeFortressStatusUpdateForWeb (0x668e30): the fortress state for the web page (the siege
// fortress status schedule job). The original takes no argument.
void DB_SiegeFortressStatusUpdateForWeb();
// CUser_DBBindRecord (0x404970): the _User rows (CharIDs) of dwJID, their count.
int CUser_DBBindRecord(CDBRecordList* pList, DWORD dwJID);
// DB_AddNewUser (0x4049f0): 0x6204 of a JID without _User rows; the row count, 0 on failure.
int DB_AddNewUser(DWORD dwJID, const char* pszAccountID, CDBRecordList* pList);
// DB_IsExistingCharName (0x404d90): non-zero when the name is taken.
BOOL DB_IsExistingCharName(const char* pszName);
// DB_AddLogChar (0x412310): one row of the character log (_AddLogChar); the third argument is
// the character name (NULL or empty: none).
void DB_AddLogChar(int nCharID, int nJID, const char* pszCharName, BYTE byEventID, int nData);
