#pragma once
#include <winsock2.h>
#include <windows.h>
#include <list>
#include <map>
#include <set>
#include <string>
#include <vector>
#include "ServerCommon/GameWorldCommon.h"

class CCharInstanceGameWorldData;

class CGameWorld;

class CGameWorldLayer;

// ---------------------------------------------------------------------------------------------
// GameWorldContextEX of the game server (vftable 0xAE8104, 0x68 bytes; ctor 0x4840D0, dtor
// 0x4841B0, scalar deleting 0x484190): the position of a game object (CGObj +0x74), the game
// world and the layer it is in, and the _CharInstanceWorldData records of a player. The
// SR_ShardManager class of the same name (SR_ShardManager/User.h) is another one.

struct GameWorldContextEX : public GameWorldContext
{
public:
    // 0x4840D0 (__stdcall)
    GameWorldContextEX();
    // 0x4841B0: Clear, then the members.
    virtual ~GameWorldContextEX();

    // sub_484240 (context in esi): no world, layer and controller, the records released,
    // place 0 (the world / layer DWORD and +0C stay).
    void Clear();
    // sub_484290 (context in ebx; CGObjPC::vf212): takes the records of the list; an activated
    // record whose layer is open becomes the active one.
    void AddInstanceData(std::list<CCharInstanceGameWorldData*>* pList);
    // sub_484300 (__fastcall; CGObjPC::vf320): the position into the active record (dirty group
    // 3), its UPDATE statement appended to the list.
    void CollectSaveQuery(std::list<std::string>* pList);
    // sub_4844B0 (context in edx, world ID in ebx): the record of the world, NULL without one.
    CCharInstanceGameWorldData* FindInstanceData(const WORD* pwWorldID);
    // sub_484500 (__stdcall; CWicket::vf08): releases the record of the world; FALSE without
    // one.
    BOOL RemoveInstanceData(const WORD* pwWorldID);
    // sub_484610 (__stdcall): every record back to the _CharInstanceWorldData table.
    void ReleaseInstanceData();
    // sub_484710 (context in eax): the record entered last (LastEnterTime), NULL without one.
    CCharInstanceGameWorldData* FindLastEnteredInstanceData();

public:
    CGameWorld*                                 m_pGameWorld;       // +24 slot 172
    CGameWorldLayer*                            m_pLayer;           // +28 slot 172
    std::vector<CCharInstanceGameWorldData*>    m_vecInstanceData;  // +2C
    CCharInstanceGameWorldData*                 m_pActiveData;      // +3C
    GameWorldContext                            m_Context40;        // +40
    void*                                       m_pController;      // +64 slot 172
};

C_ASSERT(FIELD_OFFSET(GameWorldContextEX, m_vecInstanceData) == 0x2C);

C_ASSERT(FIELD_OFFSET(GameWorldContextEX, m_Context40) == 0x40);

C_ASSERT(sizeof(GameWorldContextEX) == 0x68);
