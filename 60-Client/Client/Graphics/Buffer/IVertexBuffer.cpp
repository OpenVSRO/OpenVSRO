#include "IVertexBuffer.h"

// 0xC02090
IVertexBuffer::IVertexBuffer()
{
    // vptr install, then zero the five dwords; return this.
    m_field04 = 0;
    m_field08 = 0;
    m_field0C = 0;
    m_field10 = 0;
    m_field14 = 0;
}

// 0xC02640 (ordinary destructor body), slot 0 scalar deleting destructor 0xC027D0.
IVertexBuffer::~IVertexBuffer()
{
    // Restore the vptr only; no field cleanup, no free. The slot-0 deleting thunk frees through the CRT
    // when invoked with the low flag bit set.
}

// slot 1: 0xC020B0 nullsub (empty in the base; concrete buffers override it as Release).
void IVertexBuffer::Release()
{
}

// 0xC020C0
int IVertexBuffer::InitializeDescriptor(const int* pSource, int strideOrKind, const int* pSecondary, int /*unused*/)
{
    m_field14 = *pSource;
    m_field10 = strideOrKind;
    m_field04 = *pSecondary;
    return 1;
}
