#pragma once

#include <windows.h>

// diffuseblend (RTTI .?AUdiffuseblend@@ as the blend policy of CEEBlend<unsigned long,diffuseblend>).
// The blend of two ARGB colours by channel: every byte is a * fWeightA + b * fWeightB, truncated
// (0xC8FCC0).
struct diffuseblend
{
    // 0xC8FCC0
    static DWORD Blend(const DWORD& a, const DWORD& b, float fWeightA, float fWeightB)
    {
        DWORD dwResult = 0;
        for (int nShift = 0; nShift < 32; nShift += 8)
        {
            BYTE byA = (BYTE)(a >> nShift);
            BYTE byB = (BYTE)(b >> nShift);
            BYTE byChannel = (BYTE)(int)(byA * fWeightA + byB * fWeightB);
            dwResult |= (DWORD)byChannel << nShift;
        }
        return dwResult;
    }
};
