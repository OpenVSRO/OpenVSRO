#pragma once

#include <winsock2.h>
#include <windows.h>
#include <list>
#include <map>

#include "BSLib/ChunkAllocator.h"
#include "ServerCommon/GameWorldCommon.h"       // sGameWorldCreateParam

class CGObjChar;

class CGObj;

// BoxOffice.h: CWicket (vftable 0xB011E8, 13 slots, 0x48 bytes; pooled) and CBoxOffice
// (vftable 0xB01220, 11 slots, 0x10 bytes; the member +0x38 of CGameWorldMgr). A wicket lets a
// group of players (the JIDs of its list) into a game world instance: its world key (+8) and the
// create parameters of the world (+0x10). The box office keeps the wickets by world key.

// The object +8 of the caller of sub_5ECFB0 (a WICKET_TARGET; only the WORD +8, the folded
// getter 0x53BFA0, a game server index, is known). The owner class is not known yet: the
// wicket's own +8 is its world key.
struct WICKET_TARGET
{
    BYTE        ab00[8];
    WORD        wServerIndex;       // +08
};

C_ASSERT(FIELD_OFFSET(WICKET_TARGET, wServerIndex) == 0x08);

// sub_5ECFB0 (object in eax; sub_419900, sub_5F80B0, sub_67A820; GameWorld.cpp): the object's
// target pointer (+8, read through pObj until its class is known) is set and its server index
// is this game server's (0xC82514).
BOOL Wicket_IsOnThisServer(const void* pObj);                   // 0x5ECFB0

// The world key of a wicket (one DWORD: WORD world ID, WORD layer).
struct WICKET_WORLD_KEY
{
    WORD        wWorldID;           // +0
    WORD        wLayerID;           // +2
};

// The ticket CWicket::OnTicketCreated gets (slot 4) is the record of an AQ_GameWorld job
// (CCharInstanceGameWorldData; CGameWorldMgr::OnGameWorldQueryDone, chunk 93): WorldID /
// LayerID (logged), RegionID and PosX / PosY / PosZ, IsActivated 1: the player is moved to the
// position. Chunk 93 replaced the former stand-in WICKET_TICKET.
class CCharInstanceGameWorldData;

class CWicket
{
public:
    // sub_601D70: the world key gets WORD 1, 1 and then DWORD 0; the parameters and the list
    // are empty.
    CWicket();
    // CWicket::vf00 (0x601D30): the release to the pool (in-use byte, slot 12, the pool's Free
    // sub_6038B0; "why do you about to delete already deleted !!! [CWicket]" and an assert when
    // it was not in use).
    virtual void Release();                                                 // 0
    // CWicket::dtor (0x601DF0; vector deleting 0x6042B0): the list, then the parameters.
    virtual ~CWicket();                                                     // 1
    // CWicket::vf02 (0x601E70): the world key (*pdwKey), +0C and the create parameters
    // (sGameWorldCreateParam::CopyTo), then slot 10 and slot 11. The binary returns slot 11's
    // al.
    virtual void Init(const DWORD* pdwWorldKey, DWORD dwArg,
                      const sGameWorldCreateParam* pParam);                 // 2
    // CWicket::vf03 (0x6029D0): slot 12.
    virtual void Reset();                                                   // 3
    // CWicket::vf04 (0x6025C0): for wicket state 4 the player of the JID must be online, else
    // "Dump in CWicket::OnTicketCreated WorldID = %d , LayerID = %d, Line %d" (297) and an
    // assert; a ticket with byMove 1 moves the player (slot 222, mode 2) to the ticket's region
    // and position in the wicket's world (the same log, line 316, without the player).
    virtual void OnTicketCreated(DWORD dwJID, const CCharInstanceGameWorldData* pTicket); // 4
    // CWicket::vf05 (0x6026A0): the player of the JID (CGame's JID map, the game asserted) is
    // moved (slot 222, mode 2) into the wicket's world: to his saved place (region and
    // position of the record; the saved world is not used) when the world may be returned to
    // and the layer is 1, else to the region and position of his instance data of the world
    // (asserted; BSAssertFail's eax without). MoveTo's eax; 0 without the player.
    virtual int MoveToInstance(DWORD dwJID);                                // 5
    // CWicket::vf06 (0x6027A0): the answer of the object to the wicket (states 2 / 3,
    // asserted): only answer 1 counts, state 2 also takes 0 (other answers assert). A living
    // object first fires event 24 of its handlers (the object, the world key; a handler that
    // takes it ends here), then slot 9 (the object, answer 1). The binary returns a leftover al.
    virtual void OnAnswer(DWORD dwObjID, BYTE byAnswer);                    // 6
    // CWicket::vf07 (0x602BF0): an object enters the instance world of the wicket: 0 without
    // the object or the key ID. Unless the world may be returned to and the layer is 1, the key
    // ID must be m_dw0C ("Trying to insert instance world with invalid key id!! CharID[%d]",
    // 0x2000000) and the object's JID (slot 2) must be in the list (0 otherwise). Then an
    // AQ_GameWorld job of kind 1 with the CharID (slot 224), world and layer is posted: 1, or
    // 0 when the post fails (the job back to its pool).
    virtual BYTE InsertInstanceWorld(CGObj* pObj, DWORD dwKeyID);           // 7
    // CWicket::vf08 (0x602D50): unless the world may be returned to and the layer is 1, an
    // object of a wicket with m_Param.m_b13 1 loses its instance data of the world
    // (GameWorldContextEX::RemoveInstanceData); when it had some, the statement "delete
    // _CharInstanceWorldData where CharID = %d and WorldID = %d" is posted (AQ_BrutalQuery;
    // a failed format asserts). Nothing for NULL.
    virtual void DeleteInstanceWorld(CGObj* pObj);                          // 8
    // CWicket::vf09 (0x6029E0): the character enters the instance: an AQ_GameWorld record
    // (kind 0) of a random start position of the world (CharID, dungeon key +0C, world, layer,
    // the enter count of the character's record or 1, now, the position, byActivated, the
    // layer's create time) is posted; the character's record of the world gets its dirty bits
    // cleared. 1 when posted; 0 without the world / layer (asserted), a start position or when
    // the post fails (the job back to its pool).
    virtual BYTE EnterInstance(CGObjChar* pChar, BYTE byActivated);         // 9
    // CWicket::vf10 (0x601EB0): the JIDs of the wicket by its kind (+0x14): 1 none (the object
    // and a layer other than 1 asserted), 2 the object +0x10, 4 the members of the party +0x18,
    // 6 the parameter vector; 3 looks the guild +0x18 up, 8 tells the siege fortress manager
    // (OnDungeonCreated), 9 SpawnItemStruct; others assert. The count of the list; 0 when kind
    // 9 fails.
    virtual DWORD CollectMembers();                                         // 10
    // CWicket::vf11 (0x602410): by the wicket's state (+0x1C): 1 / 4 every player of the list
    // enters (slot 9, flag: state 1); 2 / 3 the object +0x10 enters (slot 9, 1) and every other
    // player of the list gets a wait response of query type 7 (the parameters, the object's
    // game ID, the world key); 5 nothing; others assert. The world and the layer are asserted
    // for 1 / 4. The binary returns a leftover al.
    virtual void EnterMembers();                                            // 11
    // CWicket::vf12 (0x602990): the list, the key, +0C and the parameters cleared (m_b4 1).
    virtual void Clear();                                                   // 12

    // CollectMembers kind 9 (inline in slot 10): the structure of the reference item +0x18 is
    // spawned at a gate in front of the player +0x10 (CGameWorldMgr::SpawnGateStruct) and
    // added to the layer's objects of the world. FALSE without the player, on a failed check
    // (asserted) or spawn.
    BOOL SpawnItemStruct();

    void ResetForPool()
    {
        Clear();
    }

public:
    BYTE                    m_bInUse;       // +04 the pool's in-use byte
    BYTE                    m_ab05[3];      // +05 (BUILD: the key is at +08 in the original)
    WICKET_WORLD_KEY        m_Key;          // +08
    DWORD                   m_dw0C;         // +0C
    sGameWorldCreateParam   m_Param;        // +10 m_dw0 an object ID, m_b4 the kind (vf10),
                                            //     m_b12 the state (vf11)
    std::list<DWORD>        m_listJID;      // +3C

    // The pool of the wickets (its Free is sub_6038B0). Provided by the chunk of its initializer.
    static CChunkAllocatorST<CWicket> s_Pool;
};

C_ASSERT(FIELD_OFFSET(CWicket, m_Key) == 0x08);

C_ASSERT(FIELD_OFFSET(CWicket, m_Param) == 0x10);

C_ASSERT(FIELD_OFFSET(CWicket, m_listJID) == 0x3C);

C_ASSERT(sizeof(CWicket) == 0x48);

// CBoxOffice (vftable 0xB01220, 0x10 bytes): the wickets of the game world manager by world key
// (WICKET_WORLD_KEY as a DWORD). Its constructor (sub_602F00) and destructor (vf00 0x602E90)
// are the compiler's. The wickets come from CWicket's pool (PoolObject_Alloc, sub_601CF0) and go
// back with PoolObject_FreePtr (sub_601D00).
class CBoxOffice
{
public:
    typedef std::map<DWORD, CWicket*> WicketMap;

    virtual ~CBoxOffice() {}                                                // 0
    // 1 (ReturnConst_1 0x455EB0).
    virtual int Slot01()
    {
        return 1;
    }
    // CBoxOffice::vf02 (0x602F50): slot 3. The binary returns slot 3's eax.
    virtual void Reset();                                                   // 2
    // CBoxOffice::vf03 (0x602F60): every wicket is reset (its slot 3) and given back, the map
    // emptied. The binary returns the map's head node.
    virtual void Clear();                                                   // 3
    // CBoxOffice::vf04 (0x603020): a new wicket of the world key (CWicket::Init with the
    // argument and the parameters); 1. An existing key asserts, 0.
    virtual BYTE CreateWicket(const DWORD* pdwKey, DWORD dwArg,
                              const sGameWorldCreateParam* pParam);         // 4
    // CBoxOffice::vf05 (0x603130): the wicket of the key leaves the map (slot 6 with 1), is
    // reset and given back; a missing one asserts. The binary returns the release's eax.
    virtual void DeleteWicket(const DWORD* pdwKey);                         // 5
    // CBoxOffice::vf06 (0x6030B0): the wicket of the key (erased from the map for bErase 1);
    // NULL (asserted) without one.
    virtual CWicket* FindWicket(const DWORD* pdwKey, BYTE bErase);          // 6
    // CBoxOffice::vf07 (0x603170): the wicket of the object's world (slot 5 of the object writes
    // its position over the first argument's slot) must exist; then the wicket of the key gets
    // the object (its slot 7). 0 when either is missing.
    virtual BYTE EnterWicket(CGObj* pObj, const DWORD* pdwKey, int nArg);   // 7
    // CBoxOffice::vf08 (0x6031D0): the wicket of the ticket's world / layer (WORDs of +0x20 /
    // +0x24; world 0xFFFF asserts) gets the ticket (its slot 4); asserted without one.
    virtual void OnTicketCreated(DWORD dwJID, const CCharInstanceGameWorldData* pTicket); // 8
    // CBoxOffice::vf09 (0x603230): slot 5 of the wicket of the key; BSAssertFail's eax without.
    virtual int Slot09(DWORD dwArg, DWORD dwWorldKey);                      // 9
    // CBoxOffice::vf10 (0x603270): the wicket of the key gets the answer of the object (its
    // slot 6); asserted without one. The binary returns the slot's (or the assert's) eax.
    virtual void OnAnswer(DWORD dwObjID, DWORD dwWorldKey, BYTE byAnswer);  // 10

public:
    WicketMap   m_mapWicket;        // +04
};

C_ASSERT(sizeof(CBoxOffice) == 0x10);
