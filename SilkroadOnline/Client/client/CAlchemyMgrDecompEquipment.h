#pragma once

#include "CAlchemyMgr.h"

// CAlchemyMgrDecompEquipment (RTTI .?AVCAlchemyMgrDecompEquipment@@): the dismantling page of the
// alchemy pane (manager 1, page CNIFAlchemySubWndType1): slot 0 takes the rondo stack
// (ITEM_ETC_ARCHEMY_RONDO_02, loaded automatically), slot 1 the equipment to dismantle (not a job suit
// or avatar item); the rondo cost is price / 20000 + 1. sizeof 0x130 (CNIFAlchemyWnd's ctor 0x59E390
// allocates 304 bytes): no member of its own. Base CAlchemyMgr. (The destructor body 0x574B30 is
// unreferenced: the scalar deleting destructor 0x574B40 inlines it.)
//
// Vtable 0xD8BBC4 (slots 38..54 implemented, the rest inherited):
//  38 0x5770B0 StartOperation    39 0x56EF60 ResetSlot           40 0x56EF90 SendCancelRequest (empty)
//  41 0x574C20 ResetSlots        42 0x57A760 InitializeOperation 43 0x56EFE0 OnSlotLoaded (empty)
//  44 0x5707B0 SetIdleButtonText 45 0x574B70 OnOperationAnswer   46 0x56EFA0 ResetOperation
//  47 0x5771E0 UpdateEffectPosition  48 0x57A370 CompleteOperation  49 0x56F000 Activate
//  50 0x577320 CanStart          51 0x56EFF0 IsPending           52 0x576EC0 ValidateItem
//  53 0x577370 GetStatusText     54 0x5772B0 FindTargetSlot
class CAlchemyMgrDecompEquipment : public CAlchemyMgr
{
public:
    // slot 2: 0x574B30 inlined into the scalar deleting destructor 0x574B40.
    virtual ~CAlchemyMgrDecompEquipment();

    virtual void StartOperation();                          // slot 38 (0x5770B0)
    virtual void ResetSlot(CIFSlotWithHelp* pSlot);         // slot 39 (0x56EF60)
    virtual void SendCancelRequest();                      // slot 40 (0x56EF90)
    virtual void ResetSlots();                              // slot 41 (0x574C20)
    virtual void InitializeOperation();                     // slot 42 (0x57A760)
    virtual void OnSlotLoaded(CIFSlotWithHelp* pSlot);      // slot 43 (0x56EFE0)
    virtual void SetIdleButtonText();                       // slot 44 (0x5707B0)
    virtual void OnOperationAnswer(int nParam);             // slot 45 (0x574B70)
    virtual void ResetOperation();                          // slot 46 (0x56EFA0)
    virtual void UpdateEffectPosition();                    // slot 47 (0x5771E0)
    virtual void CompleteOperation();                       // slot 48 (0x57A370)
    virtual void Activate();                                // slot 49 (0x56F000)
    virtual bool CanStart();                                // slot 50 (0x577320)
    virtual BYTE IsPending();                               // slot 51 (0x56EFF0)
    virtual int  ValidateItem(CIFSlotWithHelp* pSource, CIFSlotWithHelp* pTarget);   // slot 52 (0x576EC0)
    virtual LWString* GetStatusText();                      // slot 53 (0x577370)
    virtual CIFSlotWithHelp* FindTargetSlot(CIFSlotWithHelp* pSource);               // slot 54 (0x5772B0)

public:
    // 0x5749C0
    CAlchemyMgrDecompEquipment();

    // 0x577240: the rondos the loaded equipment costs (price / 20000 + 1; 0 without equipment).
    int  CalculateRequiredRondo();
    // 0x57A180: when the inventory holds rondos 02, load the first stack into slot 0.
    void LoadRondo();
};

C_ASSERT(sizeof(CAlchemyMgrDecompEquipment) == (sizeof(void*) == 8 ? 384 : 0x130));
