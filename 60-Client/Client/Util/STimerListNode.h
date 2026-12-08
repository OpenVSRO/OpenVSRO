#pragma once

#include <windows.h>
#include <stddef.h>   // offsetof

class CObjChild;

// Node of the global list of objects that own at least one timer (head CObjChild::s_pTimerObjects,
// 0x0110F7C0). Embedded in every CObjChild at +0x04 (CObjChild::m_timerNode). CObjChild::AddTimer
// links the object in front when its timer table goes from empty to non-empty; CObjChild::
// UpdateTimers and ~CObjChild unlink it once the table is empty again. The static walk
// CObjChild::UpdateAllObjectTimers (0xB934D0) keeps its position in s_pCursor, which Unlink
// advances, so an owner may unlink itself (or the next owner) while the walk runs.
struct STimerListNode
{
    STimerListNode*  pPrev;     // +0x00  NULL at the front
    STimerListNode*  pNext;     // +0x04
    CObjChild*       pOwner;    // +0x08  the object this node is embedded in
    STimerListNode** ppHead;    // +0x0C  head cell of the list the node was linked into

    // 0xB92470: link this node in front of *ppListHead, owned by pObject.
    void LinkFront(CObjChild* pObject, STimerListNode** ppListHead);
    // 0xB924B0: unlink this node. Advances s_pCursor when it stands on this node. The node's own
    // pPrev/pNext are left as they were (exact).
    void Unlink();

    static STimerListNode* s_pCursor;   // 0x0110F814  UpdateAllObjectTimers walk position
};

C_ASSERT(sizeof(STimerListNode) == 0x10);
C_ASSERT(offsetof(STimerListNode, pPrev)  == 0x00);
C_ASSERT(offsetof(STimerListNode, pNext)  == 0x04);
C_ASSERT(offsetof(STimerListNode, pOwner) == 0x08);
C_ASSERT(offsetof(STimerListNode, ppHead) == 0x0C);
