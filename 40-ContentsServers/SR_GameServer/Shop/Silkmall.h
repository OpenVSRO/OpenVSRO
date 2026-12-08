#pragma once

#include <windows.h>
#include <map>
#include <vector>

#include "SR_GameServer/GameSingleton.h"
#include "BSLib/SingletonT.h"

class CSilkmall;

// 0xD6A8FC: the CSilkmall object (set and cleared by it only; no other code reads it).
#define g_pSilkmallObject (CSingletonT<CSilkmall>::ms_pInstance)

// CSilkmall (RTTI CSilkmall / CSingletonT<CSilkmall>, vftable 0xAE0B64 with the deleting
// destructor only): a static object (0xCC41C0, dynamic initializer sub_42FEC0, destroyed at
// exit) whose map no code of the binary fills or reads. The element type of the inner vectors is
// not known (4-byte placeholder). The game's shop factory (0xD6A9E4, g_pShopFactory of
// GameExtern.h; CGShopFactory, ShopAppFactory.h) is another class.
class CSilkmall : public CSingletonT<CSilkmall>
{
public:
    typedef std::vector<std::vector<DWORD> > EntryVector;
    typedef std::map<DWORD, EntryVector> EntryMap;

    // inlined in sub_42FEC0: the singleton step, then the map (sub_430020).
    CSilkmall();
    // sub_42FFB0 (deleting destructor vf00 0x42FF40): the map, then the singleton pointer.
    virtual ~CSilkmall();                                                   // 0

public:
    EntryMap    m_mapEntry;     // +04
};

C_ASSERT(sizeof(CSilkmall) == 0x10);

// 0xCC41C0
extern CSilkmall g_Silkmall;
