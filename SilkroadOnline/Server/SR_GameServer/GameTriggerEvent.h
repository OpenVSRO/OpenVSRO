#pragma once
#include <winsock2.h>
#include <windows.h>
#include "SR_GameServer/GameTriggerCommon.h"

// CGameTriggerEvent (vftable 0xB07E24, 6 slots; 0x44 bytes: the leaf events keep their pool's
// in-use byte at +0x44): the events of a game trigger. The constructor, destructor and slots
// 1 / 5: chunk 60 (GameTriggerEvent.cpp / GameTriggerEvent_WORLD_ENTRANCE.cpp).

class CGameEventArg;

class CGameTrigger;

struct RefTriggerEvent;

class CGameTriggerEvent : public CGameTriggerCommon
{
public:
    // CGameTriggerEvent::ctor (0x67D2F0, __stdcall): the base, then slot 1.
    CGameTriggerEvent();
    // sub_67D360 (scalar deleting destructor vf00 0x67D3D0): slot 1, then the base.
    virtual ~CGameTriggerEvent();                                           // 0
    // CGameTriggerEvent::vf01 (0x699A10): the base's, then the trigger is cleared.
    virtual void Clear();                                                   // 1
    // Slot 3: the event of the type happened (CGameTrigger::FireEvents; the argument is
    // rewound first).
    virtual int OnEvent(const DWORD* pdwType, CGameEventArg* pArg) = 0;     // 3
    // Slot 4: the release to the pool of the leaf class.
    virtual void Release() = 0;                                             // 4
    // Slot 5 (CGameTriggerEvent::vf05 0x699DD0): the set-up from the reference row (the common
    // row of its second column, CGameTriggerCommon::SetFromRef); the trigger is kept. 1, or 0
    // for a NULL argument or a failed set-up.
    virtual int Init(const RefTriggerEvent* pRef, CGameTrigger* pTrigger);  // 5

    // sub_699BC0 (trigger in ebx, row in edi; CGameTrigger::LoadEvents): the leaf event of the
    // row's _RefTriggerCommon (TID1 1; TID2 / TID3 pick the class) from its pool, set up by
    // slot 5. NULL (asserted) for a NULL row or trigger, a missing common row or an unknown
    // type; NULL (not asserted) when slot 5 fails.
    static CGameTriggerEvent* Create(const RefTriggerEvent* pRef, CGameTrigger* pTrigger);
    // sub_67E530 (event in eax, map pushed; CGameTrigger::LoadEvents): the event goes into the
    // map under its type (m_dw3C). 1; 0 for a NULL event.
    static int Register(CGameTriggerEvent* pEvent, GameTriggerEventMap* pMap);

public:
    CGameTrigger*   m_pTrigger;     // +40
};

C_ASSERT(sizeof(CGameTriggerEvent) == (sizeof(void*) == 8 ? 88 : 0x44));
