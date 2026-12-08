#pragma once

#include <windows.h>

// SListCellStyle.h: the box of one CWin32ListCtrl cell state (name ours; 0x18 bytes, three of them
// in CWin32ListCtrl). CWin32ListCtrl::OnDrawItem 0x10010475 passes the fields to DrawBox 0x1000FFCA
// (CreatePen(nPenStyle, nPenWidth, crPen), CreateBrushIndirect({nBrushStyle, crBrush, lHatch}),
// Rectangle).

struct SListCellStyle
{
    UINT        nBrushStyle;    // +00 LOGBRUSH lbStyle
    COLORREF    crBrush;        // +04 LOGBRUSH lbColor
    ULONG_PTR   lHatch;         // +08 LOGBRUSH lbHatch
    int         nPenStyle;      // +0C
    COLORREF    crPen;          // +10
    int         nPenWidth;      // +14
};

C_ASSERT(sizeof(SListCellStyle) == 0x18);
