#pragma once

#include <windows.h>
#include <stddef.h>

class CNIFScrollBar;   // the linked scroll bar (CNIFScrollBar.h)

// CNLinkedScroll (RTTI .?AVCNLinkedScroll@@). Abstract root, no base, primary vftable 0xE17C38 with
// 4 slots: slot 0 is the concrete SetLinkedScroll, slots 1-3 are __purecall. The constructor and the
// non-deleting destructor are non-virtual (both only (re)install the vptr). Proven accessed extent is
// 0x08 (vptr + one pointer); the exact total size is not established, so sizeof is not asserted.
class CNLinkedScroll
{
public:
    // 0x479510: install the vftable and clear m_pLinked. (Dead as a standalone body under the
    // no-callers rule, but derived types - e.g. CNIFVerticalScroll - call it.)
    CNLinkedScroll();
    // 0x479520: re-install the vftable only; no field cleanup, no free. Non-virtual.
    ~CNLinkedScroll();

    // 0x479530 (vslot 0): detach the previously linked target (clearing its back-reference only when
    // unlinking), store the new one, point its back-reference at this, and refresh the scroll range.
    // Returns the previously linked target pointer (as the original does) when unlinking, else 0 (the
    // original tail-jumps into UpdateScrollRange, which returns nothing).
    virtual INT_PTR SetLinkedScroll(CNIFScrollBar* pLinked);

    // Slots 1-3 are __purecall in the original table. Slot 1 takes the linked bar's position (CNIFListCtrl
    // 0x484BC0, `ret 4`: the first visible row); slots 2 / 3 are the extents UpdateScrollRange reads
    // (thiscall, no argument, int).
    virtual void OnScrollPos(int nPos) = 0;  // vslot 1
    virtual int  GetContentExtent() = 0;  // vslot 2: the whole content (e.g. the row count)
    virtual int  GetVisibleExtent() = 0;  // vslot 3: the part that fits the window

    // 0x479560 (this in ESI): with a linked scroll bar, its range becomes 0 .. content - visible
    // (CNIFScrollBar::SetRange inlined, keeping its line step; the bar moves to 0), then the bar is
    // scrolled to content - visible.
    void UpdateScrollRange();

public:
    CNIFScrollBar*  m_pLinked;            // +0x04 the linked bar (its m_pLinkedScroll points back)
};
C_ASSERT(offsetof(CNLinkedScroll, m_pLinked) == (sizeof(void*) == 8 ? 8 : 0x04));
