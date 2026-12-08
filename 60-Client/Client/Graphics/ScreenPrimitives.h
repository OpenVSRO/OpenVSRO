#pragma once

// ScreenPrimitives.h: the screen-space primitives in one colour (free cdecl functions 0x841F30 ..
// 0x842230; no owner class in the binary, file name ours). They draw untextured pre-transformed
// vertices with the colour as the texture factor.

#include <windows.h>

// 0x842090: a horizontal line from x1 to x2 at y, drawn in pieces of nSegment pixels (the last one clipped
// to x2).
void DrawSegmentedHorizontalLine(int x1, int y, int x2, int nSegment, DWORD dwColor);
// 0x842230: the rectangle (nLeft, nTop) .. (nRight, nBottom) filled with dwColor.
void DrawScreenFilledRect(int nLeft, int nTop, int nRight, int nBottom, DWORD dwColor);
