#pragma once

#include <windows.h>          // C_ASSERT
#include <stddef.h>           // offsetof
#include "BSLib/PoolStl.h"    // LMap

class CIFWnd;

// SVScrollColumn: one column of a CIFVScrollColumnView (the element of its column vector, 0x1C
// bytes; name ours, no RTTI). A column holds page windows by control id and shows one of them at a
// time. Built by the ctor 0x7DC0C0 (CIFVScrollColumnView::AddColumn); the copy / assignment / vector
// growth helpers around 0x7DBA40..0x7DC440 are the library's.
struct SVScrollColumn
{
    typedef LMap<int, CIFWnd*>::Type PageMap;

    // 0x7DC0C0: column nIndex at x offset nLeft, nWidth wide, no page.
    SVScrollColumn(int nIndex, int nLeft, int nWidth);

    // 0x7DBA80: the shown page hides, page nPageId shows and becomes the current one (it must exist).
    CIFWnd* SelectPage(int nPageId);

    int         nIndex;         // +0x00 its place in the view
    int         nLeft;          // +0x04 x offset from the view's left edge
    int         nWidth;         // +0x08
    PageMap     mapPages;       // +0x0C the pages by control id
    CIFWnd*     pCurrentPage;   // +0x18 the shown page
};

C_ASSERT(offsetof(SVScrollColumn, mapPages) == (sizeof(void*) == 8 ? 16 : 0x0C));
C_ASSERT(offsetof(SVScrollColumn, pCurrentPage) == (sizeof(void*) == 8 ? 32 : 0x18));
C_ASSERT(sizeof(SVScrollColumn) == (sizeof(void*) == 8 ? 40 : 0x1C));
