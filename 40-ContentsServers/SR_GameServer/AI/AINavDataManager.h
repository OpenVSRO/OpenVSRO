#pragma once

#include <windows.h>
#include <map>
#include <vector>

#include "SR_GameServer/GameSingleton.h"
#include <winsock2.h>
#include "BSLib/SingletonT.h"

class CRefDungeon;

class CAINavDataManager;

#define g_pAINavDataManager (CSingletonT<CAINavDataManager>::ms_pInstance)

// The dungeons by region ID (the key is the region ID widened to a DWORD).
typedef std::map<DWORD, CRefDungeon*> RefDungeonMap;

// CAINavDataManager (vftable 0xAF996C, 0x10 bytes; the global object 0xCE21E0, built by the
// dynamic initializer sub_555F80 and destroyed by sub_AD1FA0): the AI navigation data of the
// dungeons (DATA\navmesh\AINavData*.*) and the SimpleDungeonData files of the object regions.
class CAINavDataManager : public CSingletonT<CAINavDataManager>
{
public:
    CAINavDataManager();
    // sub_556070 (deleting destructor vf00 0x556000): Release, then the map.
    virtual ~CAINavDataManager();                                                   // 0

    // sub_556550 (thunk sub_556230; manager in eax): every dungeon released and deleted, the
    // map emptied.
    void Release();
    // sub_5560E0 (manager in ebx): every AINavData*.* file of DATA\navmesh; 1 also without
    // files, 0 when a file fails.
    BYTE LoadNavData();
    // sub_556240 (name in ecx; manager pushed): one navigation data file (version 1, the
    // region ID, the block count, the dungeon, a 0 end marker).
    BYTE LoadNavDataFile(const char* pszFileName);
    // sub_556400 (thiscall): a new dungeon for the region; NULL when the region has one.
    CRefDungeon* CreateDungeon(WORD wRegionID, DWORD dwBlockCount);
    // sub_5564F0 (region in ax, manager in ecx): the dungeon of the region, NULL without one.
    CRefDungeon* FindDungeon(WORD wRegionID);
    // sub_556610 (thiscall on the vector; the callers assert the manager before): the
    // AINavData_<region>.DAT file of every region that has no entry in the data 0xCD7DF0 yet,
    // from the offset in its header. 0 on a failure (after an invalid end marker the data
    // 0xCD7DF0 is cleared).
    BYTE LoadSimpleDungeonData(std::vector<WORD>& vecRegionID);

public:
    RefDungeonMap   m_mapDungeon;       // +04
};

C_ASSERT(FIELD_OFFSET(CAINavDataManager, m_mapDungeon) == 0x04);

C_ASSERT(sizeof(CAINavDataManager) == 0x10);

extern CAINavDataManager g_AINavDataManager;        // 0xCE21E0

struct MAP_DATA_ITEM;

struct MAP_DATA_ENTRY
{
    // sub_555DD0 (__stdcall; AINavDataManager.cpp): the vector, then the region ID.
    MAP_DATA_ENTRY();
    // sub_52FF00 (__stdcall): the items, then the vector.
    ~MAP_DATA_ENTRY() { FreeItems(); }
    // sub_52FF70 (__stdcall): every item and its buffer deleted, the vector emptied.
    void FreeItems();
    // sub_555E20 (entry in ecx, index in edi; AINavDataManager.cpp): a new item for a free
    // index; for a taken one 0 after an assert.
    MAP_DATA_ITEM* SetItem(DWORD dwIndex, DWORD dwCount, BYTE* pBuffer);

    WORD                            wRegionID;      // +00
    WORD                            w02;            // +02 never set
    std::vector<MAP_DATA_ITEM*>     vecItem;        // +04
};
