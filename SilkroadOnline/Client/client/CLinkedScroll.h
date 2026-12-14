#pragma once

#include <windows.h>

// CLinkedScroll (RTTI .?AVCLinkedScroll@@, vftable 0x00D9F8A8, 4 slots). Polymorphic root, no base,
// object extent 0x08 (vptr + one scroll-bar link). Abstract: slots 1-3 are pure. It is inherited (at
// +0x36C) by CIFVScrollColumnView / CIFListCtrl / CIFPML beside CIFWnd; those are consumers, not bases.
class CIFScrollBar;  // the linked scroll bar (CIFScrollBar.h)

class CLinkedScroll
{
public:
    // The constructor (not in the seed set) installs the vptr and zeroes m_pScrollBar.
    CLinkedScroll();

    // 0x65A5F0: non-virtual destructor; only reinstalls the vptr (no field teardown).
    ~CLinkedScroll();

    // 0x65A600 (vftable slot 0): detach the previous bar when clearing, store the new bar, and attach it.
    virtual int SetScrollBar(CIFScrollBar* scrollBar);

    // vftable slots 1-3: pure in CLinkedScroll; derived classes supply the bodies.
    // slot 1 (0x00D9F8AC): the linked bar moved to nPos (CIFScrollBar::SetPos, `push pos`).
    virtual void OnScrollPos(int nPos) = 0;
    // slot 2 (0x00D9F8B0): the content extent (SyncScrollBar: the bar's max = this - slot 3).
    virtual int GetContentExtent() = 0;
    // slot 3 (0x00D9F8B4): the visible extent.
    virtual int GetVisibleExtent() = 0;

    // 0x65A630: with a bar linked, set its range to 0 .. content - visible (keeping its line step)
    // and scroll it to the end.
    void SyncScrollBar();

public:
    CIFScrollBar* m_pScrollBar;  // +0x04  the linked scroll bar, or null
};

C_ASSERT(sizeof(CLinkedScroll) == (sizeof(void*) == 8 ? 16 : 0x08));
