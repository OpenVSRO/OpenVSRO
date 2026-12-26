#include "SR_GameServer/GAvatarInventoryOP.h"
#include "SR_GameServer/GObjPC.h"              // CGObjPC::RemoveItemParamEntries

#include "ServerCommon/ReferenceData.h"            // CReferenceData

#include <map>

#include "BSNet/Msg.h"
#include "ServerCommon/InstanceRecords.h"
#include "ServerCommon/RefDataObj.h"
#include "SR_GameServer/GameExtern.h"
#include "SR_GameServer/GItem.h"

// sub_4BCF10 / sub_4BCFD0 / sub_4BD0D0 (the pool), CGAvatarInventoryOP::vf44 (0x4BB870).
GSTORAGEOP_IMPLEMENT_POOL(CGAvatarInventoryOP)

// CGAvatarInventoryOP::vf31 (0x4BBCD0)
void CGAvatarInventoryOP::RefreshEquipParamEntryForPC(CGStorage* pStorage, DWORD dwArg)
{
    pStorage->RefreshEquipParamEntry(dwArg, GSTORAGEOP_AVATAR_SLOTS, true);
}

// CGAvatarInventoryOP::vf34 (0x4BB8A0): every avatar item is checked, one TypeID per slot set
// (sub_4BD130 / sub_4BBC80 / sub_4BD1A0 are the std::map of it); the first that fails is
// asserted and logged.
BOOL CGAvatarInventoryOP::CheckAvatarsetIntegrity(CGStorage* pStorage)
{
    if (!pStorage->GetOwner() || pStorage->GetType() == -1)
        return 0;
    std::map<WORD, int> mapTypeID;
    std::vector<CGItem*>& vecSlots = pStorage->GetSlots();
    for (int i = 0; i < GSTORAGEOP_AVATAR_SLOTS; ++i)
    {
        CGItem* pItem = vecSlots.at(i);
        if (!pItem)
            continue;
        CGObj* pOwner = pStorage->GetOwner();
        CGObj* pObj = GObj_Cast(pItem);
        if (!pObj->IsAvatarItem() && !pObj->IsDevilSpirit())
        {
            BSAssertFail();
            LogIntegrity("Item is not AvatarItem but exist in AvatarInventory! "
                         "[Char: %s, Slot: %d, Item: %s]",
                         pObj->GetCodeName(), i, pOwner);
            return 0;
        }
        BYTE byReqGender =
            static_cast<const RefObjItem*>(pItem->GetRecord()->m_pRefObj)->ReqGender;
        if (byReqGender != pOwner->GetGender() &&
            static_cast<const RefObjItem*>(pItem->GetRecord()->m_pRefObj)->ReqGender != 2)
        {
            BSAssertFail();
            LogIntegrity("What ther hell!! Equiped wrong sexual Item (ri-soo?)!! "
                         "[Char: %s, Slot: %d, Item: %s]",
                         pObj->GetCodeName(), i, pOwner);
            return 0;
        }
        CInstanceItem* pRecord = pItem->GetRecord();
        const RefObjCommon* pRefObj = (const RefObjCommon*)(const BYTE*)GetSingleton_CGameReferenceData()->FindRefObj(pRecord->RefItemID);
        if (pRecord->m_pRefObj != pRefObj)
        {
            BSAssertFail();
            LogIntegrity("What the hell! RefObject Pointer is different each other!!! "
                         "[Char: %s, Slot: %d, Item: %s]",
                         pObj->GetCodeName(), i, pOwner);
            return 0;
        }
        if (!pRefObj)
            BSAssertFail();
        WORD wTypeID = pRefObj->TypeID;
        // The second test is RefTypeID_Is_3_1_14 of the binary.
        if (!RefTypeID_Is(wTypeID, 0, 3, 1, 13) && !RefTypeID_Is(wTypeID, 0, 3, 1, 14))
        {
            BSAssertFail();
            LogIntegrity("Not Avatar Item is set!! (we checked validity..)"
                         "[Char: %s, Slot: %d, Item: %s]",
                         pRefObj->CodeName128.c_str(), i, pOwner);
            return 0;
        }
        if (mapTypeID.find(wTypeID) != mapTypeID.end())
        {
            BSAssertFail();
            LogIntegrity("Same TID Avatar Item is already exist!! (we checked "
                         "validity..)[Char: %s, Slot: %d, Item: %s]",
                         pRefObj->CodeName128.c_str(), i, pOwner);
            return 0;
        }
        mapTypeID.insert(std::pair<WORD, int>(wTypeID, i));
        if (pItem->CheckEquipSlot((CGObjPC*)pOwner, (BYTE)i) == 0x180E)
        {
            BSAssertFail();
            LogIntegrity("Equiped already but CheckAvatarsetIntegrity() failed!! !"
                         "[Char: %s, Slot: %d, Item: %s]",
                         pObj->GetCodeName(), i, pOwner);
            return 0;
        }
        if (pItem->GetRecord()->OptLevel > 0xFA)
        {
            BSAssertFail();
            int nOptLevel = pItem->GetRecord()->OptLevel;
            const char* pszItem = pObj->GetCodeName();
            LogPrintf(0x2000000,
                      "Item OptLevel is invalid!!![Char: %s, Slot: %d, Item: %s, OptLevel: %d]",
                      pOwner->GetCharName(), i, pszItem, nOptLevel);
            return 0;
        }
    }
    return 1;
}

// CGAvatarInventoryOP::vf37 (0x4BBD60): an avatar item whose time is over leaves the parameter
// keeper and the owner gets 0x3078 (3, slot). The item stays in its slot.
void CGAvatarInventoryOP::CheckRentalItemValidity(CGStorage* pStorage)
{
    int nCount = pStorage->m_nSize;
    CGObj* pOwner = pStorage->GetOwner();
    std::vector<CGItem*>& vecSlots = pStorage->GetSlots();
    for (int i = 0; i < nCount; ++i)
    {
        CGItem* pItem = vecSlots.at(i);
        if (!pItem || pItem->IsAvatarPeriodValid())
            continue;
        static_cast<CGObjPC*>(pOwner)->RemoveItemParamEntries(pItem, 0);
        // The DWORD 2 is compared as a WORD.
        DWORD dwResult = 2;
        ((CGItemEquip*)pItem)->DetachOptLevelBonus((WORD*)&dwResult);
        if (*(WORD*)&dwResult != 1)
            LogPrintf(0x2000001,
                      "CGItemEquip::DetachAbilityByItemOptLevel() - What the hell? -_-;");
        BYTE byType = 3;
        CMsg* pMsg = pOwner->AllocMsgForPeer(0x3078);
        BYTE bySlot = (BYTE)i;
        pMsg->Write(byType);
        pMsg->Write(bySlot);
        pOwner->SendMsgToPeer(pMsg);
    }
}

// CGAvatarInventoryOP::vf43 (0x4BBE60)
void CGAvatarInventoryOP::UpdateRentItemInEquipSlot(CGStorage* pStorage)
{
    pStorage->UpdateRentItems(GSTORAGEOP_AVATAR_SLOTS);
}
