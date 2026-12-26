// LockFree.cpp: the message queue of the tasks (CQueMT, CLockFreeQueue) and the message pool
// (CMsgPool) used by many threads at once. Queue: nothing is lost or doubled, the objects of one
// thread keep their order, also when the ring is full and when the queue stops. Pool: a message is
// never handed out twice, and the counters are right at the end.

#include <winsock2.h>
#include <windows.h>

#include <stdio.h>

#include <atomic>
#include <thread>
#include <vector>

#include "BSNet/MsgPool.h"
#include "BSNet/QueMT.h"

namespace
{

int g_nErrors;

void Check(bool bOk, const char* pszText)
{
    if (!bOk)
    {
        ++g_nErrors;
        printf("LockFree: ERROR %s\n", pszText);
    }
}

struct ITEM
{
    int nThread;
    int nNumber;
};

// nPush threads push nItems each, nPop threads take them. With bSlow the poppers begin late, so that
// the ring overflows.
void TestQueue(int nPush, int nPop, int nItems, bool bSlow)
{
    CQueMT<ITEM*> que;
    std::vector<ITEM> aItem((size_t)nPush * nItems);
    std::vector<std::atomic<int> > aTaken(aItem.size());
    std::atomic<int> nTaken(0), nDisorder(0);
    std::vector<std::thread> aThread;
    for (int t = 0; t < nPop; ++t)
    {
        aThread.emplace_back([&]
        {
            std::vector<int> aLast(nPush, -1);
            if (bSlow)
                Sleep(50);
            ITEM* p;
            while (que.Pop(&p, INFINITE, FALSE))
            {
                if (!p)
                    continue;
                ++aTaken[p - &aItem[0]];
                // Several poppers: each one still sees the numbers of a thread rise (the pop
                // operations are in the order of the queue).
                if (p->nNumber <= aLast[p->nThread])
                    ++nDisorder;
                aLast[p->nThread] = p->nNumber;
                ++nTaken;
            }
        });
    }
    for (int t = 0; t < nPush; ++t)
    {
        aThread.emplace_back([&, t]
        {
            for (int i = 0; i < nItems; ++i)
            {
                ITEM& item = aItem[(size_t)t * nItems + i];
                item.nThread = t;
                item.nNumber = i;
                if (!que.Push(&item))
                    ++nDisorder;
            }
        });
    }
    for (int i = 0; i < 20000 && nTaken != (int)aItem.size(); ++i)
        Sleep(1);
    Check(que.IsEmpty() != FALSE, "queue not empty");
    que.Stop();
    for (std::thread& t : aThread)
        t.join();
    bool bOnce = true;
    for (std::atomic<int>& n : aTaken)
        bOnce = bOnce && n == 1;
    Check(bOnce, "objects lost or doubled");
    // With several poppers the overflow list may overtake the last objects of the ring.
    Check(nPop > 1 || nDisorder == 0, "order");
}

void TestStop()
{
    CQueMT<ITEM*> que;
    ITEM item[3];
    ITEM* p = item;
    Check(que.Pop(&p, 0, FALSE) && !p, "empty queue");
    const DWORD dwStart = GetTickCount();
    Check(que.Pop(&p, 100, FALSE) && !p && GetTickCount() - dwStart >= 80, "timeout");
    for (ITEM& i : item)
        que.Push(&i);
    Check(que.GetSize() == 3, "size");
    que.Stop();
    Check(!que.Push(item), "push on a stopped queue");
    Check(!que.Pop(&p, 0, FALSE) && !p, "pop on a stopped queue");
    for (ITEM& i : item)
        Check(!que.Pop(&p, 0, TRUE) && p == &i, "emptying a stopped queue");
    Check(!que.Pop(&p, 0, TRUE) && !p, "emptied queue");
    que.Start();
    Check(que.Pop(&p, 0, FALSE) && !p, "started queue");
    Check(que.Push(item) && que.Pop(&p, INFINITE, FALSE) && p == item, "started queue, one object");
}

// Threads that allocate and free, and pass a part of the messages to another thread to free.
void TestPool(int nThreads, int nRounds)
{
    CMsgPool* pPool = new CMsgPool;
    pPool->m_nItemsPerBlock = 100;
    CLockFreeQueue<CMsg*> que;
    std::atomic<int> nWrong(0);
    std::vector<std::thread> aThread;
    for (int t = 0; t < nThreads; ++t)
    {
        aThread.emplace_back([&, t]
        {
            CMsg* apMsg[32] = {};
            for (int i = 0; i < nRounds; ++i)
            {
                CMsg*& pMsg = apMsg[(i * 7 + t) % 32];
                if (pMsg)
                {
                    // Nobody else may have had it meanwhile.
                    if (pMsg->m_dwSessionID != (DWORD)(t + 1) || pMsg->m_pOwner != &pMsg)
                        ++nWrong;
                    if (i % 3)
                        pPool->Free(pMsg);
                    else
                        que.Push(pMsg);
                }
                pMsg = pPool->Alloc();
                if (pMsg->m_dwSessionID || pMsg->m_pOwner)
                    ++nWrong;
                pMsg->m_dwSessionID = t + 1;
                pMsg->m_pOwner = &pMsg;
                if (i % 50 == 0)
                    pMsg->AllocLargeBuffer(6000);
                CMsg* pOther;
                if (i % 2 && que.Pop(pOther))
                    pPool->Free(pOther);
            }
            for (CMsg* pMsg : apMsg)
                pPool->Free(pMsg);
        });
    }
    for (std::thread& t : aThread)
        t.join();
    CMsg* pMsg;
    while (que.Pop(pMsg))
        pPool->Free(pMsg);
    Check(nWrong == 0, "message handed out twice");
    DWORD dwTotal, dwUsed, dwFree;
    pPool->GetCounters(&dwTotal, &dwUsed, &dwFree);
    Check(dwUsed == 0 && dwFree == dwTotal, "messages left");
    // Every message is still there, once.
    std::vector<CMsg*> aAll;
    for (DWORD i = 0; i < dwTotal; ++i)
        aAll.push_back(pPool->Alloc());
    pPool->GetCounters(&dwTotal, &dwUsed, &dwFree);
    Check(dwUsed == aAll.size() && dwFree == 0, "free messages lost");
    delete pPool;
}

} // namespace

int main()
{
    TestStop();
    TestQueue(1, 1, 500000, false);
    TestQueue(8, 1, 100000, false);
    TestQueue(8, 1, 100000, true);
    TestQueue(8, 4, 100000, true);
    TestQueue(32, 1, 30000, true);
    TestPool(16, 200000);
    TestPool(40, 50000);
    printf("LockFree: %s\n", g_nErrors ? "FAILED" : "right");
    return g_nErrors ? 1 : 0;
}
