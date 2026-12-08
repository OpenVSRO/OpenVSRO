#pragma once

#include "BSLib/BSDebug.h"
#include "BSLib/ChunkAllocator.h"
#include "ServerFramework/LogQueue.h"
#include "ServerFramework/ServerDataExtern.h"    // LogPrintf
#include "ServerCommon/RefData/RefDataObj.h"
#include "SR_GameServer/Object/GObj.h"
#include "SR_GameServer/Item/GItem.h"
#include "SR_GameServer/Item/GItemEquip.h"
#include "SR_GameServer/Char/GParamKeeper.h"
#include "SR_GameServer/InstanceCOS.h"
#include "GStorageOP.h"

// The shape the derived storage operations (GStorageOP.cpp) share: an in-use flag of their own
// at +08 (beside the base's at +04, 0x0C bytes) and a pool of 500 objects. The pool is a static
// member with a dynamic initializer, an atexit destructor and the CQue destructor of the class
// (sub_4BC8B0 / sub_4BC970 / sub_4BCA70 for CGPCInventoryOP, the same three for the others).
#define GSTORAGEOP_DECLARE_POOL(Class)                                                          \
public:                                                                                         \
    virtual void Release();                                                 /* 44 */            \
                                                                                                \
public:                                                                                         \
    bool    m_bInUse;   /* +08 */                                                               \
                                                                                                \
    static CChunkAllocatorST<Class> s_Pool;

// Slot 44: back to the pool; a second release is logged and asserted.
#define GSTORAGEOP_IMPLEMENT_POOL(Class)                                                        \
    CChunkAllocatorST<Class> Class::s_Pool(NULL, 0, 500, #Class);                               \
                                                                                                \
    void Class::Release()                                                                       \
    {                                                                                           \
        if (m_bInUse)                                                                           \
        {                                                                                       \
            m_bInUse = false;                                                                   \
            s_Pool.Free(this);                                                                  \
        }                                                                                       \
        else                                                                                    \
        {                                                                                       \
            LogPrintf(0x2000000, "why do you about to delete already deleted !!! [%s]",        \
                      #Class);                                                                  \
            BSAssertFail();                                                                     \
        }                                                                                       \
    }

// sub_4BC070 (slot 27 of CGPCInventoryOP, CGChestOP and CGGuildChestOP; one body in the
// binary): a specialty good (slot 22) cannot be stored.
inline BOOL GStorageOP_CanStoreNonSpecialty(CGItem* pItem)
{
    return GObj_Cast(pItem)->IsSpecialty() == 0;
}

// The equipment slots of the inventory (0 .. 12) and the avatar slots (0 .. 4).
enum
{
    GSTORAGEOP_EQUIP_SLOTS = 13,
    GSTORAGEOP_AVATAR_SLOTS = 5
};

// ---------------------------------------------------------------------------------------------
// Provided by later parts: the calls of the derived operations into the item, parameter and
// player code (calling conventions of the binary noted).

class CGObjPC;
class CGItemEquip;
struct PCData;

// GS21 / GS22: CGItemEquip::UpdateStats (sub_495CA0), RemoveParamKeeperItemEntry,
// CGItemEquip::ApplyItemAbility, CGItemEquip::DetachOptLevelBonus, CGItem::IsAvatarPeriodValid and
// CGItemEquip::m_dwRentState: GItemEquip.h; CGItem::GetRentState and the CGItem slots 317 (vf317) and
// 323 (vf323): GItem.h.

// GS27: sub_4B3660 CParamKeeper::RemoveFromAllAndNotify (GParamKeeper.h); sub_4B7CF0
// (CGStorage::IsMovableItem) / sub_4B7F10 (CGStorage::PopItem): GStorage.h.

// GS25 / the player part: owner slots 314 (+0x4E8) and 334 (+0x538): GObjChar_UpdateSpeed /
// GObjChar_SendCharStats, GParamKeeper.h.


// The parameter / ability part
// RemoveParamKeeperItemEntry_2 (item in eax, owner and nMode pushed)
void RemoveParamKeeperItemEntry_2(CGItem* pItem, CGObj* pOwner, int nMode);
// sub_59DEB0 (item in eax, the block +0xA30 of the player in ecx):
// CGCharSkillBlock::RemoveItemResists.

// CharData.cpp: sub_4316F0 (PCData::ApplyItemEntry): CharData.h.

// ---------------------------------------------------------------------------------------------
// The loops CGPCInventoryOP (slots 0 .. 12) and CGAvatarInventoryOP (slots 0 .. 4) share.

// Slot 31 (CGPCInventoryOP 0x4BB3E0: equipment; CGAvatarInventoryOP 0x4BBCD0: item slots 277 or
// 284): with nMode 1 the entries of the items leave the parameter keeper first; the items for
// which sub_492680 is 1 are attached to the owner again.
inline void GStorageOP_RefreshEquipParamEntry(CGStorage* pStorage, DWORD dwMode, int nSlots,
                                              bool bAvatar)
{
    CGObj* pOwner = pStorage->GetOwner();
    if (!pOwner)
        return;
    std::vector<CGItem*>& vecSlots = GStorage_GetSlots(pStorage);
    for (int i = 0; i < nSlots; ++i)
    {
        CGItem* pItem = vecSlots.at(i);
        if (!pItem)
            continue;
        CGObj* pObj = GObj_Cast(pItem);
        if (bAvatar ? !(pObj->IsAvatarItem() || pObj->IsDevilSpirit()) : !pObj->IsEquip())
            continue;
        if (dwMode == 1)
            RemoveParamKeeperItemEntry_2(pItem, pOwner, 0);
        if (pItem->GetRentState() == 1)
            pItem->ApplyEquipToOwner(pOwner);
    }
}

// Slot 43 (CGPCInventoryOP 0x4BB730, CGAvatarInventoryOP 0x4BBE60): an equipped rent item whose
// state (+1E0) leaves 1 is taken off the parameter keeper and gets the new state; the owner is
// refreshed (slots 314 and 334) when one changed.
inline void GStorageOP_UpdateRentItems(CGStorage* pStorage, int nSlots)
{
    CGObj* pOwner = pStorage->GetOwner();
    BOOL bChanged = 0;
    if (!pOwner)
        return;
    std::vector<CGItem*>& vecSlots = GStorage_GetSlots(pStorage);
    for (int i = 0; i < nSlots; ++i)
    {
        CGItem* pItem = vecSlots.at(i);
        if (!pItem || GObj_Cast(pItem)->IsEquip() != 1)
            continue;
        int nState = pItem->GetRentState();
        if (((CGItemEquip*)pItem)->m_dwRentState == 1 && nState != 1)
        {
            bChanged = 1;
            RemoveParamKeeperItemEntry_2(pItem, pOwner, 1);
            ((CGItemEquip*)pItem)->m_dwRentState = nState;
        }
    }
    if (bChanged == 1)
    {
        GObjChar_UpdateSpeed((CGObjChar*)pOwner);
        GObjChar_SendCharStats((CGObjChar*)pOwner);
    }
}

// The integrity logs of slots 33 / 34: owner name, slot, item code name (taken first).
inline void GStorageOP_LogIntegrity(const char* pszFormat, const char* pszItem, int nSlot,
                                    CGObj* pOwner)
{
    LogPrintf(0x2000000, pszFormat, pOwner->GetCharName(), nSlot, pszItem);
}

// Slot 39 (CGPCInventoryOP 0x4BB580 from the bag slot 13, CGChestOP 0x4BBF50 from slot 0): the
// storage items (TypeID 3-2-3-1) from nFirst on hand their entries to the PCData; 0 when one
// fails, 0 (asserted) when the storage has fewer than nFirst slots.
inline BOOL GStorageOP_AttachLinkedStorages(CGStorage* pStorage, PCData* pData, int nFirst)
{
    int nCount = pStorage->m_nSize;
    if (nCount < nFirst)
    {
        BSAssertFail();
        return 0;
    }
    std::vector<CGItem*>& vecSlots = GStorage_GetSlots(pStorage);
    for (int i = nFirst; i < nCount; ++i)
    {
        if (!vecSlots.at(i))
            continue;
        WORD wTypeID;
        if (RefTypeID_Is(*GObj_Cast(vecSlots.at(i))->GetTID(&wTypeID), 0, 3, 2, 3, 1) &&
            !pData->ApplyItemEntry(vecSlots.at(i)))
            return 0;
    }
    return 1;
}
