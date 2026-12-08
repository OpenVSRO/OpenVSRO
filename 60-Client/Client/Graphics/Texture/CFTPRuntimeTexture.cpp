#include "CFTPRuntimeTexture.h"

// 0x4FC010: the base CTextureRuntime ctor (register with the manager) runs first; then the own
// scalar fields are cleared. m_strName self-constructs empty.
CFTPRuntimeTexture::CFTPRuntimeTexture()
{
    m_lRefCount = 0;
    m_dwParam = 0;
    m_dwTimeoutMs = 0;
}

// 0x4FC040 (+ 0x4FC2C0 deleting thunk): the original frees m_strName's buffer and tail-calls the
// base destructor; both are the implicit member/base destructor sequence here.
CFTPRuntimeTexture::~CFTPRuntimeTexture()
{
}
