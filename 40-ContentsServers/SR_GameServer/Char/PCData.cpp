#include "SR_GameServer/InstanceCOS.h"

#include "ServerCommon/RefData/InstanceRecords.h"
#include "ServerCommon/ShardDB.h"
#include "ServerCommon/RefData/TableKeeper.h"

// ---------------------------------------------------------------------------------------------
// PCData

PCData::PCData()
{
    m_dwGoldLow = 0;
    m_dwGoldHigh = 0;
    m_pChestInfo = NULL;
}

// The vector's destructor (sub_44AEE0) gives its records back first (CharDataVector_Release);
// it runs after the map and the lists +C4 / +E4 are destroyed, which has no other effect.
PCData::~PCData()
{
    PCData::Release();
    CharDataVector_Release(&m_vecCharData);
}

void PCData::Clear()
{
    CharData::Clear();
    m_listSkill.clear();
    m_listSkillMastery.clear();
    m_listQuest.clear();
    m_listGameWorldData.clear();
    m_vecCharData.clear();
    m_dwGoldLow = 0;
    m_dwGoldHigh = 0;
    m_pChestInfo = NULL;
    m_mapItemEntry.clear();
    m_listCollectionBook.clear();
}

BOOL PCData::IsEmpty()
{
    return m_pRecord == NULL && m_vecInventorySlot.empty() && m_listItem.empty() &&
           m_listBindingOption.empty() && m_listSkill.empty() && m_listSkillMastery.empty() &&
           m_dwGoldLow == 0 && m_dwGoldHigh == 0;
}
