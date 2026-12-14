#pragma once

#include <windows.h>                // DWORD, WORD, BYTE, C_ASSERT, FIELD_OFFSET

#include "BSLib/PoolStl.h"          // LMap<K,V>::Type, LWString
#include "SCOSInfo.h"               // SCOSInfo (the per-COS record)

class CMsgStreamBuffer;             // the inbound packet reader (MsgStreamBuffer.h)

// ---------------------------------------------------------------------------------------------------
// COS (companion / transport system) client data.
//
// Source file per the original asserts: D:\vss-od\Silkroad\Client\client\COSDataMgr.cpp.
// RTTI .?AVCCOSDataMgr@@, vftable 0xDE1674 (1 slot = the scalar deleting destructor).
// The per-COS record is SCOSInfo (SCOSInfo.h), drawn from the global COS001 pool.
// ---------------------------------------------------------------------------------------------------

// CCOSDataMgr (vftable 0xDE1674, 1 vslot = the scalar deleting destructor), extent 0x18. No base.
// A heap object owned by the local CICPlayer (operator new(0x18) in its ctor, held at CICPlayer+0x20D4;
// CICPlayer is not touched here). It owns a map of SCOSInfo* keyed by COS id, each value drawn from the
// global COS001 pool. One class per file.
class CCOSDataMgr
{
public:
    // key = COS id; value = an SCOSInfo* owned by the global pool g_poolCosInfo (0xEEEF18).
    typedef LMap<DWORD, SCOSInfo*>::Type CosMap;

    // 0x9a1610: stores the vptr, default-constructs the map, zeroes m_dwCurrentCosId; m_dwField14 is
    // left uninitialised on purpose (the original never writes it).
    CCOSDataMgr();
    // 0x9a1720 (scalar deleting dtor 0x9a2030, vtable slot 0): pool-deletes every owned SCOSInfo and
    // clears the map.
    virtual ~CCOSDataMgr();                                                     // slot 0

    // 0x9a1900: read one COS entry from the server packet into *pCosIdOut and create or refresh its
    // SCOSInfo. Returns pCosIdOut.
    DWORD* ReadCosInfo(DWORD* pCosIdOut, CMsgStreamBuffer* pMsg);

    // 0x9a1e40: pool-delete the SCOSInfo for dwCosId (if present) and erase its map entry.
    void DeleteCos(DWORD dwCosId);
    // 0x9a1ec0: pool-delete every SCOSInfo, clear the map, and reset the current-COS id.
    void DeleteAllCos();

    // 0x9a1010: set the ref id of dwCosId's SCOSInfo and refresh its derived stats.
    void SetCosRefId(DWORD dwCosId, DWORD dwRefId);

    // 0x99f890: first SCOSInfo whose byType == byType (map key order), else NULL.
    SCOSInfo* FindCosByType(BYTE byType);
    // 0x99f900: count of SCOSInfo with byType == byType (wraps at 256).
    BYTE CountCosByType(BYTE byType);
    // 0x99f970: whether any SCOSInfo has byType == byType.
    bool HasCosOfType(BYTE byType);

    // 0x9a0b80: the SCOSInfo for dwCosId, else NULL.
    SCOSInfo* FindCos(DWORD dwCosId);
    // 0x9a0be0: recompute the type-3 COS's derived stats from its CharData.
    void RefreshCosStats(DWORD dwCosId);
    // 0x9a0d70 (index HandleCosRemoved): the COS dwCosId's hunger state changed: bHungry prints
    // UIIT_MSG_COSPETERR_HGP_30LOW; the stats are refreshed and the COS window showing it redraws them.
    void OnCosHungerChanged(DWORD dwCosId, BYTE bHungry);
    // 0x9a0e00: re-seed dwField08/dwField0C (and type-3 hunger) of dwCosId's SCOSInfo from CharData.
    void ResetCosFromCharData(DWORD dwCosId);
    // 0x9a0e50: whether the current COS (m_dwCurrentCosId) has byType == byType.
    bool IsCurrentCosType(BYTE byType);

public:
    CosMap m_mapCos;           // +04  (0x0C) COS id -> SCOSInfo*
    DWORD  m_dwCurrentCosId;   // +10  the active COS id (0 when none)
    DWORD  m_dwField14;        // +14  uninitialised by the ctor; read by the CIFMain handler 0x8116F0
};

C_ASSERT(FIELD_OFFSET(CCOSDataMgr, m_mapCos) == (sizeof(void*) == 8 ? 8 : 0x04));
C_ASSERT(FIELD_OFFSET(CCOSDataMgr, m_dwCurrentCosId) == (sizeof(void*) == 8 ? 24 : 0x10));
C_ASSERT(FIELD_OFFSET(CCOSDataMgr, m_dwField14) == (sizeof(void*) == 8 ? 28 : 0x14));
C_ASSERT(sizeof(CCOSDataMgr) == (sizeof(void*) == 8 ? 32 : 0x18));
