#include "SR_GameServer/GParamKeeper.h"

#include "BSLib/BSDebug.h"
#include "BSNet/NetEngineLog.h"
#include "ServerFramework/ServerDataExtern.h"
#include "ServerCommon/PoolObject.h"
#include "SR_GameServer/GObj.h"
#include "SR_GameServer/GameExtern.h"
#include "SR_GameServer/GObjExtern.h"

#include <string>
#include "ServerCommon/InstanceRecords.h"
#include "ServerCommon/RefDataObj.h"
#include "ServerCommon/RefDataShop.h"
#include "SR_GameServer/GStorage.h"
#include "SR_GameServer/GItem.h"
#include "SR_GameServer/GameServerExtern.h"
#include "SR_GameServer/GameWorldExtern.h"
#include "SR_GameServer/Transaction.h"
#include "SR_GameServer/InstanceItem.h"
#include "SR_GameServer/AsyncQuery_Storage.h"
#include "SR_GameServer/GObjPC.h"
#include "SR_GameServer/Game.h"
#include "SR_GameServer/GItemExpendable.h"

// sub_485E50 (object in esi; GObj.cpp, declared in OpenMarket.h): CGame::RemoveObject.

WORD CGStorage::MoveItemInside(STORAGE_UPDATE* pUpdate)
{
    if (pUpdate->m_bySrcSlot == pUpdate->m_bySlot)
        return 0x1806;
    int nFrom = pUpdate->m_bySrcSlot;
    if (nFrom < 0 || nFrom >= m_nSize)
        return 0x1806;
    int nTo = pUpdate->m_bySlot;
    if (nTo < 0 || nTo >= m_nSize)
        return 0x1806;
    if (!GetItem(nFrom))
        return 0x1809;
    if ((short)pUpdate->m_wCount <= 0)
        return 0x1829;

    CGItem* pFrom = GetItem(pUpdate->m_bySrcSlot);
    if (!pFrom || !pFrom->HasID64())
        return 3;
    CGItem* pTo = GetItem(pUpdate->m_bySlot);
    if (!pTo)
    {
        if (GObj_Cast(pFrom)->IsExpendables() != 1)
        {
            pUpdate->m_byMoveType = 0;
            MoveItem(pUpdate->m_bySrcSlot, pUpdate->m_bySlot);
            return 1;
        }
        if ((short)pUpdate->m_wCount == pFrom->GetStockCount())
        {
            pUpdate->m_byMoveType = 0;
            MoveItem(pUpdate->m_bySrcSlot, pUpdate->m_bySlot);
            return 1;
        }
        int nCount = (short)pUpdate->m_wCount;
        if (nCount >= pFrom->GetStockCount())
            return 0x1814;
        if (m_nType != 0)
            return 5;
        pUpdate->m_byMoveType = 2;
        if (!SplitItemTo(pUpdate->m_bySrcSlot, pUpdate->m_bySlot, nCount))
            return 2;
        return 1;
    }

    if (!pTo->HasID64())
        return 3;
    int nMerge = CountCanBeMerged(pUpdate->m_bySlot, pFrom);
    if (nMerge <= 0)
    {
        pUpdate->m_byMoveType = 3;
        SwapItem(pUpdate->m_bySrcSlot, pUpdate->m_bySlot);
        return 1;
    }
    if (!GObj_Cast(pFrom)->IsExpendables() || !GObj_Cast(pTo)->IsExpendables())
    {
        BSAssertFail();
        return 2;
    }
    pUpdate->m_byMoveType = 1;
    pUpdate->m_wCount = (WORD)nMerge;
    pFrom->AddStockCount(-nMerge);
    pTo->AddStockCount(nMerge);
    if (!pFrom->GetStockCount())
    {
        RemoveItemByUpdate(pUpdate, 0);
        pUpdate->m_adwParam[0] = 0;
        return 1;
    }
    pUpdate->m_adwParam[0] = (GObj_Cast(pFrom)->IsGoldType1() == 0);
    if (((CGItemExpendable*)pTo)->IsFullStack())
        GetSingleton_CLogBuilder()->LogStorageUpdate(pUpdate);
    return 1;
}

BYTE CGObjPC::FindStackSlotByCodeName(const char* pszCodeName, int nCount)
{
    return GetInventory()->FindStackSlotByCodeName(pszCodeName, nCount);
}

BYTE CGStorage::FindStackSlotByCodeName(const char* pszCodeName, int nCount)
{
    int nLast = m_nSize;
    int nFirst = GetFirstItemSlot();
    BYTE bySlot = 0xFF;
    std::string strCodeName(pszCodeName, strlen(pszCodeName));
    const BYTE* pRefObj = GetSingleton_CGameReferenceData()->FindObjByCodeName(strCodeName);
    if (!pRefObj)
        return 0xFF;
    WORD wTypeID = ((const RefObjCommon*)pRefObj)->TypeID;
    if ((wTypeID & 2) || (wTypeID & 0x1C) != 0xC)
        return 0xFF;

    for (int n = nFirst; n < nLast; ++n)
    {
        bySlot = 0xFF;
        CGItem* pItem = FindItemHasSameRefObj(nFirst, nLast, (RefObjCommon*)pRefObj, &bySlot);
        if (!pItem)
            return 0xFF;
        CInstanceItem* pRecord = pItem->GetRecord();
        if (!pRecord->m_pRefObj)
            BSAssertFail();
        int nMaxStack = ((const RefObjItem*)pRecord->m_pRefObj)->MaxStack;
        if (pItem->GetStockCount() + nCount <= nMaxStack)
            return bySlot;
        nFirst = bySlot + 1;
    }
    return 0xFF;
}

BYTE CGObjPC::FindSlotForItem(CGItem* pItem)
{
    CGStorage* pInventory = GetInventory();
    if (!GObj_Cast(pItem)->IsExpendables())
        return pInventory->FindFirstEmptySlot(pInventory->GetFirstItemSlot());

    int nFirst = pInventory->GetFirstItemSlot();
    int nLast = pInventory->m_nSize;
    int nStart = nFirst;
    BYTE bySlot = 0xFF;
    if (nLast <= 0)
        return 0xFF;
    for (int n = 0; ; )
    {
        CGItem* pSame = pInventory->FindSameItem(pItem, nStart, &bySlot);
        if (!pSame)
            return pInventory->FindFirstEmptySlot(nFirst);
        if (pSame->GetRecord()->ID64)
        {
            int nMerge = 0;
            if (pSame->GetMergeCount(pItem, &nMerge) == 1 &&
                pItem->GetStockCount() <= nMerge)
            {
                return bySlot;
            }
        }
        if (nStart >= nLast)
            return pInventory->FindFirstEmptySlot(nFirst);
        nStart = bySlot + 1;
        if (++n >= nLast)
            return 0xFF;
    }
}

WORD CGObjPC::PickItemIntoInventory(CGItem* pItem, STORAGE_UPDATE* pUpdate)
{
    BYTE bySlot;
    if (GObj_Cast(pItem)->IsGold() == 1)
    {
        __int64 nGold = (DWORD)pItem->GetRecord()->Data;
        bySlot = 0xFE;
        if (nGold >= 0x7FFFFFFFFFFFFFFF)
            BSAssertFail();
        if (RefPrice::GetCurrencyTypeTable()[0] == 3 &&
            ((*pUpdate).GetPrice()).GetSilkCost())
        {
            BSAssertFail();
        }
        else
        {
            pUpdate->m_List.nCount |= 1;
            pUpdate->m_List.anValue[0] = nGold;
        }
    }
    else
    {
        bySlot = FindSlotForItem(pItem);
        if (bySlot == 0xFF)
            return 0x1807;
    }

    pUpdate->m_bySlot = bySlot;
    if (pItem->PickUp(bySlot, (CGObjChar*)this) == 1)
    {
        // CGItem +0x14C, the owner (slot 321)
        if (pItem->m_pOwner)
            BSAssertFail();
        pUpdate->m_adwParam[0] = 1;
        GetSingleton_CGame()->RemoveObject(GObj_Cast(pItem));
        return 1;
    }
    CGStorage* pInventory = GetInventory();
    if (pInventory->GetItem(bySlot))
        BSAssertFail();
    pUpdate->m_adwParam[0] = 0;
    pInventory->SetItem(pUpdate->m_bySlot, pItem);
    return 1;
}

WORD CGObjPC::DropInventoryItem(STORAGE_UPDATE* pUpdate)
{
    CGStorage* pInventory = GetInventory();
    int nSlot = pUpdate->m_bySrcSlot;
    if (nSlot < 0 || nSlot >= pInventory->m_nSize)
        return 0x1806;
    CGItem* pItem = pInventory->GetItem(nSlot);
    if (!pItem)
        return 0x1809;
    if (!pItem->GetRecord()->ID64)
        return 3;
    CGObj* pObj = GObj_Cast(pItem);
    if (pObj->IsContainerItem())
    {
        WORD wTypeID;
        if (!InstanceItem_IsTypeID(*GObj_Cast(pObj)->GetTID(&wTypeID), 2, 2))
            return 0x1838;
    }
    if (!pObj->CanDrop())
        return 0x1838;

    pUpdate->SetLocalPointer(1, pItem);
    pUpdate->m_adwParam[2] = pObj->m_dwGameID;
    pUpdate->m_adwParam[3] = pObj->GetRefObjID();
    pInventory->PopItem(pUpdate->m_bySrcSlot);
    pItem->SetPickOwner((DWORD)-1);
    GOBJ_POSITION pos;
    DWORD dwWorld = *(DWORD*)GObj_Cast(this)->GetWorldID(&pos);
    GOBJ_PLACE place = (GObj_Cast(this))->GetPlace();
    if (pItem->DropToGround(dwWorld, place.dw00, place.dw04, place.wRegionID, place.x, place.y,
                     place.z, 6) != 1)
    {
        GetSingleton_CGame()->RemoveObject(pObj);
        pUpdate->SetLocalPointer(1, NULL);
    }
    return 1;
}
