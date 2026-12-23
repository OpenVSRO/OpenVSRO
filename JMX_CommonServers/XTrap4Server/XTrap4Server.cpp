// XTrap4Server.dll, rebuilt from the original 32-bit DLL (see XTrap4Server.h). The session
// buffer, the map records and the packets are DWORD arrays the original indexes by number; the
// indexes here are the original's (s[n] is the session DWORD at byte offset 4 * n).
//
// Differences from the original, none of them visible to AgentServer:
//   - the server buffer's map pointer is pointer sized (the buffer is 0x1EC bytes on x86 as in
//     the original, 0x1F0 on x64);
//   - SendError zeroes the two DWORDs at bytes 8..15 of its report, which the original leaves
//     as they were on its stack;
//   - the log file writer prints a line ending in '\n' with fputs where the original passed it
//     to fprintf as the format (a '%' in the text changed the output there);
//   - the original tests &session[52] against NULL before writing a log code's arguments
//     (only possible for a session address of -208); that test is left out.

#include "XTrap4Server.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

namespace
{

// ------------------------------------------------------------------------- the server buffer

// A client version the server has learnt (104 bytes).
struct XTRAP_CLIENT_VERSION
{
    DWORD   dwVersion;          // +0
    DWORD   adwHash[5];         // +4
    DWORD   adwExtra[5];        // +24
    DWORD   adwUnused[15];      // +44
};

// 0x10005018 (XTrap_S_GetServerBuffer). XTrap_S_Start clears it, keeping dwActiveCode.
struct XTRAP_SERVER_BUFFER
{
    DWORD                   dwActiveCode;       // +0x000 0x0FFFFFFF; XTrap_S_SetActiveCode
    DWORD                   dwLearning;         // +0x004 1 while a new version is learnt
    DWORD                   dwNewestVersion;    // +0x008 0xA6002000 after XTrap_S_Start
    DWORD                   dwOldestVersion;    // +0x00C
    DWORD                   dwUnused10;         // +0x010
    DWORD                   dwLearnStart;       // +0x014 time() of the learning start
    XTRAP_CLIENT_VERSION    aVersion[3];        // +0x018
    DWORD                   dwCandVersion;      // +0x150 the version being learnt
    DWORD                   adwCandHash[3][5];  // +0x154 its candidate hashes
    DWORD                   adwCandExtra[3][5]; // +0x190
    DWORD                   adwCandHit[3];      // +0x1CC
    DWORD                   adwCandMiss[3];     // +0x1D8
    DWORD                   dwMapCount;         // +0x1E4
    DWORD*                  pMap;               // +0x1E8 dwMapCount records of 3250 DWORDs
};
#ifndef _WIN64
C_ASSERT(FIELD_OFFSET(XTRAP_SERVER_BUFFER, dwCandVersion) == 0x150);
C_ASSERT(FIELD_OFFSET(XTRAP_SERVER_BUFFER, dwMapCount) == 0x1E4);
C_ASSERT(sizeof(XTRAP_SERVER_BUFFER) == 0x1EC);
#endif

XTRAP_SERVER_BUFFER g_Server = { 0x0FFFFFFF };      // 0x10005018

// The module flags (0x10005010): 0x100 XTrap_S_SaveLog copies the line to the caller,
// 0x200 it is written to the log file.
volatile LONG   g_lModuleFlags = 0x101;

// XTrap_S_SetOption(1, ...) (0x10005470, 0x10005474)
DWORD           g_bOption;
DWORD           g_dwOptionLimit;

// The log file thread and its ring of lines (0x10005478 .. 0x10005488, 0x100059A0).
enum { LOG_RING_SIZE = 100, LOG_LINE_SIZE = 1024 };
DWORD           g_dwLogRead;
DWORD           g_dwLogWrite;
HANDLE          g_hLogThread;
HANDLE          g_hLogEvent;
volatile LONG   g_lLogEnabled;
char            g_aszLogRing[LOG_RING_SIZE][LOG_LINE_SIZE];

DWORD           g_adwCrcTable[256];                 // 0x100055A0

// The map record of a map index.
inline DWORD* MapRecord(DWORD dwIndex)
{
    return g_Server.pMap + 3250 * dwIndex;
}

// ------------------------------------------------------------------------------------ CRC-32

// sub_10001BF0: the low nBits bits of dwValue in reverse order.
DWORD Reflect(DWORD dwValue, char nBits)
{
    DWORD dwResult = 0;
    for (int i = 1; i < nBits + 1; ++i)
    {
        if (dwValue & 1)
            dwResult |= 1 << (nBits - i);
        dwValue >>= 1;
    }
    return dwResult;
}

// sub_10001B90: the table of the reflected CRC-32 (polynomial 0x04C11DB7).
void InitCrcTable()
{
    for (DWORD i = 0; i < 256; ++i)
    {
        DWORD dwCrc = Reflect(i, 8) << 24;
        for (int j = 0; j < 8; ++j)
            dwCrc = (dwCrc << 1) ^ (((LONG)dwCrc < 0) ? 0x04C11DB7 : 0);
        g_adwCrcTable[i] = Reflect(dwCrc, 32);
    }
}

// sub_10001C20
DWORD Crc32(const BYTE* pData, int nSize)
{
    DWORD dwCrc = 0xFFFFFFFF;
    for (int i = nSize; i != 0; --i)
        dwCrc = g_adwCrcTable[*pData++ ^ (BYTE)dwCrc] ^ (dwCrc >> 8);
    return ~dwCrc;
}

// ---------------------------------------------------------------------------------- the log

// sub_10001890: appends a line to XTRAP_S_<yy..>.LOG of the working directory.
DWORD WriteLogFile(const char* pszText)
{
    char szFile[1024];
    memset(szFile, 0, sizeof(szFile));
    SYSTEMTIME st;
    memset(&st, 0, sizeof(st));
    GetLocalTime(&st);
    sprintf(szFile, "XTRAP_S_%02d%02d%02d.LOG", st.wYear, st.wMonth, st.wDay);
    FILE* pFile = fopen(szFile, "a+t");
    if (!pFile)
        return 1;
    if (pszText[strlen(pszText) - 1] == '\n')
        fputs(pszText, pFile);
    else
        fprintf(pFile, "%s\n", pszText);
    fclose(pFile);
    return 0;
}

// sub_10001A90: queues a line for the log thread. 1 when the ring is full.
DWORD PushLogLine(const char* pszText)
{
    if (!g_lLogEnabled)
        return 0;
    if (!pszText)
        return 1;
    DWORD dwNext = (g_dwLogWrite + 1) % LOG_RING_SIZE;
    if (dwNext == g_dwLogRead)
        return 1;
    strcpy(g_aszLogRing[g_dwLogWrite], pszText);
    g_dwLogWrite = dwNext;
    return 0;
}

// sub_10001B10: takes the next queued line. 1 when there is none.
DWORD PopLogLine(char* pszText)
{
    if (!g_lLogEnabled)
        return 0;
    if (!pszText)
        return 1;
    if (g_dwLogRead == g_dwLogWrite)
        return 1;
    strcpy(pszText, g_aszLogRing[g_dwLogRead]);
    g_dwLogRead = (g_dwLogRead + 1) % LOG_RING_SIZE;
    return 0;
}

// StartAddress (0x10001980): writes the queued lines until the event is set (it never is).
DWORD WINAPI LogThread(LPVOID /*pParam*/)
{
    char szText[LOG_LINE_SIZE];
    memset(szText, 0, sizeof(szText));
    while (WaitForSingleObject(g_hLogEvent, 10) == WAIT_TIMEOUT)
    {
        if (PopLogLine(szText) != 1 && g_lLogEnabled)
            WriteLogFile(szText);
    }
    return 0;
}

// sub_100019F0
DWORD StartLogThread()
{
    DWORD dwThreadId = 0;
    if (g_hLogEvent)
    {
        if (g_hLogThread)
            return 0;
    }
    else if (g_hLogThread)
    {
        return 1;
    }
    g_hLogEvent = CreateEventA(NULL, FALSE, FALSE, NULL);
    if (!g_hLogEvent)
        return 1;
    g_hLogThread = CreateThread(NULL, 0, LogThread, NULL, 0, &dwThreadId);
    if (!g_hLogThread)
        return 1;
    InterlockedExchange(&g_lLogEnabled, 1);
    return 0;
}

// sub_10001A80
DWORD StopLogging()
{
    InterlockedExchange(&g_lLogEnabled, 0);
    return 0;
}

// --------------------------------------------------------------- the game packet option
// XTrap_S_SetOption(1, limit): s[47..51] count the game packets sent and received between two
// challenges; more than the limit on both sides fails the session (log code 528).

// sub_10001700
DWORD Option_Arm(DWORD* s)
{
    if (!g_bOption)
        return 1;
    s[48] = 3;
    s[49] = 0;
    s[50] = 0;
    s[51] = 0;
    s[47] = 1;
    return 0;
}

// sub_10001740
DWORD Option_Clear(DWORD* s)
{
    if (!g_bOption)
        return 1;
    s[48] = 0;
    s[49] = 0;
    s[50] = 0;
    s[51] = 0;
    return 0;
}

// sub_10001770
DWORD Option_Check(DWORD* s)
{
    if (!g_bOption)
        return 1;
    if (s[48])
    {
        DWORD dwCount = s[51];
        if (dwCount >= s[50])
            dwCount = s[50];
        if (dwCount > g_dwOptionLimit)
            return XTRAP_DETECTED;
    }
    return 0;
}

// ------------------------------------------------------------------------ the key methods
// A challenge carries ten keys; each lands in the slot its method's hash (0..9) gives.

DWORD Hash1(DWORD dwKey)    // sub_10001E70
{
    return (dwKey & 0xF) % 10;
}

DWORD Adjust1(DWORD dwSlot, DWORD* pdwKey)  // sub_10001E90
{
    *pdwKey = dwSlot | (*pdwKey & 0xFFFFFFF0);
    return 0;
}

DWORD Hash2(DWORD dwKey)    // sub_10001EB0
{
    return dwKey % 10;
}

DWORD Adjust2(DWORD dwSlot, DWORD* pdwKey)  // sub_10001EC0
{
    DWORD dwResult = *pdwKey % 10;
    *pdwKey = dwSlot + *pdwKey - dwResult;
    return dwResult;
}

DWORD Hash3(DWORD dwKey)    // sub_10001EF0
{
    return (dwKey >> 24) % 10;
}

DWORD Adjust3(DWORD dwSlot, DWORD* pdwKey)  // sub_10001F10
{
    DWORD dwHigh = *pdwKey >> 24;
    DWORD dwResult = (*pdwKey & 0xFFFFFF) | ((dwSlot + dwHigh + 255 * (dwHigh % 10)) << 24);
    *pdwKey = dwResult;
    return dwResult;
}

DWORD Hash4(DWORD dwKey)    // sub_10001F50
{
    return ((dwKey & 3) + ((dwKey >> 8) & 3) + ((dwKey >> 16) & 3) + ((dwKey >> 24) & 3)) % 10;
}

DWORD Adjust4(DWORD dwSlot, DWORD* pdwKey)  // sub_10001F90
{
    DWORD dwThird = dwSlot / 3;
    DWORD dwResult = dwThird | (*pdwKey & 0xFCFCFCFC)
                     | ((dwThird | ((dwThird | ((dwSlot % 3) << 8)) << 8)) << 8);
    *pdwKey = dwResult;
    return dwResult;
}

DWORD Hash5(DWORD dwKey)    // sub_10001FD0
{
    DWORD dwSum = 0;
    for (int i = 8; i != 0; --i)
    {
        dwKey >>= 4;
        dwSum += dwKey & 0xF;
    }
    return dwSum % 10;
}

DWORD Adjust5(DWORD dwSlot, DWORD* pdwKey)  // sub_10002000
{
    DWORD dwKey = *pdwKey;
    DWORD dwSum = 0;
    DWORD dwRest = dwKey;
    for (int i = 7; i != 0; --i)
    {
        dwSum += dwRest & 0xF;
        dwRest >>= 4;
    }
    DWORD dwHash = dwSum % 10;
    DWORD dwResult;
    if (dwSlot < dwHash)
        dwResult = (dwKey & 0x0FFFFFFF) | ((dwSlot - dwHash + 10) << 28);
    else
        dwResult = (dwKey & 0x0FFFFFFF) | ((dwSlot - dwHash) << 28);
    *pdwKey = dwResult;
    return dwResult;
}

// sub_10001D50: the method of the next challenge.
DWORD GetKeyMethod()
{
    return 1;
}

// sub_10001D60
DWORD HashKey(DWORD dwKey, DWORD dwMethod)
{
    switch (dwMethod)
    {
    case 1: return Hash1(dwKey);
    case 2: return Hash2(dwKey);
    case 3: return Hash3(dwKey);
    case 4: return Hash4(dwKey);
    case 5: return Hash5(dwKey);
    }
    return 0;
}

// sub_10001DD0: changes the key so that it hashes to dwSlot.
DWORD AdjustKey(DWORD dwSlot, DWORD* pdwKey, DWORD dwMethod)
{
    switch (dwMethod)
    {
    case 1: return Adjust1(dwSlot, pdwKey);
    case 2: return Adjust2(dwSlot, pdwKey);
    case 3: return Adjust3(dwSlot, pdwKey);
    case 4: return Adjust4(dwSlot, pdwKey);
    case 5: return Adjust5(dwSlot, pdwKey);
    }
    return 0;
}

// sub_10001C60: nCount random keys into adwKey; each also goes to adwSlot[its hash]. A key
// whose hash was already taken (by one of the keys so far, or 0 for an unused entry) is moved
// to the first free hash.
DWORD MakeKeys(DWORD* adwKey, DWORD* adwSlot, int nCount, DWORD dwMethod)
{
    DWORD adwUsed[10];
    DWORD adwHashOf[10];
    memset(adwUsed, 0, sizeof(adwUsed));
    memset(adwHashOf, 0, sizeof(adwHashOf));
    for (int i = 0; i < nCount; ++i)
    {
        DWORD dwHigh = (DWORD)rand() << 16;     // (the high half is drawn first)
        adwKey[i] = (DWORD)rand() | dwHigh;
        DWORD dwHash = HashKey(adwKey[i], dwMethod);
        int j;
        for (j = i; j >= 0; --j)
        {
            if (adwHashOf[j] == dwHash)
                break;
        }
        if (j >= 0)
        {
            int nFree;
            for (nFree = 0; nFree < 10; ++nFree)
            {
                if (!adwUsed[nFree])
                    break;
            }
            if (nFree < 10)
                AdjustKey(nFree, &adwKey[i], dwMethod);
        }
        dwHash = HashKey(adwKey[i], dwMethod);
        adwUsed[dwHash] = 1;
        adwHashOf[i] = dwHash;
        adwSlot[dwHash] = adwKey[i];
    }
    return 0;
}

// --------------------------------------------------------------------------- the packets
// A packet (128 bytes): [0] type, [1] flags, [2..29] data, [30] sequence, [31] CRC-32 of the
// first 124 bytes.

// sub_10002690: fills the packet. The data beyond nSize is left as it was.
DWORD BuildPacket(DWORD dwType, DWORD dwFlags, const void* pData, DWORD dwSize, DWORD dwSeq,
                  DWORD* pPacket)
{
    pPacket[1] = dwFlags;
    pPacket[0] = dwType;
    pPacket[30] = dwSeq;
    if (dwSize > 0x70)
        return 1;
    if (dwSize)
        memcpy(&pPacket[2], pData, dwSize);
    pPacket[31] = Crc32((const BYTE*)pPacket, 124);
    return 0;
}

// sub_10002D70: sends the session's log code and its arguments (s[52..71]) to the client.
// XTRAP_DETECTED when the session is to be dropped.
DWORD SendError(DWORD* s, DWORD* pPacket)
{
    DWORD adwData[24];
    DWORD dwCode = s[2];
    adwData[0] = dwCode;
    adwData[1] = 1301;
    adwData[2] = 0;
    adwData[3] = 0;
    memcpy(&adwData[4], &s[52], 80);

    DWORD dwType;
    DWORD dwResult;
    DWORD dwFlags = s[9];
    if ((dwFlags & 0xF00000) || dwCode == 519 || dwCode == 518)
    {
        dwType = 6;
        if (dwFlags & 0xF0)
            dwType = s[21];
        dwResult = XTRAP_DETECTED;
    }
    else
    {
        dwType = 7;
        if (dwFlags & 0xF0)
            dwType = s[22];
        dwResult = 0;
        s[9] = (dwFlags & 0xFF1FFFFF) | 0x100000;
    }
    // The low byte of s[4] counts the errors sent; after the sixth the session is dropped.
    DWORD dwCounters = s[4];
    s[4] = (dwCounters & 0xFFFFFF00) | ((dwCounters + 1) & 0xFF);
    if ((BYTE)dwCounters > 5)
        dwResult = XTRAP_DETECTED;
    if (BuildPacket(dwType, 0, adwData, 0x60, s[3], pPacket) == 1)
        return 1;
    return dwResult;
}

// sub_100026F0: finds the map record of the client module pInfo (5 DWORDs: [1] version,
// [2], [3] size, [4]) describes. 0 when one matches exactly; otherwise the closest record and a
// log code (513..516, 544), the record's and the client's values going to s[52..61].
DWORD FindMap(const DWORD* pInfo, DWORD** ppRecord, DWORD* s)
{
    DWORD dwBest = 0;
    DWORD dwBestIndex = 0;
    if ((g_Server.dwActiveCode & 3) == 0)
        return 0;

    DWORD dwCount = g_Server.dwMapCount;
    for (DWORD i = 0; i < dwCount; ++i)
    {
        DWORD* pRecord = MapRecord(i);
        if (pRecord[3101] == pInfo[1] && pRecord[3102] == pInfo[2]
            && pRecord[3104] == pInfo[4] && pRecord[3103] == pInfo[3])
        {
            if (ppRecord)
                *ppRecord = pRecord;
            return 0;
        }
        dwCount = g_Server.dwMapCount;
    }

    // The record whose version is the closest below the client's.
    if (dwCount)
    {
        DWORD dwVersion = pInfo[1];
        for (DWORD i = 0; i < dwCount; ++i)
        {
            const DWORD* pRecord = MapRecord(i);
            if (!dwBest)
                dwBest = (dwVersion < pRecord[3101]) ? 0 : dwVersion - pRecord[3101];
            if (dwVersion <= pRecord[3104] && dwVersion - pRecord[3101] <= dwBest)
            {
                dwBest = dwVersion - pRecord[3101];
                dwBestIndex = i;
            }
        }
    }
    DWORD* pRecord = MapRecord(dwBestIndex);
    if (ppRecord)
        *ppRecord = pRecord;
    memcpy(&s[57], pInfo, 20);
    memcpy(&s[52], &pRecord[3100], 20);
    if (pRecord[3101] == pInfo[1])
    {
        if (pRecord[3102] == pInfo[2] && pRecord[3104] == pInfo[4])
            return 544;
        return (pRecord[3152] & 2) ? 0 : 516;
    }
    DWORD dwSize = pInfo[3];
    DWORD dwRecordSize = pRecord[3103];
    if (9 * dwSize / 10 < dwRecordSize && 11 * dwSize / 10 > dwRecordSize)
        return 514;
    if (dwRecordSize == dwSize)
        return 513;
    if (pRecord[3102] == pInfo[2])
        return 513;
    if (pRecord[3104] == pInfo[4])
        return 513;
    return 515;
}

// sub_10002E40: with s[9] & 0xF == 1 the challenge also reports a piece of the server's
// state, chosen by s[7] / s[8] of the client's last answer.
DWORD AddServerState(DWORD* s, DWORD* pPacket)
{
    DWORD dwFlags = 0;
    if (pPacket[0] == s[16])
        return 0;
    DWORD dwWhat = s[7];
    DWORD dwIndex = s[8] >> 24;
    if (dwWhat > 0x30000)
    {
        if (dwWhat == 0x40000)
        {
            if (dwIndex <= g_Server.dwMapCount)
            {
                const DWORD* pRecord = MapRecord(dwIndex);
                pPacket[25] = pRecord[3105];
                pPacket[26] = pRecord[3107];
                pPacket[27] = pRecord[3108];
                pPacket[28] = pRecord[3109];
                pPacket[29] = pRecord[3110];
                dwFlags = s[8] | pPacket[1] | 0x400000;
            }
        }
        else if (dwWhat == 0x50000)
        {
            pPacket[23] = s[0];
            pPacket[24] = s[1];
            pPacket[25] = s[2];
            pPacket[27] = s[10];
            pPacket[29] = 0;
            pPacket[28] = s[13];
            pPacket[26] = s[9] & 0xF;
            dwFlags = s[8] | pPacket[1] | 0x500000;
        }
    }
    else if (dwWhat == 0x30000)
    {
        pPacket[25] = g_Server.dwLearning;
        pPacket[28] = g_Server.dwLearnStart;
        pPacket[26] = g_Server.dwNewestVersion;
        pPacket[27] = g_Server.dwOldestVersion;
        pPacket[29] = g_Server.dwCandVersion;
        dwFlags = s[8] | pPacket[1] | 0x300000;
    }
    else if (dwWhat == 0x10000)
    {
        if (dwIndex <= g_Server.dwMapCount)
        {
            const DWORD* pRecord = MapRecord(dwIndex);
            pPacket[22] = pRecord[3150];
            pPacket[24] = pRecord[3152];
            pPacket[23] = pRecord[3151];
            memcpy(&pPacket[25], &pRecord[3100], 20);
            dwFlags = s[8] | pPacket[1] | 0x100000;
        }
    }
    else if (dwWhat == 0x20000 && dwIndex <= 3)
    {
        // Index 3 reads past aVersion, into dwCandVersion.. (as the original).
        const DWORD* pVersion = &g_Server.aVersion[0].dwVersion + 26 * dwIndex;
        pPacket[23] = pVersion[0];
        pPacket[24] = pVersion[6];
        memcpy(&pPacket[25], &pVersion[1], 20);
        dwFlags = s[8] | pPacket[1] | 0x200000;
    }
    BuildPacket(pPacket[0], dwFlags, NULL, 0, pPacket[30], pPacket);
    return 0;
}

// --------------------------------------------------------------- the challenges (Step1)
// s[0] is the next challenge: 0 none (the session is just ready), 1 keys, 2 hash of a module
// piece, 3 a memory range, 4 and 5 two plain requests.

// sub_100028B0
DWORD Challenge0(DWORD* s)
{
    s[1] = 1;
    return 0;
}

// sub_100028C0: ten keys.
DWORD Challenge1(DWORD* s, DWORD* pPacket)
{
    DWORD adwKey[28];
    memset(adwKey, 0, sizeof(adwKey));
    DWORD dwType = 1;
    if (s[9] & 0xF0)
        dwType = s[16];
    DWORD dwMethod = GetKeyMethod();
    s[25] = dwMethod;
    if ((g_Server.dwActiveCode & 0x30000000) == 0x30000000)
    {
        for (DWORD i = 0; i < 10; ++i)
        {
            adwKey[i] = i;
            s[15 + i] = i;
        }
    }
    else if (MakeKeys(adwKey, &s[15], 10, dwMethod))
    {
        return TRUE;
    }
    return XTrap_S_SessionReset() != 0
           || BuildPacket(dwType, 0, adwKey, 0x70, s[3], pPacket) == 1;
}

// sub_10002990: one of the 100 module pieces of the client's map record; the client answers
// with its hash (s[26..35]).
DWORD Challenge2(DWORD* s, DWORD* pPacket)
{
    DWORD* pRecord = NULL;
    rand();
    DWORD adwData[13];
    memset(adwData, 0, sizeof(adwData));
    if ((g_Server.dwActiveCode & 3) == 3)
    {
        DWORD dwCode = FindMap(&s[42], &pRecord, s);
        if (dwCode)
        {
            s[1] = 4;
            s[2] = dwCode;
            return XTRAP_DETECTED;
        }
        if ((s[9] & 0xF000000) == 0)
        {
            const DWORD* pPiece = pRecord + 11 * (rand() % 100);
            s[36] = pPiece[0];
            s[38] = pRecord[3152];
            memcpy(&s[26], &pPiece[1], 40);
            s[37] = (s[9] & 0xF00) ? 80000 : 0;
        }
    }
    adwData[0] = s[36];
    adwData[10] = s[38];
    adwData[11] = s[37];
    s[9] = (s[9] & 0x0FFFFFFF) | 0x10000000;
    return BuildPacket(s[17], 0, adwData, 0x34, s[3], pPacket) == 1;
}

// sub_10002AC0: a memory range (s[39] address, s[40] size; s[41] the expected answer, 0 while
// the map record is learning it).
DWORD Challenge3(DWORD* s, DWORD* pPacket)
{
    DWORD adwData[13];
    memset(adwData, 0, sizeof(adwData));
    if ((g_Server.dwActiveCode & 0xC0) == 0)
    {
        s[41] = 0;
        s[39] = 0x401000;
        s[40] = 1024;
    }
    else if ((g_Server.dwActiveCode & 3) != 3)
    {
        s[39] = 0x401000;
        s[40] = 1024;
    }
    else
    {
        DWORD* pRecord = NULL;
        DWORD dwCode = FindMap(&s[42], &pRecord, s);
        if (dwCode)
        {
            s[1] = 4;
            s[2] = dwCode;
            return XTRAP_DETECTED;
        }
        if ((s[9] & 0xF000000) == 0)
        {
            bool bLearn = false;
            if (pRecord[3105])
            {
                // A range is being learnt: ask it of every client.
                if (pRecord[3108] != s[39] || pRecord[3109] != s[40])
                    bLearn = true;
            }
            else
            {
                DWORD dwNow = (DWORD)time(NULL);
                if (pRecord[3107] < dwNow - 120)
                {
                    // Start learning a new random range of the module.
                    pRecord[3105] = 1;
                    pRecord[3107] = dwNow;
                    DWORD dwModuleSize = s[45];
                    DWORD dwSize = (DWORD)rand() % dwModuleSize;
                    if (dwSize >= 100)
                    {
                        if (dwSize > dwModuleSize >> 2)
                            dwSize = 4000;
                    }
                    else
                    {
                        dwSize += 100;
                    }
                    dwModuleSize = s[45];
                    DWORD dwOffset = (DWORD)rand() % dwModuleSize;
                    if (dwOffset > dwModuleSize - dwSize)
                        dwOffset -= dwSize;
                    pRecord[3108] = dwOffset + s[42];
                    pRecord[3109] = dwSize;
                    pRecord[3110] = 0;
                    pRecord[3123] = 0;
                    pRecord[3136] = 0;
                    pRecord[3149] = 0;
                    pRecord[3111] = 0;
                    pRecord[3124] = 0;
                    pRecord[3137] = 0;
                    pRecord[3112] = 0;
                    pRecord[3125] = 0;
                    pRecord[3138] = 0;
                    bLearn = true;
                }
            }
            if (bLearn)
            {
                s[39] = pRecord[3108];
                s[40] = pRecord[3109];
                s[41] = 0;
            }
            else
            {
                // One of the 400 ranges learnt.
                const DWORD* pRange = &pRecord[1100 + 5 * (rand() % 400)];
                s[39] = pRange[0];
                s[40] = pRange[1];
                s[41] = pRange[4];
            }
        }
    }
    adwData[0] = s[39];
    adwData[1] = s[40];
    return BuildPacket(s[18], 0, adwData, 0x34, s[3], pPacket) == 1;
}

// sub_10002D10
DWORD Challenge4(DWORD* s, DWORD* pPacket)
{
    return BuildPacket(s[19], 0, NULL, 0, s[3], pPacket) == 1;
}

// sub_10002D40
DWORD Challenge5(DWORD* s, DWORD* pPacket)
{
    return BuildPacket(s[20], 0, NULL, 0, s[3], pPacket) == 1;
}

// ------------------------------------------------------------------ the answers (Step3)
// The client's last answer is checked by the next XTrap_CS_Step1, from s[5], s[6], s[52..79].
// p is that answer as a packet: [0] type, [1] flags, [2..29] data.

// sub_10003030: answer 1, the client module (p[2..6]).
DWORD CheckAnswer1(DWORD* s, const DWORD* p)
{
    memcpy(&s[42], &p[2], 20);
    if ((g_Server.dwActiveCode & 3) == 3)
    {
        DWORD dwCode = FindMap(&s[42], NULL, s);
        if (dwCode)
        {
            s[1] = 4;
            s[2] = dwCode;
            return XTRAP_DETECTED;
        }
    }
    if ((g_Server.dwActiveCode & 0xC) != 0xC || (p[7] && p[8]))
    {
        s[9] = (s[9] & 0xFFFFFF00) | ((s[9] & 0xF) | 0x10);
        return 0;
    }
    s[1] = 4;
    s[2] = 529;
    s[52] = p[7];
    s[53] = p[8];
    return XTRAP_DETECTED;
}

// sub_100030F0: answer 2, the hash of the module piece (p[2..11] against s[26..35]).
DWORD CheckAnswer2(DWORD* s, const DWORD* p)
{
    if ((g_Server.dwActiveCode & 0x30) == 0)
    {
        s[9] = (s[9] & 0x0FFFF0FF) | 0x100;
        return 0;
    }
    DWORD dwFlags = s[9];
    if ((dwFlags & 0xF0000000) == 0)
    {
        s[2] = 530;
        s[1] = 4;
        return XTRAP_DETECTED;
    }
    DWORD dwAnswer = (WORD)p[1];
    if (dwAnswer == 0x4FFF)
    {
        s[9] = dwFlags & 0x0FFFFFFF;
        const BYTE* pGot = (const BYTE*)&p[2];
        const BYTE* pWant = (const BYTE*)&s[26];
        DWORD i = 0;
        while (pGot[i] == pWant[i])
        {
            if (++i >= 40)
            {
                s[9] = (s[9] & 0xFFFFF0FF) | 0x100;
                return 0;
            }
        }
        s[2] = 517;
        s[1] = 4;
        memcpy(&s[52], pWant, 40);
        s[62] = i;
        ((BYTE*)&s[63])[0] = pGot[i];
        ((BYTE*)&s[63])[1] = pWant[i];
        s[64] = s[36];
        s[65] = s[38];
        s[66] = s[37];
        return XTRAP_DETECTED;
    }
    if (dwAnswer == 0x3FFF)
        s[9] = (dwFlags & 0x0FFFFFFF) | 0x10000000;
    s[9] = (s[9] & 0xFFFFF0FF) | 0x100;
    return 0;
}

// sub_10003210: ends the learning of a range after two minutes; the answer most clients gave
// (more than 50 times) is kept among the 400 ranges.
DWORD EndRangeLearning(DWORD* pRecord)
{
    if (!pRecord[3107])
        return 0;
    if ((DWORD)time(NULL) - pRecord[3107] > 120)
    {
        pRecord[3105] = 0;
        DWORD dwBest = 0;
        for (DWORD i = 0; i < 3; ++i)
        {
            if (pRecord[3111 + 13 * i] > pRecord[3111 + 13 * dwBest])
                dwBest = i;
        }
        const DWORD* pAnswer = &pRecord[13 * dwBest];
        if (pAnswer[3111] > 50)
        {
            if (pRecord[3106] > 399)
                pRecord[3106] = 0;
            DWORD* pRange = &pRecord[1100 + 5 * pRecord[3106]];
            pRange[0] = pRecord[3108];
            pRange[1] = pRecord[3109];
            pRange[4] = pAnswer[3123];
            pRange[2] = pAnswer[3111];
            pRange[3] = 0;
            DWORD dwNext = pRecord[3106];
            pRecord[3106] = dwNext + 1;
            if (dwNext >= 400)
                pRecord[3106] = 0;
            memset(&pRecord[3105], 0, 0xB4);
        }
    }
    return 0;
}

// sub_10003350: answer 3, the memory range (p[4] its checksum, p[5..14] its data). While the
// range is learnt the answers are counted in three slots of the map record.
DWORD CheckAnswer3(DWORD* s, const DWORD* p)
{
    if ((g_Server.dwActiveCode & 0xC0) == 0)
    {
        s[1] = 1;
        return 0;
    }
    DWORD* pRecord = NULL;
    DWORD dwCode = FindMap(&s[42], &pRecord, s);
    if (dwCode)
    {
        s[1] = dwCode;      // (the original sets the status, not the log code)
        return XTRAP_DETECTED;
    }
    if (pRecord[3105] == 1)
        EndRangeLearning(pRecord);

    if (s[41])
    {
        if (s[41] == p[4])
        {
            s[1] = 1;
            return 0;
        }
        s[1] = 4;
        s[2] = 532;
        s[52] = s[39];
        s[53] = s[40];
        s[54] = s[41];
        s[55] = p[2];
        s[56] = p[3];
        s[57] = p[4];
        memcpy(&s[58], &p[5], 40);
        return XTRAP_DETECTED;
    }

    if (pRecord[3110])
    {
        DWORD i = 0;
        DWORD j = 0;    // 13 * i
        while (true)
        {
            DWORD dwSlot = pRecord[j + 3123];
            if (dwSlot == p[4])
                break;
            if (dwSlot)
            {
                ++pRecord[j + 3112];
            }
            else
            {
                // A free slot takes the answer (and the loop goes on, as the original's).
                pRecord[j + 3123] = p[4];
                memcpy(&pRecord[j + 3113], &p[5], 40);
                ++pRecord[j + 3111];
            }
            j += 13;
            ++i;
            if (j >= 39)
                goto counted;
        }
        DWORD k = 13 * i;
        DWORD dwHits = pRecord[k + 3111];
        pRecord[k + 3111] = dwHits + 1;
        if (dwHits > 100)
        {
            if (pRecord[3105] == 1)
            {
                if (pRecord[3106] > 399)
                    pRecord[3106] = 0;
                DWORD* pRange = &pRecord[1100 + 5 * pRecord[3106]];
                pRange[0] = pRecord[3108];
                pRange[1] = pRecord[3109];
                pRange[4] = pRecord[k + 3123];
                pRange[2] = pRecord[k + 3111];
                pRange[3] = 0;
                DWORD dwNext = pRecord[3106];
                pRecord[3106] = dwNext + 1;
                if (dwNext >= 400)
                    pRecord[3106] = 0;
            }
            pRecord[3105] = 0;
        }
    }
    else
    {
        pRecord[3123] = p[4];
        memcpy(&pRecord[3113], &p[5], 40);
        ++pRecord[3111];
    }
counted:
    ++pRecord[3110];
    return 0;
}

// sub_10003770: starts learning a new client version.
DWORD ResetCandidates()
{
    for (DWORD i = 0; i < 3; ++i)
    {
        memset(g_Server.adwCandHash[i], 0, 20);
        g_Server.adwCandMiss[i] = 0;
        g_Server.adwCandHit[i] = 0;
        // Only the first byte (as the original).
        *(BYTE*)g_Server.adwCandExtra[i] = 0;
    }
    g_Server.dwLearnStart = (DWORD)time(NULL);
    return 0;
}

// sub_100035F0: candidate i becomes a known version, in the slot of the oldest one.
DWORD AdoptCandidate(DWORD i)
{
    DWORD dwSlot = 0;
    for (DWORD j = 1; j < 3; ++j)
    {
        if (g_Server.aVersion[j].dwVersion < g_Server.aVersion[dwSlot].dwVersion)
            dwSlot = j;
    }
    XTRAP_CLIENT_VERSION& version = g_Server.aVersion[dwSlot];
    version.dwVersion = g_Server.dwCandVersion;
    version.adwHash[0] = g_Server.adwCandHash[i][0];
    version.adwHash[2] = g_Server.adwCandHash[i][2];
    version.adwHash[4] = g_Server.adwCandHash[i][4];
    version.adwHash[3] = g_Server.adwCandHash[i][3];
    version.adwHash[1] = g_Server.adwCandHash[i][1];
    memcpy(version.adwExtra, g_Server.adwCandExtra[i], 20);
    g_Server.dwNewestVersion = version.dwVersion;

    DWORD dwOldest = 0;
    for (DWORD j = 1; j < 3; ++j)
    {
        DWORD dwVersion = g_Server.aVersion[j].dwVersion;
        if (dwVersion && dwVersion < g_Server.aVersion[dwOldest].dwVersion)
            dwOldest = j;
    }
    g_Server.dwLearnStart = 0;
    g_Server.dwOldestVersion = g_Server.aVersion[dwOldest].dwVersion;
    return 0;
}

// sub_10003700: ends the learning of a version after two minutes; the candidate most clients
// sent (more than 50 times) is adopted.
DWORD EndVersionLearning()
{
    DWORD dwBest = 0;
    if (g_Server.dwLearnStart && (DWORD)time(NULL) - g_Server.dwLearnStart > 120)
    {
        g_Server.dwLearning = 0;
        for (DWORD i = 0; i < 3; ++i)
        {
            if (g_Server.adwCandHit[i] > g_Server.adwCandHit[dwBest])
                dwBest = i;
        }
        if (g_Server.adwCandHit[dwBest] > 50)
            AdoptCandidate(dwBest);
    }
    return 0;
}

// The speed check of answers 4 and 5: of the first (at most 4) pairs, one whose times leave
// more than 10 to the total fails.
bool SpeedCheckFails(const DWORD* pTotal, const DWORD* pA, const DWORD* pB, const DWORD* pC,
                     DWORD dwCount)
{
    if (dwCount > 4)
        dwCount = 4;
    for (DWORD i = 0; i < dwCount; ++i)
    {
        if (*pTotal > pB[i] + pC[i] + 10 && pA[i] && pC[i])
            return true;
    }
    return false;
}

// sub_100037C0: answer 4, the client version (p[2], hash p[25..29], extra p[3..7]) and a
// speed report (p[8] count, p[9..13], p[14..18], p[19..23], p[24] total).
DWORD CheckAnswer4(DWORD* s, const DWORD* p)
{
    if ((g_Server.dwActiveCode & 0x300) == 0)
    {
        s[1] = 1;
        return 0;
    }
    if (p[2] < 0xA6002000 || !p[26])
    {
        s[1] = 4;
        s[2] = 535;
        s[52] = g_Server.dwNewestVersion;
        s[53] = p[2];
        s[54] = p[3];
        memcpy(&s[55], &p[25], 20);
        return XTRAP_DETECTED;
    }

    if (g_Server.dwLearning == 1)
        EndVersionLearning();
    DWORD dwVersion = p[2];
    if (g_Server.dwNewestVersion < dwVersion)
    {
        // A version newer than any known: learn it.
        if (g_Server.dwLearning == 0)
        {
            g_Server.dwLearning = 1;
            ResetCandidates();
            g_Server.dwCandVersion = p[2];
            memcpy(g_Server.adwCandHash[0], &p[25], 20);
        }
        else if (g_Server.dwLearning == 1 && g_Server.dwCandVersion == dwVersion)
        {
            bool bCounted = false;
            for (DWORD i = 0; i < 3; ++i)
            {
                DWORD* pHash = g_Server.adwCandHash[i];
                if (pHash[1] == p[26] && pHash[2] == p[27] && pHash[4] == p[29]
                    && pHash[3] == p[28])
                {
                    bCounted = true;
                    DWORD dwHits = g_Server.adwCandHit[i]++;
                    if (dwHits > 100)
                    {
                        g_Server.dwLearning = 0;
                        AdoptCandidate(i);
                        goto speed;
                    }
                }
                else if (pHash[1])
                {
                    DWORD dwMiss = g_Server.adwCandMiss[i]++;
                    if (dwMiss > 100)
                    {
                        memset(pHash, 0, 20);
                        g_Server.adwCandMiss[i] = 0;
                        g_Server.adwCandHit[i] = 0;
                    }
                }
            }
            if (!bCounted)
            {
                for (DWORD i = 0; i < 3; ++i)
                {
                    if (!g_Server.adwCandHash[i][1])
                    {
                        memcpy(g_Server.adwCandHash[i], &p[25], 20);
                        memcpy(g_Server.adwCandExtra[i], &p[3], 20);
                        break;
                    }
                }
            }
        }
    }
    else if (g_Server.dwOldestVersion <= dwVersion)
    {
        // A known version: its hash must match.
        for (DWORD i = 0; i < 3; ++i)
        {
            const XTRAP_CLIENT_VERSION& version = g_Server.aVersion[i];
            if (version.dwVersion == p[2])
            {
                if (version.adwHash[2] == p[27] && version.adwHash[4] == p[29]
                    && version.adwHash[3] == p[28] && version.adwHash[1] == p[26])
                {
                    s[9] = (s[9] & 0xFFF0FFFF) | 0x10000;
                    goto speed;
                }
                s[1] = 4;
                s[2] = 536;
                s[52] = p[2];
                s[53] = p[3];
                memcpy(&s[59], &p[25], 20);
                memcpy(&s[54], version.adwHash, 20);
                if ((s[9] & 0xF0000) == 0)
                    return XTRAP_DETECTED;
            }
            else if (i == 2)
            {
                s[1] = 4;
                s[2] = 537;
                s[53] = 3;
                s[52] = p[2];
                s[54] = g_Server.aVersion[0].dwVersion;
                s[55] = g_Server.aVersion[1].dwVersion;
                s[56] = g_Server.aVersion[2].dwVersion;
                if ((s[9] & 0xF0000) == 0)
                    return XTRAP_DETECTED;
            }
        }
    }
    else
    {
        // Older than the oldest known: taken into a free slot, otherwise refused.
        DWORD dwSlot = 0;
        for (DWORD j = 1; j < 3; ++j)
        {
            if (g_Server.aVersion[j].dwVersion < g_Server.aVersion[dwSlot].dwVersion)
                dwSlot = j;
        }
        XTRAP_CLIENT_VERSION& version = g_Server.aVersion[dwSlot];
        if (version.dwVersion == 0)
        {
            version.dwVersion = dwVersion;
            memcpy(version.adwHash, &p[25], 20);
            memcpy(version.adwExtra, &p[3], 20);
            g_Server.dwOldestVersion = p[2];
        }
        else if (g_Server.dwOldestVersion > dwVersion)
        {
            s[1] = 4;
            s[2] = 546;
            s[52] = g_Server.dwOldestVersion;
            s[53] = p[2];
            s[54] = p[3];
            memcpy(&s[55], &p[25], 20);
            if ((s[9] & 0xF0000) == 0)
                return XTRAP_DETECTED;
        }
    }

speed:
    if (!p[8])
    {
        s[1] = 4;
        s[2] = 533;
        s[68] = p[24];
        s[52] = p[8];
        memcpy(&s[63], &p[19], 20);
        memcpy(&s[53], &p[9], 20);
        memcpy(&s[58], &p[14], 20);
        return XTRAP_DETECTED;
    }
    if (SpeedCheckFails(&p[24], &p[9], &p[14], &p[19], p[8]))
    {
        // Byte 1 of s[4] counts the failures; after the fourth the session is dropped.
        DWORD dwCount = s[4] & 0xFF00;
        s[4] = (s[4] & 0xFFFF00FF) | ((s[4] + 0x100) & 0xFF00);
        if (dwCount > 0x300)
        {
            s[1] = 4;
            s[2] = 533;
            s[68] = p[24];
            s[52] = p[8];
            memcpy(&s[63], &p[19], 20);
            memcpy(&s[53], &p[9], 20);
            memcpy(&s[58], &p[14], 20);
            return XTRAP_DETECTED;
        }
    }
    else
    {
        s[4] &= 0xFFFF00FF;
    }
    return 0;
}

// sub_10003D20: answer 5, a speed report alone (p[3] count, p[4..8], p[9..13], p[14..18],
// p[19] total).
DWORD CheckAnswer5(DWORD* s, const DWORD* p)
{
    if ((g_Server.dwActiveCode & 0xC00) == 0)
    {
        s[1] = 1;
        return 0;
    }
    DWORD dwCount = p[3];
    if (dwCount <= 5)
    {
        if (dwCount == 0)
        {
            s[1] = 4;
            s[2] = 534;
            s[68] = p[19];
            s[52] = p[3];
            memcpy(&s[63], &p[14], 20);
            memcpy(&s[53], &p[4], 20);
            memcpy(&s[58], &p[9], 20);
            return XTRAP_DETECTED;
        }
        if (SpeedCheckFails(&p[19], &p[4], &p[9], &p[14], dwCount))
            return XTRAP_DETECTED;     // (the status is left as it was, as the original's)
        s[4] &= 0xFF00FFFF;
    }
    return 0;
}

} // namespace

// ================================================================================ exports

// sub_10002060 (0x10001040): clears the server buffer (keeping the active code) and every
// map record's learning state. XTRAP_BAD_MAP for a record older than 0xF0050000.
XTRAP_API DWORD XTrap_S_Start(DWORD /*dwTimeOut*/, DWORD dwMapCount, void* pMapFile)
{
    InitCrcTable();
    DWORD dwActiveCode = g_Server.dwActiveCode;
    memset(&g_Server, 0, sizeof(g_Server));
    g_Server.dwMapCount = dwMapCount;
    g_Server.pMap = (DWORD*)pMapFile;
    g_Server.dwActiveCode = dwActiveCode;
    g_Server.dwNewestVersion = 0xA6002000;
    g_Server.dwOldestVersion = 0xA6002000;
    if ((dwActiveCode & 3) == 0)
        return 0;
    for (DWORD i = 0; i < dwMapCount; ++i)
    {
        DWORD* pRecord = MapRecord(i);
        memset(&pRecord[3105], 0, 0xB4);
        if (pRecord[3150] < 0xF0050000)
            return XTRAP_BAD_MAP;
    }
    return 0;
}

// sub_10002110 (0x10001060)
XTRAP_API DWORD XTrap_S_SessionInit(DWORD dwTimeOut, DWORD /*dwMapCount*/, void* /*pMapFile*/,
                                    void* pSession)
{
    DWORD* s = (DWORD*)pSession;
    if (!s)
        return XTRAP_BAD_ARGUMENT;
    memset(s, 0, XTRAP_SESSION_SIZE);
    s[0] = 1;
    s[10] = dwTimeOut;
    s[1] = 1;
    s[12] = 20;
    s[3] = 100;
    return 0;
}

// sub_100021C0 (0x10001080): checks the client's last answer, then writes the next challenge
// (or the error report) into pBuffer. XTRAP_DETECTED when the session is to be dropped.
XTRAP_API DWORD XTrap_CS_Step1(void* pSession, void* pBuffer)
{
    DWORD* s = (DWORD*)pSession;
    DWORD* pPacket = (DWORD*)pBuffer;
    if (!s || !pPacket)
        return XTRAP_BAD_ARGUMENT;

    // s[11] the time of the last challenge, s[12] the time since.
    if (s[11])
        s[12] = (DWORD)time(NULL) - s[11];
    else
        s[12] = 20;
    s[11] = (DWORD)time(NULL);

    if (s[1] == 3)
    {
        // An answer came in (XTrap_CS_Step3).
        DWORD adwAnswer[32];
        adwAnswer[0] = s[5];
        adwAnswer[1] = s[6];
        memcpy(&adwAnswer[2], &s[52], 112);
        // (the checks' results are not used: a failed check has set s[1] to 4)
        switch (s[5])
        {
        case 1: CheckAnswer1(s, adwAnswer); break;
        case 2: CheckAnswer2(s, adwAnswer); break;
        case 3: CheckAnswer3(s, adwAnswer); break;
        case 4: CheckAnswer4(s, adwAnswer); break;
        case 5: CheckAnswer5(s, adwAnswer); break;
        case 7:
            SendError(s, pPacket);
            return XTRAP_DETECTED;
        }
        // The next challenge.
        switch (s[0])
        {
        case 1: s[0] = 2; break;
        case 2: s[0] = 3; break;
        case 3: s[0] = 4; break;
        case 4: s[0] = 5; break;
        case 5: s[0] = ((s[9] & 0xF0000000) != 0) + 2; break;
        }
    }

    if (s[1] == 4)
        return SendError(s, pPacket);

    if (Option_Check(s) == XTRAP_DETECTED)
    {
        s[2] = 528;
        s[53] = s[48];
        s[52] = s[47];
        s[54] = s[49];
        s[56] = s[51];
        s[55] = s[50];
        s[57] = g_dwOptionLimit;
        return SendError(s, pPacket);
    }

    DWORD dwResult;
    switch (s[0])
    {
    case 0: dwResult = Challenge0(s); break;
    case 1: dwResult = Challenge1(s, pPacket); break;
    case 2: dwResult = Challenge2(s, pPacket); break;
    case 3: dwResult = Challenge3(s, pPacket); break;
    case 4: dwResult = Challenge4(s, pPacket); break;
    case 5: dwResult = Challenge5(s, pPacket); break;
    default:
        return XTRAP_FAIL;
    }
    if (dwResult == XTRAP_FAIL)
        return XTRAP_FAIL;
    if (dwResult == XTRAP_DETECTED)
        return SendError(s, pPacket);

    // s[13] the time without an answer, against the timeout s[10].
    DWORD dwTimeOut = s[10];
    DWORD dwWaited = s[12] + s[13];
    s[13] = dwWaited;
    if (dwWaited <= dwTimeOut)
    {
        if ((s[9] & 0xF) == 1)
            AddServerState(s, pPacket);
        s[1] = 2;
        s[9] = (s[9] & 0xF0FFFFFF) | 0x1000000;
        Option_Arm(s);
        return dwResult;
    }
    s[2] = 519;
    s[53] = dwTimeOut;
    s[54] = s[13];
    s[52] = s[12];
    s[55] = 0;
    s[56] = s[14];
    s[57] = s[3];
    return SendError(s, pPacket);
}

// sub_10002510 (0x100010A0): takes the client's answer. 0 when it is kept for the next
// XTrap_CS_Step1 (or ignored), XTRAP_DETECTED for a bad CRC (log codes 518, 547).
XTRAP_API DWORD XTrap_CS_Step3(void* pSession, void* pBuffer)
{
    DWORD* s = (DWORD*)pSession;
    const DWORD* p = (const DWORD*)pBuffer;
    rand();
    if (!s || !p)
        return XTRAP_BAD_ARGUMENT;
    if (!p[31])
    {
        s[1] = 4;
        s[2] = 547;
        s[52] = p[0];
        s[56] = p[31];
        s[57] = 0;
        s[54] = s[3];
        s[55] = p[30];
        s[53] = p[1];
        return XTRAP_DETECTED;
    }
    DWORD dwCrc = Crc32((const BYTE*)p, 124);
    if (dwCrc != p[31])
    {
        s[1] = 4;
        s[2] = 518;
        s[52] = p[0];
        s[56] = p[31];
        s[57] = dwCrc;
        s[54] = s[3];
        s[55] = p[30];
        s[53] = p[1];
        return XTRAP_DETECTED;
    }
    DWORD dwFlags = s[9];
    if (((dwFlags & 0xF0) || p[0] == 1) && p[30] == s[3])
    {
        dwFlags &= 0xF0FFFFFF;
        s[9] = dwFlags;
        s[3] = s[3] + 1;
        s[14] = s[14] + 1;
        if (p[1] & 0xF0000000)
        {
            s[9] = (dwFlags & 0xFFFFFF00) | ((dwFlags & 0xF0) | 1);
            s[7] = p[1] & 0xF0000;
            s[8] = p[1] & 0xF000000;
        }
        s[5] = p[0];
        s[6] = p[1];
        s[1] = 3;
        if (p[0] != 7)
            memcpy(&s[52], &p[2], 112);
        if ((s[9] & 0xF) != 1)
            s[13] = 0;
    }
    Option_Clear(s);
    return 0;
}

// 0x100010C0: one log line for the session's log code, to pszOut (module flag 0x100) and the
// log file (0x200).
XTRAP_API DWORD XTrap_S_SaveLog(void* pSession, DWORD /*dwUnused*/, char* pszOut,
                                const char* pszText1, const char* pszText2,
                                const char* pszText3, const char* pszText4, int nValue)
{
    const DWORD* s = (const DWORD*)pSession;
    char szLine[1024];
    char szCode[1024];
    memset(szLine, 0, sizeof(szLine));
    memset(szCode, 0, sizeof(szCode));
    SYSTEMTIME st;
    memset(&st, 0, sizeof(st));
    GetLocalTime(&st);
    sprintf(szLine, "[%02d:%02d:%02d] [%s][%s][%s][%s][%d] ", st.wHour, st.wMinute, st.wSecond,
            pszText1, pszText2, pszText3, pszText4, nValue);

    DWORD dwCode = s[2];
    switch (dwCode)
    {
    case 513:
        sprintf(szCode, "%08X_%08X %08X_%d_%d %08X_%d_%08X_%08X", 1301, dwCode, s[52], s[53],
                s[54], s[56], s[55], s[58], s[57]);
        break;
    case 514:
    case 515:
    case 516:
    case 544:
        // The map record's module (s[52..56]) and the client's (s[57..61]).
        sprintf(szCode, "%08X_%08X %08X_%08X_%08X_%08X %08X_%08X_%08X_%08X %s.%s.%s.%s", 1301,
                dwCode, s[59], s[60], s[61], s[58], s[54], s[55], s[56], s[53],
                s[59] != s[54] ? "F" : "T", s[60] != s[55] ? "F" : "T",
                s[61] != s[56] ? "F" : "T", s[58] != s[53] ? "F" : "T");
        break;
    case 517:
        sprintf(szCode, "%08X_%08X %d", 1301, dwCode, s[62]);
        break;
    case 518:
        sprintf(szCode, "%08X_%08X %08X_%08X_%08X_%08X_%08X_%08X", 1301, dwCode, s[52], s[53],
                s[55], s[54], s[56], s[57]);
        break;
    case 519:
        sprintf(szCode, "%08X_%08X %d_%d_%d_%d_%d_%d", 1301, dwCode, s[53], s[54], s[52], s[55],
                s[56], s[57]);
        break;
    case 528:
        sprintf(szCode, "%08X_%08X %08X_%08X_%08X_%08X_%08X", 1301, dwCode, s[53], s[52], s[54],
                s[56], s[55]);
        break;
    case 529:
        sprintf(szCode, "%08X_%08X %08X_%08X", 1301, dwCode, s[52], s[53]);
        break;
    case 532:
        sprintf(szCode, "%08X_%08X %08X_%d_%08X %08x_%d_%08X", 1301, dwCode, s[52], s[53],
                s[54], s[55], s[56], s[57]);
        break;
    case 533:
    case 534:
        sprintf(szCode,
                "%08X_%08X %d_%08X %08X.%08X.%08X.%08X.%08X %08X.%08X.%08X.%08X.%08X "
                "%08X.%08X.%08X.%08X.%08X",
                1301, dwCode, s[52], s[68], s[53], s[54], s[55], s[56], s[57], s[58], s[59],
                s[60], s[61], s[62], s[63], s[64], s[65], s[66], s[67]);
        break;
    case 535:
    case 545:
    case 546:
        sprintf(szCode, "%08X_%08X %08X(%08X)_%08X %08X_%08X_%08X_%08X", 1301, dwCode, s[52],
                s[53], s[54], s[57], s[58], s[59], s[56]);
        break;
    case 536:
        sprintf(szCode, "%08X_%08X %08X_%08X %08X.%08X.%08X.%08X %08X.%08X.%08X.%08X", 1301,
                dwCode, s[52], s[53], s[56], s[57], s[58], s[55], s[61], s[62], s[63], s[60]);
        break;
    case 537:
        sprintf(szCode, "%08X_%08X %08X_%d %08X.%08X.%08X", 1301, dwCode, s[52], s[53], s[54],
                s[55], s[56]);
        break;
    default:
        sprintf(szCode, "%08X_%08X", 1301, dwCode);
        break;
    }
    strcat(szLine, szCode);
    if ((g_lModuleFlags & 0x100) && pszOut)
        strcpy(pszOut, szLine);
    if (g_lModuleFlags & 0x200)
        PushLogLine(szLine);
    return 0;
}

// 0x100016A0
XTRAP_API DWORD XTrap_S_SetModuleOn(DWORD dwFlags)
{
    if (dwFlags & 0x200)
        StartLogThread();
    InterlockedExchange(&g_lModuleFlags, (LONG)(dwFlags | (DWORD)g_lModuleFlags));
    return 0;
}

// 0x100016C0
XTRAP_API DWORD XTrap_S_SetModuleOff(DWORD dwFlags)
{
    if (dwFlags & 0x200)
        StopLogging();
    InterlockedExchange(&g_lModuleFlags, (LONG)(~dwFlags & (DWORD)g_lModuleFlags));
    return 0;
}

// 0x100016E0
XTRAP_API DWORD XTrap_S_SetOption(DWORD dwOption, DWORD* pdwValue)
{
    if (dwOption == 1)
    {
        g_bOption = 1;
        g_dwOptionLimit = *pdwValue;
    }
    return 0;
}

// 0x100017B0
XTRAP_API DWORD XTrap_CS_Loading(void* pSession)
{
    DWORD* s = (DWORD*)pSession;
    if (!g_bOption)
        return 1;
    s[48] = 4;
    s[49] = 1;
    s[50] = 0;
    s[51] = 0;
    return 0;
}

// 0x100017F0
XTRAP_API DWORD XTrap_S_SendGamePacket(void* pSession)
{
    DWORD* s = (DWORD*)pSession;
    if (!g_bOption)
        return 1;
    DWORD dwState = s[48];
    if (dwState == 3 || dwState == 4 || dwState == 1)
    {
        s[48] = 2;
        s[50] = s[50] + 1;
    }
    return 0;
}

// 0x10001840
XTRAP_API DWORD XTrap_S_RecvGamePacket(void* pSession)
{
    DWORD* s = (DWORD*)pSession;
    if (!g_bOption)
        return 1;
    if (s[48] == 2)
    {
        s[48] = 1;
        s[51] = s[51] + 1;
    }
    return 0;
}

// 0x10001880
XTRAP_API DWORD XTrap_S_GetServerBuffer(void** ppBuffer)
{
    *ppBuffer = &g_Server;
    return 0;
}

// 0x10001E60
XTRAP_API DWORD XTrap_S_SessionReset()
{
    return 0;
}

// 0x10002150
XTRAP_API DWORD XTrap_S_SetActiveCode(DWORD dwActiveCode)
{
    switch (dwActiveCode)
    {
    case 4:
        g_Server.dwActiveCode |= 0x30000000;
        break;
    case 0x0FFFFF0C:
        g_Server.dwActiveCode = (g_Server.dwActiveCode & 0xFFFFFF00)
                                | (g_Server.dwActiveCode & 0xC) | 0x3F0C;
        break;
    case 0x0FFFFFC3:
        g_Server.dwActiveCode = (g_Server.dwActiveCode & 0xFFFFFF00)
                                | (g_Server.dwActiveCode & 0xF) | 0x3F0F;
        break;
    case 0x0FFFFFFF:
        g_Server.dwActiveCode |= 0x3FFF;
        break;
    }
    return 0;
}

// _DllMain@12 (0x10003F4E)
BOOL WINAPI DllMain(HINSTANCE hInstance, DWORD dwReason, LPVOID /*pReserved*/)
{
    if (dwReason == DLL_PROCESS_ATTACH)
        DisableThreadLibraryCalls(hInstance);
    return TRUE;
}
