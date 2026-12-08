#pragma once

#include "Client/Effect/Engine/CEERefObject.h"
#include "CEFChunkObj.h"

// CEFChunkRefObj<T,N> (RTTI .?AV?$CEFChunkRefObj@VT@@$0N@@@; bases CEERefObject (+0x00) and
// CEFChunkObj<T,N> (+0x0C); sizeof 0x10). A reference-counted pooled object: when its retirement is
// requested and no reference is left (CEERefObject::RequestRetirement), OnRetirementReady returns it
// to its pool. CEFGroup and CEFElement derive from it (vftables e.g. 0xE0EC34 / 0xE0EBE4, chunk tables
// 0xE0EC2C / 0xE0EBDC).
template <class T, int N>
class CEFChunkRefObj : public CEERefObject, public CEFChunkObj<T, N>
{
public:
    // 0xC87950 (CEFGroup) / 0xC86640 (CEFElement): inline in the derived constructors.
    CEFChunkRefObj()
    {
    }

    // slot 0 (0xC87990 / 0xC86670)
    virtual ~CEFChunkRefObj()
    {
    }

    // slot 2 (0xC878F0 / 0xC86690): back into the pool.
    virtual void OnRetirementReady()
    {
        this->Recycle();
    }
};
