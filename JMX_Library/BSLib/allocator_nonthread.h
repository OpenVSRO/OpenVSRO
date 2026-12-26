#pragma once

// std::allocator_nonthread<T> of the game client (SRO_CLIENT): the RTTI of the original names it in
// the std namespace (".?AV?$allocator_nonthread@_W@std@@" inside CMemPool<.., std::basic_string<
// wchar_t, .., std::allocator_nonthread<wchar_t> >, ..>, std::n_vector<T, std::allocator_nonthread<T>
// > in the SEE* parameter templates). There it allocates from an unlocked pool (Allocate 0x401ED0,
// Deallocate 0x402AE0) and serves the client project's own containers (LString / LWString / LList
// ..., BSLib/PoolStl.h). Here it is the library's std::allocator.

#ifdef SRO_CLIENT

#include <memory>

namespace std
{
template <class T>
using allocator_nonthread = allocator<T>;
}

#endif // SRO_CLIENT
