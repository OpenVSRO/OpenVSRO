#pragma once

// IMAP: the map engine interface (RTTI .?AVIMAP@@; Landscape\MapEngine). Its vftable is pure /
// empty stubs; the only implementation is SWorld (vftable 0xDE4FB4), which overrides all 47 slots.
// IMAP has no virtual destructor (SWorld is a static object, never deleted through IMAP).
//
// The slot names are ours: from the callers (CGame, CGWorld, CPSTitle, the entity layer) where they
// call the slot, else from the body. Argument lists of the slots not ported yet are the decompiler's
// (the stack size of each body's ret); they are refined when the slot is ported (F2..F7).

#include <windows.h>
#include <d3d9.h>
#include <d3dx9math.h>              // D3DXVECTOR3

#include "BSLib/PoolStl.h"          // LString
#include "EngineCommon/EngineMath.h" // Vector3

class IFileManager;
class CFrustum;
class CCompoundObj;
struct SGFXCamera;
struct SEnvironmentRecord;
struct SDecalObj2;
template <class K, class V> class fast_multi_map;
struct NavPlace;

class IMAP
{
public:
    // The texture cache entry points of the game (CTextureCache.h: AcquireCachedTextureByName 0x5008F0 /
    // ReleaseCachedTextureByName 0x500460), the control binder (BindControl 0x4FF8C0) and the render
    // phase hook (0x84C700).
    typedef IDirect3DTexture9* (__cdecl* PFN_ACQUIRE_TEXTURE)(const LString& strName);
    typedef int (__cdecl* PFN_RELEASE_TEXTURE)(const LString& strName);
    // The control binder: an object placed with a key (RegisterWorldObject) gets its model bound
    // (nMode 0, when the model is made) or unbound (1, when the object is released).
    typedef int (__cdecl* PFN_BIND_CONTROL)(int nMode, DWORD dwKey, CCompoundObj** ppModel);
    typedef int (__cdecl* PFN_RENDER_PHASE)(int nPhase);

    virtual bool  PrepareRegionArea(WORD wRegionId, const D3DXVECTOR3* pExtent) = 0;            // 0
    virtual bool  SetCurrentRegion(WORD wRegionId) = 0;                                         // 1
    virtual WORD* GetCurrentRegion(WORD* pwRegionOut) = 0;                                      // 2
    virtual bool  SetCurrentInterior(int nInteriorIndex) = 0;                                   // 3
    virtual int   UpdateWorld(SGFXCamera* pCamera) = 0;                                         // 4 (updates the camera's matrices)
    virtual int   Draw(BYTE byPass) = 0;                                                        // 5
    virtual bool  GetOffsetFromCurrentRegion(WORD wRegionId, D3DXVECTOR3* pOut) = 0;            // 6
    virtual bool  GetRegionOffset(WORD wRegionId, WORD wOriginRegionId, D3DXVECTOR3* pOut) = 0; // 7
    virtual CFrustum* FindRegion(const WORD* pwRegionId) = 0;                                   // 8
    virtual void  SetFileManagers(IFileManager* pMapFM, IFileManager* pDataFM) = 0;             // 9
    virtual void  SetTextureCacheCallbacks(PFN_ACQUIRE_TEXTURE pfnAcquire,
                                           PFN_RELEASE_TEXTURE pfnRelease) = 0;                 // 10
    virtual void  SetControlBinder(PFN_BIND_CONTROL pfnBind) = 0;                               // 11
    virtual void  SetCameraDistanceIndex(fast_multi_map<DWORD, DWORD>* pIndex) = 0;             // 12
    virtual int   LoadEnvironmentAndObjectInfo() = 0;                                           // 13
    virtual void  ResetWorldCaches() = 0;                                                       // 14
    virtual void  RebuildObjectCacheAssociations() = 0;                                         // 15
    virtual void  UnloadWorldCaches() = 0;                                                      // 16
    virtual void  SetObjectContext(DWORD dwContext) = 0;                                        // 17
    virtual DWORD GetObjectContext() = 0;                                                       // 18
    virtual float GetTimeOfDay() = 0;                                                           // 19
    virtual void  SetTimeOfDay(float fDayFraction, int nUnused) = 0;                            // 20
    virtual void  SetMoonPhase(short nPhase) = 0;                                               // 21
    virtual void  RenderProjectedShadow(IDirect3DTexture9* pTexture, const D3DXVECTOR3* pPosition,
                                        float fSize, float fAngle, D3DCOLOR dwColor, BOOL bOnWater,
                                        const SDecalObj2* pTransform) = 0;                      // 22
    virtual void  RenderProjectedShadowWithTexture(IDirect3DTexture9* pTexture,
                                                   IDirect3DTexture9* pTexture2,
                                                   const D3DXVECTOR3* pPosition, float fSize,
                                                   float fAngle, D3DCOLOR dwColor, DWORD dwUnused6,
                                                   DWORD dwUnused7, DWORD dwUnused8) = 0;       // 23
    virtual void  RenderObjectShadowDecals(const fast_multi_map<DWORD, DWORD>* pObjects) = 0;  // 24
    virtual void  RenderObjectShadowTargets(const fast_multi_map<DWORD, DWORD>* pObjects) = 0; // 25
    virtual SDecalObj2* CreateProjectedShadow(const LString* pstrTexture, int nLifeTime,
                                              const D3DXVECTOR3* pPosition, float fWidth,
                                              float fHeight, float fAngle, D3DCOLOR dwColor,
                                              DWORD dwParam) = 0;                               // 26
    virtual IDirect3DTexture9* GetWaterWaveTexture(int nIndex) = 0;                             // 27
    virtual IDirect3DTexture9* GetRainTexture(int nIndex) = 0;                                  // 28
    virtual IDirect3DTexture9* GetSnowTexture(int nIndex) = 0;                                  // 29
    virtual bool  IntersectVisibleWorld(const D3DXVECTOR3* pStart, const D3DXVECTOR3* pEnd,
                                        D3DXVECTOR3* pHit, int nUnused) = 0;                // 30
    virtual float GetCachedWaterHeightOrDefault(const D3DXVECTOR3* pPosition, float fDefault) = 0; // 31
    virtual float GetWaterHeight() = 0;                                                         // 32
    virtual void* GetEnvironmentColorData() = 0;                                                // 33
    virtual BOOL  IntersectWorldSegment(const NavPlace* pPlace, D3DXVECTOR3 vOrigin,
                                        D3DXVECTOR3 vDirection, WORD* pwRegionId,
                                        D3DXVECTOR3* pPosition) = 0;                        // 34
    virtual int   OnDeviceCreated() = 0;                                                        // 35
    virtual int   OnDeviceDeleted() = 0;                                                        // 36
    virtual int   OnDeviceRestored() = 0;                                                       // 37
    virtual int   OnDeviceInvalidated() = 0;                                                    // 38
    virtual BOOL  LoadMapInfo() = 0;                                                            // 39
    virtual void  SetRenderPhaseCallback(PFN_RENDER_PHASE pfnCallback) = 0;                     // 40
    virtual float GetRegionLightFactor(WORD wRegionId, const Vector3* pPos) = 0;                // 41
    virtual SEnvironmentRecord* GetCurrentEnvironment() = 0;                                    // 42 (the environment.ifo record of the frame)
    virtual int   SetOption(UINT nOption, int nValue) = 0;                                      // 43
    virtual int   IsOptionEnabled(int nOption) = 0;                                             // 44
    virtual void  RegisterWorldObject(const char* pszCodeName, WORD wRegionId, const Vector3* pPos,
                                      float fAngle, DWORD dwKey) = 0;                           // 45
    virtual void  SetEnvironmentGroupEnabled(BOOL bEnable, DWORD dwKey) = 0;                    // 46
};
