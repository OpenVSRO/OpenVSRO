#pragma once

// DefualtBlend<T> (the blend policy of BlendVariable, RTTI template argument; the spelling is the
// original's): the linear blend from *pFrom to *pTo at fRatio (0..1), truncated to T.
// The unsigned char instance is the out-of-line cdecl 0x854C20 (index BlendByte); the float instance
// is inlined into BlendVariable<float>::Update (0x7EDF30).
template <class T>
struct DefualtBlend
{
    static void Blend(const T* pFrom, const T* pTo, float fRatio, T* pOut)
    {
        *pOut = (T)(fRatio * (double)*pTo + (1.0 - fRatio) * (double)*pFrom);
    }
};
