#pragma once
#include <winsock2.h>
#include <windows.h>
#include <vector>
#include "BSLib/ChunkAllocator.h"
#include "SR_GameServer/GameTriggerEvent.h"

// The composite event of a trigger and the leaf events (pooled; the factories at
// 0x699A30 .. 0x699B70 take an object from the class's pool and set its in-use byte +0x44).
// The other slots come with later chunks.

// CGameTriggerEventComposite (vftable 0xB07E5C, 0x54 bytes; CGameTrigger +0x08).
class CGameTriggerEventComposite : public CGameTriggerEvent
{
public:
    // CGameTriggerEventComposite::ctor (0x67D3F0)
    CGameTriggerEventComposite();
    // 0x67D4E0
    virtual ~CGameTriggerEventComposite();                                  // 0
    virtual int OnEvent(const DWORD* pdwType, CGameEventArg* pArg);         // 3
    // 0x699D90
    virtual void Release();                                                 // 4

    // sub_699DA0 (__stdcall composite, event; CGameTrigger::LoadEvents): the event goes to the
    // vector. 1; 0 for a NULL event.
    int AddEvent(CGameTriggerEvent* pEvent);                                // 0x699DA0
    // sub_699CF0 (composite in edi; slot 4, the destructor): every event of the vector gets its
    // slot 4 (Release; the size is read again each time), then the vector is emptied.
    void ReleaseEvents();                                                   // 0x699CF0
    // sub_699CC0 (composite in eax; the constructor): ReleaseEvents when the vector has
    // events. 1.
    int ResetEvents();                                                      // 0x699CC0

public:
    std::vector<CGameTriggerEvent*> m_vecEvent;     // +44
};

C_ASSERT(sizeof(CGameTriggerEventComposite) == (sizeof(void*) == 8 ? 112 : 0x54));

// One pooled leaf event: the constructor (the base, CGameTriggerCommon's slot 1 called directly,
// then the trigger NULL; e.g. 0x699900), Create (pool object, in-use byte 1), Release (slot 4,
// vf04 right after Create: the pool release with the class name).
#define GAME_TRIGGER_EVENT_LEAF(Class)                                                      \
    class Class : public CGameTriggerEvent                                                  \
    {                                                                                       \
    public:                                                                                 \
        Class();                                                                            \
        static Class* Create();                                                             \
        virtual int OnEvent(const DWORD* pdwType, CGameEventArg* pArg);                     \
        virtual void Release();                                                             \
        void ResetForPool() { Clear(); }                                                    \
                                                                                            \
    public:                                                                                 \
        BYTE m_bInUse;                                  /* +44 */                           \
        static CChunkAllocatorST<Class> s_Pool;                                             \
    };                                                                                      \
    C_ASSERT(FIELD_OFFSET(Class, m_bInUse) == (sizeof(void*) == 8 ? 88 : 0x44));

// The same with the destructor of the leaf (chunk 87: 0x699700 / 0x6997E0 / 0x699970 call
// CGameTriggerCommon's slot 1 directly and clear the trigger, then the base; 0x6998B0 only the
// base). CGameTriggerEvent_WORLD_CREATE's (sub_699620) is the same (chunk 111).
#define GAME_TRIGGER_EVENT_LEAF_D(Class)                                                    \
    class Class : public CGameTriggerEvent                                                  \
    {                                                                                       \
    public:                                                                                 \
        Class();                                                                            \
        virtual ~Class();                                                                   \
        static Class* Create();                                                             \
        virtual int OnEvent(const DWORD* pdwType, CGameEventArg* pArg);                     \
        virtual void Release();                                                             \
        void ResetForPool() { Clear(); }                                                    \
                                                                                            \
    public:                                                                                 \
        BYTE m_bInUse;                                  /* +44 */                           \
        static CChunkAllocatorST<Class> s_Pool;                                             \
    };                                                                                      \
    C_ASSERT(FIELD_OFFSET(Class, m_bInUse) == (sizeof(void*) == 8 ? 88 : 0x44));

GAME_TRIGGER_EVENT_LEAF_D(CGameTriggerEvent_WORLD_CREATE)       // 1-1-1 Create 0x699A30
GAME_TRIGGER_EVENT_LEAF_D(CGameTriggerEvent_WORLD_ENTRANCE)     // 1-1-2 Create 0x699A80
GAME_TRIGGER_EVENT_LEAF_D(CGameTriggerEvent_SELECT_TALK_WINDOW) // 1-2-1 Create 0x699AD0
GAME_TRIGGER_EVENT_LEAF_D(CGameTriggerEvent_POSITION_EVENTZONE) // 1-3-1 Create 0x699B20
GAME_TRIGGER_EVENT_LEAF_D(CGameTriggerEvent_MONSTER_KILL)       // 1-4-1 Create 0x699B70
