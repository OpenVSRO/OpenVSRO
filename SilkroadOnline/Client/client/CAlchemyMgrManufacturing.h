#pragma once

#include "CAlchemyMgr.h"

// CAlchemyMgrManufacturing (RTTI .?AVCAlchemyMgrManufacturing@@): the manufacturing page of the
// alchemy pane (manager 2, page CNIFAlchemySubWndType2): slot 0 takes the tablet (3/3/11/3), the other
// slots the elements (3/3/11/5) named by the tablet's first four params; the tablet's special-item
// references name the four elements and its param types their required counts. sizeof 0x1B0
// (CNIFAlchemyWnd's ctor 0x59E390 allocates 432 bytes). Base CAlchemyMgr.
//
// Vtable 0xD8BDC4 (slots 38..54 implemented, the rest inherited):
//  38 0x577630 StartOperation    39 0x577730 ResetSlot           40 0x56F010 SendCancelRequest (empty)
//  41 0x575060 ResetSlots        42 0x570800 InitializeOperation 43 0x577A80 OnSlotLoaded
//  44 0x5708A0 SetIdleButtonText 45 0x56F020 OnOperationAnswer   46 0x56F030 ResetOperation
//  47 0x577790 UpdateEffectPosition  48 0x56F070 CompleteOperation  49 0x56F080 Activate
//  50 0x575220 CanStart          51 0x56F060 IsPending           52 0x577520 ValidateItem
//  53 0x577B90 GetStatusText     54 0x5777F0 FindTargetSlot
class CAlchemyMgrManufacturing : public CAlchemyMgr
{
public:
    // slot 2: 0x574FD0 (the element names, then ~CAlchemyMgr; scalar deleting 0x575040).
    virtual ~CAlchemyMgrManufacturing();

    virtual void StartOperation();                          // slot 38 (0x577630)
    virtual void ResetSlot(CIFSlotWithHelp* pSlot);         // slot 39 (0x577730)
    virtual void SendCancelRequest();                      // slot 40 (0x56F010)
    virtual void ResetSlots();                              // slot 41 (0x575060)
    virtual void InitializeOperation();                     // slot 42 (0x570800)
    virtual void OnSlotLoaded(CIFSlotWithHelp* pSlot);      // slot 43 (0x577A80)
    virtual void SetIdleButtonText();                       // slot 44 (0x5708A0)
    virtual void OnOperationAnswer(int nParam);             // slot 45 (0x56F020)
    virtual void ResetOperation();                          // slot 46 (0x56F030)
    virtual void UpdateEffectPosition();                    // slot 47 (0x577790)
    virtual void CompleteOperation();                       // slot 48 (0x56F070)
    virtual void Activate();                                // slot 49 (0x56F080)
    virtual bool CanStart();                                // slot 50 (0x575220)
    virtual BYTE IsPending();                               // slot 51 (0x56F060)
    virtual int  ValidateItem(CIFSlotWithHelp* pSource, CIFSlotWithHelp* pTarget);   // slot 52 (0x577520)
    virtual LWString* GetStatusText();                      // slot 53 (0x577B90)
    virtual CIFSlotWithHelp* FindTargetSlot(CIFSlotWithHelp* pSource);               // slot 54 (0x5777F0)

public:
    // 0x574E40
    CAlchemyMgrManufacturing();

    enum { ELEMENT_COUNT = 4 };

public:
    LWString    m_astrElementNames[ELEMENT_COUNT];  // +0x130 the name keys (NameStrID) of the tablet's elements
    DWORD       m_adwElementCounts[ELEMENT_COUNT];  // +0x1A0 the element counts the tablet requires
};

C_ASSERT(sizeof(CAlchemyMgrManufacturing) == (sizeof(void*) == 8 ? 528 : 0x1B0));
C_ASSERT(offsetof(CAlchemyMgrManufacturing, m_astrElementNames) == (sizeof(void*) == 8 ? 384 : 0x130));
C_ASSERT(offsetof(CAlchemyMgrManufacturing, m_adwElementCounts) == (sizeof(void*) == 8 ? 512 : 0x1A0));
