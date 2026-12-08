#pragma once

#include <windows.h>
#include <set>
#include <vector>

#include "BSLib/BSDebug.h"
#include "BSLib/ChunkAllocator.h"
#include <winsock2.h>
#include <string>

class CGObjChar;
#include "EngineCommon/EngineMath.h"             // Vector3

class CObserver;

class CGObjChar;

class CPublisher;

// The base of the observers (vftable 0xAE0BE0; CGObjRelation derives from it).
class CObserver
{
public:
    // Inlined in CGObjRelation::ctor (0x432ca0).
    CObserver()
    {
        m_pOwner = NULL;
        m_pPublisher = NULL;
    }
    // CObserver::scalar_deleting_dtor (0x432940): stores the vtable only (no detach).
    virtual ~CObserver() {}                                                 // 0
    // CObserver::vf01 (0x429F50): leaves the publisher it observes; the argument is not used.
    virtual void Detach(DWORD dwArg);                                       // 1
    // Slot 2 (pure): the publisher's character notifies the observer.
    virtual void OnNotify(CGObjChar* pSource, DWORD dwFlags) = 0;           // 2

public:
    CGObjChar*      m_pOwner;       // +04 the character the observer belongs to
    CPublisher*     m_pPublisher;   // +08
};

C_ASSERT(FIELD_OFFSET(CObserver, m_pOwner) == 0x04);

C_ASSERT(FIELD_OFFSET(CObserver, m_pPublisher) == 0x08);

// The object the observers are registered with (RTTI CPublisher, vftable 0xAE0BD8, 0x14 bytes):
// a member of the relation manager of a character (CGObjRelationMgr + 0x18).
class CPublisher
{
public:
    typedef std::set<CObserver*> ObserverSet;

    // sub_432960 (__stdcall)
    CPublisher()
    {
        m_pOwner = NULL;
    }
    // sub_4329C0 (deleting destructor vf00 0x432a80): only the set is destroyed.
    virtual ~CPublisher() {}                                                // 0

    // sub_429F00 (object in eax, observer pushed): removes the observer when it is registered.
    void RemoveObserver(CObserver* pObserver);
    // sub_432A10 (object in eax, argument in ebx): every observer leaves (slot 1 with the
    // argument; that removes it from the set), then the set is emptied.
    void DetachAll(DWORD dwArg);
    // sub_4F9A30 (publisher in edi, observer pushed; sub_4F9A90, sub_4FBAE0): an observer that
    // is not registered yet observes the publisher.
    void AddObserver(CObserver* pObserver);

public:
    CGObjChar*      m_pOwner;       // +04 the character of the relation manager
    ObserverSet     m_setObservers; // +08
};

C_ASSERT(FIELD_OFFSET(CPublisher, m_pOwner) == 0x04);

C_ASSERT(FIELD_OFFSET(CPublisher, m_setObservers) == 0x08);

C_ASSERT(sizeof(CPublisher) == 0x14);

// The relations between characters: a character's CGObjRelationMgr publishes its notices to the
// relations (CGObjRelation observers) of other characters registered with it. A player owns 7
// relations of its own (the vector); every relation has a notice mask and a range.

// RTTI CGObjRelation (vftable 0xAE0BF8, 0x1C bytes). The copy constructor (0x434aa0) and the
// assignment (0x435300 / 0x435340 / 0x435450) are the implicit ones.
class CGObjRelation : public CObserver
{
public:
    // CGObjRelation::ctor (0x432ca0): m_bInUse is not set.
    CGObjRelation()
    {
        m_dw10 = 0;
        m_pOwner = NULL;
        m_dwMask = 0;
        m_nRange = 320;
    }
    // CGObjRelation::dtor (0x432af0; vector deleting destructor 0x434b20): leaves the publisher.
    virtual ~CGObjRelation()
    {
        CGObjRelation::Detach(0);
    }

    // vf01 (0x432d50): the publisher's character hears that the observer leaves (slot 369),
    // then CObserver::Detach.
    virtual void Detach(DWORD dwArg);                                       // 1
    // vf02 (0x432d20): the notice goes to the observer's character (slot 316) when it has a bit
    // of the mask.
    virtual void OnNotify(CGObjChar* pSource, DWORD dwFlags);               // 2
    // vf03 (0x432c70): back to the pool; a relation that is not in use is logged.
    virtual void Release();                                                 // 3

    // sub_432C40 (__thiscall, ecx unused): a relation from the pool, marked in use.
    static CGObjRelation* Create();
    // sub_432C50 (pointer in esi): releases the relation when it is in use and clears the
    // pointer.
    static void Destroy(CGObjRelation** ppRelation);
    // sub_4F9A90 (relation in esi, mask in eax, character in edx, range in ecx; EngageSkill,
    // sub_50FAF0, sub_52B040, sub_5830B0, inlined in sub_4FBAE0): the mask and the range; a
    // relation with a character other than pTarget leaves its publisher (slot 1) and observes
    // the relation manager of pTarget.
    void Observe(CGObjChar* pTarget, DWORD dwMask, int nRange);

    // sub_432D10 (relation in edi, character in esi): asserts without a character.
    void SetOwner(CGObjChar* pOwner)
    {
        if (!pOwner)
            BSAssertFail();
        m_pOwner = pOwner;
    }

public:
    bool            m_bInUse;       // +0C
    DWORD           m_dw10;         // +10
    DWORD           m_dwMask;       // +14 the notice bits the observer takes
    int             m_nRange;       // +18 -1: no range check

    // 0xCC41D0 (dynamic initializer sub_433990, "CGObjRelation", 500 per block; atexit
    // sub_433A50).
    static CChunkAllocatorST<CGObjRelation> s_Pool;
};

C_ASSERT(FIELD_OFFSET(CGObjRelation, m_bInUse) == 0x0C);

C_ASSERT(FIELD_OFFSET(CGObjRelation, m_dwMask) == 0x14);

C_ASSERT(FIELD_OFFSET(CGObjRelation, m_nRange) == 0x18);

C_ASSERT(sizeof(CGObjRelation) == 0x1C);

C_ASSERT(FIELD_OFFSET(CChunkAllocatorST<CGObjRelation>, m_FreeQue) == 0x0C);

C_ASSERT(FIELD_OFFSET(CChunkAllocatorST<CGObjRelation>, m_strName) == 0x40);

typedef std::vector<CGObjRelation>  ObjRelationVector;

typedef std::set<CObserver*>        ObjObserverSet;

// RTTI CGObjRelationMgr (vftable 0xAE0BF0, 0x38 bytes): a member of CGObjChar (slots 212
// Init, 214 Release, 323 Notify, 370 Reset).
class CGObjRelationMgr
{
public:
    // sub_432D90 (__stdcall)
    CGObjRelationMgr();
    // sub_432E80 (deleting destructor vf00 0x432e10): Release, then the members.
    virtual ~CGObjRelationMgr();                                            // 0

    // sub_432F00 (__stdcall): asserts without a character; a player gets its 7 relations.
    // Always TRUE.
    BOOL Init(CGObjChar* pOwner);
    // sub_432F90 (__stdcall): every relation and observer leaves, the containers are emptied and
    // the character is cleared.
    void Release();
    // sub_433100 (__stdcall): Release without clearing the character.
    void Reset();
    // sub_433270 (__stdcall): the notice to every observer. With bit 0 an observer out of its
    // range (or without a character) leaves instead, and the first own relation leaves when its
    // publisher is out of range.
    void Notify(DWORD dwFlags);

    // sub_432B50 (manager in eax): the first relation leaves (slot 1); asserts without one.
    void DetachFirst(DWORD dwArg);
    // sub_432BD0 (index in eax, manager in ecx): asserts without relations; NULL (asserted) for
    // an index out of range.
    CGObjRelation* GetRelation(int nIndex);

public:
    CGObjChar*          m_pOwner;       // +04
    ObjRelationVector   m_vecRelation;  // +08 the player's own relations
    CPublisher          m_Publisher;    // +18
    ObjObserverSet      m_set2C;        // +2C

public:
    // Former free functions (R4b, CGObjRelationMgr placeholders): the address of each body,
    // "rewrite helper" where the original has no function of its own.
    // sub_5826B0 (manager in eax, relation pushed; sub_5829D0): a relation of sub_5872C0 leaves and
    // goes back to the pool (asserted when it is not in the set), any other one only leaves.
    void ReleaseRelation(CGObjRelation* pRelation);         // 0x5826B0
    // sub_5872C0 (manager in eax; EngageSkill): a relation of the manager's character (m_dw10 1) in
    // the manager's set; NULL (asserted) when the pool has none.
    CGObjRelation* NewRelation();                           // 0x5872C0
};

C_ASSERT(FIELD_OFFSET(CGObjRelationMgr, m_vecRelation) == 0x08);

C_ASSERT(FIELD_OFFSET(CGObjRelationMgr, m_Publisher) == 0x18);

C_ASSERT(FIELD_OFFSET(CGObjRelationMgr, m_set2C) == 0x2C);

C_ASSERT(sizeof(CGObjRelationMgr) == 0x38);

// ---------------------------------------------------------------------------------------------
// Provided by GS34 / GS36 (CGObjChar) and GS19

// slot 316 (+0x4F0): a notice of a relation (the source character, the bits of the mask).
// GObjChar_OnRelationNotify: CGObjChar::OnRelationNotify (slot 316).

// slot 369 (+0x5C4): an observer of the character leaves (its character, the argument).
// GObjChar_OnObserverLeft: CGObjChar::OnRelationDetached (slot 369).

// sub_485C10 (buffer in eax, object in ecx): the region ID of the object, written to the
// buffer.
const WORD* GObjChar_GetRegionID(CGObjChar* pChar, WORD* pBuffer);

class CMsg;

class CByteStream;

class CGObjPC;

// The packet helpers of the game server. CMainProcess::SendToShardManager (sub_430990) is
// declared in GameServerExtern.h and defined in GameNet.cpp.

// sub_430A00 (__cdecl): a new packet of the network engine with the opcode.
CMsg* GameMsg_Alloc(WORD wOpcode);

// The data buffers (g_PCDataBuffer 0xC66A00, the source of g_PCDataStream, and g_GuildDataBuffer
// 0xC66A14) are CStreamBuffer objects (ServerCommon\RefData\ReferenceData.h): data +4, read position +8,
// write position (the size) +C, capacity +10.
class CStreamBuffer;

