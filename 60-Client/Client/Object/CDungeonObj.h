#pragma once

#include <windows.h>
#include <d3d9.h>                        // D3DLIGHT9, D3DLIGHT_DIRECTIONAL
#include <stddef.h>

#include "BSLib/PoolStl.h"               // LVector<T>::Type, LString
#include "ObjGeneralInfo.h"              // embedded m_generalInfo (ported, sizeof 0x2C)
#include "EngineCommon/MemPool.h"        // CMemPool (the CRTDunBlock pool)
#include "NavMesh_New/RTNavMeshDungeon.h"// SNavDungeonGrid (the dungeon cell grid, shared type)
#include "Client/Graphics/FogParameter.h"                // CRTDunBlock slot 5
#include "Client/Graphics/SLight.h"                      // CRTDunBlock slot 9
#include "Client/Resource/Runtime/CRTDunBlock.h"                 // the blocks (pool g_dunBlockPool)

class CJArchiveFm;
class CFrustum;

// CDungeonObj (RTTI .?AVCDungeonObj@@, vftable 0xE0D228, 7 slots; sizeof 0x19C). The loaded dungeon
// object of the object engine: a set of render blocks (CRTDunBlock), a cell grid keyed by packed cell
// coordinate, a directional light and two string lists, deserialized from a ".dof" archive
// ("JMXVDOF 0101"). Source: objengine/DungeonObj.cpp. One class per file.

// -------------------------------------------------------------------------------------------------
// The ".dof" file header ("JMXVDOF 0101", 0x2C bytes), checked by ReadAndValidateDofHeader (0xC209A0). Only the
// section offsets CDungeonObj::LoadArchive seeks to are named.
// -------------------------------------------------------------------------------------------------
struct SDunFileHeader
{
    char  szSignature[12]; // +0x00  "JMXVDOF 0101"
    DWORD offBlocks;       // +0x0C  block section
    DWORD offLayerLists;   // +0x10  the third object layer of every block (SaveLayerLists)
    DWORD offGrid;         // +0x14  cell-grid section (0 => absent)
    DWORD reserved18;      // +0x18
    DWORD offStrings;      // +0x1C  string-list section (0 => absent)
    DWORD reserved20;      // +0x20
    DWORD reserved24;      // +0x24
    DWORD offBounds;       // +0x28  bounding box + word + field04
};
C_ASSERT(sizeof(SDunFileHeader) == 0x2C);

// 0xC209A0 (CDungeonObj.cpp): read the .dof header and check its size, tag "DOF " and version "0101"
// (asserting on each failure); FALSE when the file is not a dungeon object file. Callers: the
// resource manager's LoadDungeonFile (0xBEBEE0) and two dungeon loaders (0xC213B0, 0xC23C50).
BOOL ReadAndValidateDofHeader(CJArchiveFm& ar, SDunFileHeader& header);

// Axis-aligned bounding box (D3DXVECTOR3 pair in the original).
struct SDunAABB
{
    float vMin[3];
    float vMax[3];
};
C_ASSERT(sizeof(SDunAABB) == 0x18);

// -------------------------------------------------------------------------------------------------
// IDungeonObj (RTTI .?AVIDungeonObj@@, vftable 0xE0D128, 7 slots): the abstract base, vptr only
// (sizeof 4). All data lives in CDungeonObj; every slot is pure except the destructor.
// -------------------------------------------------------------------------------------------------
class IDungeonObj
{
public:
    virtual ~IDungeonObj();                                             // slot 0 (0xC20310 / 0xC20320)
    virtual CRTDunBlock* GetBlock(unsigned idx) = 0;                    // slot 1
    virtual CRTDunBlock* FindBlockByName(const LString& name) = 0;      // slot 2
    virtual LVector<LString>::Type* GetStringListA() = 0;              // slot 3
    virtual LVector<LString>::Type* GetStringListB() = 0;             // slot 4
    virtual D3DLIGHT9* GetLight() = 0;                                 // slot 5
    virtual void SetDirectionalLight(const D3DLIGHT9* pLight) = 0;     // slot 6
};
C_ASSERT(sizeof(IDungeonObj) == 4);

// -------------------------------------------------------------------------------------------------
class CDungeonObj : public IDungeonObj
{
public:
    // 0xC248D0: install the vftable, zero the containers, set the bbox sentinels, the default ambient
    // colour and the default directional light. (The "other" listed function; the real constructor.)
    CDungeonObj();

    // 0xC24730: destroy every block back to the pool, then the members tear down in reverse order.
    virtual ~CDungeonObj();

    // ---- IDungeonObj overrides ----
    virtual CRTDunBlock* GetBlock(unsigned idx);                       // slot 1 (0xC20390 / thunk 0xC203E0)
    virtual CRTDunBlock* FindBlockByName(const LString& name);         // slot 2 (0xC21260 / thunk 0xC21EC0)
    virtual LVector<LString>::Type* GetStringListA();                 // slot 3 (0xC1FCB0)
    virtual LVector<LString>::Type* GetStringListB();                 // slot 4 (0xC1FCC0)
    virtual D3DLIGHT9* GetLight();                                     // slot 5 (0xC1FCD0)
    virtual void SetDirectionalLight(const D3DLIGHT9* pLight);         // slot 6 (0xC1FCE0)

    // 0xC24B90: deserialize the object from an opened ".dof" archive (bounds, blocks, cell grid and
    // the two string lists). Always returns 1 (no error handling in the original).
    int LoadArchive(CJArchiveFm& ar, const SDunFileHeader* header);

    // 0xC21ED0: writes the block count and, per block, the third object layer (m_aLayers[2], which
    // LoadArchive does not read: count, then the object indices) to the archive; the archive position
    // before it goes to header->offLayerLists. Always returns 1.
    int SaveLayerLists(CJArchiveFm& ar, SDunFileHeader* header);

    // 0xC236A0: clear the blocks, then copy the packed type, name and two trailing dwords from src.
    int InitializeGeneralInfo(const ObjGeneralInfo* src);

    // 0xC22370: destroy every block back to the pool and empty the block / active-block lists.
    void ClearBlocks();

public:
    DWORD                           m_field04;             // +0x04  file-read value
    LVector<CRTDunBlock*>::Type     m_blocks;              // +0x08  all blocks
    LVector<DWORD>::Type            m_flaggedBlockIndices; // +0x18  indices of blocks with flags&1
    LVector<CRTDunBlock*>::Type     m_activeBlocks;        // +0x28  active-block slots (rebuilt at run time)
    DWORD                           m_activeCount;         // +0x38  write index into m_activeBlocks
    SDunAABB                        m_bounds;              // +0x3C  bounding box
    BYTE                            m_unk54[0x10];         // +0x54  untouched (uninitialised in original)
    float                           m_ambient[4];          // +0x64  ambient colour (ctor 0.6,0.6,0.6,1.0)
    BYTE                            m_unk74[0x10];         // +0x74  untouched
    float                           m_vec84[4];            // +0x84  ctor 0,0,0,0
    DWORD                           m_unk94;               // +0x94  untouched
    float                           m_vec98[3];            // +0x98  ctor 0,0,-1
    ObjGeneralInfo                  m_generalInfo;         // +0xA4  embedded general info (0x2C)
    int                             m_curBlockIndex;       // +0xD0  ctor -1
    CRTDunBlock*                    m_curBlock;            // +0xD4  ctor 0
    D3DLIGHT9                       m_light;               // +0xD8  directional light (0x68)
    SNavDungeonGrid                 m_cellGrid;            // +0x140 cell grid (shared navmesh type, 0x38)
    WORD                            m_word178;             // +0x178 file-read word
    WORD                            m_pad17A;              // +0x17A
    LVector<LString>::Type          m_stringListA;         // +0x17C string list A
    LVector<LString>::Type          m_stringListB;         // +0x18C string list B
};

C_ASSERT(sizeof(CDungeonObj)                              == 0x19C);
C_ASSERT(offsetof(CDungeonObj, m_field04)                == 0x04);
C_ASSERT(offsetof(CDungeonObj, m_blocks)                 == 0x08);
C_ASSERT(offsetof(CDungeonObj, m_flaggedBlockIndices)    == 0x18);
C_ASSERT(offsetof(CDungeonObj, m_activeBlocks)           == 0x28);
C_ASSERT(offsetof(CDungeonObj, m_activeCount)            == 0x38);
C_ASSERT(offsetof(CDungeonObj, m_bounds)                 == 0x3C);
C_ASSERT(offsetof(CDungeonObj, m_ambient)                == 0x64);
C_ASSERT(offsetof(CDungeonObj, m_vec84)                  == 0x84);
C_ASSERT(offsetof(CDungeonObj, m_vec98)                  == 0x98);
C_ASSERT(offsetof(CDungeonObj, m_generalInfo)            == 0xA4);
C_ASSERT(offsetof(CDungeonObj, m_curBlockIndex)          == 0xD0);
C_ASSERT(offsetof(CDungeonObj, m_curBlock)               == 0xD4);
C_ASSERT(offsetof(CDungeonObj, m_light)                  == 0xD8);
C_ASSERT(offsetof(CDungeonObj, m_cellGrid)               == 0x140);
C_ASSERT(offsetof(CDungeonObj, m_word178)                == 0x178);
C_ASSERT(offsetof(CDungeonObj, m_stringListA)            == 0x17C);
C_ASSERT(offsetof(CDungeonObj, m_stringListB)            == 0x18C);
C_ASSERT(sizeof(D3DLIGHT9)                               == 0x68);
