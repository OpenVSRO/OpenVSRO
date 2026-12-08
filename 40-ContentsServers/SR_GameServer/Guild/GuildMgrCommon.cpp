// The game server's part of the shared guild manager base (ServerCommon\Community\GuildCommon.h): the
// functions of CGuildMgrCommon that use the shard DB tables (GuildMgrCommon.obj, 0x5D15C0 ..
// 0x5D6120 of SR_GameServer). The code is the same as the shard manager's
// (SR_ShardManager\Guild\GuildCommonShard.cpp), which cannot be compiled here (vote manager).
// CAlliance::ReleaseRecord (0x5B8BF0) sits apart in the binary but uses the same tables.

#include "ServerCommon/Community/GuildCommon.h"

#include <strsafe.h>

#include "BSLib/BSDebug.h"
#include "BSLib/DB/Database.h"
#include "ServerCommon/ShardDB.h"           // g_pShardDB
#include "ServerCommon/RefData/TableKeeper.h"       // CDBObjectList_DetachAndClear
#include "Guild.h"
#include "BSLib/Util/TimeSpan.h"
#include "BSNet/Msg/Msg.h"
#include "SR_GameServer/ZoeZoeRnd.h"             // CGCharSkillBlock::UseSkill (sub_61F580)

namespace
{

// The guild tables of the shard DB (the instance table vector +0x18 of g_pShardDB).
const unsigned int GUILD_TABLE_GUILD        = 0x0B;

const unsigned int GUILD_TABLE_ALLIEDCLANS  = 0x0D;

const unsigned int GUILD_TABLE_GUILDWAR     = 0x0E;

// The record select of LoadGuildById.
const DWORD GUILD_SQL_SIZE = 0xC00;

// The select connection of the guild statements.
const int GUILD_DB_SELECT_CONN = 6;

// The inlined table lookup: g_pShardDB is asserted (and used anyway), a short vector asserts and
// gives NULL (CShardDB::GetTable).
CDBTable* GuildTable(unsigned int nIndex)
{
    if (!g_pShardDB)
        BSAssertFail();
    return g_pShardDB->GetTable(nIndex);
}

}  // namespace

// CGuildMgrCommon::vf01 (0x5D17C0)
BOOL CGuildMgrCommon::Load()
{
    CDBTable* pGuildTable = GuildTable(GUILD_TABLE_GUILD);
    if (!pGuildTable)
    {
        BSAssertFail();
        return FALSE;
    }
    CDBRecordList listGuild;
    char szSql[0xC00];
    if (StringCchPrintfA(szSql, 0xC00, "WHERE ID <> 0"))
    {
        BSAssertFail();
        return FALSE;
    }
    if (!pGuildTable->SelectWhere(szSql, GUILD_DB_SELECT_CONN, &listGuild, 0))
    {
        CDBObjectList_DetachAndClear(&listGuild, pGuildTable);
        BSAssertFail();
        return FALSE;
    }
    for (CDBRecordList::iterator it = listGuild.begin(); it != listGuild.end(); ++it)
        CreateGuild(static_cast<CInstanceGuild*>(*it));

    CDBTable* pAllianceTable = GuildTable(GUILD_TABLE_ALLIEDCLANS);
    if (!pAllianceTable)
    {
        BSAssertFail();
        return FALSE;
    }
    CDBRecordList listAlliance;
    if (!pAllianceTable->SelectAll(GUILD_DB_SELECT_CONN, &listAlliance))
    {
        // No assert here (unlike the other two tables).
        CDBObjectList_DetachAndClear(&listAlliance, pAllianceTable);
        return FALSE;
    }
    for (CDBRecordList::iterator it = listAlliance.begin(); it != listAlliance.end(); ++it)
    {
        CInstanceAlliedClan* pAlliance = static_cast<CInstanceAlliedClan*>(*it);
        if (pAlliance->ID)
            AddAlliance(pAlliance);
    }

    CDBTable* pWarTable = GuildTable(GUILD_TABLE_GUILDWAR);
    if (!pWarTable)
    {
        BSAssertFail();
        return FALSE;
    }
    CDBRecordList listWar;
    if (!pWarTable->SelectAll(GUILD_DB_SELECT_CONN, &listWar))
    {
        CDBObjectList_DetachAndClear(&listWar, pWarTable);
        BSAssertFail();
        return FALSE;
    }
    for (CDBRecordList::iterator it = listWar.begin(); it != listWar.end(); ++it)
    {
        CInstanceGuildWar* pWar = static_cast<CInstanceGuildWar*>(*it);
        m_mapGuildWar.insert(GuildWarMap::value_type(pWar->ID, pWar));
    }
    LinkGuildWars();
    return TRUE;
}

// CGuildMgrCommon::vf02 (0x5D1C40): every element is erased while the map is walked, then the
// map is cleared. eax: the war map's head node (no caller reads it).
void CGuildMgrCommon::Clear()
{
    for (GuildMap::iterator it = m_mapGuild.begin(); it != m_mapGuild.end();)
    {
        CGuildCommon* pGuild = it->second;
        pGuild->Clear();
        delete pGuild;
        it = m_mapGuild.erase(it);
    }
    m_mapGuild.clear();
    for (AllianceMap::iterator it = m_mapAlliance.begin(); it != m_mapAlliance.end();)
    {
        it->second.ReleaseRecord();
        it = m_mapAlliance.erase(it);
    }
    m_mapAlliance.clear();
    if (g_pShardDB)
    {
        // A short table vector asserts and frees through a NULL table.
        CDBTable* pWarTable = g_pShardDB->GetTable(GUILD_TABLE_GUILDWAR);
        for (GuildWarMap::iterator it = m_mapGuildWar.begin(); it != m_mapGuildWar.end();)
        {
            pWarTable->FreeRecord(it->second);
            it = m_mapGuildWar.erase(it);
        }
    }
    m_mapGuildWar.clear();
}

// MgrCommon_Reset_441900 (0x5D1E60): Clear, then Load (both through the vftable).
BOOL CGuildMgrCommon::Reset()
{
    Clear();
    return Load();
}

// CGuildMgrCommon::RemoveGuildWar (0x5D1FD0; manager in edi): unlinks the hostile guilds (slot
// 6), erases and frees the war record; FALSE for an unknown war or a short table vector
// (asserted twice). Without the shard DB the assert is followed by the NULL read.
BOOL CGuildMgrCommon::RemoveGuildWar(CInstanceGuildWar* pWar)
{
    GuildWarMap::iterator it = m_mapGuildWar.find(pWar->ID);
    if (it == m_mapGuildWar.end())
        return FALSE;
    RemoveHostileGuilds(pWar);
    m_mapGuildWar.erase(it);
    CDBTable* pTable = GuildTable(GUILD_TABLE_GUILDWAR);
    if (!pTable)
    {
        BSAssertFail();
        return FALSE;
    }
    pTable->FreeRecord(pWar);
    return TRUE;
}

// CGuildMgrCommon::LoadGuildById (0x5D20B0): the guild record of the ID from the DB ("WHERE
// ID = %d", select connection 6); more than one row asserts and the first is returned, NULL
// (asserted) when the table or the select fails.
CInstanceGuild* CGuildMgrCommon::LoadGuildById(DWORD dwGuildID)
{
    CDBTable* pTable = GuildTable(GUILD_TABLE_GUILD);
    if (!pTable)
    {
        BSAssertFail();
        return NULL;
    }
    CDBRecordList list;
    char szSql[GUILD_SQL_SIZE];
    if (StringCchPrintfA(szSql, GUILD_SQL_SIZE, "WHERE ID = %d", dwGuildID))
    {
        BSAssertFail();
        return NULL;
    }
    if (!pTable->SelectWhere(szSql, GUILD_DB_SELECT_CONN, &list, 0))
    {
        CDBObjectList_DetachAndClear(&list, pTable);
        BSAssertFail();
        return NULL;
    }
    if (list.size() > 1)
        BSAssertFail();
    return static_cast<CInstanceGuild*>(list.front());
}

// CGuildMgrCommon::vf10 (0x5D2480): releases the alliance's record and erases it; al: 0 for
// an unknown alliance, else 1.
BOOL CGuildMgrCommon::RemoveAlliance(DWORD dwAllianceID)
{
    AllianceMap::iterator it = m_mapAlliance.find(dwAllianceID);
    if (it == m_mapAlliance.end())
        return FALSE;
    it->second.ReleaseRecord();
    m_mapAlliance.erase(it);
    return TRUE;
}

// ---------------------------------------------------------------------------------------------
// CAlliance

// sub_5D6090
void GuildGPHistory_WriteToMsgShort(const CInstanceGPHistory* pRecord, CMsg* pMsg)
{
    const TIMESTAMP_STRUCT& t = pRecord->UsedTime;
    CDateTime dt(t.year, t.month, t.day, t.hour, t.minute, t.second);
    DWORD dwTime = (DWORD)dt.GetTime();
    pMsg->WriteBytes(&dwTime, 4);
    *pMsg << pRecord->CharName.c_str();
    pMsg->WriteBytes(&pRecord->UsedGP, 4);
    pMsg->WriteBytes(&pRecord->Reason, 1);
}
