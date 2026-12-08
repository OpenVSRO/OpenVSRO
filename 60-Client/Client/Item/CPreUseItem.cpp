// CPreUseItem.cpp: the ground targeting of an inventory item (see CPreUseItem.h).
#include "CPreUseItem.h"
#include "Client/Interface/CGInterface.h"                // g_pCGInterface
#include "Client/Interface/CIFMainPopup.h"
#include "CIFInventory.h"
#include "Client/Interface/CIFWnd.h"
#include "Client/Skill/CIFDelayGaugeBoard.h"
#include "CSOItem.h"
#include "Client/Data/CItemData.h"             // SItemRecord
#include "Client/Object/Character/CICPlayer.h"                  // g_pLocalPlayer
#include "Client/Object/CIODecal.h"
#include "Client/Interface/CMessageBoxManager.h"
#include "Client/Interface/Controls/CIFMessageBox.h"
#include "Client/CGFXMainFrame.h"              // g_pMainFrame
#include "Client/CProcess.h"
#include "Client/Net/MsgStreamBuffer.h"            // CMsgStreamBuffer
#include "NavMesh_New/RegionID.h"       // NavPlace


namespace
{
    const int   CONTROL_DELAY_GAUGE_BOARD = 40;     // CGInterface panel: CIFDelayGaugeBoard (0x7994D0)
    const BYTE  DELAY_KIND_TARGETING      = 3;
    const int   TARGETING_NONE            = 0;      // CGInterface::m_nTargetingMode
    const int   TARGETING_ITEM            = 1;
    const int   TARGETING_ITEM_ALTERNATE  = 4;
    const int   TARGETING_CONFIRMING      = 10;
    const int   TARGETING_ITEM_STARTED    = 11;
    const int   TARGETING_IDLE            = 100;
    const int   NO_TARGETING_CONTEXT      = -1;
    const int   DECAL_TEXTURE_IN_RANGE    = 1;      // CIODecal::m_nTextureIndex
    const int   DECAL_TEXTURE_OUT_OF_RANGE = 3;
    const DWORD TIMER_INTERFACE_TURN      = 7;      // CGInterface timer (0x777BA0)
    const int   MSGBOX_ITEM_TARGET        = 37;     // the confirmation boxes of ConfirmItemTarget /
    const int   MSGBOX_ITEM_TARGET_ALTERNATE = 38;  //   ConfirmAlternateItemTarget
    const float MIN_TARGET_DISTANCE_SQ    = 0.25f;
    const int   ITEM_RANGE_MARGIN         = 5;      // the item's range minus 5 units

    // The own answer to the item use (0xB04C, result 2 and its error) handed to the own handlers.
    const WORD  OPCODE_ITEM_USE_RESULT    = 0xB04C;
    const BYTE  ITEM_USE_FAILED           = 2;
    const WORD  ERROR_TARGET_TOO_FAR      = 0x18D8;
    const WORD  ERROR_TARGET_INVALID      = 0x18D9;

    // The inventory item of the targeting slot.
    CSOItem* TargetingItem(int nSlot)
    {
        return g_pCGInterface->GetMainPopup()->GetInventory()->GetItemAt(nSlot);
    }

    // The local player's place (CIObject +0x74 .. +0x8B) as the picking starts from it.
    NavPlace LocalPlayerPlace()
    {
        NavPlace place;
        place.dw00 = g_pLocalPlayer->m_dwUnknown74;
        place.dw04 = g_pLocalPlayer->m_dwUnknown78;
        place.wRegionID = g_pLocalPlayer->m_wRegionId;
        place.w0A = g_pLocalPlayer->m_wPad7E;
        place.x = g_pLocalPlayer->m_vLocalPos.x;
        place.y = g_pLocalPlayer->m_vLocalPos.y;
        place.z = g_pLocalPlayer->m_vLocalPos.z;
        return place;
    }

    // An empty place for the pick result.
    NavPlace EmptyPlace()
    {
        NavPlace place;
        place.dw00 = 0;
        place.dw04 = 0;
        place.wRegionID = 0;
        place.w0A = 0;
        place.x = 0.0f;
        place.y = 0.0f;
        place.z = 0.0f;
        return place;
    }

    // The squared use range of the item (its range column at record +0x254 minus 5 units).
    float ItemRangeSq(CSOItem* pItem)
    {
        const int nRange = (int)pItem->GetRefObjData()->adwExt234[8] - ITEM_RANGE_MARGIN;
        return (float)(nRange * nRange);
    }

    // The failed item use answer (0xB04C {2, wError}) goes to the own message handlers.
    void DispatchItemUseError(WORD wError)
    {
        CMsgStreamBuffer msg(OPCODE_ITEM_USE_RESULT);
        msg << ITEM_USE_FAILED << wError;
        g_pMainFrame->m_pProcess->DispatchToHandlers(&msg);
    }

    // The targeting ends: no context, no mode, the selection marker hidden.
    void CancelItemTargeting()
    {
        g_pCGInterface->m_nTargetingContext = NO_TARGETING_CONTEXT;   // inline 0x7792B0
        g_pCGInterface->SetTargetingMode(TARGETING_NONE);
        CIODecal* pDecal = g_pCGInterface->m_pSelectionDecal;
        pDecal->m_bShown = 0;
        pDecal->m_dwTrackedGID = 0;
    }
}

// 0x629ED0
CPreUseItem::CPreUseItem()
{
}

// 0x629EF0
CPreUseItem::~CPreUseItem()
{
}

// 0x629F00
BYTE CPreUseItem::BeginItemTargeting(int nSlot)
{
    CSOItem* pItem = TargetingItem(nSlot);
    CIFDelayGaugeBoard* pBoard = static_cast<CIFDelayGaugeBoard*>(g_pCGInterface->m_windows.FindValueByKey(CONTROL_DELAY_GAUGE_BOARD, true));   // inline 0x7994D0
    pBoard->AddDelay(DELAY_KIND_TARGETING, pItem->GetRefItemId(), 0, 0);
    g_pCGInterface->SetTargetingMode(TARGETING_ITEM_STARTED);
    return 1;
}

// 0x629FA0
BYTE CPreUseItem::UpdateItemTargeting(const MSG* pMsg)
{
    const int nSlot = g_pCGInterface->GetTargetingContext();
    CIODecal* pDecal = g_pCGInterface->m_pSelectionDecal;
    switch ( g_pCGInterface->m_nTargetingMode )   // inline 0x7792A0
    {
    case TARGETING_ITEM:
    case TARGETING_ITEM_ALTERNATE:
    {
        const NavPlace from = LocalPlayerPlace();
        NavPlace to = EmptyPlace();
        float fDistanceSq = 0.0f;
        const BOOL bHit = CGInterface::PickWorldPosition(pMsg, &from, &fDistanceSq, &to);
        CSOItem* pItem = TargetingItem(nSlot);
        if ( !bHit || !pDecal || fDistanceSq <= MIN_TARGET_DISTANCE_SQ )
        {
            // (A missing marker is written to anyway, as in the original.)
            pDecal->m_bShown = 0;
            pDecal->m_dwTrackedGID = 0;
            return 0;
        }
        const float fRangeSq = ItemRangeSq(pItem);
        g_pCGInterface->KillTimer(TIMER_INTERFACE_TURN);                                     // inline 0x777BA0
        pDecal->SetPosition(to.wRegionID, reinterpret_cast<const D3DXVECTOR3*>(&to.pos));
        pDecal->m_nTextureIndex = (fRangeSq < fDistanceSq) ? DECAL_TEXTURE_OUT_OF_RANGE : DECAL_TEXTURE_IN_RANGE;
        return 1;
    }
    case TARGETING_CONFIRMING:
        if ( pDecal )
            pDecal->Render();
        return 1;
    case TARGETING_ITEM_STARTED:
    case TARGETING_IDLE:
        return 1;
    default:
        return 0;
    }
}

// 0x62A1C0
BYTE CPreUseItem::ConfirmItemTarget(const MSG* pMsg, int nSlot)
{
    const NavPlace from = LocalPlayerPlace();
    NavPlace to = EmptyPlace();
    float fDistanceSq = 0.0f;
    const BOOL bHit = CGInterface::PickWorldPosition(pMsg, &from, &fDistanceSq, &to);
    CSOItem* pItem = TargetingItem(g_pCGInterface->GetTargetingContext());
    if ( !bHit )
    {
        DispatchItemUseError(ERROR_TARGET_INVALID);
        CancelItemTargeting();
        return 0;
    }
    const float fRangeSq = ItemRangeSq(pItem);
    if ( fDistanceSq <= MIN_TARGET_DISTANCE_SQ )
    {
        DispatchItemUseError(ERROR_TARGET_INVALID);
        return 0;
    }
    if ( fRangeSq < fDistanceSq )
    {
        DispatchItemUseError(ERROR_TARGET_TOO_FAR);
        return 0;
    }
    CMessageBoxManager* pBoxes = g_pCGInterface->GetMessageBoxManager();
    if ( pBoxes->HasMessageBox(MSGBOX_ITEM_TARGET) )
    {
        if ( CIFMessageBox* pBox = pBoxes->FindMessageBox(MSGBOX_ITEM_TARGET) )
        {
            pBox->SetVisible(1);
            g_pCGInterface->SetTargetingMode(TARGETING_CONFIRMING);
        }
        return 1;
    }
    g_pCGInterface->SetTargetingMode(TARGETING_CONFIRMING);
    g_pCGInterface->SendUseItemPacket(nSlot, -1, -1);
    return 1;
}

// 0x62A5A0
BYTE CPreUseItem::ConfirmAlternateItemTarget(const MSG* pMsg, int /*nSlot*/)
{
    const NavPlace from = LocalPlayerPlace();
    NavPlace to = EmptyPlace();
    float fDistanceSq = 0.0f;
    const BOOL bHit = CGInterface::PickWorldPosition(pMsg, &from, &fDistanceSq, &to);
    CSOItem* pItem = TargetingItem(g_pCGInterface->GetTargetingContext());
    if ( !bHit )
    {
        DispatchItemUseError(ERROR_TARGET_INVALID);
        CancelItemTargeting();
        return 0;
    }
    const float fRangeSq = ItemRangeSq(pItem);
    if ( fDistanceSq <= MIN_TARGET_DISTANCE_SQ )
    {
        DispatchItemUseError(ERROR_TARGET_INVALID);
        return 0;
    }
    if ( fRangeSq < fDistanceSq )
    {
        DispatchItemUseError(ERROR_TARGET_TOO_FAR);
        return 0;
    }
    CMessageBoxManager* pBoxes = g_pCGInterface->GetMessageBoxManager();
    if ( pBoxes->HasMessageBox(MSGBOX_ITEM_TARGET_ALTERNATE) )
    {
        if ( CIFMessageBox* pBox = pBoxes->FindMessageBox(MSGBOX_ITEM_TARGET_ALTERNATE) )
        {
            pBox->SetVisible(1);
            g_pCGInterface->SetTargetingMode(TARGETING_CONFIRMING);
            return 1;
        }
    }
    // Without its confirmation box the targeting ends.
    CancelItemTargeting();
    return 0;
}

// 0x62A900
BYTE CPreUseItem::DispatchItemTargetAction(const MSG* pMsg)
{
    const int nSlot = g_pCGInterface->GetTargetingContext();
    switch ( g_pCGInterface->m_nTargetingMode )   // inline 0x7792A0
    {
    case TARGETING_ITEM:
        if ( nSlot == NO_TARGETING_CONTEXT )
            return 0;
        ConfirmItemTarget(pMsg, nSlot);
        return 1;
    case TARGETING_ITEM_ALTERNATE:
        if ( nSlot == NO_TARGETING_CONTEXT )
            return 0;
        ConfirmAlternateItemTarget(pMsg, nSlot);
        return 1;
    case TARGETING_ITEM_STARTED:
    case TARGETING_IDLE:
        return 1;
    default:
        return 0;
    }
}
