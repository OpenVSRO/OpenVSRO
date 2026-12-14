#pragma once

#include <stddef.h>           // offsetof
#include "BSLib/PoolStl.h"    // LMap, LVector, LWString
#include "CGWnd.h"

class CIFWnd;
class CNIFWnd;
class CNIFButton;
class CNIFGauge;
class CIFSlotWithHelp;
class CIFInventory;
struct SItemRecord;

// CAlchemyMgr (RTTI .?AVCAlchemyMgr@@): the abstract manager of one page of the alchemy pane
// (CNIFAlchemyWnd): it validates the items dropped on the page's slots, loads them, shows the help
// text and the progress gauge, and sends the alchemy request. The pane owns four of them (disjointing
// CAlchemyMgrDecompAccessory, dismantling CAlchemyMgrDecompEquipment, manufacturing
// CAlchemyMgrManufacturing, strengthening CAlchemyMgrReinforce) and drives them through slots
// 38..62. A plain CGWnd-derived object (no runtime-class record, never created as a window).
// sizeof 0x130 (the smallest derived class, CAlchemyMgrDecompEquipment, is allocated with 304 bytes
// and adds no member). Base CGWnd at +0 (ctor 0xB9E270 / dtor 0xB9D7A0).
//
// Vtable 0xD8B804 (64 slots: CGWnd's 38 + 26 new); slots 0, 1 and 3..37 are CGWnd's. New slots:
//  38..54 pure (_purecall 0xB436FD), implemented by the pages
//  55 0x570400 SetStatusText   56 0x56ED30 SetProcessing      57 0x570430 ShowValidationError
//  58 0x574330 RefreshLoadedItems  59 0x56EE20 ResetProgress  60 0x56ED70 UpdateProgress
//  61 0x56EE50 IsProgressComplete  62 0x56EE70 IsProcessing
class CAlchemyMgr : public CGWnd
{
public:
    // slot 2: destructor 0x571830 (the scalar deleting 0x571AE0 frees through MemCacheFree).
    virtual ~CAlchemyMgr();

    // --- new pure slots (the page implementations) ---
    // slot 38: send the alchemy request of the loaded items.
    virtual void StartOperation() = 0;
    // slot 39: empty the slot pSlot (the main slot empties the whole page).
    virtual void ResetSlot(CIFSlotWithHelp* pSlot) = 0;
    // slot 40: cancel the page's operation on the server (the pane calls it when the page is left or
    // the game is exited while no result is shown).
    virtual void SendCancelRequest() = 0;
    // slot 41: empty every slot of the page and restore its help pictures / tooltips.
    virtual void ResetSlots() = 0;
    // slot 42: the page becomes active: empty the slots, the action button text / state / tooltip,
    // the gauge, not processing.
    virtual void InitializeOperation() = 0;
    // slot 43: an item was loaded into pSlot (the dependent slots are opened).
    virtual void OnSlotLoaded(CIFSlotWithHelp* pSlot) = 0;
    // slot 44: the action button shows the page's command text.
    virtual void SetIdleButtonText() = 0;
    // slot 45: the server answered the operation (nParam: the answer's value).
    virtual void OnOperationAnswer(int nParam) = 0;
    // slot 46: back to the idle state (button text, disabled, not pending, gauge 0).
    virtual void ResetOperation() = 0;
    // slot 47: the position of the result effect (m_nEffectX / m_nEffectY).
    virtual void UpdateEffectPosition() = 0;
    // slot 48: the operation is over: refresh the loaded items.
    virtual void CompleteOperation() = 0;
    // slot 49: activate the page (InitializeOperation).
    virtual void Activate() = 0;
    // slot 50: the loaded items allow the operation.
    virtual bool CanStart() = 0;
    // slot 51: an answer is still pending.
    virtual BYTE IsPending() = 0;
    // slot 52: 0 when the inventory item of pSource may go into pTarget, else an error code of
    // ShowValidationError (100: no target slot, from TryLoadItem).
    virtual int ValidateItem(CIFSlotWithHelp* pSource, CIFSlotWithHelp* pTarget) = 0;
    // slot 53: the help text of the page's state.
    virtual LWString* GetStatusText() = 0;
    // slot 54: the slot the inventory item of pSource goes into (NULL: none).
    virtual CIFSlotWithHelp* FindTargetSlot(CIFSlotWithHelp* pSource) = 0;

    // --- new slots with base bodies ---
    // slot 55 (0x570400): the help label shows strText.
    virtual void SetStatusText(const LWString& strText);
    // slot 56 (0x56ED30): the processing flag.
    virtual BYTE SetProcessing(BYTE bProcessing);
    // slot 57 (0x570430): the system message of the validation error nCode (2 .. 17).
    virtual void ShowValidationError(int nCode);
    // slot 58 (0x574330): empty (slot 39) every loaded slot whose item stack is used up.
    virtual void RefreshLoadedItems();
    // slot 59 (0x56EE20): the progress and the gauge restart from 0.
    virtual void ResetProgress();
    // slot 60 (0x56ED70): advance the progress by the elapsed server time and show it in the gauge;
    // true (and the progress restarts) when it is complete.
    virtual bool UpdateProgress();
    // slot 61 (0x56EE50): the gauge is full.
    virtual bool IsProgressComplete();
    // slot 62 (0x56EE70): the processing flag.
    virtual BYTE IsProcessing();

public:
    // 0x574270
    CAlchemyMgr();

    // --- inline setters of the pane (CNIFAlchemyWnd::OnBindControls) ---
    void SetSlotHosts(LMap<BYTE, CNIFWnd*>::Type* pHosts) { m_pSlotHosts = pHosts; }     // 0x56ED10
    void SetActionButton(CNIFButton* pButton)              { m_pActionButton = pButton; } // 0x56ED20
    void SetGauge(CNIFGauge* pGauge)                       { m_pGauge = pGauge; }         // 0x56ED50
    void SetHelpLabel(CIFWnd* pLabel)                      { m_pHelpLabel = pLabel; }     // 0x56ED60

    // 0x57A490: load the inventory item of pSource into its target slot (FindTargetSlot) when
    // ValidateItem allows it. 0 when loaded (or pSource is NULL), 100 without a target slot, else
    // the error code (shown by ShowValidationError).
    int TryLoadItem(CIFSlotWithHelp* pSource);

    // The rondo stacks of the inventory (free functions of the original; the callers pass this in ECX
    // but the bodies do not read it):
    // 0x570D20: the number of ITEM_ETC_ARCHEMY_RONDO_01 in the inventory.
    static int CountRondo01Items();
    // 0x570DC0: the first inventory slot holding ITEM_ETC_ARCHEMY_RONDO_01 (NULL: none).
    static CIFSlotWithHelp* FindRondo01Slot();
    // 0x570E40 / 0x570EE0: the same for ITEM_ETC_ARCHEMY_RONDO_02.
    static int CountRondo02Items();
    static CIFSlotWithHelp* FindRondo02Slot();

    // The item slot of the slot index byIndex (the page's host is created by the map when absent, as
    // the original's operator[] 0x5766E0 does).
    CIFSlotWithHelp* GetSlot(BYTE byIndex);

protected:
    // The item slot of a slot host of the map.
    static CIFSlotWithHelp* SlotOf(CNIFWnd* pHost);
    // The inventory panel (CGInterface main popup -> inventory; inlined in the original).
    static CIFInventory* GetInventory();
    // The item record of the inventory slot nSlot.
    static SItemRecord* GetInventoryRecord(int nSlot);
    // Load the item of the inventory slot pSource into pTarget: a copy of the item with its stack and
    // reference id, the source slot, the icon, the kinds and help target of pSource; pSource becomes
    // opaque again. Then OnSlotLoaded(pTarget). (Inlined three times in the original: TryLoadItem
    // 0x57A490 and the LoadRondo bodies 0x579F70 / 0x57A180.)
    void LoadSlotFrom(CIFSlotWithHelp* pTarget, CIFSlotWithHelp* pSource);
    // m_vecLoadedSlots = the inventory slots of the loaded slots (the main slot 0 is skipped when
    // bSkipFirst, the slots showing the empty-slot picture when bSkipPlaceholders).
    void CollectLoadedSlots(bool bSkipFirst, bool bSkipPlaceholders);
    // The gauge shows 0.
    void ClearGauge();

public:   // CNIFAlchemyWnd resets its powder slot too
    // The empty-slot picture of the alchemy slots.
    static const char* const s_szEmptySlotPicture;  // "interface\\skill\\skl_mastery_nothing.ddj"
protected:

public:
    CNIFGauge*                      m_pGauge;           // +0x084 the page's progress gauge (control 21)
    CNIFButton*                     m_pActionButton;    // +0x088 the pane's action button (control 22)
    CIFWnd*                         m_pHelpLabel;       // +0x08C the page's help label
    LWString                        m_astrHelpKey[3];   // +0x090 the page's help text keys (+0x90 item
                                                        //        loaded, +0xAC empty, +0xC8 ready)
    LWString                        m_strStatusText;    // +0x0E4 the text GetStatusText built
    LMap<BYTE, CNIFWnd*>::Type*     m_pSlotHosts;       // +0x100 the page's slot hosts by slot index
    LVector<BYTE>::Type             m_vecLoadedSlots;   // +0x104 the inventory slots sent with the request
    int                             m_nEffectX;         // +0x114 the result effect position
    int                             m_nEffectY;         // +0x118
    float                           m_fEffectStep;      // +0x11C set by the page ctors (0.12 / 0.025)
    float                           m_fLastTime;        // +0x120 server time of the last progress step
    float                           m_fDuration;        // +0x124 the progress duration in seconds
    float                           m_fElapsed;         // +0x128 the progress so far in seconds
    BYTE                            m_bPending;         // +0x12C an answer is pending
    BYTE                            m_bProcessing;      // +0x12D the operation runs
    BYTE                            m_abyPad12E[2];     // +0x12E

private:
    CAlchemyMgr(const CAlchemyMgr&);            // not defined
    CAlchemyMgr& operator=(const CAlchemyMgr&); // not defined
};

C_ASSERT(sizeof(CAlchemyMgr) == (sizeof(void*) == 8 ? 384 : 0x130));
C_ASSERT(offsetof(CAlchemyMgr, m_pGauge) == (sizeof(void*) == 8 ? 168 : 0x084));
C_ASSERT(offsetof(CAlchemyMgr, m_pActionButton) == (sizeof(void*) == 8 ? 176 : 0x088));
C_ASSERT(offsetof(CAlchemyMgr, m_pHelpLabel) == (sizeof(void*) == 8 ? 184 : 0x08C));
C_ASSERT(offsetof(CAlchemyMgr, m_astrHelpKey) == (sizeof(void*) == 8 ? 192 : 0x090));
C_ASSERT(offsetof(CAlchemyMgr, m_strStatusText) == (sizeof(void*) == 8 ? 288 : 0x0E4));
C_ASSERT(offsetof(CAlchemyMgr, m_pSlotHosts) == (sizeof(void*) == 8 ? 320 : 0x100));
C_ASSERT(offsetof(CAlchemyMgr, m_vecLoadedSlots) == (sizeof(void*) == 8 ? 328 : 0x104));
C_ASSERT(offsetof(CAlchemyMgr, m_nEffectX) == (sizeof(void*) == 8 ? 352 : 0x114));
C_ASSERT(offsetof(CAlchemyMgr, m_fEffectStep) == (sizeof(void*) == 8 ? 360 : 0x11C));
C_ASSERT(offsetof(CAlchemyMgr, m_fLastTime) == (sizeof(void*) == 8 ? 364 : 0x120));
C_ASSERT(offsetof(CAlchemyMgr, m_fElapsed) == (sizeof(void*) == 8 ? 372 : 0x128));
C_ASSERT(offsetof(CAlchemyMgr, m_bPending) == (sizeof(void*) == 8 ? 376 : 0x12C));
C_ASSERT(offsetof(CAlchemyMgr, m_bProcessing) == (sizeof(void*) == 8 ? 377 : 0x12D));
