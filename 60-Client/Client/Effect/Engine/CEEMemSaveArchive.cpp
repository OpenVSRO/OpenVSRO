#include "CEEMemSaveArchive.h"

#include <stdlib.h>
#include <string.h>

// 0xCC47D0
CEEMemSaveArchive::CEEMemSaveArchive()
{
    m_nTotalSize = 0;
}

// 0xCC46E0
CEEMemSaveArchive::~CEEMemSaveArchive()
{
    FreeChunks();
}

// 0xCC4A00
void CEEMemSaveArchive::Write(const void* pData, size_t nSize)
{
    SChunk chunk;
    chunk.pData = ::operator new(nSize);
    chunk.nSize = nSize;
    memcpy(chunk.pData, pData, nSize);
    m_nTotalSize += nSize;
    m_chunks.push_back(chunk);
}

// 0xCC4600
void CEEMemSaveArchive::FreeChunks()
{
    for (LList<SChunk>::Type::iterator it = m_chunks.begin(); it != m_chunks.end(); ++it)
        free(it->pData);    // operator new is malloc in this CRT
    m_chunks.clear();
}

// 0xCC4A60
CEEMemSaveArchive::SChunk* CEEMemSaveArchive::Concatenate()
{
    if (!m_nTotalSize)
    {
        FreeChunks();
        return NULL;
    }

    SChunk whole;
    whole.pData = ::operator new(m_nTotalSize);
    char* pCursor = static_cast<char*>(whole.pData);
    for (LList<SChunk>::Type::iterator it = m_chunks.begin(); it != m_chunks.end(); )
    {
        if (it->nSize)
        {
            memcpy(pCursor, it->pData, it->nSize);
            free(it->pData);
            pCursor += it->nSize;
        }
        it = m_chunks.erase(it);
    }
    whole.nSize = m_nTotalSize;
    m_chunks.push_back(whole);
    return &m_chunks.back();
}

// 0xCC4B90
void CEEMemSaveArchive::WriteTo(IEESaveArchive* pArchive)
{
    SChunk* pWhole = Concatenate();
    if (pWhole)
        pArchive->Write(pWhole->pData, pWhole->nSize);
}
