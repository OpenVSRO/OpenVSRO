#include "MsgPool.h"

#include <map>
#include <stdio.h>
#include <string.h>
#include <strsafe.h>

#include "BSNet/NetEngineLog.h"

// 0x2209 wraps a session DWORD and the original opcode before the payload.
static WORD DumpOpcode(CMsg* pMsg)
{
    WORD wOpcode = *pMsg->m_pOpcode;
    if (wOpcode == 0x2209 && pMsg->m_wWritePos >= 12 && pMsg->m_nCapacity >= 12)
        return *(WORD*)pMsg->PtrAt(10);
    return wOpcode;
}

// AgentServer 0x46e1d0
CMsgPool::CMsgPool()
{
    m_pfnDump = NULL;
    m_nItemsPerBlock = 500;
    for (int i = 0; i < LIST_COUNT; ++i)
    {
        m_aList[i].qwHead = NO_MSG;
        m_aList[i].nUsed = 0;
    }
    m_nBlocks = 0;
    m_nCapacity = 0;
    SetName("NetEngine::MsgPool");
}

CMsgPool::~CMsgPool()
{
    for (DWORD i = 0; i < m_nBlocks; ++i)
        delete[] m_aBlock[i].pMsgs;
}

void CMsgPool::SetName(const char* pszName)
{
    m_strName = pszName && *pszName ? pszName : "Unknown";
}

void CMsgPool::GetCounters(DWORD* pdwTotal, DWORD* pdwUsed, DWORD* pdwFree)
{
    LONG nUsed = 0;
    for (int i = 0; i < LIST_COUNT; ++i)
        nUsed += m_aList[i].nUsed;
    *pdwTotal = m_nCapacity;
    *pdwUsed = nUsed > 0 ? nUsed : 0;
    *pdwFree = *pdwTotal > *pdwUsed ? *pdwTotal - *pdwUsed : 0;
}

// The list of the calling thread.
DWORD CMsgPool::ThreadList()
{
    static std::atomic<DWORD> s_dwNext;
    static thread_local DWORD t_dwList = s_dwNext++ % LIST_COUNT;
    return t_dwList;
}

// The number of a message: its block in the high word, its place in the block in the low one.
CMsg* CMsgPool::FromNumber(DWORD dwNumber) const
{
    return m_aBlock[dwNumber >> 16].pMsgs + (dwNumber & 0xFFFF);
}

void CMsgPool::PushFree(FREE_LIST& list, CMsg* pMsg)
{
    ULONGLONG qwHead = list.qwHead.load(std::memory_order_relaxed);
    ULONGLONG qwNew;
    do
    {
        pMsg->m_dwPoolNext.store((DWORD)qwHead, std::memory_order_relaxed);
        qwNew = (((qwHead >> 32) + 1) << 32) | pMsg->m_dwPoolNumber;
    } while (!list.qwHead.compare_exchange_weak(qwHead, qwNew, std::memory_order_release,
                                                std::memory_order_relaxed));
}

CMsg* CMsgPool::PopFree(FREE_LIST& list)
{
    ULONGLONG qwHead = list.qwHead.load(std::memory_order_acquire);
    for (;;)
    {
        if ((DWORD)qwHead == NO_MSG)
            return NULL;
        // Another thread may take the message meanwhile: its memory stays, and the exchange fails.
        CMsg* pMsg = FromNumber((DWORD)qwHead);
        const ULONGLONG qwNew = (((qwHead >> 32) + 1) << 32)
                                | pMsg->m_dwPoolNext.load(std::memory_order_relaxed);
        if (list.qwHead.compare_exchange_weak(qwHead, qwNew, std::memory_order_acquire,
                                              std::memory_order_acquire))
        {
            return pMsg;
        }
    }
}

// A free message, first from list dwList, which it belongs to from now on.
CMsg* CMsgPool::TakeFree(DWORD dwList)
{
    for (DWORD i = 0; i < LIST_COUNT;)
    {
        CMsg* pMsg = PopFree(m_aList[(dwList + i) % LIST_COUNT]);
        if (!pMsg)
        {
            ++i;
            continue;
        }
        if (pMsg->m_lInUse)
        {
            // AgentServer 0x46fcc0
            NetEngineLog(0x2000001, "someone try to allocate msg which is already in use !!! [0x%x]",
                         *pMsg->m_pOpcode);
            continue;
        }
        pMsg->m_dwPoolList = dwList;
        ++m_aList[dwList].nUsed;
        return pMsg;
    }
    return NULL;
}

CMsg* CMsgPool::Alloc()
{
    const DWORD dwList = ThreadList();
    CMsg* pMsg = TakeFree(dwList);
    if (!pMsg)
    {
        CSingleLockBS lock(&m_cs, TRUE);
        // Another thread may have added a block meanwhile, or take this one's.
        while (!(pMsg = TakeFree(dwList)))
        {
            if (!AllocItemBlock(dwList))
                return NULL;
        }
    }

    if (pMsg->m_pExtBuf)
    {
        CSingleLockBS lock(&m_cs, TRUE);
        pMsg->Reset(0);
    }
    else
    {
        pMsg->Reset(0);
    }
    InterlockedExchange(&pMsg->m_lInUse, 1);
    return pMsg;
}

void CMsgPool::Free(CMsg* pMsg)
{
    if (!pMsg)
        return;
    if (!InterlockedExchange(&pMsg->m_lInUse, 0))
    {
        // AgentServer 0x46e2f0
        NetEngineLog(0x2000001, "someone try to free msg already freed !!! [0x%x]",
                     *pMsg->m_pOpcode);
        return;
    }
    FREE_LIST& list = m_aList[pMsg->m_dwPoolList];
    --list.nUsed;
    PushFree(list, pMsg);
}

BOOL CMsgPool::AllocItemBlock(DWORD dwList)
{
    const int nCount = m_nItemsPerBlock;
    const DWORD dwBlock = m_nBlocks;
    if (nCount <= 0 || nCount > 0x10000 || dwBlock >= MAX_BLOCKS)
    {
        NetEngineLog(0x2000000, "CChunkAllocatorMT_For_CMsg::AllocItemBlock() Failed");
        return FALSE;
    }

    CMsg* pMsgs;
    try
    {
        pMsgs = new CMsg[nCount];
    }
    catch (...)
    {
        WriteAllocatorExceptionLog();
        return FALSE;
    }

    m_aBlock[dwBlock].pMsgs = pMsgs;
    m_aBlock[dwBlock].nCount = nCount;
    m_nBlocks = dwBlock + 1;
    m_nCapacity += nCount;
    for (int i = nCount - 1; i >= 0; --i)
    {
        pMsgs[i].m_dwPoolNumber = dwBlock << 16 | i;
        PushFree(m_aList[dwList], &pMsgs[i]);
    }
    return TRUE;
}

// Calls f for each handed-out message. Under m_cs.
template <class F>
void CMsgPool::ForEachUsed(F f)
{
    for (DWORD i = 0; i < m_nBlocks; ++i)
    {
        for (int k = 0; k < m_aBlock[i].nCount; ++k)
        {
            if (m_aBlock[i].pMsgs[k].m_lInUse)
                f(&m_aBlock[i].pMsgs[k]);
        }
    }
}

void CMsgPool::DumpEntries(int nThreshold)
{
    typedef std::map<DWORD, DWORD> CountMap;
    CountMap mapCount;
    FILE* pFile = NULL;
    DWORD nLines = 0;
    PFN_DUMP pfnDump = m_pfnDump;
    if (!pfnDump)
        return;

    CSingleLockBS lock(&m_cs, TRUE);
    ForEachUsed([&](CMsg* pMsg)
    {
        DWORD dwOpcode = DumpOpcode(pMsg);
        CountMap::iterator itCount = mapCount.find(dwOpcode);
        DWORD dwCount = 0;
        if (itCount == mapCount.end())
        {
            mapCount.insert(CountMap::value_type(dwOpcode, 1));
        }
        else
        {
            ++itCount->second;
            dwCount = itCount->second;
        }

        if (nThreshold > 10000 && dwCount > (DWORD)(nThreshold / 2) && dwOpcode == 0x200A &&
            nLines < 1000)
        {
            char szText[504];
            const int nText = *pMsg->m_pOpcode == 0x2209 ? 18 : 12;
            const int nEnd = pMsg->m_wWritePos < pMsg->m_nCapacity
                                ? pMsg->m_wWritePos : pMsg->m_nCapacity;
            if (nEnd < nText)
                return;
            WORD wLen = *(WORD*)pMsg->PtrAt(nText - 2);
            if (wLen > nEnd - nText)
                return;
            if (wLen > 500)
                wLen = 500;
            if (wLen)
                memcpy(szText, pMsg->PtrAt(nText), wLen);
            szText[wLen] = 0;

            SYSTEMTIME st;
            GetLocalTime(&st);
            if (!pFile)
            {
                char szFile[MAX_PATH];
                StringCchPrintfA(szFile, MAX_PATH, "%02d-%02d-%02d-%02d_LogContent.txt",
                                 st.wMonth, st.wDay, st.wHour, st.wMinute);
                if (fopen_s(&pFile, szFile, "a"))
                    return;
            }
            fprintf(pFile, "%04d-%02d-%02d\t%02d:%02d:%02d\t%s\n", st.wYear, st.wMonth, st.wDay,
                    st.wHour, st.wMinute, st.wSecond, szText);
            ++nLines;
        }
    });
    if (pFile)
        fclose(pFile);

    DWORD dwTotal = 0;
    for (CountMap::iterator it = mapCount.begin(); it != mapCount.end(); ++it)
    {
        pfnDump(it->first, it->second);
        dwTotal += it->second;
    }
    pfnDump(0xFFFF, dwTotal);
}

void CMsgPool::WriteAllocatorExceptionLog()
{
    FILE* pFile = NULL;
    if (fopen_s(&pFile, "MsgAllocatorException.log", "a"))
        return;

    typedef std::map<DWORD, DWORD> CountMap;
    CountMap mapCount;
    ForEachUsed([&](CMsg* pMsg)
    {
        DWORD dwOpcode = DumpOpcode(pMsg);
        CountMap::iterator itCount = mapCount.find(dwOpcode);
        if (itCount == mapCount.end())
            mapCount.insert(CountMap::value_type(dwOpcode, 1));
        else
            ++itCount->second;
    });

    DWORD dwTotal = 0;
    for (CountMap::iterator it = mapCount.begin(); it != mapCount.end(); ++it)
    {
        fprintf_s(pFile, "[%s] \tMsgID : 0x%X \t %d\r\n", m_strName.c_str(), it->first,
                  it->second);
        dwTotal += it->second;
    }
    fprintf_s(pFile, "Total Count %d\r\n\r\n", dwTotal);
    fclose(pFile);
}
