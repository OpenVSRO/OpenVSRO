#include "SiegeFortressCommon.h"

#include <map>
#include <string>

#include "BSLib/Util/TimeSpan.h"
#include "BSLib/BSDebug.h"
#include "BSNet/Msg/Msg.h"
#include "ClientNet/MassiveMsg.h"     // g_pBSNet
#include "ServerFramework/ServerDataExtern.h"   // LogPrintf
#include "ServerCommon/RefData/InstanceRecords.h"
#include "SR_GameServer/AsyncQuery/AsyncQuery_Siege.h"             // AQ_Siege
#include "SR_GameServer/AsyncQuery/AsyncQuery_CharDataLoader.h"          // CGObjPC::GetGuildID
#include "SR_GameServer/Game.h"                // CGame::GetGameServerIDByIndex
#include "SR_GameServer/GameExtern.h"          // GetSingleton_CGuildManager
#include "SR_GameServer/Object/GObjRelationMgr.h"
#include "SR_GameServer/GameServerExtern.h"    // GetSingleton_CGameWorldMgr
#include "SR_GameServer/Object/GObj.h"                // GObj_Cast
#include "SR_GameServer/Object/GObjPC.h"              // AllocMsgForPeer / SendMsgToPeer
#include "GObjSiegeStruct.h"
#include "SR_GameServer/Guild/Guild.h"
#include "SR_GameServer/Transaction.h"
#include "SR_GameServer/MainProcess.h"
#include "SR_GameServer/Item/InstanceItem.h"
#include "BSLib/Util/DateTimeUtil.h"            // GM_GetLocalTimestamp

// sub_62E1B0 (with sub_63C280, the record's Introduction setter: compare, assign, dirty group 7;
// the copy is passed by value and freed there).
void CSiegeFortress::SetIntroduction(const std::string* pText)
{
    if (m_pRecord)
    {
        std::string strText(*pText, 0, std::string::npos);
        m_pRecord->SetColumn(&InstanceSiegeFortressData::Introduction, strText);
    }
}

// ---------------------------------------------------------------------------------------------
// SiegeFortressDungeon / CSiegeFortress

// sub_62DEF0
SiegeFortressDungeon::SiegeFortressDungeon(const DWORD* pdwValue, const Vector3* pPos)
{
    m_w00 = 0;
    m_dw04 = *pdwValue;
    m_vPos.x = pPos->x;
    m_vPos.y = pPos->y;
    m_vPos.z = pPos->z;
    m_by40 = 0;
    m_by41 = 0;
}

namespace
{

// The arguments CSiegeFortress::ctor builds on its stack for the dungeon.
const DWORD     s_dwDungeonValue = 0;
const Vector3   s_vDungeonPos = { 0.0f, 0.0f, 0.0f };

} // namespace

// CSiegeFortress::ctor
CSiegeFortress::CSiegeFortress()
    : m_Dungeon(&s_dwDungeonValue, &s_vDungeonPos)
{
    m_dw78 = 0;
    m_nTaxIncome = 0;
}

// CSiegeFortress::dtor
CSiegeFortress::~CSiegeFortress()
{
}

// CSiegeFortress::vf04
__int64 CSiegeFortress::GetTaxIncome()
{
    if (!m_pRecord)
        BSAssertFail();
    return m_nTaxIncome;
}

// CSiegeFortress::vf05
DWORD CSiegeFortress::SetTaxIncome(__int64 nValue)
{
    if (!m_pRecord)
        BSAssertFail();
    m_nTaxIncome = nValue;
    return (DWORD)nValue;
}

// sub_62DEA0
void SiegeFortressStoneState::AddDamage(int nDamage)
{
    if (!m_pRecord)
    {
        BSAssertFail();
        if (!m_pRecord)
            BSAssertFail();
    }
    CInstanceSiegeFortressStoneState* pRecord = GetRecord();
    pRecord->SetColumn(&InstanceSiegeFortressStoneStateData::AccumulateDamage,
                       nDamage + pRecord->AccumulateDamage);
}

// sub_62E230 (chunk 94)
bool CSiegeFortress::IsDungeonCountOutdated()
{
    if (!m_pRecord)
    {
        BSAssertFail();
        return false;
    }
    if (!m_pRecord->CreatedDungeonCount)
        return false;
    TIMESTAMP_STRUCT tsNow;
    GM_GetLocalTimestamp(&tsNow);
    const TIMESTAMP_STRUCT& ts = m_pRecord->CreatedDungeonTime;
    return tsNow.year != ts.year || tsNow.month != ts.month || tsNow.day != ts.day;
}
