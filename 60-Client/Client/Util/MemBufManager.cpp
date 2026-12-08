#include <windows.h>

#include "MemBufManager.h"

#include "BSLib/BSDebug.h"                  // BSAssertDialog

static const char s_szMemBufManagerFile[] = "D:\\vss-od\\Silkroad\\Client\\client\\MemBufManager.cpp";

#ifndef SRO_CLIENT
CMemBufManager g_MemBufManager;
#endif

CMemBufManager::~CMemBufManager()
{
    Clear();
}

void CMemBufManager::Clear()
{
    for (LList<SMemBufData>::Type::iterator it = m_listData.begin(); it != m_listData.end(); ++it)
        operator delete(it->pBuffer);
    m_listData.clear();
}

SMemBufData* CMemBufManager::NewBlock()
{
    SMemBufData data;
    data.nCurSize = 0;
    data.pBuffer = operator new(BUF_SIZE);
    m_listData.push_back(data);
    SMemBufData& d = m_listData.back();
    if ((d.nCurSize != 0 || d.pBuffer != data.pBuffer) &&
        !BSAssertDialog(45, s_szMemBufManagerFile, "( d.nCurSize == 0) && ( d.pBuffer == data.pBuffer)"))
        __debugbreak();
    return &d;
}

SMemBufData* CMemBufManager::FindBlock(int nSize)
{
    for (LList<SMemBufData>::Type::iterator it = m_listData.begin(); it != m_listData.end(); ++it)
    {
        if (nSize + it->nCurSize <= BUF_SIZE)
            return &*it;
    }
    return NewBlock();
}

char* CMemBufManager::Alloc(int nSize)
{
    SMemBufData* pData = FindBlock(nSize);
    char* p = (char*)pData->pBuffer + pData->nCurSize;
    pData->nCurSize += nSize;
    if (pData->nCurSize > BUF_SIZE &&
        !BSAssertDialog(70, s_szMemBufManagerFile, "data.nCurSize <= BUF_SIZE"))
        __debugbreak();
    return p;
}

char* CMemBufManager::AllocString(int nLen)
{
    char* p = Alloc(nLen + 1);
    p[nLen] = 0;
    return p;
}
