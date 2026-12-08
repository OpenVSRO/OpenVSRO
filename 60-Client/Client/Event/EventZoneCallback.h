#pragma once

#include <windows.h>

// OnEventZoneObject (0x9E01C0, __cdecl, free; index name CheckTargetAllowed): the client's event-zone
// callback of the region manager. CPSMission::OnCreate (0x84C8D0) installs it with
// g_pRegionManager->SetZoneCallback (IRegionManager slot 7); the client counterpart of the server's
// CMap::OnEventZoneObject. It sits in the binary between the SMovementCtl members (same .obj) but takes
// no movement controller: pZone is the zone object (SNavCallBack), bit 0 of dwFlags asks for the entry
// rules, pObj is not read. Nonzero: the zone may be entered.
int __cdecl OnEventZoneObject(void* pZone, DWORD dwFlags, void* pObj);
