#pragma once

// defblend<T> (no RTTI of its own; the default blend policy of CEEBlend<T, defblend<T> >, a template
// argument in the RTTI names, e.g. .?AV?$CEEBlend@VVector@@U?$defblend@VVector@@@@@@). The weighted sum
// of two keys: a * fWeightA + b * fWeightB (out of line for Vector 0xC87E20 and unsigned char
// 0xCB9AF0, the latter truncated to the byte).
template <class T>
struct defblend
{
    static T Blend(const T& a, const T& b, float fWeightA, float fWeightB)
    {
        return static_cast<T>(a * fWeightA + b * fWeightB);
    }
};
