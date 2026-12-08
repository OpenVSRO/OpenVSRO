#include "CEFMesh.h"

#include <new>        // operator new
#include <stdlib.h>   // free (operator new maps to malloc in this CRT; the original frees both buffers with free)

// 0xCAF680
CEFMesh::CEFMesh()
    : m_pVertices(NULL), m_nVertices(0), m_pIndices(NULL), m_nIndices(0)
{
}

// 0xCAF6A0
CEFMesh::~CEFMesh()
{
    if (m_pVertices)
        free(m_pVertices);
    if (m_pIndices)
        free(m_pIndices);
}

// 0xCAF7B0
SEFVertex* CEFMesh::AllocVertices(WORD nCount)
{
    if (m_pVertices)
        free(m_pVertices);
    m_pVertices = static_cast<SEFVertex*>(operator new(sizeof(SEFVertex) * nCount));
    m_nVertices = nCount;
    return m_pVertices;
}

// 0xCAF6D0
WORD* CEFMesh::AllocIndices(WORD nCount)
{
    if (m_pIndices)
        free(m_pIndices);
    m_pIndices = static_cast<WORD*>(operator new(sizeof(WORD) * nCount));
    m_nIndices = nCount;
    return m_pIndices;
}
