#pragma once

#include <winsock2.h>
#include <windows.h>
#include <map>
#include <string>
#include "BSLib/SingletonT.h"

class CGameWorld;
class CGameWorldLayer;

// PublicInstance.h: the public instances of the game worlds (PublicInstance.cpp, 0x605640 ..
// 0x6082E0): CPublicInstance, one instance of a game world, and CPublicInstanceWorldMgr, the
// singleton 0xD6A9A8 (getter sub_41D070, GameWorldExtern.h) that keeps them by the world /
// layer key and binds a world ID to one of its layers. The gate of Chin's tomb links the
// instance of floor 5 to the one of floor 6 (CGame's 0x3C92 handler).

// ---------------------------------------------------------------------------------------------
// CPublicInstance (vftable 0xB014A4, 1 slot, 0x38 bytes; ctor sub_605640 __stdcall, dtor
// 0x605730; the scalar deleting destructor CPublicInstance::vf00 0x6056C0).

class CPublicInstance
{
public:
    typedef std::map<std::string, CPublicInstance*> LinkMap;

    // sub_605640: the string, the map, +0x34 / +0x36 1, +0x2C / +0x30 zero.
    CPublicInstance();
    // 0x605730: the map, then the string.
    virtual ~CPublicInstance();                                             // 0

    // sub_6057B0 (__stdcall instance, target; CGame's 0x3C92 handler): pTo goes into the link
    // map under "Chins_Floor6". When the name is there already it asserts and returns
    // BSAssertFail's eax; else 0 (the insert's result is dropped).
    BOOL LinkFloor6(CPublicInstance* pTo);
    // sub_6059B0 (__thiscall, the name by value; CTriggeredPortalSpawner::CTriggerData slot 1):
    // an empty name or "this" selects this instance. Other names return the linked instance or NULL.
    CPublicInstance* FindLinked(std::string strName);

public:
    std::string             m_strName;      // +04
    LinkMap                 m_mapLink;      // +20 the linked instances by name
    CGameWorld*             m_pWorld;       // +2C its game world (CGameWorldMgr::OnMsg3C15;
                                            //     slot 47 takes the key)
    CGameWorldLayer*        m_pLayer;       // +30 its layer (CGameWorldMgr::OnMsg3C15)
    WORD                    m_w34;          // +34 1 (with +0x36: the key of the gate target)
    WORD                    m_w36;          // +36 1
};

C_ASSERT(FIELD_OFFSET(CPublicInstance, m_mapLink) == (sizeof(void*) == 8 ? 40 : 0x20));

C_ASSERT(FIELD_OFFSET(CPublicInstance, m_pWorld) == (sizeof(void*) == 8 ? 56 : 0x2C));

C_ASSERT(FIELD_OFFSET(CPublicInstance, m_w34) == (sizeof(void*) == 8 ? 72 : 0x34));

C_ASSERT(sizeof(CPublicInstance) == (sizeof(void*) == 8 ? 80 : 0x38));

// ---------------------------------------------------------------------------------------------
// CPublicInstanceWorldMgr (vftable 0xB014AC, 1 slot, 0x1C bytes; base CSingletonT: the
// constructor sets 0xD6A9A8, the destructor sub_606B90 clears it; the scalar
// deleting destructor vf00 0x606AD0 is the template's).

class CPublicInstanceWorldMgr : public CSingletonT<CPublicInstanceWorldMgr>
{
public:
    typedef std::map<DWORD, CPublicInstance*> InstanceMap;
    typedef std::map<WORD, WORD> BoundLayerMap;

    // sub_606A40 (the dynamic initializer of the static object 0xD1543C): asserted when the
    // singleton is set already; 0xD6A9A8 = this, then the two maps.
    CPublicInstanceWorldMgr();
    // sub_606B90: the two maps, then 0xD6A9A8 = NULL.
    virtual ~CPublicInstanceWorldMgr();                                     // 0

    // sub_606C80 (key in ecx, manager in edi; CGameWorldMgr, sub_5F7B50): an instance of the
    // key there already is removed (Remove); a new instance (asserted when new fails, then
    // dereferenced) gets the key as its +0x34 / +0x36 and joins the map (the insert's result is
    // dropped, so a key that is still there keeps the old entry). Returns the new instance.
    CPublicInstance* Create(const DWORD* pdwKey);

    // sub_606C10 (manager in eax, key in ebx; Game.cpp, chunks 66 .. 111): the instance of the
    // world / layer key (world | layer << 16), NULL without one. A NULL entry asserts and is
    // returned.
    CPublicInstance* Find(const DWORD* pdwKey);
    // sub_606D30 (key in eax, manager in ecx; chunk 66): the instance of the key leaves the map
    // and is deleted (slot 0). Nothing without one.
    void Remove(const DWORD* pdwKey);
    // sub_606D80 (__stdcall manager, world, layer): the world gets bound to the layer. A world
    // of 0xFFFF asserts (and goes on); without the instance of the key, or when the world is
    // bound already, it asserts and returns NULL; else the instance.
    CPublicInstance* BindWorldLayer(WORD wWorldID, WORD wLayerID);
    // sub_606E70 (manager in eax; world and out pushed): the layer the world is bound to into
    // *pwLayer; 1, or an assert and 0 without one.
    BOOL GetBoundLayer(WORD wWorldID, WORD* pwLayer);
    // sub_606E30 (__stdcall manager, layer; world in cx): 1 when the world is bound to wLayerID,
    // else an assert and 0.
    BOOL CheckBoundLayer(WORD wWorldID, WORD wLayerID);
    // sub_606EE0 (manager in esi, layer in ax, world pushed; Game.cpp, chunks 70 / 95 / 110):
    // a world bound to wLayerID is unbound (eax: the erased count, 1); else BSAssertFail's eax.
    int UnbindWorldLayer(WORD wWorldID, WORD wLayerID);
    // sub_411CC0 (manager in eax; CGame's shard manager loss; Game.cpp by the address): the
    // bound layers are emptied, every instance is deleted, then the instance map is emptied.
    void Clear();

public:
    InstanceMap     m_mapInstance;      // +04 by world | layer << 16
    BoundLayerMap   m_mapBoundLayer;    // +10 world ID -> the layer it is bound to
};

C_ASSERT(FIELD_OFFSET(CPublicInstanceWorldMgr, m_mapBoundLayer) == (sizeof(void*) == 8 ? 24 : 0x10));

C_ASSERT(sizeof(CPublicInstanceWorldMgr) == (sizeof(void*) == 8 ? 40 : 0x1C));
