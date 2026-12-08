#pragma once

#include <windows.h>

struct GOBJ_PLACE;
namespace AI
{
class CTactics;
}

// CPositioner (vftable 0xAF96B4, 0x28 bytes): the 8 places around an object (the member +0x04
// of CGObjPC_COSManager). Each slot is a direction around the object and holds the tactics of
// the pet / mercenary standing there; the tactics keeps its slot index (+0xE4).
class CPositioner
{
public:
    enum
    {
        SLOT_COUNT = 8,
    };

    // sub_5552E0 (positioner in eax): the count, then the slots.
    CPositioner()
    {
        m_nCount = 0;
        ClearSlots();
    }
    // sub_555320 (deleting destructor 0x555300)
    virtual ~CPositioner();

    // sub_555330 (positioner in eax; sub_4F9DC0): the slots, then the count.
    CPositioner* Reset()
    {
        CPositioner* pThis = ClearSlots();
        pThis->m_nCount = 0;
        return pThis;
    }

    // sub_555480 (positioner in eax)
    CPositioner* ClearSlots()
    {
        for (int i = 0; i < SLOT_COUNT; ++i)
            m_apSlot[i] = NULL;
        return this;
    }

    // sub_5554B0 (positioner in eax, slot in ecx; tactics pushed): the tactics gives up its
    // slot (only when it holds it). Returns the positioner.
    CPositioner* Leave(DWORD dwSlot, AI::CTactics* pTactics);
    // sub_555460 (positioner in eax, slot in ecx, tactics in esi; place pushed): the slot is
    // given up and a slot around the place is taken again. Returns 0.
    int Take(DWORD dwSlot, AI::CTactics* pTactics, const GOBJ_PLACE* pPlace);
    // sub_555340 (place in ecx, positioner in ebx; tactics pushed): the slot of the direction
    // from the place to the tactics' owner, or the nearest free one; -1 when the two regions
    // are not near each other.
    int TakeAround(const GOBJ_PLACE* pPlace, AI::CTactics* pTactics);
    // sub_5554A0 (slot in eax, tactics in edx, positioner in ecx): the slot is set, counted when
    // it was free. Returns the slot.
    int SetSlot(int nSlot, AI::CTactics* pTactics);
    // sub_5554D0 (step in eax, positioner in edx, slot in esi): the step is advanced and the slot
    // that far after, then before the slot is tried; -1 when both are taken.
    int FindFreeSlot(int* pnStep, int nSlot);

public:
    int             m_nCount;                   // +04 the used slots
    AI::CTactics*   m_apSlot[SLOT_COUNT];       // +08
};

C_ASSERT(FIELD_OFFSET(CPositioner, m_nCount) == 0x04);
C_ASSERT(FIELD_OFFSET(CPositioner, m_apSlot) == 0x08);
C_ASSERT(sizeof(CPositioner) == 0x28);
