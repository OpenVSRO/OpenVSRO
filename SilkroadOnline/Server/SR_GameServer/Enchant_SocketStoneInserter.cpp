#include "SR_GameServer/Enchant_SocketStoneInserter.h"

#include <new>
#include <string>

#include "BSLib/BSDebug.h"
#include "BSNet/Msg.h"
#include "ServerCommon/InstanceRecords.h"
#include "ServerCommon/RefDataObj.h"
#include "SR_GameServer/Bless_AvatarItemWithNPC.h"
#include "SR_GameServer/PCClientConfig.h"
#include "SR_GameServer/Enchant_EnchantAvatarItem.h"
#include "SR_GameServer/Enchant_Reinforce.h"
#include "SR_GameServer/Enchant_SocketMaker.h"
#include "SR_GameServer/GameWorldExtern.h"
#include "SR_GameServer/GItem.h"
#include "SR_GameServer/GObjPC.h"
#include "SR_GameServer/InstanceItem.h"

#include <stdlib.h>
#include "ServerFramework/ServerDataExtern.h"
#include "ServerCommon/ReferenceData.h"
#include "SR_GameServer/AsyncQuery.h"
#include "SR_GameServer/GameExtern.h"
#include "SR_GameServer/GameServerExtern.h"
#include "SR_GameServer/GItemEquip.h"
#include "SR_GameServer/Transaction.h"

namespace
{

// The answers.
const WORD MSG_REINFORCE_ACK        = 0xB150;

const WORD MSG_STONE_ENCHANT_ACK    = 0xB151;

const WORD MSG_SOCKET_ACK           = 0xB16A;

const WORD MSG_AVATAR_ENCHANT       = 0x34A8;

const WORD MSG_BLESS_AVATAR         = 0x34AA;

// The results of the requests (ENCHANT_ERR_NOT_EQUIP 0x5408: Enchant_EnchantAvatarItem.h).
enum
{
    ENCHANT_ERR_DEVIL_SPIRIT        = 0x540F,
    ENCHANT_ERR_NO_COUNT            = 0x5413,   // a request with no item
    ENCHANT_ERR_INVALID_SLOT        = 0x5414,
    ENCHANT_ERR_DB_JOB              = 0x5428,   // result flag 0x40
};

// The character state the requests set and clear (slot 171).
const DWORD CHAR_STATE_MAKESTUFF = 15;

inline BOOL IsInventorySlot(BYTE bySlot)
{
    return (BYTE)(bySlot - 13) <= 0x62;
}

inline void SkipMsg(CMsg* pMsg)
{
    pMsg->m_wReadPos = pMsg->m_wWritePos;
}

// The stream 0xCD3A80 (g_PCDataStream) attached to a packet (sub_42C8F0).
inline CMsgStream& PCDataStream_Attach(CMsg* pMsg)
{
    CMsgStream& stream = g_PCDataStream;
    new (&stream) CMsgStream(pMsg);
    return stream;
}

// The answer of a failed make-stuff request by its kind (3, 6, 8: 0xB150; 4, 5: 0xB151; 7:
// 0x34A8); nothing for another kind.
void SendMakeStuffError(CGObjPC* pPC, BYTE byKind, WORD wResult)
{
    switch (byKind)
    {
    case 3:
    case 6:
    case 8:
        pPC->SendError(MSG_REINFORCE_ACK, wResult);
        break;
    case 4:
    case 5:
        pPC->SendError(MSG_STONE_ENCHANT_ACK, wResult);
        break;
    case 7:
        pPC->SendError(MSG_AVATAR_ENCHANT, wResult);
        break;
    }
}

// The enchant object of a make-stuff kind (sub_506740 / sub_507CF0); NULL for kind 6 and any
// other.
CEnchant* CreateEnchant(CGObjPC* pPC, BYTE byKind)
{
    switch (byKind)
    {
    case MAKESTUFF_KIND_REINFORCE:
        return new CEnchant_Reinforce(pPC);
    case MAKESTUFF_KIND_MAGIC_STONE:
        return new CEnchant_EnchantMagicStone(pPC);
    case MAKESTUFF_KIND_ATTR_STONE:
        return new CEnchant_EnchantAttrStone(pPC);
    case MAKESTUFF_KIND_AVATAR:
        return new CEnchant_EnchantAvatarItem(pPC);
    case MAKESTUFF_KIND_UPPER_REINFORCE:
        return new CEnchant_UpperReinforce(pPC);
    }
    return NULL;
}

// CEnchant has no virtual destructor: the binary frees every enchant object with a plain
// operator delete and leaks the text of an avatar enchantment. The avatar enchantment, the only
// one with a member to destroy, is deleted through its own type.
inline void FreeEnchant(CEnchant* pEnchant)
{
    CEnchant_EnchantAvatarItem* pAvatar = dynamic_cast<CEnchant_EnchantAvatarItem*>(pEnchant);
    if (pAvatar)
    {
        delete pAvatar;
        return;
    }
    operator delete(pEnchant);
}

// sub_506E20 / sub_506EE0 / sub_507910: a running request is cancelled (answer 1, 1).
void CancelMakeStuff(CGObjPC* pPC, WORD wOpcode)
{
    PC_MAKESTUFF_STATE& state = pPC->m_MakeStuff;
    if (state.dw02 && state.dw06 != 3)
    {
        state.Reset();
        pPC->SetCharacterState(CHAR_STATE_MAKESTUFF, 0);
        CMsg* pMsg = pPC->AllocMsgForPeer(wOpcode);
        BYTE byResult = 1;
        BYTE byOne = 1;
        pMsg->WriteBytes(&byResult, 1);
        pMsg->WriteBytes(&byOne, 1);
        pPC->SendMsgToPeer(pMsg);
    }
}

}  // namespace

void CGObjPC::ExecuteSocketInsert()
{
    PC_MAKESTUFF_STATE& state = m_MakeStuff;
    WORD wResult = 2;
    CEnchant* pEnchant = NULL;
    if (state.by01 != MAKESTUFF_KIND_SOCKET_INSERT)
    {
        BSAssertFail();
    }
    else
    {
        pEnchant = new CEnchant_SocketStoneInserter(this, state.by00);
        if (pEnchant)
        {
            DWORD dwFlags = 0;
            wResult = pEnchant->Execute(&dwFlags);
            if (wResult == 1)
            {
                CMsg* pMsg = NULL;
                if (state.by01 == MAKESTUFF_KIND_SOCKET_INSERT)
                {
                    pMsg = AllocMsgForPeer(MSG_SOCKET_ACK);
                    BYTE byOne = 1;
                    BYTE byTwo = 2;
                    pMsg->WriteBytes(&byOne, 1);
                    pMsg->WriteBytes(&byTwo, 1);
                }
                CMsgStream& stream = PCDataStream_Attach(pMsg);
                PC_MAKESTUFF_ENTRY* pEntries = pEnchant->GetEntries();
                stream.Write<BYTE>((BYTE)pEntries->dwSlot);
                ((CGItem*)pEntries->pItem)->WriteToStream(&stream, 1);
                stream.Detach(pMsg);
                pEnchant->ConsumeItems(FALSE);
                BOOL bLast = ++state.dw0E == state.dw0A;
                state.dw06 = 0;
                if (bLast)
                {
                    state.Reset();
                    SetCharacterState(CHAR_STATE_MAKESTUFF, 0);
                }
                FreeEnchant(pEnchant);
                SendMsgToPeer(pMsg);
                return;
            }
        }
    }
    SetCharacterState(CHAR_STATE_MAKESTUFF, 0);
    if (pEnchant)
        FreeEnchant(pEnchant);
    CMsg* pMsg = AllocMsgForPeer(MSG_SOCKET_ACK);
    if (state.by01 == MAKESTUFF_KIND_SOCKET_INSERT)
    {
        BYTE byResult = 2;
        BYTE byOp = 2;
        pMsg->WriteBytes(&byResult, 1);
        pMsg->WriteBytes(&byOp, 1);
        pMsg->WriteBytes(&wResult, 2);
    }
    else
    {
        BSAssertFail();
    }
    SendMsgToPeer(pMsg);
    state.Reset();
}

// ---------------------------------------------------------------------------------------------
// The requests

void CGObjPC::OnReinforceReq(CMsg* pMsg)
{
    if (pMsg->ReadForwardOnly<BYTE>() == 2)
    {
        BYTE byKind = pMsg->ReadForwardOnly<BYTE>();
        PrepareMakeStuff(byKind, pMsg);
        return;
    }
    CancelMakeStuff(this, MSG_REINFORCE_ACK);
}

void CGObjPC::OnStoneEnchantReq(CMsg* pMsg)
{
    if (pMsg->ReadForwardOnly<BYTE>() == 2)
    {
        BYTE byKind = pMsg->ReadForwardOnly<BYTE>();
        PrepareMakeStuff(byKind, pMsg);
        return;
    }
    CancelMakeStuff(this, MSG_STONE_ENCHANT_ACK);
}

void CGObjPC::OnAvatarEnchantReq(CMsg* pMsg)
{
    if (pMsg->ReadForwardOnly<BYTE>() == 2)
    {
        PrepareMakeStuff(MAKESTUFF_KIND_AVATAR, pMsg);
        return;
    }
    CancelMakeStuff(this, MSG_AVATAR_ENCHANT);
}

void CGObjPC::OnSocketReq(CMsg* pMsg)
{
    BYTE byOp = pMsg->ReadForwardOnly<BYTE>();
    BYTE byKind = pMsg->ReadForwardOnly<BYTE>();
    switch (byOp)
    {
    case 1:
    {
        PC_MAKESTUFF_STATE& state = m_MakeStuff;
        if (state.dw02 && state.dw06 != 3)
        {
            state.Reset();
            SetCharacterState(CHAR_STATE_MAKESTUFF, 0);
            CMsg* pAns = AllocMsgForPeer(MSG_SOCKET_ACK);
            BYTE byResult = 1;
            pAns->WriteBytes(&byResult, 1);
            pAns->WriteBytes(&byOp, 1);
            pAns->WriteBytes(&byKind, 1);
            SendMsgToPeer(pAns);
        }
        break;
    }
    case 2:
        PrepareSocketInsert(byKind, pMsg);
        break;
    case 3:
    case 4:
        SocketMakeOrErase(byKind, pMsg);
        break;
    default:
        BSAssertFail();
        break;
    }
}

void CGObjPC::SocketMakeOrErase(BYTE byKind, CMsg* pMsg)
{
    WORD wResult = 2;
    CEnchant* pEnchant = NULL;
    BYTE bySlot = pMsg->ReadForwardOnly<BYTE>();
    BYTE bySocket = pMsg->ReadForwardOnly<BYTE>();
    if (byKind == MAKESTUFF_KIND_SOCKET_MAKE)
    {
        pEnchant = new CEnchant_SocketMaker(this, bySocket);
    }
    else if (byKind == MAKESTUFF_KIND_SOCKET_ERASE)
    {
        pEnchant = new CEnchant_SocketStoneEraser(this, bySocket);
    }
    else
    {
        BSAssertFail();
        SkipMsg(pMsg);
    }
    if (pEnchant)
    {
        CGItem* pItem;
        if (!IsInventorySlot(bySlot))
            wResult = SOCKET_ERR_INVALID_SLOT;
        else if ((pItem = GetInventoryItem(bySlot)) == NULL)
            wResult = 3;
        else if ((wResult = CMakeStuff::CheckTarget(pItem)) == 1 &&
                 (wResult = pEnchant->InsertItem(bySlot, pItem)) == 1)
        {
            if (byKind == MAKESTUFF_KIND_SOCKET_MAKE)
            {
                wResult = static_cast<CEnchant_SocketMaker*>(pEnchant)->FindStone();
            }
            else if (byKind == MAKESTUFF_KIND_SOCKET_ERASE)
            {
                wResult = static_cast<CEnchant_SocketStoneEraser*>(pEnchant)->FindStone();
            }
            else
            {
                BSAssertFail();
                wResult = 2;
            }
            if (wResult == 1)
            {
                DWORD dwFlags = 0;
                wResult = pEnchant->Execute(&dwFlags);
                if (wResult == 1)
                {
                    CMsg* pAns = AllocMsgForPeer(MSG_SOCKET_ACK);
                    BYTE byResult = 1;
                    BYTE byOp;
                    if (byKind == MAKESTUFF_KIND_SOCKET_MAKE)
                    {
                        byOp = 3;
                        pAns->WriteBytes(&byResult, 1);
                        pAns->WriteBytes(&byOp, 1);
                    }
                    else if (byKind == MAKESTUFF_KIND_SOCKET_ERASE)
                    {
                        byOp = 4;
                        pAns->WriteBytes(&byResult, 1);
                        pAns->WriteBytes(&byOp, 1);
                    }
                    CMsgStream& stream = PCDataStream_Attach(pAns);
                    stream.Write<BYTE>((BYTE)pEnchant->m_aEntry[0].dwSlot);
                    ((CGItem*)pEnchant->m_aEntry[0].pItem)->WriteToStream(&stream, 1);
                    stream.Detach(pAns);
                    pEnchant->ConsumeItems(FALSE);
                    FreeEnchant(pEnchant);
                    SendMsgToPeer(pAns);
                    return;
                }
            }
        }
    }
    else if (byKind == MAKESTUFF_KIND_SOCKET_MAKE || byKind == MAKESTUFF_KIND_SOCKET_ERASE)
    {
        SkipMsg(pMsg);
    }
    SkipMsg(pMsg);
    if (pEnchant)
        FreeEnchant(pEnchant);
    CMsg* pAns = AllocMsgForPeer(MSG_SOCKET_ACK);
    BYTE byOp;
    if (byKind == MAKESTUFF_KIND_SOCKET_MAKE)
    {
        byOp = 3;
    }
    else if (byKind == MAKESTUFF_KIND_SOCKET_ERASE)
    {
        byOp = 4;
    }
    else
    {
        BSAssertFail();
        SendMsgToPeer(pAns);
        return;
    }
    BYTE byResult = 2;
    pAns->WriteBytes(&byResult, 1);
    pAns->WriteBytes(&byOp, 1);
    pAns->WriteBytes(&wResult, 2);
    SendMsgToPeer(pAns);
}

void CGObjPC::PrepareSocketInsert(BYTE byKind, CMsg* pMsg)
{
    PC_MAKESTUFF_STATE& state = m_MakeStuff;
    WORD wResult = 2;
    CEnchant* pEnchant = NULL;
    BYTE byTarget = pMsg->ReadForwardOnly<BYTE>();
    BYTE byStone = pMsg->ReadForwardOnly<BYTE>();
    BYTE bySocket = pMsg->ReadForwardOnly<BYTE>();
    if (byKind == MAKESTUFF_KIND_SOCKET_INSERT)
    {
        pEnchant = new CEnchant_SocketStoneInserter(this, bySocket);
        if (pEnchant)
        {
            SetCharacterState(CHAR_STATE_MAKESTUFF, 2);
            if (!IsInventorySlot(byTarget) || !IsInventorySlot(byStone))
            {
                wResult = SOCKET_ERR_INVALID_SLOT;
            }
            else
            {
                CGItem* pItem = GetInventoryItem(byTarget);
                if (!pItem)
                {
                    wResult = 3;
                }
                else if ((wResult = pEnchant->InsertItem(byTarget, pItem)) == 1)
                {
                    CGItem* pStone = GetInventoryItem(byStone);
                    if (!pStone)
                    {
                        wResult = 3;
                    }
                    else if ((wResult = pEnchant->InsertItem(byStone, pStone)) == 1)
                    {
                        state.by00 = bySocket;
                        state.by01 = MAKESTUFF_KIND_SOCKET_INSERT;
                        state.dw02 = 1;
                        state.dw06 = 0;
                        state.dw0E = 0;
                        state.dw0A = 1;
                        FreeEnchant(pEnchant);
                        return;
                    }
                }
            }
        }
        else
        {
            SkipMsg(pMsg);
        }
    }
    else
    {
        BSAssertFail();
        SkipMsg(pMsg);
    }
    SkipMsg(pMsg);
    SetCharacterState(CHAR_STATE_MAKESTUFF, 0);
    if (pEnchant)
        FreeEnchant(pEnchant);
    CMsg* pAns = AllocMsgForPeer(MSG_SOCKET_ACK);
    if (byKind == MAKESTUFF_KIND_SOCKET_INSERT)
    {
        BYTE byResult = 2;
        BYTE byOp = 2;
        pAns->WriteBytes(&byResult, 1);
        pAns->WriteBytes(&byOp, 1);
        pAns->WriteBytes(&wResult, 2);
    }
    else
    {
        BSAssertFail();
    }
    SendMsgToPeer(pAns);
    state.Reset();
}

CBless_AvatarItemWithNPC::~CBless_AvatarItemWithNPC()
{
}

void CGObjPC::PrepareMakeStuff(BYTE byKind, CMsg* pMsg)
{
    BYTE byCount = pMsg->ReadForwardOnly<BYTE>();
    CEnchant* pEnchant = CreateEnchant(this, byKind);
    if (!pEnchant)
    {
        SkipMsg(pMsg);
        return;
    }
    SetCharacterState(CHAR_STATE_MAKESTUFF, 2);
    WORD wResult;
    if (!byCount)
    {
        wResult = ENCHANT_ERR_NO_COUNT;
    }
    else
    {
        int nDone = 0;
        for (;;)
        {
            BYTE bySlot = pMsg->ReadForwardOnly<BYTE>();
            if (bySlot < 13 || bySlot >= 0x70)
            {
                wResult = ENCHANT_ERR_INVALID_SLOT;
                break;
            }
            CGItem* pItem = GetInventoryItem(bySlot);
            if (!pItem)
            {
                wResult = 3;
                break;
            }
            if (!nDone)
            {
                wResult = CMakeStuff::CheckTarget(pItem);
                if (wResult != 1)
                    break;
            }
            wResult = pEnchant->InsertItem(bySlot, pItem);
            if (wResult != 1)
                break;
            if (++nDone >= byCount)
            {
                PC_MAKESTUFF_STATE& state = m_MakeStuff;
                state.dw02 = 1;
                state.dw0A = 1;
                state.by01 = byKind;
                state.dw06 = 0;
                state.dw0E = 0;
                FreeEnchant(pEnchant);
                return;
            }
        }
    }
    SkipMsg(pMsg);
    SetCharacterState(CHAR_STATE_MAKESTUFF, 0);
    FreeEnchant(pEnchant);
    SendMakeStuffError(this, byKind, wResult);
    m_MakeStuff.Reset();
}

WORD CMakeStuff::CheckTarget(CGItem* pItem)
{
    if (!pItem->IsEquip() || pItem->IsJobEquip() == 1)
        return ENCHANT_ERR_NOT_EQUIP;
    if (pItem->IsDevilSpirit() != 1)
        return 1;
    const RefObjItem* pRef = static_cast<const RefObjItem*>(pItem->GetRecord()->m_pRefObj);
    if (pRef && pRef->Params[1].Param == 1)
        return 1;
    return ENCHANT_ERR_DEVIL_SPIRIT;
}

void CGObjPC::OnBlessAvatarItemReq(CMsg* pMsg)
{
    std::string strText;
    BYTE bySlot;
    pMsg->Read(bySlot);
    *pMsg >> strText;
    WORD wResult;
    if (!IsInventorySlot(bySlot))
    {
        wResult = 9;
    }
    else
    {
        CGItem* pItem = GetInventoryItem(bySlot);
        if (!pItem)
        {
            wResult = 3;
        }
        else if (!pItem->IsAvatarItem())
        {
            wResult = 8;
        }
        else
        {
            CBless_AvatarItemWithNPC* pBless = new CBless_AvatarItemWithNPC(this);
            if (!pBless)
            {
                SkipMsg(pMsg);
                return;
            }
            wResult = pBless->Init(bySlot, pItem, strText);
            if (wResult == 1)
            {
                DWORD dwFlags = 0;
                wResult = pBless->Execute(&dwFlags);
                if (wResult == 1)
                {
                    BYTE bySuccess = (BYTE)(dwFlags & 1);
                    CMsg* pAns = AllocMsgForPeer(MSG_BLESS_AVATAR);
                    BYTE byOne = 1;
                    pAns->WriteBytes(&byOne, 1);
                    pAns->WriteBytes(&bySuccess, 1);
                    CMsgStream& stream = PCDataStream_Attach(pAns);
                    stream.Write<BYTE>(bySlot);
                    if (bySuccess == 1)
                        pItem->WriteToStream(&stream, 1);
                    stream.Detach(pAns);
                    delete pBless;
                    SendMsgToPeer(pAns);
                    return;
                }
            }
            delete pBless;
        }
    }
    SendError(MSG_BLESS_AVATAR, wResult);
}
