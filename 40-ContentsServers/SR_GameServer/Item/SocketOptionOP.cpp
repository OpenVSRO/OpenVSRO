#include "SocketOptionOP.h"

#include "BSLib/BSDebug.h"
#include "SR_GameServer/Object/GObjChar.h"             // BindingOptionOP_New3
#include "ServerFramework/ServerDataExtern.h"   // LogPrintf
#include "ServerCommon/RefData/InstanceRecords.h"      // CInstanceBindingOptionWithItem
#include "GItem.h"                // CGItem::FindBindingOptions
#include "SR_GameServer/Object/GObjPC.h"
#include "SR_GameServer/ZoeZoeRnd.h"            // CGCharSkillBlock::RemoveGrantedSkill

// SocketOptionOP.cpp: CSocketOptionOP (0x66E150 .. 0x66EAA0).

// The pool's dynamic initializer (sub_66E300; the AUTO pass took it for an STL instance).
CChunkAllocatorST<CSocketOptionOP> CSocketOptionOP::s_Pool(NULL, 0, 500, "CSocketOptionOP");

// sub_66E150 (__cdecl): a block of the pool, marked in use.
IBindingOptionOP* BindingOptionOP_New3()
{
    CSocketOptionOP* pOP = CSocketOptionOP::s_Pool.Alloc();
    pOP->m_bInUse = 1;
    return pOP;
}

// sub_66E1E0 (CAlchemyMagicOptionOP::AddBindingOption is folded into this code)
BYTE CSocketOptionOP::AddBindingOption(DWORD /*dwArg1*/, DWORD /*dwArg2*/)
{
    LogPrintf(0x2000001, "## Illegal ## CSocketOptionOP::AddBindingOption Entered!");
    BSAssertFail();
    return 0;
}

// The folded copy at sub_66B220 (CAlchemyMagicOptionOP's address).
BYTE CSocketOptionOP::RemoveBindingOption(DWORD /*dwArg1*/, DWORD /*dwArg2*/, DWORD /*dwArg3*/)
{
    LogPrintf(0x2000001, "## Illegal ## CSocketOptionOP::RemoveBindingOption Entered!");
    BSAssertFail();
    return 0;
}

// CSocketOptionOP::vf09: the in-use byte goes, slot 1, the pool; "why do you about to delete
// already deleted !!! [CSocketOptionOP]" and an assert when it was not in use.
void CSocketOptionOP::Delete()
{
    if (!m_bInUse)
    {
        LogPrintf(0x2000000, "why do you about to delete already deleted !!! [%s]",
                  "CSocketOptionOP");
        BSAssertFail();
        return;
    }
    m_bInUse = 0;
    Reset();
    s_Pool.Free(this);
}

// CSocketOptionOP::vf03
WORD CSocketOptionOP::Apply(CGObjPC* /*pOwner*/, CGItem* /*pItem*/)
{
    LogPrintf(0x2000001, "## Illegal ##  CSocketOptionOP::SetParamKeeperForMagicOpt Entered!");
    BSAssertFail();
    return 2;
}

// CSocketOptionOP::vf07: every socket option (binding options of type 1) of the item with an
// option ID takes its granted skill off the owner (CGCharSkillBlock::RemoveGrantedSkill). eax:
// the last call's leftover (no caller reads it).
void CSocketOptionOP::PutoutTheBindingItem(CGObjPC* pOwner, CGItem* pItem)
{
    CInstanceItem::BindingOptionList* pList = pItem->FindBindingOptions(1);
    if (!pList)
        return;
    for (CInstanceItem::BindingOptionList::iterator it = pList->begin(); it != pList->end(); ++it)
    {
        DWORD dwSkillID = (DWORD)(*it)->nOptID;
        if (dwSkillID)
            ((CGObjChar*)pOwner)->m_SkillBlock.RemoveGrantedSkill(dwSkillID);
    }
}

// CSocketOptionOP::vf06 (0x66E200, __stdcall): every socket option (binding options of type 1)
// of the item with an option ID grants its skill to the owner (CGCharSkillBlock::GrantSkill);
// an unknown skill asserts and is logged. The checked list iterators are walked as plain
// iterators. eax: a leftover (no caller reads it).
void CSocketOptionOP::PutOnTheBindingItem(CGObjPC* pOwner, CGItem* pItem)
{
    CInstanceItem::BindingOptionList* pList = pItem->FindBindingOptions(1);
    if (!pList)
        return;
    for (CInstanceItem::BindingOptionList::iterator it = pList->begin(); it != pList->end(); ++it)
    {
        CInstanceBindingOptionWithItem* pOpt = *it;
        if (!pOpt->nOptID)
            continue;
        if (((CGObjChar*)pOwner)->m_SkillBlock.GrantSkill((DWORD)pOpt->nOptID))
            continue;
        BSAssertFail();
        // BUG(GS-3332): the format names an instance ID the call does not pass: the slot and
        // the item DB ID fill the two 64-bit fields, the file name and the function shift into
        // the %s, and the last %s reads the line number 91 as a string.
        LogPrintf(0x2000000,
                  "## Invalid Skill ID[%d] is used!! [InstanceID:%i64d][ItemDBID:%i64d] ## %s, %s, %d",
                  pOpt->nOptID, (DWORD)pOpt->nSlot, pOpt->nItemDBID,
                  "D:\\WORK2005\\Source\\SilkroadOnline\\Server\\SR_GameServer\\SocketOptionOP.cpp",
                  "CSocketOptionOP::PutonTheBindingItem", 91);
    }
}
