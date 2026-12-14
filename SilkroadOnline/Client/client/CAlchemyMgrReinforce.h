#pragma once

#include "CAlchemyMgr.h"
#include "CSOItem.h"

// CAlchemyMgrReinforce (RTTI .?AVCAlchemyMgrReinforce@@): the strengthening page of the alchemy pane
// (manager 3, page CNIFAlchemySubWndType2): slot 0 takes the equipment, slot 1 the ingredient (an
// elixir 3/3/10/1, 3/2/3/1 or 3/3/10/4, or an attribute / magic stone 3/3/11/1, 3/3/11/7, 3/3/11/2),
// slot 2 the lucky powder (3/3/10/2) of an elixir. At the start the equipment is copied
// (m_snapshotItem) so the result can be compared. sizeof 0x330 (CNIFAlchemyWnd's ctor 0x59E390
// allocates 816 bytes). Base CAlchemyMgr.
//
// Vtable 0xD8BF7C (slots 38..54 implemented, the rest inherited):
//  38 0x57A810 StartOperation    39 0x577F20 ResetSlot           40 0x578090 SendCancelRequest
//  41 0x5757A0 ResetSlots        42 0x5708F0 InitializeOperation 43 0x578500 OnSlotLoaded
//  44 0x570990 SetIdleButtonText 45 0x56F090 OnOperationAnswer   46 0x56F0A0 ResetOperation
//  47 0x578190 UpdateEffectPosition  48 0x56F0E0 CompleteOperation  49 0x56F0F0 Activate
//  50 0x578670 CanStart          51 0x56F0D0 IsPending (0)       52 0x578AC0 ValidateItem
//  53 0x5786E0 GetStatusText     54 0x5781F0 FindTargetSlot
class CAlchemyMgrReinforce : public CAlchemyMgr
{
public:
    // slot 2: 0x5756E0 (the param text, the snapshot item, then ~CAlchemyMgr; scalar deleting
    // 0x575780).
    virtual ~CAlchemyMgrReinforce();

    virtual void StartOperation();                          // slot 38 (0x57A810)
    virtual void ResetSlot(CIFSlotWithHelp* pSlot);         // slot 39 (0x577F20)
    virtual void SendCancelRequest();                      // slot 40 (0x578090)
    virtual void ResetSlots();                              // slot 41 (0x5757A0)
    virtual void InitializeOperation();                     // slot 42 (0x5708F0)
    virtual void OnSlotLoaded(CIFSlotWithHelp* pSlot);      // slot 43 (0x578500)
    virtual void SetIdleButtonText();                       // slot 44 (0x570990)
    virtual void OnOperationAnswer(int nParam);             // slot 45 (0x56F090)
    virtual void ResetOperation();                          // slot 46 (0x56F0A0)
    virtual void UpdateEffectPosition();                    // slot 47 (0x578190)
    virtual void CompleteOperation();                       // slot 48 (0x56F0E0)
    virtual void Activate();                                // slot 49 (0x56F0F0)
    virtual bool CanStart();                                // slot 50 (0x578670)
    virtual BYTE IsPending();                               // slot 51 (0x56F0D0)
    virtual int  ValidateItem(CIFSlotWithHelp* pSource, CIFSlotWithHelp* pTarget);   // slot 52 (0x578AC0)
    virtual LWString* GetStatusText();                      // slot 53 (0x5786E0)
    virtual CIFSlotWithHelp* FindTargetSlot(CIFSlotWithHelp* pSource);               // slot 54 (0x5781F0)

public:
    // 0x575550
    CAlchemyMgrReinforce();

    // 0x57A390: copy the loaded equipment into m_snapshotItem (with its variance and stat rolls),
    // remember its plus level and durability and the ingredient's first param.
    void UpdateEquipmentSnapshot();

    // The reinforce kinds of m_byReinforceKind.
    enum
    {
        KIND_ELIXIR          = 0,
        KIND_ATTRIBUTE_STONE = 1,
        KIND_MAGIC_STONE     = 2,
    };

public:
    BYTE        m_byReinforceKind;          // +0x130 KIND_* of the loaded ingredient
    BYTE        m_abyPad131[3];             // +0x131
    DWORD       m_dwSnapshotOptLevel;       // +0x134 the equipment's plus level at the start
    DWORD       m_dwSnapshotDurability;     // +0x138 the equipment's durability at the start
    DWORD       m_dwPad13C;                 // +0x13C (CSOItem alignment)
    CSOItem     m_snapshotItem;             // +0x140 the equipment at the start
    LWString    m_strIngredientParam;       // +0x310 the ingredient's first param
    DWORD       m_dwPad32C;                 // +0x32C
};

C_ASSERT(sizeof(CAlchemyMgrReinforce) == (sizeof(void*) == 8 ? 976 : 0x330));
C_ASSERT(offsetof(CAlchemyMgrReinforce, m_byReinforceKind) == (sizeof(void*) == 8 ? 384 : 0x130));
C_ASSERT(offsetof(CAlchemyMgrReinforce, m_dwSnapshotOptLevel) == (sizeof(void*) == 8 ? 388 : 0x134));
C_ASSERT(offsetof(CAlchemyMgrReinforce, m_dwSnapshotDurability) == (sizeof(void*) == 8 ? 392 : 0x138));
C_ASSERT(offsetof(CAlchemyMgrReinforce, m_snapshotItem) == (sizeof(void*) == 8 ? 400 : 0x140));
C_ASSERT(offsetof(CAlchemyMgrReinforce, m_strIngredientParam) == (sizeof(void*) == 8 ? 936 : 0x310));
