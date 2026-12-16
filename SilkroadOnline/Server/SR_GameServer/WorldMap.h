#pragma once

#include <winsock2.h>
#include <windows.h>
#include <map>
#include <vector>

#include "SR_GameServer/WorldLayerObjContainer.h"

class CMsg;

class CRegion;

struct RefRegionRow;

// WorldMap.cpp: CWorldMap, the regions of one game world (CMap keeps one per world). It creates
// the regions of the reference regions of this game server (CRgnTerrain for a field region,
// CRgnObject for a dungeon region), gives the dungeon regions their cell tables from the data
// 0xCD7DF0, groups the field regions by climate (the 0x3809 time messages of the shard manager
// go to the regions of a climate) and activates the regions.

// ---------------------------------------------------------------------------------------------
// CWorldMap (vftable 0xAF82E4, 1 slot, 0x2C bytes)

class CWorldMap
{
public:
    // sub_53B280 (__stdcall)
    CWorldMap();
    // sub_53B370 (deleting CWorldMap::vf00 0x53B300): Release, then the members.
    virtual ~CWorldMap();                                                       // 0

    // sub_53B4B0 (map in esi, world ID in ax, the world's max count in cx): the regions of the
    // server, their climates, then their activation; FALSE when a step fails.
    BOOL Create(WORD wWorldID, WORD wMaxCount);
    // sub_53B3E0 (map in ebx): a world that loaded its regions releases the enabled ones at the
    // navigation data; every region is deleted and the map emptied (in the binary both only for
    // world 1).
    void Release();
    // sub_53B670 (map in ebx): the enabled regions create their NPCs (with the world ID); TRUE.
    BOOL InitializeStructures();
    // sub_53BDB0 (__stdcall; 0x3809 of the shard manager): BYTE count, then per entry the
    // climate ID (DWORD) and the time (WORD) for the regions of the climate; the count.
    int OnShardMsg(CMsg* pMsg);

protected:
    // sub_53B6F0 (__stdcall): a region for each reference region of the server in this world
    // (with "load real region" progress logs), then the cell tables of the dungeon regions
    // (sub_556610 loads them); FALSE on a failure.
    BOOL LoadRegions();
    // sub_53BAC0 (type in ebx; __stdcall): the region of the reference region (0 CRgnTerrain,
    // 1 CRgnProxyTerrain, 2 CRgnObject; built with the server index) after the navigation data
    // loaded it, initialized and stored by its ID; NULL on a failure.
    CRegion* CreateRegion(const RefRegionRow* pRef, int nType);
    // sub_53B540 (__stdcall): every enabled terrain region joins the list of its climate; a
    // region without a climate fails.
    BOOL AssignClimates();
    // sub_53BC80 (map in eax): slot 4 of the terrain regions, then of the dungeon regions (world
    // / layer 1), then slot 17 of every region.
    void ActivateRegions();

public:
    WORD                m_wWorldID;     // +04
    WORD                m_wMaxCount;    // +06 the layer count of the regions
    WORD                m_wServerIndex; // +08 AssocServer of the last region loaded
    WORD                m_w0A;          // +0A
    RegionMap           m_mapRegion;    // +0C by region ID
    DWORD               m_dw18;         // +18
    DWORD               m_dw1C;         // +1C
    ClimateRegionMap    m_mapClimate;   // +20 the terrain regions by climate ID

public:
    // Former free functions (R4b, CWorldMap placeholders): the address of each body,
    // "rewrite helper" where the original has no function of its own.
    // +0xC
    RegionMap* GetRegions();                                // rewrite helper
    // sub_411660 (region in ax, map in ecx; Game.cpp): the region of the ID, NULL without one.
    CRegion* FindRegion(WORD wRegionID);                    // 0x411660
    // WORD +4
    WORD GetWorldID();                                      // rewrite helper
};

C_ASSERT(FIELD_OFFSET(CWorldMap, m_mapRegion) == 0x0C);

C_ASSERT(FIELD_OFFSET(CWorldMap, m_mapClimate) == 0x20);

C_ASSERT(sizeof(CWorldMap) == 0x2C);
