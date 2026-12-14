#include "client/CRTSocket.h"
#include "client/CRTBranch.h"                // m_socketByName
#include "client/CPrimNode.h"                // the source primitive (parent, children, bone record)
#include "client/BoneData.h"                 // the parent bone name
#include "EngineCommon/AllocPoolAlign16.h"   // CAllocPoolAlign16 (pose / world matrix pools)
#include "EngineCommon/MemPool.h"            // CMemPool (AniState pool)
#include "CFrustum.h"                       // g_matrixPool64_1112F10 (the world matrix pool here)

#include <string.h>   // memset

// --- pools (named; defined by the engine's static pool initialisers) ------------------------------
// 0x11143C0: the 192-byte 16-aligned pose-matrix pool ("S00082"); one pose triple per socket.
CAllocPoolAlign16<0x5330303038320000ULL, 192, 1000, 1> g_matrixPool192_11143C0;   // static initialiser 0xD7A570
// 0x1114410: the AniState pool ("S00052").
CMemPool<0x5330303035320000ULL, AniState, 1000, 1> g_aniStatePool_1114410;   // static initialiser 0xD7A5B0

// ------------------------------------------------------------------------------------------------
// Lifecycle
// ------------------------------------------------------------------------------------------------

// 0xC50920
CRTSocket::CRTSocket()
{
    // The vftable, m_children (empty list) and m_aniStates (empty map) are compiler-constructed here.
    m_pPrimitive = NULL;
    m_pBranch = NULL;
    m_pParent = NULL;
    m_field28 = 0;

    // Three identity-quaternion transforms; the translations are left uninitialised (quirk).
    m_transformA.quat[0] = m_transformA.quat[1] = m_transformA.quat[2] = 0.0f;
    m_transformA.quat[3] = 1.0f;
    m_transformB.quat[0] = m_transformB.quat[1] = m_transformB.quat[2] = 0.0f;
    m_transformB.quat[3] = 1.0f;
    m_transformC.quat[0] = m_transformC.quat[1] = m_transformC.quat[2] = 0.0f;
    m_transformC.quat[3] = 1.0f;

    // quirk: the original does not null-check the pose allocation before writing the three matrices.
    m_pPose = static_cast<D3DXMATRIX*>(g_matrixPool192_11143C0.Alloc());
    for (int i = 0; i < 3; ++i)
    {
        D3DXMATRIX& matrix = m_pPose[i];
        memset(&matrix, 0, sizeof(D3DXMATRIX));
        matrix.m[0][0] = 1.0f;
        matrix.m[1][1] = 1.0f;
        matrix.m[2][2] = 1.0f;
        matrix.m[3][3] = 1.0f;
    }

    m_flags = 0;
    m_scale = 1.0f;
    m_pWorldMatrix = NULL;
    m_kind = 0;
    // m_bracketName is intentionally not cleared here (keeps the recycled pool byte until bound).
}

// 0xC518B0 (reached from the slot-0 deleting thunk 0xC51E40, which the compiler generates).
CRTSocket::~CRTSocket()
{
    m_pParent = NULL;
    m_pPrimitive = NULL;
    m_pBranch = NULL;
    m_children.clear();

    if (m_pPose)
    {
        g_matrixPool192_11143C0.Free(m_pPose);
        m_pPose = NULL;
    }
    if (m_pWorldMatrix)
    {
        g_matrixPool64_1112F10.Free(m_pWorldMatrix);
        m_pWorldMatrix = NULL;
    }

    // Each owned AniState value returns to its pool (its own map is torn down by ~AniState). The map
    // nodes and the list/map sentinels are then freed by the compiler-emitted member destruction.
    for (LMap<DWORD, AniState*>::Type::iterator it = m_aniStates.begin(); it != m_aniStates.end(); ++it)
        g_aniStatePool_1114410.Delete(it->second);
}

// ------------------------------------------------------------------------------------------------
// Binding / state
// ------------------------------------------------------------------------------------------------

// slot 1 (0xC50A40)
int CRTSocket::BindPrimitiveSocket(CRTBranch* pBranch, CPrimNode* pPrimitive)
{
    m_pBranch = pBranch;
    m_pPrimitive = pPrimitive;

    // The primitive's name (CSubPrim slot 2). The original selects the LString SSO buffer or heap pointer by
    // capacity; LString::c_str() reproduces that selection.
    const LString* pName = pPrimitive->GetName();

    if (pName->c_str()[0] == '[')
        m_bracketName = 1;
    return 1;
}

// 0xC479F0
void CRTSocket::SetDirty(char bDirty)
{
    if (bDirty)
        m_flags |= 1u;
    else
        m_flags &= ~1u;
}

// 0xC4FB00
void CRTSocket::ResolveSocketHierarchy()
{
    m_children.clear();
    // The parent: the branch socket of the primitive's parent bone name.
    m_pParent = m_pPrimitive->m_pParent ? m_pBranch->FindSocket(m_pPrimitive->m_pBoneData->name2) : NULL;

    for (LList<CPrimNode*>::Type::iterator it = m_pPrimitive->m_children.begin();
         it != m_pPrimitive->m_children.end(); ++it)
    {
        // A child primitive without a socket in the branch is left out (the original files the NULL
        // and recurses into it).
        CRTSocket* pChild = m_pBranch->FindSocket(*(*it)->GetName());
        if (!pChild)
            continue;
        m_children.push_back(pChild);
        pChild->ResolveSocketHierarchy();
    }
}

// 0xC47A40
void CRTSocket::MarkAncestorsDirty()
{
    SetDirty(1);
    CRTSocket* pSocket = this;
    for (CRTSocket* pParent = m_pParent; pParent; pParent = pSocket->m_pParent)
    {
        if (pSocket->m_pBranch != pParent->m_pBranch)
            break;
        pParent->SetDirty(1);
        pSocket = pParent;
    }
}

// 0xC4AAF0
void CRTSocket::SetScale(float fScale)
{
    m_scale = fScale;
    if (fScale == 1.0f)
    {
        m_flags &= ~2u;
        return;
    }
    m_flags |= 2u;
    if (!m_pWorldMatrix)
    {
        m_pWorldMatrix = static_cast<D3DXMATRIX*>(g_matrixPool64_1112F10.Alloc());   // 0x425400
        memset(m_pWorldMatrix, 0, sizeof(D3DXMATRIX));
    }
}

// 0xC4BFA0
void CRTSocket::ClearDirtyRecursive(CRTSocket* pSocket)
{
    if (!pSocket || !(pSocket->m_flags & 1))
        return;
    pSocket->SetDirty(0);
    for (LList<CRTSocket*>::Type::iterator it = pSocket->m_children.begin(); it != pSocket->m_children.end(); ++it)
        ClearDirtyRecursive(*it);
}
