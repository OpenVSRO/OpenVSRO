#pragma once

// DefualtCopy<T> (the copy policy of BlendVariable, RTTI template argument; the spelling is the
// original's): a plain assignment. No code of its own in the binary (always inlined).
template <class T>
struct DefualtCopy
{
    static void Copy(T& dst, const T& src) { dst = src; }
};
