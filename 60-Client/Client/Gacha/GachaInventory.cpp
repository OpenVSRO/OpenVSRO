#include "GachaInventory.h"
#include "Client/Interface/CGInterface.h"              // g_pCGInterface
#include "Client/Interface/CIFMainPopup.h"
#include "Client/Item/CIFInventory.h"
#include "Client/Item/CSOItem.h"
#include "Client/Data/CItemData.h"           // SItemRecord (SObjectDefinition::wTypeBits)
#include "Client/Object/TypeID.h"

namespace
{
    // The TypeID of the gacha coin.
    const BYTE GACHA_COIN_TID1 = 3;
    const BYTE GACHA_COIN_TID2 = 3;
    const BYTE GACHA_COIN_TID3 = 14;
    const BYTE GACHA_COIN_TID4 = 2;
}

// 0x745AB0
BOOL HasGachaCoinInInventory()
{
    CIFInventory* pInventory = g_pCGInterface->GetMainPopup()->GetInventory();
    const int nCount = pInventory->GetItemListSize();
    for ( int nSlot = 0; nSlot < nCount; ++nSlot )
    {
        CSOItem* pItem = pInventory->GetItemAt(nSlot);
        if ( !pItem->IsValid() )
            continue;
        const STypeID type(pItem->GetRefObjData()->wTypeBits);
        if ( !type.Bionic() && type.GetTID1() == GACHA_COIN_TID1 && type.GetTID2() == GACHA_COIN_TID2
             && type.GetTID3() == GACHA_COIN_TID3 && type.GetTID4() == GACHA_COIN_TID4 )
            return TRUE;
    }
    return FALSE;
}
