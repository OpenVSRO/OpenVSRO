#pragma once

#include <winsock2.h>
#include <windows.h>

#include <map>

#include "SR_GameServer/Quest/SummonScrollEvent.h"

class IGObj;
struct GOBJ_ENTRY_POINT;

// QEV_PANDORA_BOX_100LV.h (C133): CQEV_PANDORA_BOX_100LV (vftable 0xB2AB64, 34 slots, 0x2D0
// bytes; the object 0xD239E0, dynamic initializer sub_872D50 and destructor sub_875E60 with
// chunk 140; code in QEV_WINTER_EVENT_2009.cpp by the .obj range), the summon event 10100: the
// box ITEM_ETC_E060517_MON_GENERATION_BOX used (CSummonScrollEvent::CheckRaise, slot 24) spawns
// MOB_EVENT_PANDORA next to the player and an event daemon job around it that spawns ten
// MOB_EVE_STRONG_* monsters of the player's level band.
class CQEV_PANDORA_BOX_100LV : public CSummonScrollEvent
{
public:
    // sub_872D50 (chunk 140): CSummonScrollEvent's constructor, the vftable, the map.
    explicit CQEV_PANDORA_BOX_100LV(const char* pszCodeName)
        : CSummonScrollEvent(pszCodeName)
    {
    }

    // 21 (vf21 0x872DD0): the ID 10100, one drop item (the box) registered; the daemon serial
    // starts at the tick count; then the level table (slot 22). 1, or 0 (asserted) when the
    // box is not registered.
    virtual int SetupConfig();                                              // 21
    // 22 (vf22 0x872E20): the (level, MOB_EVE_STRONG_*) table into m_mapLevelMob (the
    // reference IDs; 91 pairs, levels 21 .. 110).
    virtual void SetupLevelMonsters();                                      // 22
    // 23 (vf23 0x8758F0): ten monster IDs for the level (110 at most) into pdwRefObj.
    virtual int GetLevelMonsters(int nLevel, DWORD* pdwRefObj, BYTE* pbyCount); // 23
    // 24 (vf24 0x875BB0): the box spawned and its event daemon generated.
    virtual int OnUseBox(IGObj* pPlayer, GOBJ_ENTRY_POINT* pPos);           // 24

    // sub_875A20 (place in ecx, player pushed; no event object): MOB_EVENT_PANDORA spawned in
    // the player's world at the place with a random angle within 20, body mode 2. The new
    // object or NULL.
    static IGObj* SpawnPandoraBox(GOBJ_ENTRY_POINT* pPos, IGObj* pPlayer);

    int                     m_nDaemonSerial;    // +2C0 the tick count of slot 21, +1 per daemon
    std::multimap<int, DWORD> m_mapLevelMob;      // +2C4 level -> reference object ID (sub_528020)
};

C_ASSERT(FIELD_OFFSET(CQEV_PANDORA_BOX_100LV, m_nDaemonSerial) == (sizeof(void*) == 8 ? 960 : 0x2C0));
C_ASSERT(FIELD_OFFSET(CQEV_PANDORA_BOX_100LV, m_mapLevelMob) == (sizeof(void*) == 8 ? 968 : 0x2C4));
C_ASSERT(sizeof(CQEV_PANDORA_BOX_100LV) == (sizeof(void*) == 8 ? 984 : 0x2D0));

// The global object (0xD239E0; dynamic initializer sub_872D50, chunk 140).
extern CQEV_PANDORA_BOX_100LV g_QEV_PANDORA_BOX_100LV;
