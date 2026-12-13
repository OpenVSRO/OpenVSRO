#pragma once

#include <windows.h>

class CDBSessionMgr;

// Certification database access of the certification server: the architecture load
// (the nine SRO_CERTIFICATION tables of the Replace.Certification schema) into the global
// certification lists, the shard updates and the billing silk query.

// Loads the nine tables into the global lists (CertArch_BuildServerNotifyTargets, with
// the certification body first so the framework takes it as its own) and indexes the
// shard records. False (with a log line) on any failure.
bool CertDB_LoadArchitecture(CDBSessionMgr* pSession);

// UPDATE Shard SET szName / nMaxUser. True when the statement succeeded.
bool CertDB_UpdateShardName(CDBSessionMgr* pSession, WORD wShard, const char* pszName);
bool CertDB_UpdateShardMaxUser(CDBSessionMgr* pSession, WORD wShard, int nMaxUser);

// _GetSilkDataForGameServer of the account database. Returns the CDBQuery result code
// (0: anValues filled with {return value, silk own, silk gift, mileage}).
int CertDB_GetSilkData(CDBSessionMgr* pSession, int nJID, int anValues[4]);
