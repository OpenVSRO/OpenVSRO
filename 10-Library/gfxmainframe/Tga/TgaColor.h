#pragma once

// TgaColor.h: STgaColor, one pixel as CTga::GetPixel returns it and CTga::SetPixel takes it (by
// value): red, green, blue, alpha bytes (the image itself stores blue, green, red, alpha). No
// name in the binary (names ours). Its constructor is inline (out-of-line copy 0xBBA220, no
// caller; inlined at the start of CTga::GetPixel).

#include <windows.h>

struct STgaColor
{
    // 0xBBA220: stores alpha, blue, green, red in that order.
    STgaColor()
    {
        byRed = byGreen = byBlue = byAlpha = 0;
    }

    BYTE    byRed;      // +00
    BYTE    byGreen;    // +01
    BYTE    byBlue;     // +02
    BYTE    byAlpha;    // +03
};

C_ASSERT(sizeof(STgaColor) == 4);
