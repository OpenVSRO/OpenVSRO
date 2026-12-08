#include "SR_GameServer/Object/GObjRelationMgr.h"
#include "BuyBackItem.h"

#include "SR_GameServer/Item/InstanceItem.h"
#include "BSNet/Msg/Msg.h"
#include "ServerCommon/ByteStream.h"
#include "ServerCommon/RefData/RefDataObj.h"
#include "ServerCommon/ShardDB.h"
#include "SR_GameServer/AsyncQuery/AsyncQuery_Storage.h"
#include "SR_GameServer/GameExtern.h"
#include "SR_GameServer/GameWorld/GameWorldExtern.h"
#include "SR_GameServer/Transaction.h"

// sub_429F00
void CPublisher::RemoveObserver(CObserver* pObserver)
{
    ObserverSet::iterator it = m_setObservers.find(pObserver);
    if (it != m_setObservers.end())
        m_setObservers.erase(it);
}

// CObserver::vf01 (0x429F50)
void CObserver::Detach(DWORD /*dwArg*/)
{
    if (m_pPublisher)
    {
        m_pPublisher->RemoveObserver(this);
        m_pPublisher = NULL;
    }
}

// ---------------------------------------------------------------------------------------------
// CBuyBackItem

// sub_42A3F0: the record's constructor leaves the vtable of CInstanceItem, so the call is
// CInstanceItem::InitData either way.
CBuyBackItem::CBuyBackItem()
{
    InitData();
    m_nPrice = 0;
}
