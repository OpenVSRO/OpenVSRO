#include "NavMesh_New/RegionManagerBody.h"   // SNavCallBack (winsock2.h before windows.h)
#include "EventZoneCallback.h"
#include "Client/Fortress/FlagWarStatus.h"                // g_mapEventZoneState (0x00EE75C4)
#include "BSLib/PoolStl.h"                  // LSet, LMap
#include "Client/Data/RefShopLookups.h"            // g_GlobalDataManager (FindEventZone 0x9383E0)
#include "SEventZoneRecord.h"
#include "Client/Fortress/SStructureVisual.h"               // AreAllStructuresBroken / Open (the zone's structures)
#include "Client/Object/Character/CICPlayer.h"                      // g_pLocalPlayer (its event team)
#include "Client/Object/CIEventRuntimeObj.h"                // g_setActiveEventZones (0x00EE77CC)

// The event zones currently entered (CIEventRuntimeObj::OnLeave 0x5356F0 erases its zone id).
// Per-zone state values (the flag war status packet, FlagWarStatus.h): 0 = enterable.

namespace
{
    // 0x5356B0 (lib:stl SetContainsKey): the zone is in g_setActiveEventZones.
    bool IsActiveEventZone(DWORD dwZoneId)
    {
        return g_setActiveEventZones.find(dwZoneId) != g_setActiveEventZones.end();
    }

    // 0x4F87B0 (lib:stl MapGetOrZero, on g_mapEventZoneState): the zone's state, 0 when it has none.
    DWORD GetEventZoneState(DWORD dwZoneId)
    {
        LMap<DWORD, DWORD>::Type::const_iterator it = g_mapEventZoneState.find(dwZoneId);
        return it == g_mapEventZoneState.end() ? 0 : it->second;
    }
}

// 0x9E01C0
int __cdecl OnEventZoneObject(void* pZone, DWORD dwFlags, void* pObj)
{
    const SNavCallBack* pEventZone = static_cast<const SNavCallBack*>(pZone);
    DWORD dwZoneId = pEventZone->m_dwZoneID;

    if (IsActiveEventZone(dwZoneId))
        return 1;
    if (!(dwFlags & 1))
        return 0;

    // In a team event (the local character's team byte) the zone state alone decides.
    if (g_pLocalPlayer && g_pLocalPlayer->m_byEventTeam != 0xFF)
        return GetEventZoneState(dwZoneId) == 0;

    // BUG(CL-1020): the rule map is keyed by a BYTE, so only the low byte of the zone id is looked up.
    SEventZoneRecord* pRule = g_GlobalDataManager.FindEventZone((BYTE)dwZoneId);
    if (!pRule)
        return 0;

    switch (pRule->nEntryRule)
    {
    case SEventZoneRecord::RULE_CLOSED:
        return 0;
    case SEventZoneRecord::RULE_OPEN:
        return 1;
    case SEventZoneRecord::RULE_CONDITION_A:
        if (AreAllStructuresBroken(dwZoneId))
            return 0;
        break;
    case SEventZoneRecord::RULE_CONDITION_AB:
        if (AreAllStructuresBroken(dwZoneId) || AreAllStructuresOpen(dwZoneId))
            return 0;
        break;
    default:
        break;
    }
    // Every other case asks the active-zone set again (already known to miss above).
    return IsActiveEventZone(dwZoneId);
}
