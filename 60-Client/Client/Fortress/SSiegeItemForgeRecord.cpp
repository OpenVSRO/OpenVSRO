#include "SSiegeItemForgeRecord.h"
#include "Client/CGlobalDataManager.h"                 // g_GlobalDataManager.GetItemData
#include "Client/Data/CItemData.h"                     // SItemRecord

namespace
{
    // The ids of ids re-ordered by the items' first required level through a multimap (equal levels
    // keep their order).
    void SortIdsByReqLevel(LVector<DWORD>::Type& ids)
    {
        LMultiMap<int, DWORD>::Type byLevel;
        for ( unsigned int i = 0; i < ids.size(); ++i )
        {
            const int nLevel = (int)g_GlobalDataManager.GetItemData(ids[i])->adwReqLevel[0];
            byLevel.insert(std::make_pair(nLevel, ids[i]));
        }
        ids.clear();
        for ( LMultiMap<int, DWORD>::Type::iterator it = byLevel.begin(); it != byLevel.end(); ++it )
            ids.push_back(it->second);
    }
}

// 0x752D80
void SSiegeItemForgeRecord::SortItemIdsByLevel()
{
    // (The original reuses one tree for both lists, emptying it in between.)
    SortIdsByReqLevel(vecItemIds);
    SortIdsByReqLevel(vecTypeId3332Ids);
}
