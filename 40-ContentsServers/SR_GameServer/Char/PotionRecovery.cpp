#include "PotionRecovery.h"

#include "BSLib/BSDebug.h"
#include "SR_GameServer/Object/GObj.h"
#include "SR_GameServer/Object/GObjExtern.h"

#include "SR_GameServer/Item/GItemExpendable.h"
#include <math.h>
#include <time.h>
#include <strsafe.h>
#include "BSLib/Util/DateTimeUtil.h"
#include "BSLib/Util/TimeSpan.h"
#include "BSNet/IBSNet.h"
#include "ClientNet/MassiveMsg.h"
#include "ServerFramework/ServerDataExtern.h"
#include "ServerCommon/RefData/InstanceRecords.h"
#include "ServerCommon/RefData/ReferenceData.h"
#include "ServerCommon/RefData/RefDataObj.h"
#include "ServerCommon/RefData/RefDataMisc.h"
#include "ServerCommon/Community/GuildCommon.h"
#include "SR_GameServer/AsyncQuery/AsyncQuery.h"
#include "SR_GameServer/Item/InstanceItem.h"
#include "SR_GameServer/GameExtern.h"
#include "SR_GameServer/GameServerExtern.h"
#include "SR_GameServer/GameWorld/GameWorldExtern.h"
#include "SR_GameServer/Guild/Guild.h"
#include "SR_GameServer/Object/GObjFactory.h"
#include "SR_GameServer/Shop/OpenMarketAgent.h"
#include "SR_GameServer/AsyncQuery/AsyncJobMgr.h"
#include "SR_GameServer/AsyncQuery/AsyncQuery_Siege.h"
#include "SR_GameServer/AsyncQuery/AsyncQuery_CharDataLoader.h"
#include "EngineCommon/EngineMath.h"
#include "GCharAbnormalStatusMgr.h"
#include "SR_GameServer/Event/EventHandlers.h"
#include "SR_GameServer/AsyncQuery/AsyncQuery_LogWriter.h"
#include "NavMesh_New/RegionManagerBody.h"
#include "SR_GameServer/Transaction.h"
#include "SR_GameServer/AsyncQuery/AsyncQuery_Storage.h"
#include "SR_GameServer/AsyncQuery/AsyncQuery_TimedJob.h"
#include "SR_GameServer/Shop/FleaMarket.h"
#include "SR_GameServer/Item/GItemCOSSummoner.h"
#include "SR_GameServer/Item/GItemEquip.h"
#include "SR_GameServer/Item/GItemMonsterCapsule.h"
#include "SR_GameServer/Object/GObjChar.h"
#include "SR_GameServer/Object/GObjPC.h"
#include "SR_GameServer/SiegeFortress/GObjSiegeObject.h"
#include "SR_GameServer/SiegeFortress/GObjSiegeStruct.h"
#include "SR_GameServer/Skill/GSkillObject.h"
#include "SR_GameServer/Storage/GStorageOP.h"

namespace
{

}  // namespace

int CGItem::SetCount(int nCount)
{
    this->GetRecord()->SetColumn(&InstanceItemData::Data, nCount);
    return nCount;
}

POTION_RECOVERY::POTION_RECOVERY(int nTotal)
{
    nAmount = nTotal / 5;
    nTicks = 4;
    if (nAmount <= 0)
        BSAssertFail();
    if (nAmount < 1)
        nAmount = 1;
    else if (nAmount >= 1000000)
        nAmount = 1000000;
}

int CPotionRecovery::GetQueued(int nIndex)
{
    int nSum = 0;
    RecoveryList& list = m_list[nIndex];
    for (RecoveryList::iterator it = list.begin(); it != list.end(); ++it)
        nSum += it->nTicks * it->nAmount;
    return nSum;
}
