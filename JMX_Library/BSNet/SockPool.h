#pragma once

#include <windows.h>

#include "BSLib/ChunkAllocator.h"

class CBaseSocket;
class CSockDatagram;
class CSockStream;
struct IBSNet;

// The engine's socket pools are CChunkAllocatorMT<CSockStream> (connecting and accepted
// streams, CNetEngine +0x118 / +0x194) and CChunkAllocatorMT<CSockDatagram> (+0x210), 500
// objects per block.
typedef CChunkAllocatorMT<CSockStream> CSockStreamPool;
typedef CChunkAllocatorMT<CSockDatagram> CSockDatagramPool;

// The pool releases of the sockets are members (bodies in SockPool.cpp):
// CSockStream::ReleaseToConnectPool / ReleaseToAcceptPool / CloseAndRelease,
// CSockDatagram::ReleaseToPool and NETENGINE_DATAGRAM::ReleaseSocket (NetEngine.cpp).

// NetStat_GetPoolCounters_B: capacity, objects in use and free objects under the pool lock.
template <class T>
void SockPool_GetCounters(CChunkAllocatorMT<T>* pPool, DWORD* pdwTotal, DWORD* pdwUsed,
                          DWORD* pdwFree)
{
    CSingleLockBS lock(&pPool->m_cs, TRUE);
    *pdwTotal = pPool->m_nCapacity;
    DWORD dwUsed = pPool->m_nInUse;
    *pdwUsed = dwUsed;
    *pdwFree = *pdwTotal >= dwUsed ? *pdwTotal - dwUsed : 0;
}
