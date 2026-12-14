#pragma once

#include <stddef.h>           // offsetof
#include "BSLib/PoolStl.h"    // LString

struct IDirect3DTexture9;

// SCustomMapTile (0x2C; constructor 0x612210): one recoloured map tile of a monster area of the
// world map guide (CNIFWorldMap +0x229BC, built by AddMonsterAreaOverlay 0x624F40): a copy of the
// tile picture "interface\worldmap\monster\<area>_<x>x<z>.ddj" with the area's cells tinted, drawn
// over map tile (nColumn, nRow) of the map dwMapId. Freed by ClearCustomMapOverlays (the texture
// released, then the name and the block). No RTTI; name ours.
struct SCustomMapTile
{
    // 0x612210: the empty name.
    SCustomMapTile() : pTexture(NULL), nColumn(0), nRow(0), dwMapId(0) {}

    IDirect3DTexture9*  pTexture;   // +0x00 the tinted copy (its own reference)
    int                 nColumn;    // +0x04 the map tile it covers
    int                 nRow;       // +0x08
    LString             strName;    // +0x0C the tile picture
    DWORD               dwMapId;    // +0x28 the map of the tile (world overview tiles or dungeon tiles)
};

C_ASSERT(offsetof(SCustomMapTile, strName) == (sizeof(void*) == 8 ? 16 : 0x0C));
C_ASSERT(offsetof(SCustomMapTile, dwMapId) == (sizeof(void*) == 8 ? 48 : 0x28));
C_ASSERT(sizeof(SCustomMapTile) == (sizeof(void*) == 8 ? 56 : 0x2C));
