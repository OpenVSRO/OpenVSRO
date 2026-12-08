#include "PackedDateTime.h"

void PackedDateTime_GetLocal(DWORD* pdwOut)
{
    SYSTEMTIME st;
    GetLocalTime(&st);
    *pdwOut = ((BYTE)st.wYear - 16) & 0x3F
            | (((st.wMonth & 0xF)
                | (16 * ((st.wDay & 0x1F)
                         | (32 * ((st.wHour & 0x1F)
                                  | (32 * ((st.wSecond << 6) | (st.wMinute & 0x3F)))))))) << 6);
}

int PackedDateTime_Compare(const DWORD* pdwLeft, const DWORD* pdwRight)
{
    DWORD dwLeft = *pdwLeft;
    DWORD dwRight = *pdwRight;
    if (dwLeft == dwRight)
        return 0;
    static const int s_anShift[5] = { 0, 6, 10, 15, 20 };
    static const DWORD s_adwMask[5] = { 0x3F, 0xF, 0x1F, 0x1F, 0x3F };
    for (int i = 0; i < 5; ++i)
    {
        DWORD l = (dwLeft >> s_anShift[i]) & s_adwMask[i];
        DWORD r = (dwRight >> s_anShift[i]) & s_adwMask[i];
        if (l > r)
            return -1;
        if (l < r)
            return 1;
    }
    if ((dwLeft >> 26) > (dwRight >> 26))
        return -1;
    return (dwLeft >> 26) < (dwRight >> 26);
}
