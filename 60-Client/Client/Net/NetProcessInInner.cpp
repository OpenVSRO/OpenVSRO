// NetProcessInInner.cpp (D:\vss-od\Silkroad\Client\client\NetProcessInInner.cpp): the CNetProcessIn handlers of
// the chat, the stalls and the character's own state.
#include "CNetProcessIn.h"
#include "Client/Skill/CIFSkillWithdrawal.h"
#include "Client/Chat/CIFChatViewer.h"
#include "MsgStreamBuffer.h"
#include "Client/Skill/SkillManager.h"                // AttachHandleToActorActions (0xA56230)
#include "Client/Object/CIGIDObject.h"
#include "Client/Object/Character/CICharactor.h"
#include "Client/Object/Character/CICUser.h"
#include "Client/Object/Character/CICPlayer.h"                  // g_pLocalPlayer, g_dwLocalPlayerGID
#include "Client/Util/StringConvert.h"              // MultiToWide / MultiToLWString
#include "Client/Interface/CGInterface.h"                // g_pCGInterface
#include "Client/Stall/CIFStall.h"
#include "Client/CTextStringManager.h"         // g_TextStringManager
#include "BSLib/BSDebug.h"              // BSDebugOutput
#include "Client/Stall/CIFStallSlot.h"
#include "Client/Item/CIFInventory.h"
#include "Client/Interface/CIFMainPopup.h"
#include "Client/Item/CSOItem.h"
#include "Client/Object/TypeID.h"
#include "Client/Data/CItemData.h"             // SItemRecord
#include "Client/CGlobalDataManager.h"         // g_GlobalDataManager
#include "Client/Event/CNIFEventWord.h"
#include "Client/Interface/CNInterfaceResource.h"        // g_NInterfaceResource
#include "Client/Interface/CInterfaceNetSender.h"    // g_InterfaceNetSender
#include "Client/ItemMall/CIFStoreForPackage.h"         // the trade goods store (0x300C kind 0x0C0A)
#include "Client/Community/CNIFConfirmReputation.h"      // the shrine reputation window (0x300C)
#include "Client/Data/CCharacterData.h"       // SCharacterRecord::strNameStrID
#include "Client/QuickSlot/CNIFUnderMenuBar.h"           // the shortcut slots (0xB04C)
#include "Client/Interface/Controls/CIFSlotWithHelp.h"            // the hovered item slot
#include "Client/Interface/CGWnd.h"                      // CGWnd::s_pHoverWindow / CreateWnd
#include "Client/Sound/CGEffSoundBody.h"             // g_pSoundBody
#include "Client/Interface/Controls/CIFMessageBox.h"
#include "Client/Interface/CMessageBoxManager.h"
#include "Client/CGFXMainFrame.h"              // g_pMainFrame
#include "Client/CGame.h"                      // GetCurrentDisplayConfig, g_dwAutoMobItemRefObjId
#include "Client/Option/SDisplayConfig.h"
#include "Client/Process/CPSMission.h"                 // g_pGameProcess
#include "gfxmainframe/Time/FrameTime.h" // g_dwFrameTime
#include "Client/Data/CCharacterDependentData.h"    // g_charDependentData
#include "Client/Collection/SCollectionBookItem.h"
#include "Client/Collection/CNIFCollectionWnd.h"
#include "Client/Skill/ReuseDelay.h"                 // REUSE_DELAY_KIND_ITEM
#include "Client/Data/CSkillData.h"            // CSkillData::GetRecord
#include "Client/Data/SObjectDefinition.h"     // byCountry
#include <stdio.h>                      // swprintf_s
#include "Client/Item/SItemOperation.h"             // the item move answer (0xB034)
#include "Client/Item/CDropItemManager.h"           // g_DropItemManager
#include "Client/ItemMall/CIFNewItemMall.h"
#include "Client/Job/CIFSpecialtyDeal.h"
#include "Client/Item/CSOPackageItem.h"
#include "Client/ItemMall/CMallItemData.h"
#include "Client/Data/CRefPackageItemData.h"
#include "Client/Data/CRefScrapOfPackageItemData.h"
#include "Client/Data/CRefShopdata.h"
#include "Client/Item/CIFStorageRoom.h"             // the storage / guild storage windows (ApplyItemMove)
#include "Client/Item/CIFEquipment.h"
#include "Client/COS/CIFCOS.h"
#include "Client/COS/CIFCOSInventory.h"
#include "Client/Exchange/CIFExchange.h"
#include "Client/NPC/CIF_NPCWindow.h"              // FindStorageWindow (area 82)
#include "Client/COS/CCOSDataMgr.h"                // FindCos, SCOSInfo
#include "Client/ItemMall/CIFNewItemMallShopSlot.h"     // RefreshBasket
#include "Client/Object/CCObjCharacter.h"             // the set-item slots of the local player's model
#include <intrin.h>                     // __debugbreak

// --- unported callees ---
#include "Client/Util/TextUtil.h"   // FormatInt / FormatInt64Grouped / WStringLessNoCase
#include "Client/Skill/CIFDelayGaugeBoard.h"   // the delay gauges (panel 40)
#include "Client/Chat/CIFWholeChat.h"
#include "Client/Character/CIFPlayerMiniInfo.h"     // MarkPortraitDirty

namespace
{
    const DWORD kSystemMessageColor = 0xFFDBC99B;
    const UINT  CONTROL_STALL       = 33;       // CGInterface panel: CIFStall
    const char  kInnerSourceFile[]  = "D:\\vss-od\\Silkroad\\Client\\client\\NetProcessInInner.cpp";
    const int   ASSERT_LINE_STALL_OPENED  = 4961;   // GetGidObjectChecked lines
    const int   ASSERT_LINE_STALL_RENAMED = 4981;
    const int   ASSERT_LINE_STALL_CLOSED  = 5039;
    const BYTE  STANCE_NONE         = 0;        // CICharactor::m_byStance
    const BYTE  STANCE_STALL        = 4;
    const DWORD STALL_TITLE_COLOR   = 0xFFFEB5FF;
    // OnItemMoveResult (0xB034): the operations (SItemOperation::byOperation) it treats apart.
    const BYTE  ITEM_OP_BUY             = 0x08;     // from the NPC shop
    const BYTE  ITEM_OP_SELL            = 0x09;     // to the NPC shop (the buy-back list)
    const BYTE  ITEM_OP_0E              = 0x0E;
    const BYTE  ITEM_OP_COS_PICK_UP     = 0x11;
    const BYTE  ITEM_OP_COS_BUY         = 0x13;
    const BYTE  ITEM_OP_MALL_BUY        = 0x18;
    const BYTE  ITEM_OP_PET_PICK_UP     = 0x1C;
    const BYTE  ITEM_OP_BUY_BACK        = 0x22;
    const BYTE  ITEM_OP_AMOUNT_MERGE    = 0x27;
    const BYTE  ITEM_OP_AMOUNT_SPLIT    = 0x28;
    const BYTE  ITEM_OP_AMOUNT_SET      = 0x29;
    const BYTE  ITEM_OP_AMOUNT_UPDATE   = 0x2A;
    const BYTE  ITEM_OP_BUY_EXTRA       = 0x2B;
    const BYTE  EQUIPMENT_SLOT_COUNT    = 13;       // the inventory window's slots follow the equipment
    const int   STORE_TAB_SLOTS         = 30;       // a shop page holds 30 slots
    const UINT  CONTROL_SPECIALTY_STORE = 15;       // CGInterface panel: CIFStoreForPackage (0x7994B0)
    const UINT  CONTROL_SPECIALTY_DEAL  = 67;       // CGInterface panel: CIFSpecialtyDeal (0x7998B0)
    const int   ASSERT_LINE_MALL_ITEM   = 2445;     // OnItemMoveResult: the mall item
    // "\xc0\xcc\xbb\xf3..." (EUC-KR): "an item from a strange shop. (Shop == NULL)" (0xDDAC4C).
    const char  kShopIsNull[] = "\xc0\xcc\xbb\xf3\xc7\xd1 \xbc\xa5\xbf\xa1\xbc\xad \xb3\xd1\xbe\xee\xbf\xc2 "
                                "\xb9\xb0\xb0\xc7\xc0\xcc\xb4\xd9.(Shop == NULL)";
    // EUC-KR "item purchase success" / "item purchase failure" (0xDDB0C8 / 0xDDB0B4).
    const char  kItemBuySucceeded[] = "\xbe\xc6\xc0\xcc\xc5\xdb \xb1\xb8\xc0\xd4 \xbc\xba\xb0\xf8";
    const char  kItemBuyFailed[]    = "\xbe\xc6\xc0\xcc\xc5\xdb \xb1\xb8\xc0\xd4 \xbd\xc7\xc6\xd0";

    // 0x7994B0: the specialty store (shop) window.
    CIFStoreForPackage* SpecialtyStore()
    {
        return static_cast<CIFStoreForPackage*>(g_pCGInterface->m_windows.FindValueByKey(CONTROL_SPECIALTY_STORE, true));
    }

    // 0xDD957C / 0xDD9594 / 0xDD9600 (EUC-KR): "Opened the stall[%d]", "Closed the stall[%d]",
    // "Left the stall.[%d]".
    const char kStallOpened[] = "\xB3\xEB\xC1\xA1\xC0\xBB \xBF\xAD\xBE\xFA\xBD\xC0\xB4\xCF\xB4\xD9[%d]";
    const char kStallClosed[] = "\xB3\xEB\xC1\xA1\xC0\xBB \xB4\xDD\xBE\xD2\xBD\xC0\xB4\xCF\xB4\xD9[%d]";
    const char kStallLeft[]   = "\xB3\xEB\xC1\xA1\xBF\xA1\xBC\xAD \xB6\xB0\xB3\xB5\xBD\xC0\xB4\xCF\xB4\xD9.[%d]";

    // The stall window (NULL when not created).
    CIFStall* StallWnd()
    {
        return static_cast<CIFStall*>(g_pCGInterface->m_windows.FindValueByKey(CONTROL_STALL, true));
    }

    // 0xDD961C (EUC-KR): "Bought the item.[%d,%d]" (logged with one argument).
    const char kStallBought[] =
        "\xB9\xB0\xB0\xC7\xC0\xBB \xB1\xB8\xB8\xC5\xC7\xDF\xBD\xC0\xB4\xCF\xB4\xD9.[%d,%d]";
}

// 0x872010 [0x302D]
void CNetProcessIn::OnChatCooldown(CMsgStreamBuffer* pMsg)
{
    BYTE bySeconds = 0;
    *pMsg >> bySeconds;
    static_cast<CIFChatViewer*>(g_pCGInterface->GetChatViewer())->StartChatCooldown(bySeconds);
}

// 0x872040 [0xB0B1]
void CNetProcessIn::OnStallOpenResult(CMsgStreamBuffer* pMsg)
{
    BYTE byResult = 0;
    *pMsg >> byResult;
    BSDebugOutput(kStallOpened, byResult);
    if ( byResult == 1 )
    {
        CIFStall* pStall = StallWnd();
        if ( pStall )
        {
            pStall->AddChatUser(g_dwLocalPlayerGID);
            pStall->SetTrading(0);
            pStall->SetVisible(1);
            g_pCGInterface->OnWndToggled(pStall);
        }
    }
    else if ( byResult == 2 )
    {
        WORD wError = 0;
        *pMsg >> wError;
        g_pCGInterface->ShowSystemMessage(10, wError, kSystemMessageColor, 0, 1);
    }
}

// 0x8720F0 [0xB0B2]
void CNetProcessIn::OnStallCloseResult(CMsgStreamBuffer* pMsg)
{
    BYTE byResult = 0;
    *pMsg >> byResult;
    BSDebugOutput(kStallClosed, byResult);
    if ( byResult == 1 )
    {
        CIFStall* pStall = StallWnd();
        if ( pStall )
        {
            pStall->CIFWnd::CloseWindow();
            pStall->SetTrading(0);
        }
        g_pLocalPlayer->SetStance(STANCE_NONE);
    }
    else if ( byResult == 2 )
    {
        WORD wError = 0;
        *pMsg >> wError;
        g_pCGInterface->ShowSystemMessage(10, wError, kSystemMessageColor, 0, 1);
    }
    g_pCGInterface->ToggleStallWnd(0);
}

// 0x8721B0 [0x30B9]
void CNetProcessIn::OnStallClosed(CMsgStreamBuffer* pMsg)
{
    DWORD dwOwnerGid = 0;
    WORD  wUnused = 0;
    *pMsg >> dwOwnerGid >> wUnused;
    CICUser* pOwner = static_cast<CICUser*>(
        CIGIDObject::GetGidObjectChecked(dwOwnerGid, kInnerSourceFile, ASSERT_LINE_STALL_CLOSED));
    pOwner->SetStance(STANCE_NONE);
    // The stall shown is the closed one: it closes too.
    CIFStall* pStall = StallWnd();
    if ( pStall && pStall->m_dwOwnerGID == dwOwnerGid )
    {
        pStall->SetTrading(0);
        g_pCGInterface->ToggleStallWnd(0);
    }
    pOwner->SetStallOpen(0);
}

// 0x872450 [0xB0B5]
void CNetProcessIn::OnStallLeaveResult(CMsgStreamBuffer* pMsg)
{
    BYTE byResult = 0;
    *pMsg >> byResult;
    BSDebugOutput(kStallLeft, byResult);
    if ( byResult == 1 )
    {
        CIFStall* pStall = StallWnd();
        if ( pStall )
        {
            pStall->SetVisible(0);
            pStall->SetTrading(0);
        }
    }
    else if ( byResult == 2 )
    {
        WORD wError = 0;
        *pMsg >> wError;
        g_pCGInterface->ShowSystemMessage(10, wError, kSystemMessageColor, 0, 1);
    }
    g_pCGInterface->ToggleStallWnd(0);
}

// 0x872500 [0xB0B4]
void CNetProcessIn::OnStallBuyResult(CMsgStreamBuffer* pMsg)
{
    BYTE byResult = 0;
    *pMsg >> byResult;
    if ( byResult == 1 )
    {
        CIFStall* pStall = static_cast<CIFStall*>(g_pCGInterface->m_windows.FindValueByKey(CONTROL_STALL, true));
        BYTE byRow = 0;
        *pMsg >> byRow;
        BSDebugOutput(kStallBought, 1);
        if ( pStall )
            pStall->ShowRowItem(byRow);
    }
    else if ( byResult == 2 )
    {
        WORD wError = 0;
        *pMsg >> wError;
        g_pCGInterface->ShowSystemMessage(10, wError, kSystemMessageColor, 0, 1);
    }
}

// 0x8726E0 [0x30CF]
void CNetProcessIn::OnSkipDwordByte(CMsgStreamBuffer* pMsg)
{
    DWORD dwUnused = 0;
    BYTE  byUnused = 0;
    *pMsg >> dwUnused;
    *pMsg >> byUnused;
}

// 0x872710 [0x3011]
void CNetProcessIn::OnInterfaceByte648(CMsgStreamBuffer* pMsg)
{
    BYTE byValue = 0;
    *pMsg >> byValue;
    g_pCGInterface->m_by648 = byValue;
}

// 0x872740 [0x3058]
void CNetProcessIn::OnHealthChange(CMsgStreamBuffer* pMsg)
{
    DWORD dwGID = 0;
    int   nDelta = 0;
    *pMsg >> dwGID;
    *pMsg >> nDelta;
    CICharactor* pCharactor = static_cast<CICharactor*>(CIGIDObject::GetGidObject(dwGID));
    if ( !pCharactor )
        return;
    const int nHealth = (int)pCharactor->GetClampedHealth();
    AttachHandleToActorActions(pCharactor, nDelta + nHealth, nDelta);
}

// 0x8727A0 [0xB05B]
void CNetProcessIn::OnTransitionCancelResult(CMsgStreamBuffer* pMsg)
{
    BYTE byResult = 0;
    *pMsg >> byResult;
    if ( byResult == 1 )
    {
        g_pCGInterface->ShowSystemMessageByType(0, g_TextStringManager.GetText(L"UIIT_MSG_TRANSITION_CANCEL_RESULT")->c_str());
    }
    else if ( byResult == 2 )
    {
        WORD wError = 0;
        *pMsg >> wError;                         // dropped
    }
}

// 0x873C10 [0x30B8]
void CNetProcessIn::OnStallOpened(CMsgStreamBuffer* pMsg)
{
    DWORD dwOwnerGid = 0;
    LString strNarrowTitle;
    DWORD dwStallItemId = 0;
    *pMsg >> dwOwnerGid >> strNarrowTitle >> dwStallItemId;
    LWString strTitle;
    MultiToWide(strNarrowTitle.c_str(), &strTitle);
    CICUser* pOwner = static_cast<CICUser*>(
        CIGIDObject::GetGidObjectChecked(dwOwnerGid, kInnerSourceFile, ASSERT_LINE_STALL_OPENED));
    pOwner->SetStallName(&strTitle);
    pOwner->SetStance(STANCE_STALL);
    pOwner->m_dwStallItemId = dwStallItemId;
    pOwner->SetStallOpen(1);
}

// 0x873D60 [0x30BB]
void CNetProcessIn::OnStallRenamed(CMsgStreamBuffer* pMsg)
{
    DWORD dwOwnerGid = 0;
    LString strNarrowTitle;
    *pMsg >> dwOwnerGid >> strNarrowTitle;
    LWString strTitle;
    strTitle.assign(MultiToLWString(strNarrowTitle), 0, LWString::npos);
    CICUser* pOwner = static_cast<CICUser*>(
        CIGIDObject::GetGidObjectChecked(dwOwnerGid, kInnerSourceFile, ASSERT_LINE_STALL_RENAMED));
    pOwner->SetStallName(&strTitle);
    pOwner->SetLabelText(&strTitle, STALL_TITLE_COLOR);
    // The stall shown is the renamed one: its title follows.
    CIFStall* pStall = StallWnd();
    if ( pStall && pStall->IsVisible() && pStall->m_dwOwnerGID == dwOwnerGid )
        pStall->SetTitle(strTitle, true);
}

// --- the stall contents (0x872290, 0x873FF0, 0x878230, 0x87A260) ---

namespace
{
    const int   ASSERT_LINE_STALL_ENTERED = 5372;
    const int   SYSMSG_STALL            = 10;       // CGInterface::ShowSystemMessage type of the stalls
    const BYTE  STALL_CHAT_REF          = 1;        // CGInterface::m_apWindowRef index of the stall chat
    const BYTE  STALL_ROW_END           = 0xFF;     // the item list terminator
    const BYTE  INVENTORY_SLOT_BASE     = 13;       // the packets count the 13 equipment slots first
    const DWORD NIF_EVENT_WORD          = 178;      // g_NInterfaceResource: CNIFEventWord
    const __int64 STALL_FEE_MIN         = 1;        // the network stall fee: 1 % of the price, 1 .. 100000
    const __int64 STALL_FEE_MAX         = 100000;
    const BYTE  STALL_UPDATE_PRICE      = 1;        // OnStallUpdateResult kinds
    const BYTE  STALL_UPDATE_ADD        = 2;
    const BYTE  STALL_UPDATE_REMOVE     = 3;
    const BYTE  STALL_UPDATE_SKIP       = 4;
    const BYTE  STALL_UPDATE_TRADING    = 5;
    const BYTE  STALL_UPDATE_MESSAGE    = 6;
    const WORD  STALL_ERROR_PRICE_OK    = 4;        // OnStallUpdateResult: codes shown without a message
    const WORD  STALL_ERROR_ADD_OK      = 2;
    const WORD  STALL_ERROR_REMOVE_OK   = 5;
    const WORD  STALL_NETWORK_REGISTERED = 1;       // the trading answer's network code
    const WORD  STALL_NETWORK_USE_CITY  = 0x3C4A;
    const BYTE  STALL_EVENT_VISITOR_LEFT    = 1;    // OnStallEvent kinds
    const BYTE  STALL_EVENT_VISITOR_ENTERED = 2;
    const BYTE  STALL_EVENT_SOLD        = 3;
    const BYTE  STALL_EVENT_SOLD_NETWORK = 4;

    // 0xDD9780 (EUC-KR): "Entered the stall (owner:%s)".
    const char kStallEntered[] = "\xB3\xEB\xC1\xA1\xBF\xA1 \xC2\xFC\xB0\xA1\xC7\xDF\xBD\xC0\xB4\xCF\xB4\xD9 (\xC1\xD6\xC0\xCE:%s)";
    // 0xDD95E4 (EUC-KR): "Refresh the items in the stall".
    const char kStallItemsRefresh[] = "\xB3\xEB\xC1\xA1\xBF\xA1\xC0\xD6\xB4\xC2 \xBE\xC6\xC0\xCC\xC5\xDB \xC1\xA4\xBA\xB8 \xB0\xBB\xBD\xC5";
    // 0xDDA62C (EUC-KR): "The stall item information was modified.[%d]".
    const char kStallUpdated[] =
        "\xB3\xEB\xC1\xA1\xC0\xC7 \xBE\xC6\xC0\xCC\xC5\xDB\xC1\xA4\xBA\xB8\xB0\xA1 \xBC\xF6\xC1\xA4\xB5\xC7\xBE\xFA\xBD\xC0\xB4\xCF\xB4\xD9.[%d]";
    // 0xDDA990 / 0xDDA968 (EUC-KR): "Another user left / entered the stall.[%d]".
    const char kStallVisitorLeft[] =
        "\xB4\xD9\xB8\xA5 \xC0\xAF\xC0\xFA\xB0\xA1 \xB3\xEB\xC1\xA1\xBF\xA1\xBC\xAD \xB3\xAA\xB0\xAC\xBD\xC0\xB4\xCF\xB4\xD9.[%d]";
    const char kStallVisitorEntered[] =
        "\xB4\xD9\xB8\xA5 \xC0\xAF\xC0\xFA\xB0\xA1 \xB3\xEB\xC1\xA1\xBF\xA1 \xB5\xE9\xBE\xEE\xBF\xD4\xBD\xC0\xB4\xCF\xB4\xD9.[%d]";
    // 0xDDA944 (EUC-KR): "The item was sold %s [I:%d][R:%d]".
    const char kStallItemSold[] = "\xBE\xC6\xC0\xCC\xC5\xDB \xC6\xC8\xB7\xC8\xBD\xC0\xB4\xCF\xB4\xD9 %s [I:%d][R:%d]";

    // The rest of the message is dropped (the stall window does not exist).
    void SkipRemaining(CMsgStreamBuffer* pMsg)
    {
        pMsg->m_nRead = pMsg->m_nWritten;
    }

    // A line in the chat of the stall window (inlined 0x778A10).
    void StallChat(const wchar_t* pszText)
    {
        g_pCGInterface->AppendWindowRefChat(STALL_CHAT_REF, pszText, kSystemMessageColor);
    }
}

// 0x872290 (stdcall): the stall's rows again from the message (row, item, inventory slot, count,
// price; 0xFF ends); the own stall disables the inventory slots of the offered items.
void CNetProcessIn::ReadStallItems(CMsgStreamBuffer* pMsg)
{
    BSDebugOutput(kStallItemsRefresh);
    CIFStall* pStall = StallWnd();
    if ( !pStall )
    {
        SkipRemaining(pMsg);
        return;
    }
    CIFInventory* pInventory = g_pCGInterface->GetMainPopup()->GetInventory();
    pStall->ClearItems();
    if ( pStall->IsOwnStall() )
        pInventory->SetAllSlotsEnabled(1);
    BYTE byRow = 0;
    *pMsg >> byRow;
    while ( byRow != STALL_ROW_END )
    {
        CSOItem item;
        item.Read(pMsg, 1);
        BYTE byInventorySlot = 0;
        WORD wQuantity = 0;
        __int64 n64Price = 0;
        *pMsg >> byInventorySlot >> wQuantity >> n64Price;
        byInventorySlot -= INVENTORY_SLOT_BASE;
        item.SetSlot(byInventorySlot);
        item.SetQuantity(wQuantity);
        pStall->SetRowItem(byRow, n64Price, &item);
        if ( pStall->IsOwnStall() )
            pInventory->SetSlotEnabled(byInventorySlot, 0);
        *pMsg >> byRow;
    }
}

// 0x873FF0 [0xB0B3]
void CNetProcessIn::OnStallEntered(CMsgStreamBuffer* pMsg)
{
    BYTE byResult = 0;
    *pMsg >> byResult;
    if ( byResult == 1 )
    {
        CIFStall* pStall = StallWnd();
        if ( !pStall )
        {
            g_pCGInterface->ToggleStallWnd(1);
            pStall = StallWnd();
        }
        if ( !pStall )
        {
            SkipRemaining(pMsg);
            g_InterfaceNetSender.SendStallLeave();
            return;
        }
        pStall->ResetStall();
        g_GlobalDataManager.RequestStallGuide();
        DWORD dwOwnerGid = 0;
        LString strMessageNarrow;
        BYTE byTrading = 0;
        BYTE byUnused = 0;
        *pMsg >> dwOwnerGid >> strMessageNarrow >> byTrading >> byUnused;
        LWString strMessage;
        MultiToWide(strMessageNarrow.c_str(), &strMessage);
        pStall->SetOwner(dwOwnerGid);
        if ( byTrading == 0 )
            pStall->SetTrading(0);
        else if ( byTrading == 1 )
            pStall->SetTrading(1);
        CICUser* pOwner = static_cast<CICUser*>(
            CIGIDObject::GetGidObjectChecked(dwOwnerGid, kInnerSourceFile, ASSERT_LINE_STALL_ENTERED));
        pStall->SetTitle(*pOwner->GetStallName(), true);
        pStall->SetMessage(strMessage, true);
        BSDebugOutput(kStallEntered, pOwner->GetNarrowName().c_str());

        BYTE byRow = 0;
        *pMsg >> byRow;
        while ( byRow != STALL_ROW_END )
        {
            CSOItem item;
            item.Read(pMsg, 1);
            BYTE byInventorySlot = 0;
            WORD wQuantity = 0;
            __int64 n64Price = 0;
            *pMsg >> byInventorySlot >> wQuantity >> n64Price;
            item.SetQuantity(wQuantity);
            pStall->SetRowItem(byRow, n64Price, &item);
            *pMsg >> byRow;
        }
        BYTE byVisitors = 0;
        *pMsg >> byVisitors;
        for ( BYTE i = 0; i < byVisitors; ++i )
        {
            DWORD dwVisitorGid = 0;
            *pMsg >> dwVisitorGid;
            pStall->AddChatUser(dwVisitorGid);
        }
        pStall->AddChatUser(g_dwLocalPlayerGID);
        pStall->SetVisible(1);
        g_pCGInterface->OnWndToggled(pStall);
    }
    else if ( byResult == 2 )
    {
        WORD wError = 0;
        *pMsg >> wError;
        g_pCGInterface->ShowSystemMessage(SYSMSG_STALL, wError, kSystemMessageColor, 0, 1);
    }
}

// --- 0x874EA0 [0x300C]: the game notices ---------------------------------------------------------

namespace
{
    // The sub kinds of 0x300C (the first WORD).
    enum
    {
        GAME_NOTIFY_UNIQUE_APPEAR       = 0x0C05,   // a unique monster appeared (its ref ID)
        GAME_NOTIFY_UNIQUE_KILLED       = 0x0C06,   // a unique monster was killed (ref ID, killer name)
        GAME_NOTIFY_BADGE_GAIN          = 0x0C07,   // the 2005 event badge (kind, name)
        GAME_NOTIFY_SPECIALTY_CLOSE     = 0x0C0A,   // the trade goods store closes (then the default)
        GAME_NOTIFY_TELEPORT_OPEN       = 0x0C10,   // the Qin-Shi tomb floor 4 teleport
        GAME_NOTIFY_TELEPORT_CLOSE      = 0x0C11,
        GAME_NOTIFY_ROC_APPEAR          = 0x0C12,   // the Roc quest
        GAME_NOTIFY_ROC_DISAPPEAR       = 0x0C13,
        GAME_NOTIFY_ROC_BERSERKER       = 0x0C14,   // a count (0 start, 0xFF again)
        GAME_NOTIFY_ROC_BYEBYE          = 0x0C15,   // a count
        GAME_NOTIFY_TEXT_KEY            = 0x0C16,   // a text key (narrow)
        GAME_NOTIFY_SHRINE_ENTRANCE     = 0x0C17,   // the Egypt shrine opens (shrine, count)
        GAME_NOTIFY_SHRINE_UNION        = 0x0C18,   // the union of a shrine (shrine, union, schedules)
        GAME_NOTIFY_SHRINE_UNION_KIND   = 0x0C19,   // only the union kind of a shrine
        GAME_NOTIFY_DUNGEON_DESTROY     = 0x0C1A,   // the Egypt dungeon closes (minutes)
        GAME_NOTIFY_TOMB_CONDITION      = 0x0C1B,   // the pharaoh tomb's entrance condition (game world)
        GAME_NOTIFY_SERVER_TEXT         = 0x0C1C,   // a text key for the notice (1) / system messages (2)
    };

    const int   SHRINE_FIRST                = 0;        // Egypt shrine indexes (CNIFConfirmReputation rows)
    const int   SHRINE_SECOND               = 1;
    const int   SHRINE_THIRD                = 2;
    const BYTE  SHRINE_UNION_NONE           = 0;        // SShrineReputationEntry::byUnionKind
    const BYTE  SHRINE_UNION_MERCHANT_HUNTER = 1;
    const BYTE  SHRINE_UNION_THIEF          = 2;
    const BYTE  SHRINE_UNION_ALL            = 3;
    const BYTE  ROC_BERSERKER_AGAIN         = 0xFF;
    const BYTE  SERVER_TEXT_NOTICE          = 1;
    const BYTE  SERVER_TEXT_SYSTEM          = 2;
    const int   SYSMSG_GAME_NOTIFY          = 17;       // ShowSystemMessage type of an unknown kind
    const DWORD NIF_REPUTATION              = 166;      // CNInterfaceResource: CNIFConfirmReputation
    const int   ASSERT_LINE_WRONG_SHRINE    = 517;
    const int   ASSERT_LINE_UNKNOWN_SHRINE  = 518;

    // The unique monsters of 0x0C05 / 0x0C06: the NameStrID of the ref record, the appear text, the
    // "killed by" text and the text without a known killer ("???").
    struct SUniqueNotice
    {
        const wchar_t*  pszNameStrId;
        const wchar_t*  pszAppear;
        const wchar_t*  pszKilledBy;
        const wchar_t*  pszKilled;
    };
    const SUniqueNotice kUniqueNotices[] =
    {
        { L"SN_MOB_CH_TIGERWOMAN", L"UIIT_MSG_APPEAR_TIGER_GIRL", L"UIIT_MSG_ANYONE_DEAD_TIGER_GIRL", L"UIIT_MSG_DEAD_TIGER_GIRL" },
        { L"SN_MOB_KK_ISYUTARU",   L"UIIT_MSG_APPEAR_IYUTARU",    L"UIIT_MSG_ANYONE_DEAD_IYUTARU",    L"UIIT_MSG_DEAD_IYUTARU" },
        { L"SN_MOB_OA_URUCHI",     L"UIIT_MSG_APPEAR_URRUCHI",    L"UIIT_MSG_ANYONE_DEAD_URRUCHI",    L"UIIT_MSG_DEAD_URRUCHI" },
        { L"SN_MOB_TK_BONELORD",   L"UIIT_MSG_APPEAR_BONELORD",   L"UIIT_MSG_ANYONE_DEAD_BONELORD",   L"UIIT_MSG_DEAD_BONELORD" },
    };
    // Tahomet (SN_MOB_RM_TAHOMET) has its own appear text, but its "killed" line without a killer is
    // the generic UIIT_MSG_DEAD_UNIC with its name; other uniques use UIIT_MSG_APPEAR_UNIC /
    // UIIT_MSG_ANYONE_DEAD_UNIC / UIIT_MSG_DEAD_UNIC with their name.
    const wchar_t kTahometNameStrId[] = L"SN_MOB_RM_TAHOMET";
    const wchar_t kUnknownKiller[]    = L"???";

    const wchar_t* NoticeText(const wchar_t* pszKey)
    {
        return g_TextStringManager.GetText(pszKey)->c_str();
    }

    // The line on the system messages (channel 0) and in the notice window.
    void ShowNoticeAndSystemMessage(const wchar_t* pszText)
    {
        g_pCGInterface->ShowSystemMessageByType(0, pszText);
        LWString strText(pszText);
        g_pCGInterface->ShowNotificationIfNonEmpty(&strText);
    }

    // The two-part zone name of a shrine ("<first>]/[<second>"); empty for an unknown shrine.
    LWString ShrineZoneName(BYTE byShrine)
    {
        if ( byShrine == SHRINE_FIRST )
            return LWString(NoticeText(L"SN_ZONE_21837_2")) + L"]/[" + *g_TextStringManager.GetText(L"SN_ZONE_21836_2");
        if ( byShrine == SHRINE_SECOND )
            return *g_TextStringManager.GetText(L"SN_ZONE_21836_4");
        if ( byShrine == SHRINE_THIRD )
            return LWString(NoticeText(L"SN_ZONE_21835_3")) + L"]/[" + *g_TextStringManager.GetText(L"SN_ZONE_21835_5");
        return LWString();
    }

    void RefreshShrineReputationWnd()
    {
        if ( g_NInterfaceResource.GetInterface(NIF_REPUTATION) )   // 0x799970
            static_cast<CNIFConfirmReputation*>(g_NInterfaceResource.GetInterface(NIF_REPUTATION))->RefreshReputation();
    }
}

// 0x874EA0 [0x300C]. Every line is formatted into a 512-character buffer.
void CNetProcessIn::OnGameNotify(CMsgStreamBuffer* pMsg)
{
    wchar_t szText[512];
    WORD wKind = 0;
    *pMsg >> wKind;
    switch ( wKind )
    {
    case GAME_NOTIFY_UNIQUE_APPEAR:
        {
            DWORD dwRefObjId = 0;
            *pMsg >> dwRefObjId;
            const LWString& strName = g_GlobalDataManager.GetCharacterData(dwRefObjId)->strNameStrID;
            for ( int i = 0; i < _countof(kUniqueNotices); ++i )
            {
                if ( strName == kUniqueNotices[i].pszNameStrId )
                {
                    g_pCGInterface->ShowSystemMessageByType(0, NoticeText(kUniqueNotices[i].pszAppear));
                    g_pCGInterface->ShowNotificationIfNonEmpty(g_TextStringManager.GetText(kUniqueNotices[i].pszAppear));
                    return;
                }
            }
            if ( strName == kTahometNameStrId )
            {
                g_pCGInterface->ShowSystemMessageByType(0, NoticeText(L"UIIT_MSG_APPEAR_TAHOMET"));
                g_pCGInterface->ShowNotificationIfNonEmpty(g_TextStringManager.GetText(L"UIIT_MSG_APPEAR_TAHOMET"));
                return;
            }
            swprintf_s(szText, _countof(szText), NoticeText(L"UIIT_MSG_APPEAR_UNIC"),
                       g_TextStringManager.GetText(strName)->c_str());
            ShowNoticeAndSystemMessage(szText);
        }
        return;

    case GAME_NOTIFY_UNIQUE_KILLED:
        {
            DWORD   dwRefObjId = 0;
            LString strKiller;
            *pMsg >> dwRefObjId;
            *pMsg >> strKiller;
            LWString strKillerW;
            MultiToWide(strKiller.c_str(), &strKillerW);
            const bool bUnknownKiller = (strKillerW == kUnknownKiller);
            const LWString& strName = g_GlobalDataManager.GetCharacterData(dwRefObjId)->strNameStrID;
            for ( int i = 0; i < _countof(kUniqueNotices); ++i )
            {
                if ( strName == kUniqueNotices[i].pszNameStrId )
                {
                    if ( bUnknownKiller )
                        swprintf_s(szText, _countof(szText), NoticeText(kUniqueNotices[i].pszKilled));
                    else
                        swprintf_s(szText, _countof(szText), NoticeText(kUniqueNotices[i].pszKilledBy), strKillerW.c_str());
                    ShowNoticeAndSystemMessage(szText);
                    return;
                }
            }
            if ( strName == kTahometNameStrId )
            {
                if ( bUnknownKiller )
                    swprintf_s(szText, _countof(szText), NoticeText(L"UIIT_MSG_DEAD_UNIC"),
                               NoticeText(kTahometNameStrId));
                else
                    swprintf_s(szText, _countof(szText), NoticeText(L"UIIT_MSG_ANYONE_DEAD_TAHOMET"), strKillerW.c_str());
            }
            else if ( bUnknownKiller )
            {
                swprintf_s(szText, _countof(szText), NoticeText(L"UIIT_MSG_DEAD_UNIC"),
                           g_TextStringManager.GetText(strName)->c_str());
            }
            else
            {
                swprintf_s(szText, _countof(szText), NoticeText(L"UIIT_MSG_ANYONE_DEAD_UNIC"), strKillerW.c_str(),
                           g_TextStringManager.GetText(strName)->c_str());
            }
            ShowNoticeAndSystemMessage(szText);
        }
        return;

    case GAME_NOTIFY_BADGE_GAIN:
        {
            BYTE    byBadge = 0;
            LString strName;
            *pMsg >> byBadge;
            *pMsg >> strName;
            LWString strNameW;
            MultiToWide(strName.c_str(), &strNameW);
            // BUG(CL-1954): the original hands the LWString object itself to the format (by value
            // through the varargs: the line shows a garbage / null name), and an unknown badge shows
            // the uninitialized buffer. The name's text and an empty line here.
            const wchar_t* pszFormat = NULL;
            if ( byBadge == 1 )
                pszFormat = NoticeText(L"UIIT_MSG_EVENT_051021_BADGEGAIN_BLUEDRAGON");
            else if ( byBadge == 2 )
                pszFormat = NoticeText(L"UIIT_MSG_EVENT_051021_BADGEGAIN_PHOENIX");
            else if ( byBadge == 3 )
                pszFormat = NoticeText(L"UIIT_MSG_EVENT_051021_BADGEGAIN_WHITETIGER");
            else if ( byBadge == 4 )
                pszFormat = NoticeText(L"UIIT_MSG_EVENT_051021_BADGEGAIN_TURTLE");
            szText[0] = L'\0';
            if ( pszFormat )
                swprintf_s(szText, _countof(szText), pszFormat, strNameW.c_str());
            LWString strText(szText);
            g_pCGInterface->ShowNotificationIfNonEmpty(&strText);
        }
        return;

    case GAME_NOTIFY_SPECIALTY_CLOSE:
        {
            CIFStoreForPackage* pStore =
                static_cast<CIFStoreForPackage*>(g_pCGInterface->m_windows.FindValueByKey(CONTROL_SPECIALTY_STORE, true));
            if ( g_pCGInterface->m_by7B5 && pStore->IsCosTradeMode() && pStore->HasTradeGoods() )
                g_pCGInterface->ToggleNpcTradeWnd(0, 0);
        }
        break;      // and the default line

    case GAME_NOTIFY_TELEPORT_OPEN:
        g_pCGInterface->ShowNotificationIfNonEmpty(g_TextStringManager.GetText(L"UIIT_TQ_F4_TELEPORT_OPEN"));
        g_pCGInterface->ShowSystemMessageByType(0, NoticeText(L"UIIT_TQ_F4_TELEPORT_OPEN"));
        return;

    case GAME_NOTIFY_TELEPORT_CLOSE:
        g_pCGInterface->ShowNotificationIfNonEmpty(g_TextStringManager.GetText(L"UIIT_TQ_F4_TELEPORT_CLOSE"));
        g_pCGInterface->ShowSystemMessageByType(0, NoticeText(L"UIIT_TQ_F4_TELEPORT_CLOSE"));
        return;

    case GAME_NOTIFY_ROC_APPEAR:
    case GAME_NOTIFY_ROC_DISAPPEAR:
        {
            LWString strText(*g_TextStringManager.GetText(wKind == GAME_NOTIFY_ROC_APPEAR ? L"UIIT_MSG_QUEST_ROC_APPEAR"
                                                                                        : L"UIIT_MSG_QUEST_ROC_DISAPPEAR"));
            g_pCGInterface->ShowSystemMessageByType(0, strText.c_str());
            g_pCGInterface->ShowNotificationIfNonEmpty(&strText);
        }
        return;

    case GAME_NOTIFY_ROC_BERSERKER:
        {
            BYTE byCount = 0;
            *pMsg >> byCount;
            if ( byCount == 0 )
                swprintf_s(szText, _countof(szText), NoticeText(L"UIIT_MSG_QUEST_ROC_BERSERKER_START"), 0);
            else if ( byCount == ROC_BERSERKER_AGAIN )
                swprintf_s(szText, _countof(szText), NoticeText(L"UIIT_MSG_QUEST_ROC_BERSERKER_AGAIN"));
            else
                swprintf_s(szText, _countof(szText), NoticeText(L"UIIT_MSG_QUEST_ROC_BERSERKER"), byCount);
            ShowNoticeAndSystemMessage(szText);
        }
        return;

    case GAME_NOTIFY_ROC_BYEBYE:
        {
            BYTE byCount = 0;
            *pMsg >> byCount;
            swprintf_s(szText, _countof(szText), NoticeText(L"UIIT_MSG_QUEST_ROC_BYEBYE"), byCount);
            ShowNoticeAndSystemMessage(szText);
        }
        return;

    case GAME_NOTIFY_TEXT_KEY:
        {
            LString strKey;
            *pMsg >> strKey;
            LWString strKeyW = MultiToLWString(strKey.c_str());
            g_pCGInterface->ShowSystemMessageByType(0, NoticeText(strKeyW.c_str()));
            g_pCGInterface->ShowNotificationIfNonEmpty(g_TextStringManager.GetText(strKeyW.c_str()));
        }
        return;

    case GAME_NOTIFY_SHRINE_ENTRANCE:
        {
            BYTE byShrine = 0;
            BYTE byCount = 0;
            *pMsg >> byShrine;
            *pMsg >> byCount;
            if ( byShrine > SHRINE_THIRD )
                return;
            LWString strZone = ShrineZoneName(byShrine);
            swprintf_s(szText, _countof(szText), NoticeText(L"UIIT_MSG_EGYPT_SHRINE_ENTRANCE_ALARM"), strZone.c_str(),
                       byCount);
            LWString strText(szText);
            g_pCGInterface->ShowNotificationIfNonEmpty(&strText);
            g_pCGInterface->ShowSystemMessageByType(0, szText);
        }
        return;

    case GAME_NOTIFY_SHRINE_UNION:
        {
            BYTE byShrine = 0;
            BYTE byUnion = 0;
            *pMsg >> byShrine;
            *pMsg >> byUnion;
            LWString strZone = ShrineZoneName(byShrine);
            LWString strUnion;
            if ( byUnion == SHRINE_UNION_NONE )
                strUnion = *g_TextStringManager.GetText(L"UIIT_STT_EGYPT_SHRINE_ENTRANCE_UNION_EMPTY");
            else if ( byUnion == SHRINE_UNION_MERCHANT_HUNTER )
                strUnion = LWString(NoticeText(L"UIIT_PAG_COMPANY_MERCHANT")) + L" / "
                           + *g_TextStringManager.GetText(L"UIIT_PAG_COMPANY_HENTER");
            else if ( byUnion == SHRINE_UNION_THIEF )
                strUnion = *g_TextStringManager.GetText(L"UIIT_PAG_COMPANY_THIEF");
            else if ( byUnion == SHRINE_UNION_ALL )
                strUnion = *g_TextStringManager.GetText(L"UIIT_STT_EGYPT_SHRINE_ENTRANCE_UNION_ALL");

            if ( byShrine == SHRINE_SECOND && byUnion == SHRINE_UNION_NONE )
            {
                strUnion = *g_TextStringManager.GetText(L"UIIT_STT_EGYPT_SHRINE_ENTRANCE_UNION_ALL");
                swprintf_s(szText, _countof(szText), NoticeText(L"UIIT_MSG_EGYPT_SHRINE_ENTRANCE_UNION_ALARM_04"),
                           strUnion.c_str(), strZone.c_str());
            }
            else
            {
                swprintf_s(szText, _countof(szText), NoticeText(L"UIIT_MSG_EGYPT_SHRINE_ENTRANCE_UNION_ALARM_01"),
                           strUnion.c_str(), strZone.c_str());
            }
            LWString strText(szText);
            g_pCGInterface->ShowNotificationIfNonEmpty(&strText);
            g_pCGInterface->ShowSystemMessageByType(0, szText);

            if ( byShrine <= SHRINE_SECOND )
            {
                BYTE abyPeriodStart[4] = { 0, 0, 0, 0 };
                BYTE abyEntranceTime[4] = { 0, 0, 0, 0 };
                for ( int i = 0; i < 4; ++i )
                    *pMsg >> abyPeriodStart[i];
                for ( int i = 0; i < 4; ++i )
                    *pMsg >> abyEntranceTime[i];
                g_GlobalDataManager.SetShrineSchedule(byShrine, byUnion, abyEntranceTime, abyPeriodStart);
                RefreshShrineReputationWnd();
            }
        }
        return;

    case GAME_NOTIFY_SHRINE_UNION_KIND:
        {
            BYTE byShrine = 0;
            BYTE byUnion = 0;
            *pMsg >> byShrine;
            *pMsg >> byUnion;
            if ( byShrine == SHRINE_THIRD )
            {
                // "The server sent the wrong shrine!!" (EUC-KR, 0xDD99B4)
                if ( !BSAssertDialog(ASSERT_LINE_WRONG_SHRINE, kInnerSourceFile,
                                     "\xBC\xAD\xB9\xF6\xBF\xA1\xBC\xAD \xBC\xBA\xBC\xD2\xB8\xA6 \xC0\xDF\xB8\xF8 \xBA\xB8\xB3\xBB\xC1\xE1\xB4\xD9!!") )
                    __debugbreak();
            }
            else if ( byShrine > SHRINE_THIRD )
            {
                // "The server sent a shrine that does not exist!!" (EUC-KR, 0xDD9994)
                if ( !BSAssertDialog(ASSERT_LINE_UNKNOWN_SHRINE, kInnerSourceFile,
                                     "\xBC\xAD\xB9\xF6\xBF\xA1\xBC\xAD \xBE\xF8\xB4\xC2 \xBC\xBA\xBC\xD2\xB8\xA6 \xBA\xB8\xB3\xBB\xC1\xE1\xB4\xD9!!") )
                    __debugbreak();
            }
            g_GlobalDataManager.SetShrineUnionKind(byShrine, byUnion);
            RefreshShrineReputationWnd();
        }
        return;

    case GAME_NOTIFY_DUNGEON_DESTROY:
        {
            BYTE byMinutes = 0;
            *pMsg >> byMinutes;
            swprintf_s(szText, _countof(szText), NoticeText(L"UIIT_MSG_EGYPT_DUNGEON_DESTROY_ALARM"), byMinutes);
            LWString strText(szText);
            g_pCGInterface->ShowNotificationIfNonEmpty(&strText);
            g_pCGInterface->ShowSystemMessageByType(0, szText);
        }
        return;

    case GAME_NOTIFY_TOMB_CONDITION:
        {
            WORD wWorldId = 0;
            *pMsg >> wWorldId;
            LWString strWorld = g_GlobalDataManager.GetGameWorldCodeName(wWorldId);
            const wchar_t* pszZone = NULL;
            if ( strWorld == L"INS_PHARAOH_NOVICE" )
                pszZone = L"SN_ZONE_21836_10";
            else if ( strWorld == L"INS_PHARAOH_EXPERT" )
                pszZone = L"SN_ZONE_21836_11";
            else if ( strWorld == L"INS_PHARAOH_MASTER" )
                pszZone = L"SN_ZONE_21836_12";
            // BUG(CL-1955): another game world shows the uninitialized buffer in the original; an
            // empty line here.
            szText[0] = L'\0';
            if ( pszZone )
                swprintf_s(szText, _countof(szText), NoticeText(L"UIIT_MSG_EGYPT_TOMB_ENTRANCE_CONDITION_ERROR_04"),
                           NoticeText(pszZone));
            g_pCGInterface->ShowSystemMessageByType(0, szText);
        }
        return;

    case GAME_NOTIFY_SERVER_TEXT:
        {
            BYTE    byTarget = 0;
            LString strKey;
            *pMsg >> byTarget;
            *pMsg >> strKey;
            LWString strKeyW = MultiToLWString(strKey);
            if ( byTarget == SERVER_TEXT_NOTICE )
                g_pCGInterface->ShowNotificationIfNonEmpty(g_TextStringManager.GetText(strKeyW));
            else if ( byTarget == SERVER_TEXT_SYSTEM )
                g_pCGInterface->ShowSystemMessageByType(0, g_TextStringManager.GetText(strKeyW)->c_str());
        }
        return;
    }
    g_pCGInterface->ShowSystemMessage(SYSMSG_GAME_NOTIFY, wKind, kSystemMessageColor, 0, 1);
}

// 0x878230 [0xB0BA]
void CNetProcessIn::OnStallUpdateResult(CMsgStreamBuffer* pMsg)
{
    BYTE byResult = 0;
    *pMsg >> byResult;
    BSDebugOutput(kStallUpdated, byResult);
    if ( byResult == 1 )
    {
        BYTE byKind = 0;
        *pMsg >> byKind;
        CIFStall* pStall = StallWnd();
        if ( !pStall )
        {
            SkipRemaining(pMsg);
            return;
        }
        CIFSlotWithHelp::ResetAllSlotAlpha();                                    // 0x674B00
        switch ( byKind )
        {
        case STALL_UPDATE_PRICE:
        {
            BYTE byRow = 0;
            WORD wQuantity = 0;
            __int64 n64Price = 0;
            WORD wCode = 0;
            *pMsg >> byRow >> wQuantity >> n64Price;
            pStall->SetRowPrice(byRow, n64Price, wQuantity);
            *pMsg >> wCode;
            if ( wCode != STALL_ERROR_PRICE_OK && wCode )
                g_pCGInterface->ShowSystemMessage(SYSMSG_STALL, wCode, kSystemMessageColor, 0, 1);
            break;
        }
        case STALL_UPDATE_ADD:
        case STALL_UPDATE_REMOVE:
        {
            WORD wCode = 0;
            *pMsg >> wCode;
            const WORD wSilent = (byKind == STALL_UPDATE_ADD) ? STALL_ERROR_ADD_OK : STALL_ERROR_REMOVE_OK;
            if ( wCode != wSilent && wCode )
                g_pCGInterface->ShowSystemMessage(SYSMSG_STALL, wCode, kSystemMessageColor, 0, 1);
            ReadStallItems(pMsg);
            break;
        }
        case STALL_UPDATE_SKIP:
        {
            BYTE byUnused = 0;
            *pMsg >> byUnused;
            break;
        }
        case STALL_UPDATE_TRADING:
        {
            BYTE byTrading = 0;
            *pMsg >> byTrading;
            if ( byTrading == 0 )
            {
                pStall->SetTrading(0);
                StallChat(g_TextStringManager.GetText(L"UIIT_STT_STALL_CONDITION_END")->c_str());
            }
            else if ( byTrading == 1 )
            {
                pStall->SetTrading(1);
                StallChat(g_TextStringManager.GetText(L"UIIT_STT_STALL_CONDITION_START")->c_str());
            }
            WORD wNetwork = 0;
            *pMsg >> wNetwork;
            if ( wNetwork == STALL_NETWORK_REGISTERED )
            {
                StallChat(g_TextStringManager.GetText(L"UIIT_MSG_WARENETWORK_REGIST_SUCCESS")->c_str());
            }
            else if ( wNetwork == STALL_NETWORK_USE_CITY && pStall->IsOwnStall() )
            {
                g_pCGInterface->CreateSimpleMsgBox(g_pCGInterface,
                    LWString(g_TextStringManager.GetText(L"UIIT_MSG_WARENETWORK_USE_CITY")->c_str()),
                    LWString(L"UIIT_STT_CONFIRM_BOX"), 0, NULL);
                g_pCGInterface->ShowSystemMessage(SYSMSG_STALL, STALL_NETWORK_USE_CITY, kSystemMessageColor, 0, 1);
            }
            break;
        }
        case STALL_UPDATE_MESSAGE:
        {
            LString strMessageNarrow;
            *pMsg >> strMessageNarrow;
            const LWString strMessage = MultiToLWString(strMessageNarrow);
            pStall->SetMessage(strMessage, true);
            break;
        }
        default:
            break;
        }
    }
    else if ( byResult == 2 )
    {
        WORD wError = 0;
        *pMsg >> wError;
        g_pCGInterface->ShowSystemMessage(SYSMSG_STALL, wError, kSystemMessageColor, 0, 1);
        CIFSlotWithHelp::ResetAllSlotAlpha();
    }
}

// 0x87A260 [0x30B7]
void CNetProcessIn::OnStallEvent(CMsgStreamBuffer* pMsg)
{
    BYTE byKind = 0;
    *pMsg >> byKind;
    CIFStall* pStall = StallWnd();
    if ( !pStall )
    {
        SkipRemaining(pMsg);
        return;
    }
    switch ( byKind )
    {
    case STALL_EVENT_VISITOR_LEFT:
    {
        DWORD dwVisitorGid = 0;
        *pMsg >> dwVisitorGid;
        pStall->RemoveChatUser(dwVisitorGid);
        BSDebugOutput(kStallVisitorLeft, dwVisitorGid);
        return;
    }
    case STALL_EVENT_VISITOR_ENTERED:
    {
        DWORD dwVisitorGid = 0;
        *pMsg >> dwVisitorGid;
        pStall->AddChatUser(dwVisitorGid);
        BSDebugOutput(kStallVisitorEntered, dwVisitorGid);
        return;
    }
    case STALL_EVENT_SOLD:
    case STALL_EVENT_SOLD_NETWORK:
        break;
    default:
        return;
    }

    BYTE byRow = 0;
    LString strBuyerNarrow;
    *pMsg >> byRow >> strBuyerNarrow;
    LWString strBuyer;
    MultiToWide(strBuyerNarrow.c_str(), &strBuyer);
    const DWORD dwRefItemId = pStall->GetRowItemRefId(byRow);
    BSDebugOutput(kStallItemSold, strBuyerNarrow.c_str(), byRow, dwRefItemId);
    if ( dwRefItemId )
    {
        const LWString* pItemName = g_TextStringManager.GetText(g_GlobalDataManager.GetItemData(dwRefItemId)->strNameStrID);
        wchar_t szText[256];
        if ( byKind == STALL_EVENT_SOLD_NETWORK )
        {
            swprintf_s(szText, 256, g_TextStringManager.GetText(L"UIIT_MSG_WARENETWORK_BUY_SUCCESS")->c_str(),
                       strBuyer.c_str(), pItemName->c_str());
            StallChat(szText);
            // The own network stall pays a fee of 1 % of the price (1 .. 100000).
            if ( pStall->IsOwnStall() && pStall->m_apRows[byRow]->GetPrice() )
            {
                __int64 n64Fee = (__int64)((double)pStall->m_apRows[byRow]->GetPrice() * 0.009999999776482582);
                if ( n64Fee <= 0 )
                    n64Fee = STALL_FEE_MIN;
                else if ( n64Fee >= STALL_FEE_MAX )
                    n64Fee = STALL_FEE_MAX;
                LWString strFee;
                FormatInt64Grouped(&strFee, n64Fee, 3, NULL);           // 0x8C1D50
                swprintf_s(szText, 256, g_TextStringManager.GetText(L"UIIT_MSG_WARENETWORK_CHARGE")->c_str(),
                           strFee.c_str());
                StallChat(szText);
            }
        }
        else
        {
            swprintf_s(szText, 256, g_TextStringManager.GetText(L"UIIT_MSG_STREET_STORE_SELL_COMMODITY")->c_str(),
                       strBuyer.c_str(), pItemName->c_str());
            StallChat(szText);
        }

        // The own stall: the sold count leaves the inventory item (an emptied slot is enabled again) and
        // the event word drops the item's letter; the row goes.
        if ( pStall->IsOwnStall() )
        {
            CIFStallSlot* pRow = pStall->m_apRows[byRow];
            const BYTE byInventorySlot = pRow->GetInventorySlot();
            CIFInventory* pInventory = g_pCGInterface->GetMainPopup()->GetInventory();
            CSOItem item(*pInventory->GetItemAt(byInventorySlot));     // 0x5D2A80
            if ( !STypeID(item.GetRefObjData()->wTypeBits).IsExpendable() )
            {
                item.m_bValid = 0;
            }
            else
            {
                item.SetQuantity(item.GetOverlapCount() - pRow->GetQuantity());
                if ( (int)item.GetOverlapCount() <= 0 )
                    item.m_bValid = 0;
            }
            pInventory->RefreshSlot(byInventorySlot, &item);
            if ( !item.m_bValid )
                pInventory->SetSlotEnabled(byInventorySlot, 1);
            static_cast<CNIFEventWord*>(g_NInterfaceResource.GetInterface(NIF_EVENT_WORD))
                ->RemoveLetterByCodeName(item.GetRefObjData()->strCodeName);
        }
        pStall->RemoveRow(byRow);
    }
    ReadStallItems(pMsg);
    if ( pStall->IsOwnStall() && pStall->IsEmpty() )
        g_InterfaceNetSender.SendStallClose();
}

// --- 0x87A7B0 [0xB04C]: the item use answer ------------------------------------------------------

namespace
{
    const int   SYSMSG_ITEM_USE             = 1;        // ShowSystemMessage type of a failed use
    const UINT  CONTROL_DELAY_GAUGE_BOARD   = 40;       // CGInterface panels: CIFDelayGaugeBoard
    const UINT  CONTROL_WHOLE_CHAT          = 56;       //                     CIFWholeChat
    const DWORD NIF_UNDER_MENU_BAR          = 175;      // CNInterfaceResource: CNIFUnderMenuBar
    const DWORD NIF_COLLECTION              = 210;      //                      CNIFCollectionWnd
    const int   ASSERT_LINE_POTION_COUNTRY  = 1666;
    const int   ASSERT_LINE_CURE_COUNTRY    = 1796;
    const BYTE  DELAY_GAUGE_TELEPORT        = 0;        // CIFDelayGaugeBoard::AddDelay kinds
    const BYTE  DELAY_GAUGE_RECOVERY        = 4;
    const int   GAME_PROCESS_TELEPORT_CAST  = 2;        // CPSMission::SetState (inline setter 0x84AB10)
    const int   GAME_PROCESS_STATE_6        = 6;
    const DWORD ABNORMAL_BIT_21             = 0x00200000;   // CICharactor::m_dwAbnormalMask: the HP /
    const DWORD ABNORMAL_BIT_22             = 0x00400000;   // MP potion delay gets 4 s more
    const BYTE  COUNTRY_CHINESE             = 0;        // SObjectDefinition::byCountry
    const BYTE  COUNTRY_EUROPEAN            = 1;
    const BYTE  TID4_RECOVERY_KIT           = 10;       // potion TypeID4 of the recovery structure kit
    const int   MSGBOX_WIDTH                = 308;      // the 3/3/12/4 message box (CPSOuterInterface's size)
    const int   MSGBOX_HEIGHT               = 144;

    // "(m_byCountry : %d)" with a EUC-KR text in front (0xDCD9D0): an unknown country of the player.
    const char kUnknownCountry[] =
        "\xB3\xBB \xC4\xB3\xB8\xAF\xC5\xCD\xB0\xA1 \xC0\xAF\xB7\xB4\xB5\xB5 \xC1\xDF\xB1\xB9\xB5\xB5 "
        "\xBE\xC6\xB4\xCF\xB4\xD9..\xA4\xD1.\xA4\xD1 (m_byCountry : %d)";

    // The local player's country (its effective reference record's Country).
    BYTE LocalPlayerCountry()
    {
        return g_pLocalPlayer->GetEffectiveReferenceData()->byCountry;
    }

    // The slot under the cursor when it is a CIFSlotWithHelp (asked once for the inventory and once
    // for the under menu bar, each only when that window exists); NULL otherwise.
    CIFSlotWithHelp* HoveredItemSlot(CIFInventory* pInventory, CNIFUnderMenuBar* pUnderBar)
    {
        CIFSlotWithHelp* pSlot = NULL;
        if ( pInventory && CGWnd::s_pHoverWindow->IsExactKindOf(&g_CIFSlotWithHelpRuntimeClass) )
            pSlot = static_cast<CIFSlotWithHelp*>(CGWnd::s_pHoverWindow);
        if ( pUnderBar && CGWnd::s_pHoverWindow->IsExactKindOf(&g_CIFSlotWithHelpRuntimeClass) )
            pSlot = static_cast<CIFSlotWithHelp*>(CGWnd::s_pHoverWindow);
        return pSlot;
    }

    void PlayUiFileSound(const char* pszFile)
    {
        LString strFile(pszFile);
        g_pSoundBody->PlayOneShotSound(strFile, reinterpret_cast<const Vector3*>(&g_pLocalPlayer->m_vWorldPos), 1.0f);
    }
}

// 0x87A7B0 [0xB04C]. The answer carries the inventory slot, the stack count left and the type word
// of the used item: the reuse delays of the item kind start (potions by the player's country and
// state), casting items start their gauge, special items open their windows; then the slot shows
// the count left (or is emptied, the shortcuts follow).
void CNetProcessIn::OnItemUseResult(CMsgStreamBuffer* pMsg)
{
    BYTE byResult = 0;
    *pMsg >> byResult;
    if ( byResult != 1 )
    {
        WORD wError = 0;
        *pMsg >> wError;
        g_pCGInterface->ShowSystemMessage(SYSMSG_ITEM_USE, wError, kSystemMessageColor, 0, 1);
        return;
    }

    CIFInventory* pInventory = g_pCGInterface->GetMainPopup()->GetInventory();
    BYTE byInvenSlot = 0;
    WORD wCount = 0;
    WORD wTypeBits = 0;
    *pMsg >> byInvenSlot;
    *pMsg >> wCount;
    *pMsg >> wTypeBits;
    const int nSlot = byInvenSlot - INVENTORY_SLOT_BASE;
    const STypeID typeId(wTypeBits);

    CSOItem* pItem = pInventory->GetItemAt(nSlot);
    if ( pItem->GetRefObjData()->dwCoolTimeParamId )
        g_pCGInterface->AddReuseDelayByType(REUSE_DELAY_KIND_ITEM, pItem->GetRefObjData()->dwCoolTimeParamId,
                                            pItem->GetRefObjData());

    const BOOL bBionic = typeId.Bionic();
    bool bHandled = false;
    if ( !bBionic && typeId.GetTID1() == 3 && typeId.GetTID2() == 3
         && (typeId.GetTID3() == 1 || typeId.GetTID3() == 2) )
    {
        bHandled = true;
        CSOItem* pUsed = pInventory->GetItemAt(nSlot);
        SItemRecord* pRecord = g_GlobalDataManager.GetItemData(pUsed->GetRefItemId());
        int nDelay = 0;
        const BYTE byCountry = LocalPlayerCountry();
        if ( byCountry == COUNTRY_CHINESE )
            nDelay = 1000;
        else if ( byCountry == COUNTRY_EUROPEAN )
            nDelay = 15000;
        else if ( !BSAssertDialog(ASSERT_LINE_POTION_COUNTRY, kInnerSourceFile, kUnknownCountry, LocalPlayerCountry()) )
            __debugbreak();

        if ( typeId.GetTID3() == 1 )
        {
            if ( pRecord->adwParamType[1] || pRecord->adwParamType[3] )
                nDelay = 4000;
            switch ( typeId.GetTID4() )
            {
            case 1:
                if ( g_pLocalPlayer->m_dwAbnormalMask & ABNORMAL_BIT_21 )
                    nDelay += 4000;
                g_pCGInterface->AddReuseDelayByType(1, nDelay, NULL);
                break;
            case 2:
                if ( g_pLocalPlayer->m_dwAbnormalMask & ABNORMAL_BIT_22 )
                    nDelay += 4000;
                g_pCGInterface->AddReuseDelayByType(2, nDelay, NULL);
                break;
            case 3:
                if ( !pUsed->GetRefObjData()->dwCoolTimeParamId )
                    g_pCGInterface->AddReuseDelayByType(3, nDelay, NULL);
                break;
            case 4:
                g_pCGInterface->AddReuseDelayByType(4, 1000, NULL);
                break;
            case 5:
                g_pCGInterface->AddReuseDelayByType(5, 1000, NULL);
                break;
            case 7:
                g_pCGInterface->AddReuseDelayByType(6, 1000, NULL);
                break;
            case 9:
                g_pCGInterface->AddReuseDelayByType(7, 1000, NULL);
                break;
            case TID4_RECOVERY_KIT:
                {
                    BSDebugOutput("Recovery Structure Casting Start");
                    CIFWnd* pGauge = g_pCGInterface->m_windows.FindValueByKey(CONTROL_DELAY_GAUGE_BOARD, true);
                    // The skill of the kit's first special reference is looked up (loaded on demand);
                    // the result is not used.
                    g_GlobalDataManager.FindSkillDataOnDemand(pRecord->pSpecialItemRefs->begin()->dwLinkedId)->GetRecord();
                    static_cast<CIFDelayGaugeBoard*>(pGauge)->AddDelay(DELAY_GAUGE_RECOVERY, pUsed->GetRefItemId(), 0, 0);
                    CIFInventory* pInventoryNow = g_pCGInterface->GetMainPopup()->GetInventory();
                    CNIFUnderMenuBar* pUnderBar =
                        static_cast<CNIFUnderMenuBar*>(g_NInterfaceResource.GetInterface(NIF_UNDER_MENU_BAR));
                    CIFSlotWithHelp* pSlot = HoveredItemSlot(pInventoryNow, pUnderBar);
                    if ( pSlot && pSlot->GetSlotObject() )
                    {
                        const STypeID hoveredType(pSlot->GetSlotObject()->GetRefObjData()->wTypeBits);
                        if ( hoveredType.IsTypeId_3_3_1() && hoveredType.GetTID4() == TID4_RECOVERY_KIT )
                            pSlot->ShowTooltip();
                    }
                }
                break;
            default:
                break;
            }
        }
        else if ( typeId.IsTypeId_3_3_2() )
        {
            if ( LocalPlayerCountry() <= COUNTRY_EUROPEAN )
                nDelay = 1000;
            else if ( !BSAssertDialog(ASSERT_LINE_CURE_COUNTRY, kInnerSourceFile, kUnknownCountry, LocalPlayerCountry()) )
                __debugbreak();
            switch ( typeId.GetTID4() )
            {
            case 1:
                g_pCGInterface->AddReuseDelayByType(13, 20000, NULL);
                break;
            case 6:
                g_pCGInterface->AddReuseDelayByType(14, nDelay, NULL);
                break;
            case 7:
                g_pCGInterface->AddReuseDelayByType(15, 1000, NULL);
                break;
            }
        }
        g_pSoundBody->PlayUiSound(L"snd_potion");     // slot 10
    }
    else if ( !bBionic && typeId.GetTID1() == 3 && typeId.GetTID2() == 3 && typeId.GetTID3() == 3 )
    {
        bHandled = true;
        switch ( typeId.GetTID4() )
        {
        case 1:
        case 3:
            {
                if ( typeId.GetTID4() == 1 )
                    BSDebugOutput("Teleport Casting Start");
                CSOItem* pScroll = pInventory->GetItemAt(nSlot);
                CIFWnd* pGauge = g_pCGInterface->m_windows.FindValueByKey(CONTROL_DELAY_GAUGE_BOARD, true);
                static_cast<CIFDelayGaugeBoard*>(pGauge)->AddDelay(DELAY_GAUGE_TELEPORT, pScroll->GetRefItemId(), 0, 0);
                g_pGameProcess->SetState(GAME_PROCESS_TELEPORT_CAST);     // inline setter 0x84AB10
            }
            break;
        case 2:
            if ( pInventory->GetItemAt(nSlot)->GetRefItemId() == g_dwAutoMobItemRefObjId )
                g_pCGInterface->AddReuseDelayByType(17, 3600000, NULL);
            break;
        case 4:
            {
                SItemRecord* pScrollRecord = pInventory->GetItemAt(nSlot)->GetRefObjData();
                wchar_t szText[255];
                swprintf_s(szText, _countof(szText), g_TextStringManager.GetText(L"UIIT_MSG_ITEMB_STSTALL_CHAINGE")->c_str(),
                           g_TextStringManager.GetText(pScrollRecord->strNameStrID)->c_str());
                LWString strText(szText);
                g_pCGInterface->ShowNotificationIfNonEmpty(&strText);
            }
            break;
        case 5:
            if ( CIFWnd* pWholeChat = g_pCGInterface->m_windows.FindValueByKey(CONTROL_WHOLE_CHAT, true) )
                static_cast<CIFWholeChat*>(pWholeChat)->UpdateRemainingCount(wCount);
            break;
        case 8:
            pInventory->GetItemAt(nSlot);       // no effect
            break;
        default:
            break;
        }
    }

    if ( !bHandled )
    {
        if ( typeId.IsTypeId_3_3_13() && !pItem->GetRefObjData()->dwCoolTimeParamId )
        {
            switch ( typeId.GetTID4() )
            {
            case 1:  g_pCGInterface->AddReuseDelayByType(19, 1000, NULL); break;
            case 2:  g_pCGInterface->AddReuseDelayByType(20, 1000, NULL); break;
            case 3:  g_pCGInterface->AddReuseDelayByType(21, 1000, NULL); break;
            case 6:
                g_pCGInterface->AddReuseDelayByType(22, 1000, NULL);
                g_pCGInterface->StopTimer22();
                break;
            case 7:  g_pCGInterface->AddReuseDelayByType(23, 1000, NULL); break;
            case 8:  g_pCGInterface->AddReuseDelayByType(24, 1000, NULL); break;
            case 9:
                g_pGameProcess->SetState(GAME_PROCESS_STATE_6);          // inline setter 0x84AB10
                g_pCGInterface->AddReuseDelayByType(25, 1000, NULL);
                break;
            case 10: g_pCGInterface->AddReuseDelayByType(26, 1000, NULL); break;
            case 11: g_pCGInterface->AddReuseDelayByType(27, 1000, NULL); break;
            case 16:
                {
                    // The awakening of a pet: the item's +0x38 is the inventory slot of the pet item
                    // here; that item restarts its clock and its slot blinks.
                    CSOItem* pPetItem = pInventory->GetItemAt(pItem->GetCosRefObjId());
                    pPetItem->SetState(1);
                    pPetItem->m_dwRemainStamp = g_dwFrameTime;
                    if ( CIFSlotWithHelp* pPetSlot = pInventory->GetSlotWnd(pItem->GetCosRefObjId()) )
                        pPetSlot->SetRemainTimer(1);
                    g_pCGInterface->ShowSystemMessageByType(0,
                        g_TextStringManager.GetText(L"UIIT_MSG_NASRUN_AWAKE_RENEW")->c_str());
                }
                break;
            default:
                break;
            }
        }
        else if ( typeId.IsTypeId_3_3_12_3() )
        {
            g_pCGInterface->AddReuseDelayByType(29, 3600000, NULL);
            g_pCGInterface->CreateSimpleMsgBox(g_pCGInterface, *g_TextStringManager.GetText(L"UIIT_MSG_GUILD_RECALL_CONFIRM"),
                                               LWString(L"UIIT_STT_CONFIRM_BOX"), 0, NULL);
        }
        else if ( typeId.IsTypeId_3_3_12_2() )
        {
            const LWString& strCode = pInventory->GetItemAt(nSlot)->GetRefObjData()->strCodeName;
            if ( strCode == L"ITEM_ETC_GUILD_CREST_USER" )
                g_pCGInterface->GetMessageBoxManager()->CreateMessageBox(g_pCGInterface, 26, 0, g_dwLocalPlayerGID, LWString(L""));
            else if ( strCode == L"ITEM_ETC_GUILD_CREST_DELETE" )
                g_pCGInterface->CreateSimpleMsgBox(g_pCGInterface,
                                                   *g_TextStringManager.GetText(L"UIIT_MSG_GUILD_CREST_DELETE_COMPLETE"),
                                                   LWString(L"UIIT_STT_CONFIRM_BOX"), 0, NULL);
            else if ( strCode == L"ITEM_ETC_UNION_CREST_USER" )
                g_pCGInterface->GetMessageBoxManager()->CreateMessageBox(g_pCGInterface, 27, 0, g_dwLocalPlayerGID, LWString(L""));
            else if ( strCode == L"ITEM_ETC_UNION_CREST_DELETE" )
                g_pCGInterface->CreateSimpleMsgBox(g_pCGInterface,
                                                   *g_TextStringManager.GetText(L"UIIT_MSG_UNION_CREST_DELETE_COMPLETE"),
                                                   LWString(L"UIIT_STT_CONFIRM_BOX"), 0, NULL);
        }
        else if ( typeId.IsTypeId_3_3_6() )
        {
            g_pCGInterface->AddReuseDelayByType(31, 1000, NULL);
            if ( typeId.IsTypeId_3_3_6_2() )
            {
                CIFInventory* pInventoryNow = g_pCGInterface->GetMainPopup()->GetInventory();
                CNIFUnderMenuBar* pUnderBar =
                    static_cast<CNIFUnderMenuBar*>(g_NInterfaceResource.GetInterface(NIF_UNDER_MENU_BAR));
                CIFSlotWithHelp* pSlot = HoveredItemSlot(pInventoryNow, pUnderBar);
                if ( pSlot && pSlot->GetSlotObject()
                     && STypeID(pSlot->GetSlotObject()->GetRefObjData()->wTypeBits).IsTypeId_3_3_6_2() )
                    pSlot->ShowTooltip();
            }
        }
        else if ( typeId.IsTypeId_3_1_14() )
        {
            const __int64 n64Seconds = (int)pItem->GetRefObjData()->adwParamType[0];
            pItem->SetState(1);
            pItem->m_dwRemainStamp = g_dwFrameTime;
            pItem->SetRemainTime(n64Seconds * 1000);
        }
        else if ( typeId.IsTypeId_3_3_9() )
        {
        }
        else if ( typeId.IsTypeId_3_3_12_7() )
        {
            PlayUiFileSound("prim\\snd\\ui\\gacha_change_2.wav");
        }
        else if ( typeId.IsTypeId_3_3_12_5() )
        {
            // A collection book item: its bit (1-based index dwValue24) in the theme's flags.
            SCollectionBookItem* pBookItem = g_GlobalDataManager.FindCollectionBookItem(pItem->GetRefItemId());
            const DWORD dwIndex = pBookItem->dwValue24;
            DWORD dwWord = dwIndex >> 5;
            if ( (dwIndex & 0x1F) == 0 )
                --dwWord;
            g_charDependentData.SetReferenceFlags(pBookItem->dwValue20, dwWord, 1 << (dwIndex - 32 * dwWord - 1));
            CNIFCollectionWnd* pCollection =
                static_cast<CNIFCollectionWnd*>(g_NInterfaceResource.GetInterface(NIF_COLLECTION));
            pCollection->SetVisible(1);
            pCollection->RequestTailReorder();
            pCollection->ShowTheme(pBookItem->dwValue20, pBookItem->dwValue24);
            PlayUiFileSound("prim\\snd\\ui\\eventcomplete1.wav");
        }
    }

    // The tail for every answer.
    if ( !bBionic && typeId.GetTID1() == 3 && typeId.GetTID2() == 3 && typeId.GetTID3() == 12 && typeId.GetTID4() == 4 )
    {
        RECT rcBox;   // {x, y, cx, cy} as CGWnd::CreateWnd takes it
        rcBox.left = GetCurrentDisplayConfig()->nScreenWidth / 2 - 150;
        rcBox.top = GetCurrentDisplayConfig()->nScreenHeight / 2 - 72;
        rcBox.right = MSGBOX_WIDTH;
        rcBox.bottom = MSGBOX_HEIGHT;
        CIFMessageBox* pBox = static_cast<CIFMessageBox*>(
            CGWnd::CreateWnd(g_pMainFrame->m_pProcess, &g_CIFMessageBoxRuntimeClass, &rcBox, 0, 0));
        pBox->SwitchBoxType(CIFMessageBox::LAYOUT_INFORMATION);
        pBox->SetupMessageBox(CIFMessageBox::MSGBOX_FLAGWAR_JOIN, 0);
    }
    if ( !bBionic && typeId.GetTID1() == 3 && typeId.GetTID2() == 2 )
        pInventory->GetItemAt(nSlot)->SetSlot(nSlot);

    if ( wCount )
    {
        CSOItem itemLeft(*pInventory->GetItemAt(nSlot));
        itemLeft.SetQuantity(wCount);
        pInventory->RefreshSlot(nSlot, &itemLeft);
    }
    else
    {
        DWORD dwRefItemId = pInventory->GetItemAt(nSlot)->GetRefItemId();
        CSOItem itemEmpty;
        itemEmpty.m_bValid = 0;
        itemEmpty.SetQuantity(0);
        pInventory->RefreshSlot(nSlot, &itemEmpty);
        static_cast<CNIFUnderMenuBar*>(g_NInterfaceResource.GetInterface(NIF_UNDER_MENU_BAR))
            ->RefreshItemShortcuts(nSlot, dwRefItemId, 1);
    }
}

// --- 0x87B770 / 0x87BA20: one item move of the item move answer into the slot windows ----------------

namespace
{
    // The interface windows ApplyItemMove updates (CGInterface::m_windows ids).
    const UINT  CONTROL_STORAGE         = 19;       // CIFStorageRoom (0x7994C0)
    const UINT  CONTROL_EXCHANGE        = 26;       // CIFExchange (0x798D30)
    const UINT  CONTROL_SKILL_WITHDRAWAL = 43;      // CIFSkillWithdrawal (0x799570)
    const UINT  CONTROL_COS             = 120;      // CIFCOS (0x799350)
    const UINT  CONTROL_GUILD_STORAGE   = 145;      // CIFStorageRoom of the guild (0x799640)
    const int   CONTROL_PLAYER_MINI_INFO = 11;      // CGInterface child: CIFPlayerMiniInfo
    const int   STORAGE_TAB_SLOTS       = 30;       // a storage page holds 30 slots
    const int   COS_PAGE_SLOTS          = SCOSInfo::SLOTS_PER_PAGE;
    const BYTE  SLOT_GOLD               = 0xFE;     // the pick-up of gold (operation 6, slot 0xFE)
    const int   SYSMSG_ITEM             = 1;        // ShowSystemMessageFormat type of the item messages
    const DWORD REUSE_DELAY_JOB_SUIT    = 16;       // CGInterface::AddReuseDelayByType kind
    const int   JOB_SUIT_DELAY_MS       = 600000;   // a job suit taken off: 10 minutes
    const int   DURABILITY_DANGER       = 6;        // "snd_eqdanger" at this durability or below
    // The operations (SItemOperation::byOperation) that pick a branch of ApplyItemMove.
    const BYTE  ITEM_OP_INV_TO_STORAGE      = 0x02;
    const BYTE  ITEM_OP_STORAGE_TO_INV      = 0x03;
    const BYTE  ITEM_OP_STORAGE_GOLD_OUT    = 0x0B;
    const BYTE  ITEM_OP_STORAGE_GOLD_IN     = 0x0C;
    const BYTE  ITEM_OP_EXCHANGE_GOLD       = 0x0D;
    const BYTE  ITEM_OP_COS_TO_INV          = 0x1A;
    const BYTE  ITEM_OP_INV_TO_COS          = 0x1B;
    const BYTE  ITEM_OP_INV_TO_GUILD        = 0x1E;
    const BYTE  ITEM_OP_GUILD_TO_INV        = 0x1F;
    const BYTE  ITEM_OP_GUILD_GOLD_IN       = 0x20;
    const BYTE  ITEM_OP_GUILD_GOLD_OUT      = 0x21;
    const BYTE  SKILL_WITHDRAWAL_ITEM_KIND  = 3;    // SItemOperation::by008 of the skill withdrawal scroll
    const int   GOLD_DEVICE                 = 0;    // SPackagePaymentData::allPrice[0]: the gold amount

    // NetProcessInInner.cpp assert lines of MergeInventoryItemStacks / ApplyItemMove.
    const int   ASSERT_LINE_MERGE_VALID     = 2298;
    const int   ASSERT_LINE_MERGE_SAME      = 2303;
    const int   ASSERT_LINE_MERGE_TYPE      = 2308;
    const int   ASSERT_LINE_MERGE_TOTAL     = 2318;
    const int   ASSERT_LINE_INV_TARGET      = 3651;
    const int   ASSERT_LINE_EQUIP_TO_EQUIP  = 3693;
    const int   ASSERT_LINE_EQUIP_TARGET    = 3731;
    const int   ASSERT_LINE_SHOP_TARGET     = 4014;
    const int   ASSERT_LINE_GUILD_GOLD      = 4030;
    const int   ASSERT_LINE_GUILD_TO_INV    = 4050;
    const int   ASSERT_LINE_GUILD_INV_SLOT  = 4051;
    const int   ASSERT_LINE_GUILD_FROM      = 4085;
    const int   ASSERT_LINE_GUILD_TO        = 4086;
    const int   ASSERT_LINE_STORAGE_GOLD    = 4109;
    const int   ASSERT_LINE_STORAGE_TO_INV  = 4129;
    const int   ASSERT_LINE_STORAGE_INV_SLOT = 4130;
    const int   ASSERT_LINE_STORAGE_FROM    = 4163;
    const int   ASSERT_LINE_STORAGE_TO      = 4164;
    const int   ASSERT_LINE_COS_FROM        = 4237;
    const int   ASSERT_LINE_COS_TO          = 4238;
    const int   ASSERT_LINE_COS_SELL        = 4306;
    const int   ASSERT_LINE_COS_TO_INV      = 4403;
    const int   ASSERT_LINE_COS_INV_SLOT    = 4404;
    const int   ASSERT_LINE_MALL_ITEM_MOVE  = 4647;
    const int   ASSERT_LINE_AREA            = 4849;

    const char  kAssertZero[]           = "0";
    const char  kStorageToStorage[]     = "Storage Item Error!! ( Page[%d] Index[%d] ) (to Storage)";
    const char  kStorageFromStorage[]   = "Storage Item Error!! ( Page[%d] Index[%d] ) (from Storage)";
    const char  kStorageToInventory[]   = "Storage Item Error!! ( Page[%d] Index[%d] ) (to Inventory)";
    const char  kInventoryFromStorage[] = "Inventory Item Error!!( Inv_Index[%d]) (from Storage)";
    const char  kGuildToInventory[]     = "Guild Storage Item Error!! ( Page[%d] Index[%d] ) (to Inventory)";
    const char  kInventoryFromGuild[]   = "Inventory Item Error!!(Inv_Index[%d]) (from GuildStorage)";
    const char  kCosToCos[]             = "COS_Inven Item Error!! (Inv_Index[%d]) (to CosInv)";
    const char  kCosFromCos[]           = "COS Inven Item Error!! (Inv_Index[%d]) (from CosInv)";
    const char  kCosToStorage[]         = "COS_Inv Item Error!!( Index[%d]) (to Storage)";
    const char  kCosToInventory[]       = "COS_Inv Item Error!! ( Page[%d] Index[%d] ) (to Inventory)";
    const char  kInventoryFromCos[]     = "Inventory Item Error!!(Inv_Index[%d]) (from COS_Inv)";
    const char  kStorageGold[]          = "pWSR->GetGold() >= pSO->m_sCost.Cost[PAYMENT_DEVICE_GOLDPRICE]";
    const char  kGuildStorageGold[]     = "pGuildWSR->GetGold() >= pSO->m_sCost.Cost[PAYMENT_DEVICE_GOLDPRICE]";
    const char  kMergeValid[]           = "item1.m_blValid";
    const char  kMergeSameItem[]        = "item1.IsSameItemType(&item2)";
    const char  kMergeSameType[]        = "item1.GetItemDataPtr()->m_sTID.wTypeID == item2.GetItemDataPtr()->m_sTID.wTypeID";
    const char  kMergeTotal[]           = "nTotalCount <= iMax * 2 (%s,%d,%d<=%d*2)";
    // EUC-KR (0xDDAFDC / 0xDDACF0): "ChangeSlot - specialty goods bought / sold : %d pieces";
    // (0xDDAD14): "Ack specialty goods: selling all.. [Index(%d), Count(%d)]".
    const char  kChangeSlotBought[]     = "ChangeSlot - \xc6\xaf\xbb\xea\xc7\xb0 \xb1\xb8\xb8\xc5 : %d \xb0\xb3";
    const char  kChangeSlotSold[]       = "ChangeSlot - \xc6\xaf\xbb\xea\xc7\xb0 \xc6\xc7\xb8\xc5 : %d \xb0\xb3";
    const char  kAckSellAll[]           = "Ack \xc6\xaf\xbb\xea\xc7\xb0 \xb8\xf0\xb5\xce \xc6\xc7\xb8\xc5 \xc1\xdf.. "
                                          "[Index(%d), Count(%d)]";

    CIFWnd* InterfaceWindow(UINT nId)
    {
        return g_pCGInterface->m_windows.FindValueByKey(nId, true);
    }

    // The stack-able kind (not bionic, TypeID 3 / 3) of the item's record.
    bool IsExpendableItem(CSOItem* pItem)
    {
        return STypeID(pItem->GetRefObjData()->wTypeBits).IsExpendable();
    }

    // The item's name (its NameStrID text) for the item messages.
    const wchar_t* ItemDisplayName(CSOItem* pItem)
    {
        return g_TextStringManager.GetText(pItem->GetRefObjData()->strNameStrID)->c_str();
    }

    // "UIIT_MSG_STATE_GET_ITEM_EXPENDABLE": nCount pieces of the item gained.
    void ShowGotExpendableItem(CSOItem* pItem, int nCount)
    {
        const wchar_t* pszName = ItemDisplayName(pItem);
        g_pCGInterface->ShowSystemMessageFormat(SYSMSG_ITEM,
            g_TextStringManager.GetText(L"UIIT_MSG_STATE_GET_ITEM_EXPENDABLE")->c_str(), pszName, nCount);
    }

    // "UIIT_MSG_STATE_GET_ITEM_NONEXPENDABLE": the item gained.
    void ShowGotNonExpendableItem(CSOItem* pItem)
    {
        const wchar_t* pszName = ItemDisplayName(pItem);
        g_pCGInterface->ShowSystemMessageFormat(SYSMSG_ITEM,
            g_TextStringManager.GetText(L"UIIT_MSG_STATE_GET_ITEM_NONEXPENDABLE")->c_str(), pszName);
    }

    // The equip sound of the item's kind.
    void PlayEquipSound(CSOItem* pItem)
    {
        g_pSoundBody->PlayNamedDispatchedSound(L"snd_equip", pItem->GetRefObjData()->wTypeBits, NULL);
    }

    // The player mini info redraws its portrait and the interface re-counts its windows (after an
    // equipment or avatar change).
    void RefreshAfterEquipmentChange()
    {
        static_cast<CIFPlayerMiniInfo*>(g_pCGInterface->GetChildById(CONTROL_PLAYER_MINI_INFO))->MarkPortraitDirty();
        g_pCGInterface->UpdateCachedIndex();
    }

    // The set-item tracker of the local player's model.
    CCObjCharacter* LocalPlayerModel()
    {
        return static_cast<CCObjCharacter*>(g_pLocalPlayer->m_pAnimation);
    }

    // The inventory page of the COS window when it shows pCos (NULL otherwise).
    CIFCOSInventory* ShownCosInventory(DWORD dwCosId)
    {
        CIFCOS* pCosWnd = static_cast<CIFCOS*>(InterfaceWindow(CONTROL_COS));
        if ( !pCosWnd )
            return NULL;
        DWORD dwShownId = 0;
        if ( *pCosWnd->GetCosId(&dwShownId) != dwCosId )
            return NULL;
        return pCosWnd->GetInventoryWnd();
    }

    // The underbar's shortcuts follow a moved inventory / equipment slot.
    void RemapShortcuts(CNIFUnderMenuBar* pUnderBar, BYTE byOldKind, BYTE byOldSlot, BYTE byNewKind, BYTE byNewSlot,
                        char bUseNewSlot)
    {
        pUnderBar->RemapShortcutReferences(byOldKind, byOldSlot, byNewKind, byNewSlot, bUseNewSlot);
    }

    // The word event window takes the letter item (by its code name) in / out.
    void AddEventLetter(CSOItem* pItem)
    {
        static_cast<CNIFEventWord*>(g_NInterfaceResource.GetInterface(NIF_EVENT_WORD))
            ->AddLetterByCodeName(pItem->GetRefObjData()->strCodeName);
    }
    void RemoveEventLetter(CSOItem* pItem)
    {
        static_cast<CNIFEventWord*>(g_NInterfaceResource.GetInterface(NIF_EVENT_WORD))
            ->RemoveLetterByCodeName(pItem->GetRefObjData()->strCodeName);
    }

    // A package item bought from a shop / the mall: its stack (and validity) from the matching scrap
    // record of the package. The count of the scrap is used unless the package holds a single
    // expendable without one (then the answer's quantity). bMallItem: a time-limited COS item of the
    // mall gets no amount (-1). The inlined scrap loops of the cases 15 -> 70 and 167 -> 70.
    void ApplyPackageScrapCounts(CSOPackageItem* pPackage, CSOItem* pItem, int nQuantity, bool bMallItem)
    {
        LVector<CRefScrapOfPackageItemData*>::Type* pScraps = pPackage->GetPackage()->GetItems();
        for ( LVector<CRefScrapOfPackageItemData*>::Type::iterator it = pScraps->begin(); it != pScraps->end(); ++it )
        {
            SRefScrapOfPackageItemData* pScrap = &(*it)->m_Data;
            if ( pItem->GetRefObjData()->dwID != (DWORD)pScrap->nScrapItemID )
                continue;
            const int nScrapCount = pScrap->nB;
            if ( !pPackage->HasSeveralItems() && IsExpendableItem(pItem) && nScrapCount <= 0 )
            {
                if ( nQuantity == 0 )
                {
                    pItem->m_bValid = 0;
                    continue;
                }
                pItem->m_bValid = 1;
                pItem->SetQuantity(nQuantity);
                continue;
            }
            if ( bMallItem && STypeID(pItem->GetRefObjData()->wTypeBits).IsTypeId_3_2_3_1() )
                pItem->m_dwGoldAmount = (DWORD)-1;
            if ( IsExpendableItem(pItem) )
            {
                pItem->m_bValid = nScrapCount != 0;
                pItem->SetQuantity(nScrapCount);
            }
            else
            {
                pItem->m_bValid = nQuantity != 0;
                pItem->SetQuantity(1);
            }
        }
    }
}

// 0x87B770 (__usercall: esi pSrc, edi pDst, the count on the stack): move nCount pieces of the slot
// copy pSrc onto the slot copy pDst. The same stack-able item with the same rental terms stacks up to
// the record's maximum (the rest stays in pSrc, or the counts are swapped when pDst was full); a part of
// a stack moves into an empty pDst; anything else swaps the two.
void CNetProcessIn::MergeInventoryItemStacks(CSOItem* pSrc, CSOItem* pDst, int nCount)
{
    SRentItemRecord* pSrcRent = pSrc->GetRentInfo();
    SRentItemRecord* pDstRent = pDst->GetRentInfo();
    if ( pSrc->IsSameItem(pDst) && IsExpendableItem(pSrc) && pSrcRent->IsSameTerms(*pDstRent) )
    {
        if ( !pSrc->m_bValid && !BSAssertDialog(ASSERT_LINE_MERGE_VALID, kInnerSourceFile, kMergeValid) )
            __debugbreak();
        if ( !pDst->m_bValid )
            pDst->SetQuantity(0);
        if ( !pSrc->IsSameItem(pDst) && !BSAssertDialog(ASSERT_LINE_MERGE_SAME, kInnerSourceFile, kMergeSameItem) )
            __debugbreak();
        const int nMax = (int)pSrc->GetRefObjData()->dwExt1C0;     // the stack size
        if ( pSrc->GetRefObjData()->wTypeBits != pDst->GetRefObjData()->wTypeBits
             && !BSAssertDialog(ASSERT_LINE_MERGE_TYPE, kInnerSourceFile, kMergeSameType) )
            __debugbreak();
        const int nTotal = (int)(pDst->GetOverlapCount() + pSrc->GetOverlapCount());
        if ( nTotal > 2 * nMax )
        {
            // (The wide code name goes to a narrow %s in the original.)
            if ( !BSAssertDialog(ASSERT_LINE_MERGE_TOTAL, kInnerSourceFile, kMergeTotal,
                                 pSrc->GetRefObjData()->strCodeName.c_str(), pSrc->GetOverlapCount(),
                                 pDst->GetOverlapCount(), nMax) )
                __debugbreak();
        }
        if ( nTotal <= nMax )
        {
            pDst->SetQuantity(nTotal);
            pSrc->m_bValid = 0;
            pDst->m_bValid = 1;
        }
        else if ( (int)pDst->GetOverlapCount() == nMax )
        {
            pDst->SetQuantity(pSrc->GetOverlapCount());
            pSrc->SetQuantity(nMax);
        }
        else
        {
            pDst->SetQuantity(nMax);
            pSrc->SetQuantity(nTotal - nMax);
        }
    }
    else if ( IsExpendableItem(pSrc) && (int)pSrc->GetOverlapCount() != nCount && !pDst->m_bValid )
    {
        pSrc->SetQuantity(pSrc->GetOverlapCount() - nCount);
        *pDst = *pSrc;
        pDst->SetQuantity(nCount);
    }
    else
    {
        CSOItem swap(*pSrc);
        *pSrc = *pDst;
        *pDst = swap;
    }
}

// 0x87BA20 (stdcall): one move of the item move answer, from the slot area byFrom into byTo (the
// SItemOperation::AREA_* window ids of GetContainerKinds). Every area pair updates its windows from
// stack copies of the slots (MergeInventoryItemStacks), shows the pick-up messages, follows the
// shortcuts and plays the equip sound. nIndex: the bought piece of a package (shop / mall purchases).
void CNetProcessIn::ApplyItemMove(CMsgStreamBuffer* pMsg, SItemOperation* pOp, BYTE byFrom, BYTE byTo, int nIndex)
{
    CIFEquipment* pEquipment = g_pCGInterface->GetMainPopup()->GetEquipment();
    CIFInventory* pInventory = g_pCGInterface->GetMainPopup()->GetInventory();
    CIFStoreForPackage* pStore = SpecialtyStore();
    CIFStorageRoom* pStorage = static_cast<CIFStorageRoom*>(InterfaceWindow(CONTROL_STORAGE));
    CIFStorageRoom* pGuildStorage = static_cast<CIFStorageRoom*>(InterfaceWindow(CONTROL_GUILD_STORAGE));
    CIFExchange* pExchange = static_cast<CIFExchange*>(InterfaceWindow(CONTROL_EXCHANGE));
    CNIFUnderMenuBar* pUnderBar = static_cast<CNIFUnderMenuBar*>(g_NInterfaceResource.GetInterface(NIF_UNDER_MENU_BAR));
    SItemOperation& op = *pOp;
    const int nQuantity = (short)op.wQuantity;

    switch ( byFrom )
    {
    case SItemOperation::AREA_GROUND:
    case SItemOperation::AREA_3:
        if ( byTo == SItemOperation::AREA_INVENTORY )
        {
            if ( op.bySlotTo == SLOT_GOLD )
            {
                DWORD dwGold = 0;
                pMsg->ReadBytes(&dwGold, sizeof(dwGold));
                g_pCGInterface->ShowSystemMessageFormat(SYSMSG_ITEM,
                    g_TextStringManager.GetText(L"UIIT_MSG_STATE_GAIN_GOLD")->c_str(), dwGold);
                return;
            }
            if ( !op.vecSlotCounts.empty() )
            {
                // Several stacks changed at once: their counts (0: the slot is emptied).
                for ( BYTE i = 0; i < op.vecSlotCounts.size(); ++i )
                {
                    const BYTE bySlot = (BYTE)(op.vecSlotCounts.at(i).bySlot - EQUIPMENT_SLOT_COUNT);
                    CSOItem* pSlotItem = pInventory->GetItemAt(bySlot);
                    if ( !pSlotItem->m_bValid )
                        continue;
                    if ( op.vecSlotCounts.at(i).wCount )
                        pSlotItem->SetQuantity(op.vecSlotCounts.at(i).wCount);
                    else
                        pSlotItem->m_bValid = 0;
                    pInventory->RefreshSlot(bySlot, pSlotItem);
                    RemapShortcuts(pUnderBar, SItemOperation::AREA_INVENTORY, bySlot, 0, 0, 0);
                }
                return;
            }
            const BYTE byInvSlot = (BYTE)(op.bySlotTo - EQUIPMENT_SLOT_COUNT);
            CSOItem* pSlotItem = pInventory->GetItemAt(byInvSlot);
            if ( pSlotItem->m_bValid && IsExpendableItem(pSlotItem) )
            {
                // More of a stack: the answer carries the new count.
                CSOItem item;
                item.Read(pMsg, 1);
                const int nGained = (int)(item.GetOverlapCount() - pSlotItem->GetOverlapCount());
                pSlotItem->SetQuantity(item.GetOverlapCount());
                if ( byFrom == SItemOperation::AREA_GROUND )
                    ShowGotExpendableItem(&item, nGained);
            }
            else
            {
                CSOItem item;
                item.Read(pMsg, 1);
                pInventory->RefreshSlot(byInvSlot, &item);
                SItemRecord* pRecord = g_GlobalDataManager.GetItemData(item.GetRefItemId());
                if ( !IsExpendableItem(&item)
                     || (pRecord->IsTypeId_3_3_13_15() && (pRecord->adwParamType[5] & 2)) )
                    ShowGotNonExpendableItem(&item);
                else
                    ShowGotExpendableItem(&item, item.GetOverlapCount());
            }
            AddEventLetter(pSlotItem);
            return;
        }
        if ( byTo != SItemOperation::AREA_COS )
            return;
        {
            const BYTE byCosSlot = op.bySlotTo;
            const DWORD dwCosId = op.dwCosId;
            SCOSInfo* pCos = g_pLocalPlayer->GetCosDataMgr()->FindCos(dwCosId);
            CSOItem* pSlotItem = pCos ? pCos->GetInventorySlotByIndex(byCosSlot) : NULL;
            if ( pSlotItem && pSlotItem->m_bValid && IsExpendableItem(pSlotItem) )
            {
                CSOItem item;
                item.Read(pMsg, 1);
                if ( item.m_bValid )
                {
                    const int nGained = (int)(item.GetOverlapCount() - pSlotItem->GetOverlapCount());
                    pSlotItem->SetQuantity(item.GetOverlapCount());
                    if ( byFrom == SItemOperation::AREA_GROUND )
                        ShowGotExpendableItem(&item, nGained);
                }
                return;
            }
            CSOItem item;
            item.Read(pMsg, 1);
            if ( !item.m_bValid )
                return;
            pCos = g_pLocalPlayer->GetCosDataMgr()->FindCos(dwCosId);
            if ( !pCos )
                return;
            pCos->SetInventorySlotByIndex(byCosSlot, &item);
            if ( CIFCOSInventory* pCosInventory = ShownCosInventory(dwCosId) )
                pCosInventory->RefreshSlotByIndex(byCosSlot, true);
            if ( byFrom != SItemOperation::AREA_GROUND )
                return;
            if ( IsExpendableItem(&item) )
                ShowGotExpendableItem(&item, item.GetOverlapCount());
            else
                ShowGotNonExpendableItem(&item);
        }
        return;

    case SItemOperation::AREA_NPC_SHOP:
        if ( byTo == SItemOperation::AREA_INVENTORY )
        {
            // The bought piece nIndex of the package is filled in place and shown in the slot.
            const BYTE byInvSlot = (BYTE)(op.bySlotTo - EQUIPMENT_SLOT_COUNT);
            CSOPackageItem* pPackage = pStore->GetGoodsSlot(op.by002, op.bySlotFrom / STORE_TAB_SLOTS,
                                                            op.bySlotFrom % STORE_TAB_SLOTS);
            CSOItem* pItem = pPackage->GetItems()->at(nIndex);
            pItem->ReadRentInfo(pMsg);
            ApplyPackageScrapCounts(pPackage, pItem, nQuantity, false);
            pItem->SetDurability(pItem->GetStats()->nDurability);
            pItem->SetRefItemId(pItem->GetRefItemId());
            pInventory->RefreshSlot(byInvSlot, pItem);
            PlayEquipSound(pItem);
            return;
        }
        if ( byTo == SItemOperation::AREA_COS )
        {
            // Specialty goods bought into the trade COS: a copy of the piece, named after the buyer.
            const BYTE byCosSlot = op.bySlotTo;
            CSOPackageItem* pPackage = pStore->GetGoodsSlot(op.by002, op.bySlotFrom / STORE_TAB_SLOTS,
                                                            op.bySlotFrom % STORE_TAB_SLOTS);
            CSOItem item(*pPackage->GetItems()->at(nIndex));
            LVector<CRefScrapOfPackageItemData*>::Type* pScraps = pPackage->GetPackage()->GetItems();
            for ( LVector<CRefScrapOfPackageItemData*>::Type::iterator it = pScraps->begin(); it != pScraps->end(); ++it )
            {
                SRefScrapOfPackageItemData* pScrap = &(*it)->m_Data;
                if ( item.GetRefObjData()->dwID != (DWORD)pScrap->nScrapItemID )
                    continue;
                const int nScrapCount = pScrap->nB;
                if ( pPackage->HasSeveralItems() || !IsExpendableItem(&item) || nScrapCount != 0 )
                {
                    item.m_bValid = 1;
                    item.SetQuantity(nScrapCount);
                }
                else if ( nQuantity )
                {
                    item.m_bValid = 1;
                    item.SetQuantity(nQuantity);
                }
                else
                {
                    item.m_bValid = 0;
                }
            }
            item.SetDurability(item.GetStats()->nDurability);
            item.SetRefItemId(item.GetRefItemId());
            item.SetExtraText(g_pLocalPlayer->GetCharName());
            const DWORD dwCosId = op.dwCosId;
            if ( SCOSInfo* pCos = g_pLocalPlayer->GetCosDataMgr()->FindCos(dwCosId) )
            {
                pCos->SetInventorySlotByIndex(byCosSlot, &item);
                if ( CIFCOSInventory* pCosInventory = ShownCosInventory(dwCosId) )
                {
                    pCosInventory->RefreshSlotByIndex(byCosSlot, true);
                    pCos->SetInventoryFlag(1);
                }
            }
            if ( CIFWnd* pDeal = InterfaceWindow(CONTROL_SPECIALTY_DEAL) )
            {
                BSDebugOutput(kChangeSlotBought, nQuantity);
                static_cast<CIFSpecialtyDeal*>(pDeal)->AddDealCount(nQuantity);
            }
            PlayEquipSound(&item);
            DWORD dwDropped = 0;
            pMsg->ReadBytes(&dwDropped, sizeof(dwDropped));
            return;
        }
        if ( !BSAssertDialog(ASSERT_LINE_SHOP_TARGET, kInnerSourceFile, kAssertZero) )
            __debugbreak();
        return;

    case SItemOperation::AREA_STORAGE:
        if ( byTo == SItemOperation::AREA_STORAGE )
        {
            const int nFromPage = op.bySlotFrom / STORAGE_TAB_SLOTS;
            const int nFromIndex = op.bySlotFrom % STORAGE_TAB_SLOTS;
            const int nToPage = op.bySlotTo / STORAGE_TAB_SLOTS;
            const int nToIndex = op.bySlotTo % STORAGE_TAB_SLOTS;
            if ( !pStorage->GetItem(nFromPage, nFromIndex)
                 && !BSAssertDialog(ASSERT_LINE_STORAGE_FROM, kInnerSourceFile, kStorageToStorage, nFromPage, nFromIndex) )
                __debugbreak();
            if ( !pStorage->GetItem(nToPage, nToIndex)
                 && !BSAssertDialog(ASSERT_LINE_STORAGE_TO, kInnerSourceFile, kStorageFromStorage, nToPage, nToIndex) )
                __debugbreak();
            CSOItem fromItem(*pStorage->GetItem(nFromPage, nFromIndex));
            CSOItem toItem(*pStorage->GetItem(nToPage, nToIndex));
            MergeInventoryItemStacks(&fromItem, &toItem, nQuantity);
            pStorage->SetItem(nFromPage, nFromIndex, &fromItem);
            pStorage->SetItem(nToPage, nToIndex, &toItem);
            return;
        }
        if ( byTo != SItemOperation::AREA_INVENTORY )
            return;
        if ( op.byOperation == ITEM_OP_STORAGE_GOLD_OUT )
        {
            if ( pStorage->m_n64Gold < op.payment.allPrice[GOLD_DEVICE]
                 && !BSAssertDialog(ASSERT_LINE_STORAGE_GOLD, kInnerSourceFile, kStorageGold) )
                __debugbreak();
            pStorage->SetGold(pStorage->m_n64Gold - op.payment.allPrice[GOLD_DEVICE]);
            return;
        }
        if ( op.byOperation != ITEM_OP_STORAGE_TO_INV )
            return;
        {
            const int nPage = op.bySlotFrom / STORAGE_TAB_SLOTS;
            const int nIndex2 = op.bySlotFrom % STORAGE_TAB_SLOTS;
            const BYTE byInvSlot = (BYTE)(op.bySlotTo - EQUIPMENT_SLOT_COUNT);
            CSOItem* pStored = pStorage->GetItem(nPage, nIndex2);
            CSOItem* pSlotItem = pInventory->GetItemAt(byInvSlot);
            if ( !pStored && !BSAssertDialog(ASSERT_LINE_STORAGE_TO_INV, kInnerSourceFile, kStorageToInventory, nPage, nIndex2) )
                __debugbreak();
            if ( !pSlotItem && !BSAssertDialog(ASSERT_LINE_STORAGE_INV_SLOT, kInnerSourceFile, kInventoryFromStorage, byInvSlot) )
                __debugbreak();
            CSOItem fromItem(*pStored);
            CSOItem toItem(*pSlotItem);
            MergeInventoryItemStacks(&fromItem, &toItem, fromItem.GetOverlapCount());
            pStorage->SetItem(nPage, nIndex2, &fromItem);
            pInventory->RefreshSlot(byInvSlot, &toItem);
        }
        return;

    case SItemOperation::AREA_EXCHANGE:
        return;

    case SItemOperation::AREA_SOLD_ITEMS:
        if ( byTo == SItemOperation::AREA_INVENTORY )
        {
            // A sold item bought back.
            const BYTE byInvSlot = (BYTE)(op.bySlotTo - EQUIPMENT_SLOT_COUNT);
            CSOItem* pItem = g_pCGInterface->GetTransientItem(op.by010);
            if ( nQuantity )
            {
                pItem->m_bValid = 1;
                pItem->SetQuantity(nQuantity);
            }
            else
            {
                pItem->m_bValid = 0;
            }
            pItem->SetRefItemId(pItem->GetRefItemId());
            pInventory->RefreshSlot(byInvSlot, pItem);
            PlayEquipSound(pItem);
        }
        return;

    case SItemOperation::AREA_INVENTORY:
    {
        const BYTE byInvSlot = (BYTE)(op.bySlotFrom - EQUIPMENT_SLOT_COUNT);
        switch ( byTo )
        {
        case SItemOperation::AREA_GROUND:
        case SItemOperation::AREA_3:
        {
            // Dropped / given away: the slot is emptied.
            CSOItem item(*pInventory->GetItemAt(byInvSlot));
            item.SetQuantity(0);
            item.m_bValid = 0;
            pInventory->RefreshSlot(byInvSlot, &item);
            RemapShortcuts(pUnderBar, SItemOperation::AREA_INVENTORY, byInvSlot, 0, 0, 0);
            if ( item.GetRefObjData() )
                RemoveEventLetter(&item);
            if ( byTo == SItemOperation::AREA_3 && op.by008 == SKILL_WITHDRAWAL_ITEM_KIND
                 && InterfaceWindow(CONTROL_SKILL_WITHDRAWAL) )
                static_cast<CIFSkillWithdrawal*>(InterfaceWindow(CONTROL_SKILL_WITHDRAWAL))->OnConfirm();
            return;
        }
        case SItemOperation::AREA_NPC_SHOP:
        {
            // Sold: nQuantity pieces leave the stack.
            CSOItem item(*pInventory->GetItemAt(byInvSlot));
            if ( nQuantity == (int)item.GetOverlapCount() )
                item.m_bValid = 0;
            else
                item.SetQuantity(item.GetOverlapCount() - nQuantity);
            pInventory->RefreshSlot(byInvSlot, &item);
            RemapShortcuts(pUnderBar, SItemOperation::AREA_INVENTORY, byInvSlot, 0, 0, 0);
            if ( item.GetRefObjData() )
                RemoveEventLetter(&item);
            return;
        }
        case SItemOperation::AREA_STORAGE:
        {
            if ( op.byOperation == ITEM_OP_STORAGE_GOLD_IN )
            {
                pStorage->SetGold(pStorage->m_n64Gold + op.payment.allPrice[GOLD_DEVICE]);
                return;
            }
            if ( op.byOperation != ITEM_OP_INV_TO_STORAGE )
                return;
            const int nPage = op.bySlotTo / STORAGE_TAB_SLOTS;
            const int nIndex2 = op.bySlotTo % STORAGE_TAB_SLOTS;
            CSOItem fromItem(*pInventory->GetItemAt(byInvSlot));
            CSOItem toItem(*pStorage->GetItem(nPage, nIndex2));
            MergeInventoryItemStacks(&fromItem, &toItem, fromItem.GetOverlapCount());
            pInventory->RefreshSlot(byInvSlot, &fromItem);
            pStorage->SetItem(nPage, nIndex2, &toItem);
            RemapShortcuts(pUnderBar, SItemOperation::AREA_INVENTORY, byInvSlot, 0, 0, 0);
            return;
        }
        case SItemOperation::AREA_EXCHANGE:
            if ( op.byOperation == ITEM_OP_EXCHANGE_GOLD )
                pExchange->SetPartnerGold(op.payment.allPrice[GOLD_DEVICE]);
            return;
        case SItemOperation::AREA_INVENTORY:
        {
            const BYTE byToSlot = (BYTE)(op.bySlotTo - EQUIPMENT_SLOT_COUNT);
            CSOItem fromItem(*pInventory->GetItemAt(byInvSlot));
            CSOItem toItem(*pInventory->GetItemAt(byToSlot));
            // The shortcuts follow onto the target when the whole stack joins it.
            char bStacked = 0;
            if ( fromItem.m_bValid && toItem.m_bValid && fromItem.IsSameItem(&toItem) && IsExpendableItem(&fromItem)
                 && (int)toItem.GetOptLevel() + (int)fromItem.GetOverlapCount()
                        <= (int)fromItem.GetRefObjData()->dwExt1C0 )
                bStacked = 1;
            MergeInventoryItemStacks(&fromItem, &toItem, nQuantity);
            pInventory->RefreshSlot(byInvSlot, &fromItem);
            pInventory->RefreshSlot(byToSlot, &toItem);
            RemapShortcuts(pUnderBar, SItemOperation::AREA_INVENTORY, byInvSlot, SItemOperation::AREA_INVENTORY,
                           byToSlot, bStacked);
            PlayEquipSound(&toItem);
            return;
        }
        case SItemOperation::AREA_EQUIPMENT:
        {
            const BYTE byEquipSlot = op.bySlotTo;
            CSOItem fromItem(*pInventory->GetItemAt(byInvSlot));
            CSOItem toItem(*pEquipment->GetEquipSlotObject(byEquipSlot));
            if ( fromItem.m_bValid )
            {
                SItemRecord* pRecord = fromItem.GetRefObjData();
                if ( STypeID(pRecord->wTypeBits).IsAccessory() )
                {
                    if ( toItem.m_bValid )
                        LocalPlayerModel()->RemoveEquipmentSetSlot(byEquipSlot, toItem.GetRefObjData()->dwID);
                    LocalPlayerModel()->AddEquipmentSetSlot(byEquipSlot, pRecord->dwID);
                }
            }
            CIFSlotWithHelp::s_bRefreshHoverTooltip = TRUE;
            pEquipment->SetAvatarMode(0);
            pEquipment->UpdateEquipSlot(byEquipSlot, &fromItem);
            pInventory->RefreshSlot(byInvSlot, &toItem);
            RemapShortcuts(pUnderBar, SItemOperation::AREA_INVENTORY, byInvSlot, SItemOperation::AREA_EQUIPMENT,
                           byEquipSlot, 0);
            const STypeID type(fromItem.GetRefObjData()->wTypeBits);
            if ( !type.IsAccessory() && fromItem.GetRefObjData()->IsEquipment() && !type.IsTypeId_3_1_7()
                 && (int)fromItem.GetDurability() <= DURABILITY_DANGER )
                g_pSoundBody->PlayUiSound(L"snd_eqdanger");
            PlayEquipSound(&fromItem);
            pEquipment->UpdatePreviewModel();
            RefreshAfterEquipmentChange();
            return;
        }
        case SItemOperation::AREA_AVATAR:
        {
            const BYTE byAvatarSlot = op.bySlotTo;
            CSOItem fromItem(*pInventory->GetItemAt(byInvSlot));
            CSOItem toItem(*pEquipment->GetAvatarSlotItem(byAvatarSlot));
            pEquipment->SetAvatarMode(1);
            pEquipment->SetAvatarSlotItem(byAvatarSlot, &fromItem);
            pInventory->RefreshSlot(byInvSlot, &toItem);
            RemapShortcuts(pUnderBar, SItemOperation::AREA_INVENTORY, byInvSlot, SItemOperation::AREA_AVATAR,
                           byAvatarSlot, 0);
            PlayEquipSound(&fromItem);
            pEquipment->UpdatePreviewModel();
            RefreshAfterEquipmentChange();
            return;
        }
        case SItemOperation::AREA_COS:
        {
            SCOSInfo* pCos = g_pLocalPlayer->GetCosDataMgr()->FindCos(op.dwObjectId);
            if ( !pCos || op.byOperation != ITEM_OP_INV_TO_COS )
                return;
            const int nPage = op.bySlotTo / COS_PAGE_SLOTS;
            const int nIndex2 = op.bySlotTo % COS_PAGE_SLOTS;
            CSOItem fromItem(*pInventory->GetItemAt(byInvSlot));
            CSOItem toItem(*pCos->GetInventorySlot(nPage, nIndex2));
            MergeInventoryItemStacks(&fromItem, &toItem, fromItem.GetOverlapCount());
            pInventory->RefreshSlot(byInvSlot, &fromItem);
            pCos->SetInventorySlot(nPage, nIndex2, &toItem);
            RemapShortcuts(pUnderBar, SItemOperation::AREA_INVENTORY, byInvSlot, 0, 0, 0);
            if ( CIFCOSInventory* pCosInventory = ShownCosInventory(pCos->dwCosId) )
                pCosInventory->RefreshSlot(nPage, nIndex2, true);
            return;
        }
        case SItemOperation::AREA_GUILD_STORAGE:
        {
            if ( op.byOperation == ITEM_OP_GUILD_GOLD_IN )
            {
                pGuildStorage->SetGold(pGuildStorage->m_n64Gold + op.payment.allPrice[GOLD_DEVICE]);
                return;
            }
            if ( op.byOperation != ITEM_OP_INV_TO_GUILD )
                return;
            const int nPage = op.bySlotTo / STORAGE_TAB_SLOTS;
            const int nIndex2 = op.bySlotTo % STORAGE_TAB_SLOTS;
            CSOItem fromItem(*pInventory->GetItemAt(byInvSlot));
            CSOItem toItem(*pGuildStorage->GetItem(nPage, nIndex2));
            MergeInventoryItemStacks(&fromItem, &toItem, fromItem.GetOverlapCount());
            pInventory->RefreshSlot(byInvSlot, &fromItem);
            pGuildStorage->SetItem(nPage, nIndex2, &toItem);
            RemapShortcuts(pUnderBar, SItemOperation::AREA_INVENTORY, byInvSlot, 0, 0, 0);
            return;
        }
        default:
            if ( !BSAssertDialog(ASSERT_LINE_INV_TARGET, kInnerSourceFile, kAssertZero) )
                __debugbreak();
            return;
        }
    }

    case SItemOperation::AREA_EQUIPMENT:
    {
        const BYTE byEquipSlot = op.bySlotFrom;
        switch ( byTo )
        {
        case SItemOperation::AREA_GROUND:
        case SItemOperation::AREA_3:
        {
            CSOItem item(*pEquipment->GetEquipSlotObject(byEquipSlot));
            SItemRecord* pRecord = item.GetRefObjData();
            if ( STypeID(pRecord->wTypeBits).IsAccessory() )
                LocalPlayerModel()->RemoveEquipmentSetSlot(byEquipSlot, pRecord->dwID);
            CIFSlotWithHelp::s_bRefreshHoverTooltip = TRUE;
            if ( nQuantity == (int)item.GetOverlapCount() || nQuantity == 0 )
            {
                item.SetQuantity(0);
                item.m_bValid = 0;
            }
            else
            {
                item.SetQuantity(item.GetOverlapCount() - nQuantity);
            }
            pEquipment->UpdateEquipSlot(byEquipSlot, &item);
            pEquipment->UpdatePreviewModel();
            RefreshAfterEquipmentChange();
            RemapShortcuts(pUnderBar, SItemOperation::AREA_EQUIPMENT, byEquipSlot, 0, 0, 0);
            PlayEquipSound(&item);
            return;
        }
        case SItemOperation::AREA_INVENTORY:
        {
            const BYTE byInvSlot = (BYTE)(op.bySlotTo - EQUIPMENT_SLOT_COUNT);
            CSOItem fromItem(*pEquipment->GetEquipSlotObject(byEquipSlot));
            CSOItem toItem(*pInventory->GetItemAt(byInvSlot));
            pInventory->RefreshSlot(byInvSlot, &fromItem);
            pEquipment->UpdateEquipSlot(byEquipSlot, &toItem);
            pEquipment->UpdatePreviewModel();
            SItemRecord* pRecord = fromItem.GetRefObjData();
            if ( STypeID(pRecord->wTypeBits).IsAccessory() )
                LocalPlayerModel()->RemoveEquipmentSetSlot(byEquipSlot, pRecord->dwID);
            CIFSlotWithHelp::s_bRefreshHoverTooltip = TRUE;
            RefreshAfterEquipmentChange();
            RemapShortcuts(pUnderBar, SItemOperation::AREA_EQUIPMENT, byEquipSlot, SItemOperation::AREA_INVENTORY,
                           byInvSlot, 0);
            PlayEquipSound(&fromItem);
            // A job suit taken off may not be worn again for 10 minutes.
            if ( STypeID(fromItem.GetRefObjData()->wTypeBits).IsJobSuit() )
                g_pCGInterface->AddReuseDelayByType(REUSE_DELAY_JOB_SUIT, JOB_SUIT_DELAY_MS, NULL);
            return;
        }
        case SItemOperation::AREA_EQUIPMENT:
            if ( !BSAssertDialog(ASSERT_LINE_EQUIP_TO_EQUIP, kInnerSourceFile, kAssertZero) )
                __debugbreak();
            return;
        default:
            if ( !BSAssertDialog(ASSERT_LINE_EQUIP_TARGET, kInnerSourceFile, kAssertZero) )
                __debugbreak();
            return;
        }
    }

    case SItemOperation::AREA_AVATAR:
        if ( byTo == SItemOperation::AREA_INVENTORY )
        {
            const BYTE byAvatarSlot = op.bySlotFrom;
            const BYTE byInvSlot = (BYTE)(op.bySlotTo - EQUIPMENT_SLOT_COUNT);
            CSOItem slotItem(*pInventory->GetItemAt(byInvSlot));
            CSOItem avatarItem(*pEquipment->GetAvatarSlotItem(byAvatarSlot));
            pInventory->RefreshSlot(byInvSlot, &avatarItem);
            RemapShortcuts(pUnderBar, SItemOperation::AREA_AVATAR, byAvatarSlot, SItemOperation::AREA_INVENTORY,
                           byInvSlot, 0);
            pEquipment->SetAvatarSlotItem(byAvatarSlot, &slotItem);
            PlayEquipSound(&avatarItem);
            pEquipment->UpdatePreviewModel();
            RefreshAfterEquipmentChange();
        }
        return;

    case SItemOperation::AREA_NPC_STORAGE:
        if ( byTo == SItemOperation::AREA_STORAGE )
        {
            CIFStorageRoom* pNpcStorage = static_cast<CIFStorageRoom*>(
                static_cast<CIF_NPCWindow*>(g_pCGInterface->GetNpcWindow())->FindStorageWindow(op.wStorageServerId));
            const int nFromPage = op.bySlotFrom / STORAGE_TAB_SLOTS;
            const int nFromIndex = op.bySlotFrom % STORAGE_TAB_SLOTS;
            const int nToPage = op.bySlotTo / STORAGE_TAB_SLOTS;
            const int nToIndex = op.bySlotTo % STORAGE_TAB_SLOTS;
            CSOItem fromItem(*pNpcStorage->GetItem(nFromPage, nFromIndex));
            CSOItem toItem(*pStorage->GetItem(nToPage, nToIndex));
            MergeInventoryItemStacks(&fromItem, &toItem, fromItem.GetOverlapCount());
            pNpcStorage->SetItem(nFromPage, nFromIndex, &fromItem);
            pStorage->SetItem(nToPage, nToIndex, &toItem);
        }
        return;

    case SItemOperation::AREA_COS:
        switch ( byTo )
        {
        case SItemOperation::AREA_GROUND:
        case SItemOperation::AREA_3:
        {
            SCOSInfo* pCos = g_pLocalPlayer->GetCosDataMgr()->FindCos(op.dwObjectId);
            if ( !pCos )
                return;
            const BYTE byCosSlot = op.bySlotFrom;
            CSOItem item(*pCos->GetInventorySlotByIndex(byCosSlot));
            item.SetQuantity(0);
            item.m_bValid = 0;
            pCos->SetInventorySlotByIndex(byCosSlot, &item);
            if ( CIFCOSInventory* pCosInventory = ShownCosInventory(pCos->dwCosId) )
                pCosInventory->RefreshSlotByIndex(byCosSlot, true);
            return;
        }
        case SItemOperation::AREA_NPC_SHOP:
        {
            // Specialty goods sold from the trade COS (one by one while the COS window sells all).
            SCOSInfo* pCos = g_pLocalPlayer->GetCosDataMgr()->FindCos(op.dwCosId);
            if ( !pCos )
                return;
            const BYTE byCosSlot = op.bySlotFrom;
            CSOItem* pSlotItem = pCos->GetInventorySlotByIndex(byCosSlot);
            if ( !pSlotItem && !BSAssertDialog(ASSERT_LINE_COS_SELL, kInnerSourceFile, kCosToStorage, byCosSlot) )
                __debugbreak();
            CSOItem item(*pSlotItem);
            if ( nQuantity == (int)item.GetOverlapCount() )
                item.m_bValid = 0;
            else
                item.SetQuantity(item.GetOverlapCount() - nQuantity);
            pCos->SetInventorySlotByIndex(byCosSlot, &item);
            CIFCOS* pCosWnd = static_cast<CIFCOS*>(InterfaceWindow(CONTROL_COS));
            // BUG(CL-1957): the original reads the inventory page of the COS window before it checks
            // that the window exists (a NULL window crashes here).
            CIFCOSInventory* pCosInventory = pCosWnd ? pCosWnd->GetInventoryWnd() : NULL;
            DWORD dwShownId = 0;
            if ( pCosWnd && *pCosWnd->GetCosId(&dwShownId) == pCos->dwCosId && pCosInventory )
            {
                pCosInventory->RefreshSlotByIndex(byCosSlot, true);
                if ( pCosInventory->IsSellingAll() )
                {
                    BSDebugOutput(kAckSellAll, byCosSlot, nQuantity);
                    pCosInventory->SellNextItem();
                    return;
                }
            }
            if ( CIFWnd* pDeal = InterfaceWindow(CONTROL_SPECIALTY_DEAL) )
            {
                BSDebugOutput(kChangeSlotSold, nQuantity);
                static_cast<CIFSpecialtyDeal*>(pDeal)->AddDealCount(nQuantity);
            }
            return;
        }
        case SItemOperation::AREA_INVENTORY:
        {
            SCOSInfo* pCos = g_pLocalPlayer->GetCosDataMgr()->FindCos(op.dwObjectId);
            if ( !pCos || op.byOperation != ITEM_OP_COS_TO_INV )
                return;
            const int nPage = op.bySlotFrom / COS_PAGE_SLOTS;
            const int nIndex2 = op.bySlotFrom % COS_PAGE_SLOTS;
            const BYTE byInvSlot = (BYTE)(op.bySlotTo - EQUIPMENT_SLOT_COUNT);
            CSOItem* pCosItem = pCos->GetInventorySlot(nPage, nIndex2);
            CSOItem* pSlotItem = pInventory->GetItemAt(byInvSlot);
            if ( !pCosItem && !BSAssertDialog(ASSERT_LINE_COS_TO_INV, kInnerSourceFile, kCosToInventory, nPage, nIndex2) )
                __debugbreak();
            if ( !pSlotItem && !BSAssertDialog(ASSERT_LINE_COS_INV_SLOT, kInnerSourceFile, kInventoryFromCos, byInvSlot) )
                __debugbreak();
            CSOItem fromItem(*pCosItem);
            CSOItem toItem(*pSlotItem);
            MergeInventoryItemStacks(&fromItem, &toItem, fromItem.GetOverlapCount());
            pCos->SetInventorySlot(nPage, nIndex2, &fromItem);
            pInventory->RefreshSlot(byInvSlot, &toItem);
            if ( CIFCOSInventory* pCosInventory = ShownCosInventory(pCos->dwCosId) )
                pCosInventory->RefreshSlot(nPage, nIndex2, true);
            return;
        }
        case SItemOperation::AREA_COS:
        {
            SCOSInfo* pCos = g_pLocalPlayer->GetCosDataMgr()->FindCos(op.dwCosId);
            if ( !pCos )
                return;
            const BYTE byFromSlot = op.bySlotFrom;
            const BYTE byToSlot = op.bySlotTo;
            CSOItem* pFromSlot = pCos->GetInventorySlotByIndex(byFromSlot);
            CSOItem* pToSlot = pCos->GetInventorySlotByIndex(byToSlot);
            if ( !pFromSlot && !BSAssertDialog(ASSERT_LINE_COS_FROM, kInnerSourceFile, kCosToCos, byFromSlot) )
                __debugbreak();
            if ( !pToSlot && !BSAssertDialog(ASSERT_LINE_COS_TO, kInnerSourceFile, kCosFromCos, byToSlot) )
                __debugbreak();
            CSOItem fromItem(*pFromSlot);
            CSOItem toItem(*pToSlot);
            // (The original also tests here whether both stack, without using the result.)
            MergeInventoryItemStacks(&fromItem, &toItem, nQuantity);
            pCos->SetInventorySlotByIndex(byFromSlot, &fromItem);
            pCos->SetInventorySlotByIndex(byToSlot, &toItem);
            if ( CIFCOSInventory* pCosInventory = ShownCosInventory(pCos->dwCosId) )
            {
                pCosInventory->RefreshSlotByIndex(byFromSlot, false);
                pCosInventory->RefreshSlotByIndex(byToSlot, true);
            }
            PlayEquipSound(&toItem);
            return;
        }
        default:
            return;
        }

    case SItemOperation::AREA_GUILD_STORAGE:
        if ( byTo == SItemOperation::AREA_INVENTORY )
        {
            if ( op.byOperation == ITEM_OP_GUILD_GOLD_OUT )
            {
                if ( pGuildStorage->m_n64Gold < op.payment.allPrice[GOLD_DEVICE]
                     && !BSAssertDialog(ASSERT_LINE_GUILD_GOLD, kInnerSourceFile, kGuildStorageGold) )
                    __debugbreak();
                pGuildStorage->SetGold(pGuildStorage->m_n64Gold - op.payment.allPrice[GOLD_DEVICE]);
                return;
            }
            if ( op.byOperation != ITEM_OP_GUILD_TO_INV )
                return;
            const int nPage = op.bySlotFrom / STORAGE_TAB_SLOTS;
            const int nIndex2 = op.bySlotFrom % STORAGE_TAB_SLOTS;
            const BYTE byInvSlot = (BYTE)(op.bySlotTo - EQUIPMENT_SLOT_COUNT);
            CSOItem* pStored = pGuildStorage->GetItem(nPage, nIndex2);
            CSOItem* pSlotItem = pInventory->GetItemAt(byInvSlot);
            if ( !pStored && !BSAssertDialog(ASSERT_LINE_GUILD_TO_INV, kInnerSourceFile, kGuildToInventory, nPage, nIndex2) )
                __debugbreak();
            if ( !pSlotItem && !BSAssertDialog(ASSERT_LINE_GUILD_INV_SLOT, kInnerSourceFile, kInventoryFromGuild, byInvSlot) )
                __debugbreak();
            CSOItem fromItem(*pStored);
            CSOItem toItem(*pSlotItem);
            MergeInventoryItemStacks(&fromItem, &toItem, fromItem.GetOverlapCount());
            pGuildStorage->SetItem(nPage, nIndex2, &fromItem);
            pInventory->RefreshSlot(byInvSlot, &toItem);
            return;
        }
        if ( byTo == SItemOperation::AREA_GUILD_STORAGE )
        {
            const int nFromPage = op.bySlotFrom / STORAGE_TAB_SLOTS;
            const int nFromIndex = op.bySlotFrom % STORAGE_TAB_SLOTS;
            const int nToPage = op.bySlotTo / STORAGE_TAB_SLOTS;
            const int nToIndex = op.bySlotTo % STORAGE_TAB_SLOTS;
            CSOItem* pFromSlot = pGuildStorage->GetItem(nFromPage, nFromIndex);
            CSOItem* pToSlot = pGuildStorage->GetItem(nToPage, nToIndex);
            if ( !pFromSlot && !BSAssertDialog(ASSERT_LINE_GUILD_FROM, kInnerSourceFile, kStorageToStorage, nFromPage, nFromIndex) )
                __debugbreak();
            if ( !pToSlot && !BSAssertDialog(ASSERT_LINE_GUILD_TO, kInnerSourceFile, kStorageFromStorage, nToPage, nToIndex) )
                __debugbreak();
            CSOItem fromItem(*pFromSlot);
            CSOItem toItem(*pToSlot);
            MergeInventoryItemStacks(&fromItem, &toItem, nQuantity);
            pGuildStorage->SetItem(nFromPage, nFromIndex, &fromItem);
            pGuildStorage->SetItem(nToPage, nToIndex, &toItem);
        }
        return;

    case SItemOperation::AREA_ITEM_MALL:
    {
        // A mall purchase: the mall window is opened for the time of the update when it is closed.
        CIFNewItemMall* pMall = static_cast<CIFNewItemMall*>(g_pCGInterface->GetNewItemMallWnd());
        bool bOpenedHere = false;
        if ( !pMall )
        {
            g_pCGInterface->ToggleNewItemMallWnd(1);
            pMall = static_cast<CIFNewItemMall*>(g_pCGInterface->GetNewItemMallWnd());
            bOpenedHere = true;
        }
        if ( byTo == SItemOperation::AREA_INVENTORY )
        {
            const BYTE byInvSlot = (BYTE)(op.bySlotTo - EQUIPMENT_SLOT_COUNT);
            DWORD dwShopId = 0;
            if ( CRefShopdata* pShop = g_GlobalDataManager.GetGroupShopByIndex(0, op.by014) )
                dwShopId = pShop->GetData()->nID;
            CMallItemData* pMallItem = static_cast<CIFNewItemMall*>(g_pCGInterface->GetNewItemMallWnd())->m_pShopSlot->FindMallItem(
                dwShopId, op.by002, op.bySlotFrom);
            if ( !pMallItem && !BSAssertDialog(ASSERT_LINE_MALL_ITEM_MOVE, kInnerSourceFile, kShopIsNull) )
                __debugbreak();
            CSOPackageItem* pPackage = pMallItem->GetPackageItem();
            CSOItem* pItem = pPackage->GetItems()->at(nIndex);
            pItem->ReadRentInfo(pMsg);
            if ( STypeID(pItem->GetRefObjData()->wTypeBits).IsTypeId_3_1_14() )
                pItem->SetState(0);
            ApplyPackageScrapCounts(pPackage, pItem, nQuantity, true);
            pItem->SetDurability(pItem->GetStats()->nDurability);
            pItem->SetRefItemId(pItem->GetRefItemId());
            pInventory->RefreshSlot(byInvSlot, pItem);
            if ( pMall->m_bBuyFromBasket )
            {
                pMall->m_dwSelectedItemId = pPackage->GetPackage()->GetData()->nID;
                pMall->m_pShopSlot->RefreshBasket();
            }
            if ( pMall->m_bPurchasing )
            {
                pMall->RemovePurchaseAndContinue(pPackage->GetPackage()->GetData()->nID, 1);
                pMall->RemovePreviewItem(pItem->GetRefItemId(), 1);
            }
            pMall->ReleasePendingPurchase();
            PlayEquipSound(pItem);
        }
        if ( bOpenedHere )
            g_pCGInterface->ToggleNewItemMallWnd(0);
        return;
    }

    default:
        if ( !BSAssertDialog(ASSERT_LINE_AREA, kInnerSourceFile, kAssertZero) )
            __debugbreak();
        return;
    }
}

// 0x87F370 [0xB034] (stdcall in the original)
void CNetProcessIn::OnItemMoveResult(CMsgStreamBuffer* pMsg)
{
    BYTE byResult = 0;
    *pMsg >> byResult;
    g_pCGInterface->SetItemMovePending(0);
    CIFSlotWithHelp::ResetAllSlotAlpha();
    if ( byResult == 1 )
    {
        SItemOperation op;
        op.Read(pMsg, 0);
        if ( op.byOperation == ITEM_OP_COS_PICK_UP )
            g_DropItemManager.HandlePickupResult(op.dwCosId, 1, 0);
        else if ( op.byOperation == ITEM_OP_PET_PICK_UP )
            g_DropItemManager.HandlePickupResult(op.dw034, 1, 0);
        BYTE byFrom = 0;
        BYTE byTo = 0;
        CIFStoreForPackage* pStore = SpecialtyStore();
        if ( op.byOperation == ITEM_OP_BUY || op.byOperation == ITEM_OP_MALL_BUY
             || op.byOperation == ITEM_OP_COS_BUY || op.byOperation == ITEM_OP_BUY_EXTRA )
        {
            ApplyPackagePurchase(pMsg, op, pStore);
        }
        else if ( op.byOperation == ITEM_OP_AMOUNT_UPDATE || op.byOperation == ITEM_OP_AMOUNT_MERGE
                  || op.byOperation == ITEM_OP_AMOUNT_SPLIT || op.byOperation == ITEM_OP_AMOUNT_SET )
        {
            // The amount of an inventory item (its dword amount, CSOItem +0xA0) merged, split or set.
            CIFInventory* pInventory = g_pCGInterface->GetMainPopup()->GetInventory();
            const BYTE byToSlot = (BYTE)(op.bySlotTo - EQUIPMENT_SLOT_COUNT);
            const BYTE byFromSlot = (BYTE)(op.bySlotFrom - EQUIPMENT_SLOT_COUNT);
            CSOItem* pToItem = pInventory->GetItemAt(byToSlot);
            CSOItem* pFromItem = pInventory->GetItemAt(byFromSlot);
            switch ( op.byOperation )
            {
            case ITEM_OP_AMOUNT_MERGE:
            {
                CSOItem item;
                item.Reset();
                pToItem->m_dwGoldAmount += op.wQuantity;
                pInventory->RefreshSlot(byFromSlot, &item);
                break;
            }
            case ITEM_OP_AMOUNT_SPLIT:
            {
                CSOItem item;
                item.m_bValid = 1;
                item.SetRefItemId(op.dw044);
                item.SetQuantity(1);
                pInventory->RefreshSlot(byToSlot, &item);
                --pFromItem->m_dwGoldAmount;
                break;
            }
            case ITEM_OP_AMOUNT_SET:
                pFromItem->m_dwGoldAmount = op.dw044 - op.wQuantity;
                break;
            case ITEM_OP_AMOUNT_UPDATE:
            {
                DWORD dwAmount = 0;
                *pMsg >> dwAmount;
                pToItem->m_dwGoldAmount = dwAmount;
                break;
            }
            }
        }
        else
        {
            op.GetContainerKinds(&byFrom, &byTo);
            ApplyItemMove(pMsg, &op, byFrom, byTo, 0);
            for ( unsigned int i = 0; i < op.vecSubOperations.size(); ++i )
            {
                SItemOperation* pSub = &op.vecSubOperations.at(i);   // 0x7911F0
                BYTE bySubFrom = 0;
                BYTE bySubTo = 0;
                pSub->GetContainerKinds(&bySubFrom, &bySubTo);
                ApplyItemMove(pMsg, pSub, bySubFrom, bySubTo, 0);
            }
            if ( op.byOperation == ITEM_OP_SELL )
            {
                CIFInventory* pInventory = g_pCGInterface->GetMainPopup()->GetInventory();
                CSOItem* pItem = pInventory->GetItemAt((BYTE)(op.bySlotFrom - EQUIPMENT_SLOT_COUNT));
                g_pCGInterface->AddTransientEffect(op.by010, pItem, op.wQuantity);
                SpecialtyStore()->RefreshBuybackSlots();
            }
            if ( op.byOperation == ITEM_OP_BUY_BACK )
            {
                g_pCGInterface->DeleteTransientItem(op.by010);
                SpecialtyStore()->RefreshBuybackSlots();
            }
            g_pCGInterface->HideWnd34AndRefreshEquipState();
            BSDebugOutput(kItemBuySucceeded);
        }
    }
    else if ( byResult == 2 )
    {
        WORD wError = 0;
        *pMsg >> wError;
        g_pCGInterface->ShowSystemMessage(1, wError, kSystemMessageColor, 0, 1);
        if ( g_pCGInterface->GetNewItemMallWnd() )
            static_cast<CIFNewItemMall*>(g_pCGInterface->GetNewItemMallWnd())->EndPendingTransaction(1);
        if ( CIFWnd* pDeal = g_pCGInterface->m_windows.FindValueByKey(CONTROL_SPECIALTY_DEAL, true) )   // inline 0x7998B0
            static_cast<CIFSpecialtyDeal*>(pDeal)->CloseDeal();
        BSDebugOutput(kItemBuyFailed);
    }
}

// 0x87F370, the purchases (operations 8 / 0x13 / 0x18 / 0x2B): every bought item of the package goes
// to its slot of vecSlots, then the sub-moves.
void CNetProcessIn::ApplyPackagePurchase(CMsgStreamBuffer* pMsg, SItemOperation& op, CIFStoreForPackage* pStore)
{
    BYTE byFrom = 0;
    BYTE byTo = 0;
    CSOPackageItem* pPackage = NULL;
    if ( op.byOperation == ITEM_OP_BUY || op.byOperation == ITEM_OP_COS_BUY || op.byOperation == ITEM_OP_BUY_EXTRA )
    {
        pPackage = pStore->GetGoodsSlot(op.by002, op.bySlotFrom / STORE_TAB_SLOTS, op.bySlotFrom % STORE_TAB_SLOTS);
    }
    else if ( op.byOperation == ITEM_OP_MALL_BUY )
    {
        CIFNewItemMall* pMall = static_cast<CIFNewItemMall*>(g_pCGInterface->GetNewItemMallWnd());
        DWORD dwShopId = 0;
        if ( CRefShopdata* pShop = g_GlobalDataManager.GetGroupShopByIndex(0, op.by014) )
            dwShopId = pShop->GetData()->nID;
        CMallItemData* pMallItem = pMall->m_pShopSlot->FindMallItem(dwShopId, op.by002, op.bySlotFrom);
        if ( !pMallItem && !BSAssertDialog(ASSERT_LINE_MALL_ITEM, kInnerSourceFile, kShopIsNull) )
            __debugbreak();
        pPackage = pMallItem->GetPackageItem();
    }

    if ( !pPackage->HasSeveralItems() )
    {
        // One item in the package: the record of the package's scrap list that names it decides
        // between one slot (a consumable of count 0) and one slot per bought piece.
        CSOItem* pFirstItem = pPackage->GetItems()->at(0);
        LVector<CRefScrapOfPackageItemData*>::Type* pScraps = pPackage->GetPackage()->GetItems();
        for ( LVector<CRefScrapOfPackageItemData*>::Type::iterator it = pScraps->begin(); it != pScraps->end(); ++it )
        {
            SRefScrapOfPackageItemData* pScrap = &(*it)->m_Data;               // inline 0x982350
            if ( pFirstItem->GetRefObjData()->dwID != (DWORD)pScrap->nScrapItemID )
                continue;
            const STypeID type(pFirstItem->GetRefObjData()->wTypeBits);
            if ( !type.Bionic() && type.GetTID1() == 3 && type.GetTID2() == 3 && pScrap->nB == 0 )
            {
                op.bySlotTo = op.vecSlots.at(0);
                op.GetContainerKinds(&byFrom, &byTo);
                ApplyItemMove(pMsg, &op, byFrom, byTo, 0);
                g_pCGInterface->HideWnd34AndRefreshEquipState();
                BSDebugOutput(kItemBuySucceeded);
            }
            else
            {
                for ( int i = 0; i < op.wQuantity; ++i )
                {
                    op.bySlotTo = op.vecSlots.at(i);
                    op.GetContainerKinds(&byFrom, &byTo);
                    ApplyItemMove(pMsg, &op, byFrom, byTo, 0);
                    g_pCGInterface->HideWnd34AndRefreshEquipState();
                    BSDebugOutput(kItemBuySucceeded);
                }
            }
            if ( op.byOperation == ITEM_OP_BUY_EXTRA )
            {
                // The extra purchase is followed by an operation 0x0E move of the same slots.
                op.byOperation = ITEM_OP_0E;
                op.GetContainerKinds(&byFrom, &byTo);
                ApplyItemMove(pMsg, &op, byFrom, byTo, 0);
            }
        }
    }
    else
    {
        // Several items: each bought piece j fills wQuantity slots.
        // (The original divides by wQuantity without a check.)
        const int nPerPiece = (short)op.wQuantity;
        for ( unsigned int j = 0; j < op.vecSlots.size() / nPerPiece; ++j )
        {
            for ( int i = 0; i < nPerPiece; ++i )
            {
                op.bySlotTo = op.vecSlots.at(i + j * nPerPiece);
                op.GetContainerKinds(&byFrom, &byTo);
                ApplyItemMove(pMsg, &op, byFrom, byTo, j);
                g_pCGInterface->HideWnd34AndRefreshEquipState();
                BSDebugOutput(kItemBuySucceeded);
            }
        }
        if ( op.byOperation == ITEM_OP_COS_BUY )
            static_cast<CIFSpecialtyDeal*>(g_pCGInterface->m_windows.FindValueByKey(CONTROL_SPECIALTY_DEAL, true))->CloseDeal();
    }

    for ( LVector<SItemOperation>::Type::iterator it = op.vecSubOperations.begin(); it != op.vecSubOperations.end(); ++it )
    {
        BYTE bySubFrom = 0;
        BYTE bySubTo = 0;
        it->GetContainerKinds(&bySubFrom, &bySubTo);
        ApplyItemMove(pMsg, &*it, bySubFrom, bySubTo, 0);
    }
}
