#include "CLinkedScroll.h"
#include "CIFScrollBar.h"   // CIFScrollBar::SetLinkedView (0x6592F0) / SetRangeKeepStep / SetPos

// The constructor is not in the seed set; it installs the vptr (compiler-emitted) and zeroes the link.
CLinkedScroll::CLinkedScroll()
{
    m_pScrollBar = 0;
}

// 0x65A5F0
CLinkedScroll::~CLinkedScroll()
{
    // Reinstall the vptr only (compiler-emitted); no field teardown in the original.
}

// 0x65A600 (vftable slot 0)
int CLinkedScroll::SetScrollBar(CIFScrollBar* scrollBar)
{
    // 0 when there is neither an old nor a new bar (the original returns an uninitialised EAX).
    int result = 0;

    if ( m_pScrollBar && !scrollBar )
        result = m_pScrollBar->SetLinkedView(0);  // detach the old bar
    m_pScrollBar = scrollBar;
    if ( scrollBar )
        return scrollBar->SetLinkedView(this);    // attach the new bar
    return result;
}

// 0x65A630
void CLinkedScroll::SyncScrollBar()
{
    if ( !m_pScrollBar )
        return;
    int nVisible = GetVisibleExtent();
    int nMax = GetContentExtent() - nVisible;
    m_pScrollBar->SetRangeKeepStep(0, nMax);
    m_pScrollBar->SetPos(nMax);
}
