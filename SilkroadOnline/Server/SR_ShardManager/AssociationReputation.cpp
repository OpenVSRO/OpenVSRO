#include "SR_ShardManager/AssociationReputation.h"

#include <strsafe.h>

#include "BSLib/DB/Database.h"
#include "ServerCommon/InstanceRecords.h"
#include "SR_ShardManager/AdminQueryJobs.h"
#include "ServerCommon/StringUtil.h"
#include "SR_ShardManager/ShardDBQueries.h"
#include "SR_ShardManager/AQServerEvent.h"
#include "SR_ShardManager/ShardExtern.h"
#include "SR_ShardManager/ShardLogJobs.h"

enum
{
    SHARD_TABLE_ASSOCIATION_REPUTATION = 0x32,
};

static CAssociationReputationMgr g_AssociationReputationMgr;

CAssociationReputationMgr::CAssociationReputationMgr()
{
    m_Anubis.nHunter = 0;
    m_Anubis.nRobber = 0;
    m_SavedAnubis.nHunter = 0;
    m_SavedAnubis.nRobber = 0;
    m_Haroeris.nHunter = 0;
    m_Haroeris.nRobber = 0;
    m_SavedHaroeris.nHunter = 0;
    m_SavedHaroeris.nRobber = 0;
}

CAssociationReputationMgr::~CAssociationReputationMgr()
{
}

int CAssociationReputationMgr::SelectAssociation(const std::string& strTemple,
                                                 const std::string& strCode)
{
    if (!g_pShardDB)
        BSAssertFail();
    std::vector<CDBTable*>& vecTables = g_pShardDB->GetInstanceTables();
    if (vecTables.empty() || vecTables.size() <= SHARD_TABLE_ASSOCIATION_REPUTATION)
    {
        BSAssertFail();
        BSAssertFail();
        return 0;
    }
    CDBTable* pTable = vecTables[SHARD_TABLE_ASSOCIATION_REPUTATION];
    if (!pTable)
    {
        BSAssertFail();
        return 0;
    }

    CDBRecordList list;
    char szClause[0xC00];
    if (StringCchPrintfA(szClause, 0xC00,
                         "WHERE AssociationCodeName = '%s' and AssociationTypeName = '%s'",
                         strCode.c_str(), strTemple.c_str()) != S_OK)
    {
        BSAssertFail();
        return 0;
    }
    if (!pTable->SelectWhere(szClause, 6, &list, 0))
    {
        CDBObjectList_DetachAndClear(&list, pTable);
        BSAssertFail();
        return 0;
    }
    if (list.empty())
    {
        BSAssertFail();
        return 0;
    }
    int nReputation = static_cast<CInstanceAssociatedReputation*>(list.front())->Reputation;
    CDBObjectList_DetachAndClear(&list, pTable);
    return nReputation;
}

void CAssociationReputationMgr::LoadAssociations()
{
    m_Anubis.nHunter =
        SelectAssociation(std::string("TEMPLE_ANUBIS"), std::string("TraderHunter"));
    m_Anubis.nRobber = SelectAssociation(std::string("TEMPLE_ANUBIS"), std::string("Robber"));
    m_SavedAnubis = m_Anubis;
    m_Haroeris.nHunter =
        SelectAssociation(std::string("TEMPLE_HAROERIS"), std::string("TraderHunter"));
    m_Haroeris.nRobber = SelectAssociation(std::string("TEMPLE_HAROERIS"), std::string("Robber"));
    m_SavedHaroeris = m_Haroeris;
    m_bLoaded = TRUE;
    m_nAnubisWinner = ASSOC_WINNER_NONE;
    m_nHaroerisWinner = ASSOC_WINNER_NONE;
}

int CAssociationReputationMgr::TempleIndexFromCode(const std::string& strCode)
{
    if (strCode.compare("TEMPLE_ANUBIS") == 0)
        return ASSOC_TEMPLE_ANUBIS;
    return strCode.compare("TEMPLE_HAROERIS") == 0 ? ASSOC_TEMPLE_HAROERIS : -1;
}

void CAssociationReputationMgr::AddHunterPoint(const std::string& strCode, int nPoint)
{
    switch (TempleIndexFromCode(strCode))
    {
    case ASSOC_TEMPLE_ANUBIS:
        m_Anubis.nHunter += nPoint;
        break;
    case ASSOC_TEMPLE_HAROERIS:
        m_Haroeris.nHunter += nPoint;
        break;
    }
}

void CAssociationReputationMgr::AddRobberPoint(const std::string& strCode, int nPoint)
{
    switch (TempleIndexFromCode(strCode))
    {
    case ASSOC_TEMPLE_ANUBIS:
        m_Anubis.nRobber += nPoint;
        break;
    case ASSOC_TEMPLE_HAROERIS:
        m_Haroeris.nRobber += nPoint;
        break;
    }
}

int CAssociationReputationMgr::GetHunterPoint(const std::string& strCode)
{
    switch (TempleIndexFromCode(strCode))
    {
    case ASSOC_TEMPLE_ANUBIS:
        return m_Anubis.nHunter;
    case ASSOC_TEMPLE_HAROERIS:
        return m_Haroeris.nHunter;
    }
    return 0;
}

int CAssociationReputationMgr::GetRobberPoint(const std::string& strCode)
{
    switch (TempleIndexFromCode(strCode))
    {
    case ASSOC_TEMPLE_ANUBIS:
        return m_Anubis.nRobber;
    case ASSOC_TEMPLE_HAROERIS:
        return m_Haroeris.nRobber;
    }
    return 0;
}

BOOL CAssociationReputationMgr::ResetHunterPoint(int nTemple)
{
    if (nTemple == ASSOC_TEMPLE_ANUBIS)
        m_Anubis.nHunter = 0;
    else if (nTemple == ASSOC_TEMPLE_HAROERIS)
        m_Haroeris.nHunter = 0;
    return TRUE;
}

BOOL CAssociationReputationMgr::ResetRobberPoint(int nTemple)
{
    if (nTemple == ASSOC_TEMPLE_ANUBIS)
        m_Anubis.nRobber = 0;
    else if (nTemple == ASSOC_TEMPLE_HAROERIS)
        m_Haroeris.nRobber = 0;
    return TRUE;
}

void CAssociationReputationMgr::FlushIfChanged()
{
    if (m_bLoaded && m_Anubis.nHunter >= 0 && m_Anubis.nRobber >= 0 &&
        m_Haroeris.nHunter >= 0 && m_Haroeris.nRobber >= 0 && IsChanged())
    {
        QueueDBUpdate(&m_Haroeris, &m_Anubis);
    }
}

BOOL CAssociationReputationMgr::QueueDBUpdate(const ASSOC_TEMPLE_POINTS* pHaroeris,
                                              const ASSOC_TEMPLE_POINTS* pAnubis)
{
    AQ_AssociationReputation* pJob = AQ_AssociationReputation::Alloc();
    if (!pJob)
        return FALSE;
    if (!DB_UpdateAssociationReputation(pJob, &pAnubis->nHunter, &pHaroeris->nHunter))
    {
        pJob->ReturnToPool();
        return FALSE;
    }
    if (!g_pMainProcess->SendOverlapJob(pJob, g_pMainProcess->m_pOverlapProcessTask))
        return FALSE;
    m_SavedAnubis = *pAnubis;
    m_SavedHaroeris = *pHaroeris;
    return TRUE;
}

BOOL CAssociationReputationMgr::IsChanged() const
{
    return m_Anubis.nHunter != m_SavedAnubis.nHunter || m_Anubis.nRobber != m_SavedAnubis.nRobber ||
           m_Haroeris.nHunter != m_SavedHaroeris.nHunter ||
           m_Haroeris.nRobber != m_SavedHaroeris.nRobber;
}

BOOL CAssociationReputationMgr::UpdateTemple(int nTemple)
{
    if (nTemple == ASSOC_TEMPLE_ANUBIS || nTemple == ASSOC_TEMPLE_HAROERIS)
    {
        if (!ResetHunterPoint(nTemple) || !ResetRobberPoint(nTemple))
            return FALSE;
    }
    return QueueDBUpdate(&m_Haroeris, &m_Anubis) != FALSE;
}

BOOL CAssociationReputationMgr::DecideTempleWinner(int nTemple)
{
    if (!g_pMainProcess)
        BSAssertFail();
    if (g_pMainProcess->m_ShardInfo.bTeenage == 1)
    {
        // Teenage service: no association war, the temple is a draw.
        if (nTemple == ASSOC_TEMPLE_ANUBIS)
            m_nAnubisWinner = ASSOC_WINNER_DRAW;
        else if (nTemple == ASSOC_TEMPLE_HAROERIS)
            m_nHaroerisWinner = ASSOC_WINNER_DRAW;
        return TRUE;
    }

    if (nTemple == ASSOC_TEMPLE_ANUBIS)
    {
        if (m_Anubis.nHunter > m_Anubis.nRobber)
            m_nAnubisWinner = ASSOC_WINNER_TRADER_HUNTER;
        else if (m_Anubis.nHunter < m_Anubis.nRobber)
            m_nAnubisWinner = ASSOC_WINNER_ROBBER;
        else
            m_nAnubisWinner = ASSOC_WINNER_DRAW;
    }
    else if (nTemple == ASSOC_TEMPLE_HAROERIS)
    {
        if (m_Haroeris.nHunter > m_Haroeris.nRobber)
            m_nHaroerisWinner = ASSOC_WINNER_TRADER_HUNTER;
        else if (m_Haroeris.nHunter < m_Haroeris.nRobber)
            m_nHaroerisWinner = ASSOC_WINNER_ROBBER;
        else
            // As the original: 0. The game servers take 3 for Haroeris only on teenage shards
            // (CGameSJ_TempleOfHaroerisGate::OpenGates and GameMsg_3CDE_TempleGate assert on it).
            m_nHaroerisWinner = ASSOC_WINNER_NONE;
    }
    else
    {
        return TRUE;
    }
    return UpdateTemple(nTemple) ? TRUE : FALSE;
}

// ---------------------------------------------------------------------------------------------
// The calls of the other groups


// ---------------------------------------------------------------------------------------------
// CWebDB

static CWebDB g_WebDB;

CWebDB::CWebDB()
{
    m_dw04 = 0;
}

CWebDB::~CWebDB()
{
}
