#pragma once

#include <windows.h>
#include <stddef.h>                     // offsetof
#include <d3d9.h>                       // D3DCOLOR, D3DLIGHT9
#include <d3dx9math.h>                  // D3DXVECTOR3, D3DXMATRIX
#include "BSLib/PoolStl.h"              // LString, LVector
#include "EngineCommon/MemPool.h"       // CMemPool (the block / fog / light pools)
#include "IRTDunBlock.h"
#include "Client/Graphics/FogParameter.h"
#include "Client/Graphics/SLight.h"
#include "Client/World/SDunBlockObject.h"

class CJArchiveFm;
class CCompoundObj;
class IDungeonObj;

// CRTDunBlock (RTTI .?AVCRTDunBlock@@, vftable 0xE0E424, 19 slots; sizeof 0x148): one render block of a
// dungeon (objengine\RTDunBlock.cpp of the SimpleViewer object engine). It owns the block's model
// (made from its resource on first use), its placed objects and lights, two fog-carrier models, the
// portal outline and an optional motion of its dynamic objects. CDungeonObj allocates the blocks from
// g_dunBlockPool, sets m_pOwner and loads them from the ".dof" archive (Load).
//
// The editor-side members (Save 0xC69160, the render helpers 0xC68900 / 0xC68A40, the environment
// refresh 0xC68B40 / 0xC66DF0, RemoveObjectFromLayers 0xC6AEC0, RebuildDynamicObjectList 0xC6DB00,
// MoveBlock, CopyFromTransformed, ...) are only reached from unreferenced code and are not ported.
class CRTDunBlock : public IRTDunBlock
{
public:
    enum
    {
        MOTION_NONE     = 0,
        MOTION_LOOP     = 1,
        MOTION_PINGPONG = 2,    // the direction flips at the end of every period
        LAYER_COUNT     = 3,
    };

    // 0xC6D410
    CRTDunBlock();
    // 0xC6DF30 (scalar deleting destructor 0xC6E7B0, slot 0)
    virtual ~CRTDunBlock();

    // ---- IRTDunBlock ----
    virtual int GetNameIndex();        // 1  0xC66A30
    virtual int GetFloorIndex();       // 2  0xC66A40
    virtual void SetPosition(const Vector3* pPosition);                         // 3  0xC677D0
    virtual int LoadRuntimeObjects();                                           // 4  0xC6DC00
    virtual FogParameter* GetFogParameters();              // 5  0xC66A50
    virtual D3DCOLOR GetAmbientColor();    // 6  0xC66A60
    virtual void QueueRenderObjects();                                          // 7  0xC66D70
    virtual void Update(DWORD dwElapsed, CFrustum* pFrustum);                   // 8  0xC687C0
    virtual SLight* FindNearestLight(const D3DXVECTOR3* pPosition, int* pnIndex); // 9  0xC6AC70
    virtual BOOL IntersectSegment(const D3DXVECTOR3* pStart, const D3DXVECTOR3* pEnd,
                                  SSegmentHit* pHit);                           // 10 0xC67ED0
    virtual const LString* GetName();          // 11 0xC66A70
    virtual const float* GetBounds();          // 12 0xC66A80
    virtual void SetRotation(float fRotationY, BOOL bRecomputeBounds);          // 13 0xC67720
    virtual LVector<D3DXVECTOR3>::Type* GetPortalVertices(); // 14 0xC66AB0
    virtual int GetPortalId();         // 15 0xC66AC0
    virtual D3DXMATRIX* GetTransform();           // 16 0xC6D710
    virtual D3DXVECTOR3* GetPosition(D3DXVECTOR3* pOut);                        // 17 0xC6D730
    virtual float GetRotation();        // 18 0xC6D720

    // ---- nonvirtual ----
    // 0xC6F1D0: read the block from the dungeon archive (always 1).
    int Load(CJArchiveFm* pArchive);
    // 0xC66AD0: the block's model loaded if needed, then the bounds recomputed from its geometry.
    void GetCollisionBounds();
    // 0xC66DB0: the motion restarts (the direction back to its start for the loop / ping-pong modes).
    void ResetMotion();
    // 0xC67870: the motion time advanced; at the end of a period it wraps (and a ping-pong motion
    // turns round).
    void UpdateMotion(DWORD dwElapsed);
    // 0xC67810: the runtime light of light nIndex, or the dungeon's own light for an invalid index.
    D3DLIGHT9* GetLight(int nIndex);
    // 0xC6D750: every object's model destroyed, the object lists emptied.
    void ClearObjects();
    // 0xC6D8B0: every light's runtime light returned to the pool, the light list emptied.
    void ClearLights();
    // 0xC6DA30: objects, lights and the block's model gone; the layer lists emptied.
    void Clear();
    // 0xC6C870: the outline of every portal object's quad (its two triangles) into m_PortalVertices.
    int BuildPortalVertices();

public:
    IDungeonObj*                        m_pOwner;           // +0x004 the dungeon (set by CDungeonObj, not by the constructor)
    CCompoundObj*                       m_pRuntimeObject;   // +0x008 the block's model (LoadRuntimeObjects)
    D3DXMATRIX*                         m_pMatrix;          // +0x00C the block's world matrix (64-byte matrix pool)
    float                               m_fRotationY;       // +0x010
    DWORD                               m_dwFlags;          // +0x014 bit 0: listed in CDungeonObj::m_flaggedBlockIndices
    LString                             m_strName;          // +0x018
    LString                             m_strFile;          // +0x034 the block's resource
    float                               m_afBounds[6];      // +0x050 min.xyz, max.xyz
    DWORD                               m_dwField68;        // +0x068 the first value of the archive record
    D3DCOLOR                            m_dwAmbientColor;   // +0x06C
    FogParameter*                       m_pFog;             // +0x070 from g_fogParameterPool
    LVector<SDunBlockObject>::Type      m_Objects;          // +0x074
    LVector<SDunBlockObject*>::Type     m_DynamicObjects;   // +0x084 the FLAG_DYNAMIC objects
    int                                 m_nDynamicObjects;  // +0x094
    LVector<SLight>::Type               m_Lights;           // +0x098
    LVector<DWORD>::Type                m_aLayers[LAYER_COUNT]; // +0x0A8 object indices (the first two are loaded)
    LString                             m_strRegionName;    // +0x0D8
    CCompoundObj*                       m_pFogModel;        // +0x0F4 an empty model carrying the block's fog, queued with the block
    CCompoundObj*                       m_pObjectFogModel;  // +0x0F8 the same for the objects, queued by Update
    D3DXVECTOR3                         m_vMotionDirection; // +0x0FC handed to the objects' models (CCompoundObj +0x190)
    DWORD                               m_dwMotionTime;     // +0x108 ms
    BYTE                                m_byMotionMode;     // +0x10C MOTION_*
    BYTE                                m_abPad10D[3];      // +0x10D
    D3DXVECTOR3                         m_vMotionStart;     // +0x110
    DWORD                               m_dwMotionPeriod;   // +0x11C ms
    D3DXVECTOR3                         m_vMotionOrientation; // +0x120
    int                                 m_nNameIndex;       // +0x12C
    int                                 m_nFloorIndex;      // +0x130
    int                                 m_nPortalId;        // +0x134
    LVector<D3DXVECTOR3>::Type          m_PortalVertices;   // +0x138

private:
    CRTDunBlock(const CRTDunBlock&);
    CRTDunBlock& operator=(const CRTDunBlock&);
};
C_ASSERT(offsetof(CRTDunBlock, m_pOwner)           == 0x004);
C_ASSERT(offsetof(CRTDunBlock, m_dwFlags)          == 0x014);
C_ASSERT(offsetof(CRTDunBlock, m_strFile)          == 0x034);
C_ASSERT(offsetof(CRTDunBlock, m_afBounds)         == 0x050);
C_ASSERT(offsetof(CRTDunBlock, m_pFog)             == 0x070);
C_ASSERT(offsetof(CRTDunBlock, m_Objects)          == 0x074);
C_ASSERT(offsetof(CRTDunBlock, m_DynamicObjects)   == 0x084);
C_ASSERT(offsetof(CRTDunBlock, m_nDynamicObjects)  == 0x094);
C_ASSERT(offsetof(CRTDunBlock, m_Lights)           == 0x098);
C_ASSERT(offsetof(CRTDunBlock, m_aLayers)          == 0x0A8);
C_ASSERT(offsetof(CRTDunBlock, m_strRegionName)    == 0x0D8);
C_ASSERT(offsetof(CRTDunBlock, m_pFogModel)        == 0x0F4);
C_ASSERT(offsetof(CRTDunBlock, m_vMotionDirection) == 0x0FC);
C_ASSERT(offsetof(CRTDunBlock, m_byMotionMode)     == 0x10C);
C_ASSERT(offsetof(CRTDunBlock, m_vMotionStart)     == 0x110);
C_ASSERT(offsetof(CRTDunBlock, m_dwMotionPeriod)   == 0x11C);
C_ASSERT(offsetof(CRTDunBlock, m_nNameIndex)       == 0x12C);
C_ASSERT(offsetof(CRTDunBlock, m_nPortalId)        == 0x134);
C_ASSERT(offsetof(CRTDunBlock, m_PortalVertices)   == 0x138);
C_ASSERT(sizeof(CRTDunBlock) == 0x148);

// 0x11140A0 ("S00007"): the pool CDungeonObj draws its blocks from (New = the factory 0xC20BF0).
extern CMemPool<0x5330303030370000ui64, CRTDunBlock, 100, 1> g_dunBlockPool;
// 0x1114728 ("S00044"): the blocks' fog parameters (New 0xC67FE0 / Delete 0xC68D00).
extern CMemPool<0x5330303034340000ui64, FogParameter, 100, 1> g_fogParameterPool;
// 0x1114780 ("S00045"): the runtime point lights of the blocks' lights.
extern CMemPool<0x5330303034350000ui64, D3DLIGHT9, 100, 1> g_dunLightPool;

// 0xC67500 (thiscall on the matrix): the rotation matrix of Euler angles (x, y, z); no translation.
void BuildEulerRotationMatrix(D3DXMATRIX* pOut, const D3DXVECTOR3* pAngles);
