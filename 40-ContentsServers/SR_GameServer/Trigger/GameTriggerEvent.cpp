#include "GameTriggerEvent.h"
#include "GameTriggerEvent_WORLD_ENTRANCE.h"   // CGameTriggerEventComposite

// GameTriggerEvent.cpp: the constructor and destructor of CGameTriggerEvent (0x67D2F0 ..
// 0x67D3D0 of SR_GameServer). Slots 1 / 5: GameTriggerEvent_WORLD_ENTRANCE.cpp.

// CGameTriggerEvent::ctor
CGameTriggerEvent::CGameTriggerEvent()
{
    CGameTriggerEvent::Clear();
}

// sub_67D360
CGameTriggerEvent::~CGameTriggerEvent()
{
    CGameTriggerEvent::Clear();
}

// ---------------------------------------------------------------------------------------------
// CGameTriggerEventComposite (GameTriggerEvent_WORLD_ENTRANCE.h; chunk 95)

// CGameTriggerEventComposite::ctor: the base, the vector empty, then ResetEvents.
CGameTriggerEventComposite::CGameTriggerEventComposite()
{
    ResetEvents();
}

// CGameTriggerEventComposite::dtor (0x67D460; deleting slot 0 0x67D4E0): the events released,
// the vector freed, then the base destructor (sub_67D360).
CGameTriggerEventComposite::~CGameTriggerEventComposite()
{
    ReleaseEvents();
}
