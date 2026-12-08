#pragma once

#include <windows.h>
#include <stddef.h>
#include <d3dx9math.h>       // D3DXMATRIX, D3DXVECTOR3

#include "BSLib/PoolStl.h"
// First: CEFGroup.h instantiates CEELinkedList<CEFElement> while CEFElement is still incomplete.
#include "CEFGroup.h"
#include "CEFChunkRefObj.h"
#include "CEFRenderSystem.h"   // SEFVertex
#include "Client/Graphics/PointTransform.h"    // TransformPoint3Affine
#include "SEFRenderData.h"

class CEFStoredEffect;
struct IEECommand;


// CEFElement (RTTI .?AVCEFElement@@, base CEFChunkRefObj<CEFElement,8192>; vftable 0xE0EBFC, 5 slots,
// chunk table 0xE0EBF4; sizeof 0x23C, pool 0x01114E80). One particle of a running effect: emitted by a
// group (m_pGroup) into the group's updater, it carries its own transform (position, displacement,
// the local / extra / shape matrices), the render settings its key commands set (scale, colour,
// texture rectangle) and the groups it emits itself (m_groups). It sits in five intrusive lists at
// once: its group's elements, its updater's elements / retire queue / transform list, and the
// elements of its effect (render order). CEFEffect derives from it (the root element of a tree).
//
// VTABLE (declaration order == slot order):
//   0 ~CEFElement (deleting 0xC86BA0)   1 RequestRetirement 0xC87A20   2 OnRetirementReady 0xC87AA0
//   3 QueueRetirement 0xC87AE0          4 Init 0xC88490
class CEFElement : public CEFChunkRefObj<CEFElement, 8192>
{
public:
    // The render kinds of a stored object's render command (its m_nCommandId; 0 = "RenderNone").
    enum
    {
        EF_RENDER_QUAD          = 1,
        EF_RENDER_MESH          = 2,
        EF_RENDER_RIBBON        = 3,
        EF_RENDER_SPLINE_RIBBON = 4,
        EF_RENDER_TRAIL         = 5
    };

    // 0xC86AA0 (inlined into the pool's Alloc 0xC86C30; the base of CEFEffect)
    CEFElement();

    // 0xC86B90 (the scalar deleting destructor 0xC86BA0 is compiler-generated)
    virtual ~CEFElement();

    // 0xC87A20 (vslot 1): give the emission slot back to the group, leave the effect / updater / group
    // lists, retire every group the element emits, then retire the element once no group holds it.
    virtual char RequestRetirement();

    // 0xC87AA0 (vslot 2): leave the transform list, release the group (retiring it when it was the
    // last holder), then back into the pool.
    virtual void OnRetirementReady();

    // 0xC87AE0 (vslot 3): queue the element for retirement at the next update of its updater.
    virtual void QueueRetirement();

    // 0xC88490 (vslot 4): a new element of the group: render resource, the transform taken over from
    // the source element (relative to the group's anchors), default render settings, then into the
    // lists of the updater, the group and the effect.
    virtual void Init();

    // The pool hook (no work for this class).
    void ResetForPool(int /*bHandOut*/)
    {
    }

    // 0xC883D0: the render resource (the first entry of the stored object's render data, NULL when
    // it does not render) and its first texture.
    void CacheRenderResource();

    // 0xC893F0: the key commands of one frame of the user program (CEFUpdater::RunUserProgram).
    void ApplyKeyCommands(LList<IEECommand*>::Type& commands);

    // The geometry of the element into the effect renderer (CEFEffect::Render by the render kind):
    void RenderQuad();          // 0xC8C210 a textured unit square
    void RenderMesh();          // 0xC8BF50 the shape of the render resource
    void RenderRibbon();        // 0xC8DE80
    void RenderSplineRibbon();  // 0xC8E020
    void RenderTrail();         // 0xC8C3A0

public:
    CEFStoredEffect*            m_pStoredEffect;        // +0x010 the effect file the element runs
    CEFGroup*                   m_pGroup;               // +0x014 the emitting group (NULL for an effect)
    CEELinkedList<CEFGroup>     m_groups;               // +0x018 the groups this element emits
    BYTE                        m_bRetireQueued;        // +0x030
    CEFElement*                 m_pPrevInGroup;         // +0x034 CEFGroup::m_elements links
    CEFElement*                 m_pNextInGroup;         // +0x038
    CEFElement*                 m_pPrevElement;         // +0x03C CEFUpdater::m_elements links
    CEFElement*                 m_pNextElement;         // +0x040
    CEFElement*                 m_pPrevRetired;         // +0x044 CEFUpdater::m_retiredElements links
    CEFElement*                 m_pNextRetired;         // +0x048
    CEFElement*                 m_pPrevEffectElement;   // +0x04C CEFEffect::m_elements links
    CEFElement*                 m_pNextEffectElement;   // +0x050
    int                         m_nFrame;               // +0x054 frames lived (the effect: -1 before the first)
    CEFElement*                 m_pPrevTransform;       // +0x058 CEFUpdater::m_transformElements links
    CEFElement*                 m_pNextTransform;       // +0x05C
    BYTE                        m_bMatrixChanged;       // +0x060 m_matLocal changed this frame
    BYTE                        m_bNoZWrite;            // +0x061 a mesh element that leaves the depth buffer alone
    D3DXMATRIX                  m_matResolved;          // +0x064 the change of m_matLocal over the frame
    D3DXVECTOR3                 m_vSavedPosition;       // +0x0A4 m_vPosition at the start of the frame
    D3DXMATRIX                  m_matLocal;             // +0x0B0 orientation
    D3DXMATRIX                  m_matRotationVelocity;  // +0x0F0 multiplied into m_matLocal every frame
    D3DXMATRIX                  m_matShapeRotation;     // +0x130 orientation of the drawn shape
    D3DXMATRIX                  m_matShapeRotVelocity;  // +0x170 multiplied into m_matShapeRotation
    D3DXVECTOR3                 m_vPosition;            // +0x1B0
    D3DXVECTOR3                 m_vDisplacement;        // +0x1BC added to m_vPosition every frame
    D3DXVECTOR3                 m_vScale;               // +0x1C8
    SEFRenderData::SResource*   m_pRenderResource;      // +0x1D4 shape / textures of the stored object
    IDirect3DTexture9*          m_pTexture;             // +0x1D8 the resource's first texture
    D3DXMATRIX                  m_matWorld;             // +0x1DC the drawing transform (CEFEffect::Render)
    DWORD                       m_adwUnused21C[3];      // +0x21C never accessed
    DWORD                       m_dwDiffuse;            // +0x228 vertex colour
    float                       m_fTexU;                // +0x22C texture rectangle: left
    float                       m_fTexV;                // +0x230                    top
    float                       m_fTexWidth;            // +0x234                    width
    float                       m_fTexHeight;           // +0x238                    height
};

C_ASSERT(sizeof(CEELinkedList<CEFGroup>) == 0x18);
C_ASSERT(offsetof(CEFElement, m_pStoredEffect)       == 0x010);
C_ASSERT(offsetof(CEFElement, m_groups)              == 0x018);
C_ASSERT(offsetof(CEFElement, m_bRetireQueued)       == 0x030);
C_ASSERT(offsetof(CEFElement, m_pPrevInGroup)        == 0x034);
C_ASSERT(offsetof(CEFElement, m_pPrevEffectElement)  == 0x04C);
C_ASSERT(offsetof(CEFElement, m_nFrame)              == 0x054);
C_ASSERT(offsetof(CEFElement, m_pPrevTransform)      == 0x058);
C_ASSERT(offsetof(CEFElement, m_bMatrixChanged)      == 0x060);
C_ASSERT(offsetof(CEFElement, m_matResolved)         == 0x064);
C_ASSERT(offsetof(CEFElement, m_vSavedPosition)      == 0x0A4);
C_ASSERT(offsetof(CEFElement, m_matLocal)            == 0x0B0);
C_ASSERT(offsetof(CEFElement, m_matRotationVelocity) == 0x0F0);
C_ASSERT(offsetof(CEFElement, m_matShapeRotation)    == 0x130);
C_ASSERT(offsetof(CEFElement, m_matShapeRotVelocity) == 0x170);
C_ASSERT(offsetof(CEFElement, m_vPosition)           == 0x1B0);
C_ASSERT(offsetof(CEFElement, m_vDisplacement)       == 0x1BC);
C_ASSERT(offsetof(CEFElement, m_vScale)              == 0x1C8);
C_ASSERT(offsetof(CEFElement, m_pRenderResource)     == 0x1D4);
C_ASSERT(offsetof(CEFElement, m_matWorld)            == 0x1DC);
C_ASSERT(offsetof(CEFElement, m_dwDiffuse)           == 0x228);
C_ASSERT(offsetof(CEFElement, m_fTexHeight)          == 0x238);
C_ASSERT(sizeof(CEFElement) == 0x23C);

// 0x01114F9C / 0x01114FAC: the scratch geometry the element renderers fill before handing it to the
// effect renderer (grown, never shrunk).
extern LVector<SEFVertex>::Type g_EFScratchVertices;
extern LVector<WORD>::Type      g_EFScratchIndices;
