#include "IObjRenderer.h"

// 0xC40FD0 (dead: no callers). Installs the IObjRenderer vftable.
IObjRenderer::IObjRenderer()
{
}

// 0xC41370 (ordinary destructor body), slot 0 scalar deleting destructor 0xC41380.
IObjRenderer::~IObjRenderer()
{
    // Restore the interface vptr only; no cleanup, no free. The deleting-destructor thunk in slot 0
    // performs the operator delete when invoked with the low flag bit set.
}
