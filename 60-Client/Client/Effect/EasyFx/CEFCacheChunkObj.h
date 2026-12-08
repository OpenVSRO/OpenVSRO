#pragma once

#include "CEFChunkObj.h"

// CEFCacheChunkObj<T,N,nCache> (RTTI .?AV?$CEFCacheChunkObj@VT@@$0N@$0nCache@@@; vptr only, 1 slot). The
// pooled-allocation base of the EasyFx objects the resource caches hand out (CEFStoredEffect: N 256,
// nCache 128; vftable 0xE0F7F8, slot 0 the pool's Recycle 0xCB8D40). No members of its own; the cache
// size is a template argument only.
template <class T, int N, int nCache>
class CEFCacheChunkObj : public CEFChunkObj<T, N>
{
};
