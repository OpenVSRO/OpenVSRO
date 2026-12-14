#pragma once

#include "CAlchemyMgr.h"

// CAlchemyMgrDecompAccessory (RTTI .?AVCAlchemyMgrDecompAccessory@@): the disjointing page of the
// alchemy pane (manager 0, page CNIFAlchemySubWndType1): slot 0 takes the rondo stack
// (ITEM_ETC_ARCHEMY_RONDO_01, loaded automatically), slots 1.. the 3/3/11/4 stones to disjoint; the
// rondo cost is (price / 1000 + 1) per stone. sizeof 0x138 (CNIFAlchemyWnd's ctor 0x59E390 allocates
// 312 bytes). Base CAlchemyMgr.
//
// Vtable 0xD8B904 (slots 38..54 implemented, the rest inherited):
//  38 0x576B60 StartOperation    39 0x56EE80 ResetSlot           40 0x56EEB0 SendCancelRequest
//  41 0x574880 ResetSlots        42 0x57A6B0 InitializeOperation 43 0x56EF00 OnSlotLoaded (empty)
//  44 0x570760 SetIdleButtonText 45 0x574560 OnOperationAnswer   46 0x56EEC0 ResetOperation
//  47 0x574660 UpdateEffectPosition  48 0x57A160 CompleteOperation  49 0x56EF50 Activate
//  50 0x574910 CanStart          51 0x56EF10 IsPending           52 0x576980 ValidateItem
//  53 0x576CC0 GetStatusText     54 0x574800 FindTargetSlot
class CAlchemyMgrDecompAccessory : public CAlchemyMgr
{
public:
    // slot 2: 0x571920 (only ~CAlchemyMgr; scalar deleting 0x571B00).
    virtual ~CAlchemyMgrDecompAccessory();

    virtual void StartOperation();                          // slot 38 (0x576B60)
    virtual void ResetSlot(CIFSlotWithHelp* pSlot);         // slot 39 (0x56EE80)
    virtual void SendCancelRequest();                      // slot 40 (0x56EEB0)
    virtual void ResetSlots();                              // slot 41 (0x574880)
    virtual void InitializeOperation();                     // slot 42 (0x57A6B0)
    virtual void OnSlotLoaded(CIFSlotWithHelp* pSlot);      // slot 43 (0x56EF00)
    virtual void SetIdleButtonText();                       // slot 44 (0x570760)
    virtual void OnOperationAnswer(int nParam);             // slot 45 (0x574560)
    virtual void ResetOperation();                          // slot 46 (0x56EEC0)
    virtual void UpdateEffectPosition();                    // slot 47 (0x574660)
    virtual void CompleteOperation();                       // slot 48 (0x57A160)
    virtual void Activate();                                // slot 49 (0x56EF50)
    virtual bool CanStart();                                // slot 50 (0x574910)
    virtual BYTE IsPending();                               // slot 51 (0x56EF10)
    virtual int  ValidateItem(CIFSlotWithHelp* pSource, CIFSlotWithHelp* pTarget);   // slot 52 (0x576980)
    virtual LWString* GetStatusText();                      // slot 53 (0x576CC0)
    virtual CIFSlotWithHelp* FindTargetSlot(CIFSlotWithHelp* pSource);               // slot 54 (0x574800)

public:
    // 0x5743E0
    CAlchemyMgrDecompAccessory();

    // 0x574730: the rondos the loaded stones cost: (price / 1000 + 1) times the stack, summed.
    int  CalculateRequiredRondo();
    // 0x579F70: when the inventory holds rondos, load the first rondo stack into slot 0.
    void LoadRondo();

public:
    int     m_nAnswerQuantity;      // +0x130 the quantity of the server's answer (OnOperationAnswer)
    int     m_nLoadedQuantity;      // +0x134 the stack total of the loaded stones at the answer
};

C_ASSERT(sizeof(CAlchemyMgrDecompAccessory) == (sizeof(void*) == 8 ? 392 : 0x138));
C_ASSERT(offsetof(CAlchemyMgrDecompAccessory, m_nAnswerQuantity) == (sizeof(void*) == 8 ? 384 : 0x130));
C_ASSERT(offsetof(CAlchemyMgrDecompAccessory, m_nLoadedQuantity) == (sizeof(void*) == 8 ? 388 : 0x134));
