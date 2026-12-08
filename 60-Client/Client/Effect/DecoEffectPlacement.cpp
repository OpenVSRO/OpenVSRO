#include "DecoEffectPlacement.h"
#include "Client/Object/ICompoundObj.h"
#include "Client/Object/CCObjAnimation.h"
#include "Client/Object/Character/CICharactor.h"
#include "Client/Object/Character/CICMonster.h"                         // g_CICMonsterRuntimeClass (0x00EF1A84)
#include "Client/Object/Character/CICPlayer.h"                          // g_CICPlayerRuntimeClass (0x00EF1B44)
#include "Client/Object/CEntityManager.h"                     // g_pEntityManager: FindEntity (0x517250)
#include "Client/CGame.h"                              // GetCurrentDisplayConfig (0x4F9CD0)
#include "Client/Option/SDisplayConfig.h"
#include "Client/Object/CGlobalObj.h"                         // g_GlobalObj: the effect manager (accessor 0xBBDBA0)
#include "Client/Effect/EasyFx/IEasyFxSystem.h"
#include "Client/Effect/EasyFx/IEasyFxEffect.h"
#include "Client/Skill/SSkillEffectTarget.h"
#include "Client/Interface/SGWndRuntimeClass.h"
#include "EngineCommon/EngineMath.h"            // Vector3::TransformCoord (0x410C30)

namespace
{
    // The effect detail options (SDisplayQuality::byEffectDetail).
    enum { EFFECTS_NONE = 0, EFFECTS_SOME = 1 };
    // The scale modes of CreateScaledEntityEffect.
    enum { SCALE_BY_HEIGHT = 1, SCALE_BY_MODEL = 2 };
    // The ride's node offset: doubled and taken at 70 %.
    const float kRideOffsetScale = 2.0f * 0.7f;
}

// 0xA50DC0
bool ShouldDisplayEntityEffect(BYTE byDisplay, DWORD dwEntityId)
{
    if (byDisplay == EFFECTS_NONE)
        return false;
    if (byDisplay != EFFECTS_SOME)
        return true;
    // BUG(CL-1968): an id the manager does not know is tested through a NULL entity.
    CIEntity* pEntity = g_pEntityManager->FindEntity(dwEntityId);
    return pEntity->IsExactKindOf(&g_CICMonsterRuntimeClass) || pEntity->IsExactKindOf(&g_CICPlayerRuntimeClass);
}

// 0xA51120
IEasyFxEffect* CreateScaledEntityEffect(const LString* pFile, BYTE byScaleMode, CICharactor* pOwner)
{
    const BYTE byDisplay = GetCurrentDisplayConfig()->current.byEffectDetail;
    if (pOwner && !ShouldDisplayEntityEffect(byDisplay, pOwner->m_dwEntityId))
        return NULL;

    IEasyFxEffect* pEffect = NULL;
    IEasyFxSystem* pEffects = g_GlobalObj.GetEffectManager();
    pEffects->CreateEffect(pFile, &pEffect);
    if (!pEffect || !pOwner)
        return pEffect;

    if (byScaleMode == SCALE_BY_HEIGHT)
    {
        pEffect->SetScale(pOwner->GetScaledHeight());
    }
    else if (byScaleMode == SCALE_BY_MODEL)
    {
        if (pOwner->m_fUnknown44C == 0.0f)
            pEffect->SetScale(pOwner->m_fScale);
        else
            pEffect->SetScale(pOwner->m_fScale * pOwner->m_fUnknown44C);
    }
    return pEffect;
}

// 0xA4A140
D3DXVECTOR3* ComputeAttachWorldPosition(CICharactor* pOwner, const SSkillEffectTarget* pTarget, WORD* pwRegion,
                                        D3DXVECTOR3* pvPosition, int bUseRide, float fScale)
{
    D3DXMATRIX  matNode;
    D3DXVECTOR3 vOffset(0.0f, 0.0f, 0.0f);
    float       fModelHeight;
    for (;;)
    {
        ICompoundObj* pModel = pOwner->m_pAnimation->m_pAnim;
        CICharactor*  pRide  = pOwner->GetRideObject();
        ICompoundObj* pPlacedModel = (pRide && bUseRide) ? pRide->m_pAnimation->m_pAnim : pModel;
        matNode = *static_cast<const D3DXMATRIX*>(pPlacedModel->GetTransform());
        fModelHeight = matNode._42;
        matNode._41 = matNode._42 = matNode._43 = 0.0f;

        if (pTarget->pOffset)
        {
            // Without a scale: the height on a ride, else the model scale (only for a character with a model
            // record).
            float fUsedScale = fScale;
            bool bPlain = !bUseRide;
            if (fScale <= 0.0f && pOwner->m_pLodData)
            {
                if (!bUseRide)
                    fScale = pOwner->m_fScale;
                else
                    fScale = pOwner->GetConfiguredHeight() + pOwner->GetScaledHeight();
                fUsedScale = fScale;
            }
            D3DXVECTOR3 vScaled = *pTarget->pOffset * fUsedScale;
            if (!bPlain)
                vScaled *= kRideOffsetScale;
            D3DXVec3TransformCoord(&vOffset, &vScaled, &matNode);   // 0x410C30
        }

        if (!pTarget->pName)
            break;
        const D3DXMATRIX* pNode = static_cast<const D3DXMATRIX*>(pModel->FindNodeTransform(*pTarget->pName));
        if (pNode)
        {
            matNode = *pNode * matNode;
            break;
        }
        // The node is not on this model: try the ride.
        pRide = pOwner->GetRideObject();
        if (!pRide)
            break;
        if (fScale <= 0.0f && pOwner->m_pLodData)
        {
            if (!bUseRide)
                fScale = pOwner->m_fScale;
            else
                fScale = pOwner->GetConfiguredHeight() + pOwner->GetScaledHeight();
        }
        pOwner = pRide;
    }

    if (pTarget->pOffset)
    {
        matNode._41 += vOffset.x;
        matNode._42 += vOffset.y;
        matNode._43 += vOffset.z;
    }
    *pwRegion = pOwner->m_wRegionId;
    pvPosition->x = pOwner->m_vLocalPos.x + matNode._41;
    pvPosition->y = pOwner->m_vLocalPos.y + matNode._42;
    pvPosition->z = pOwner->m_vLocalPos.z + matNode._43;
    // The height is taken relative to the placed model's own height.
    pvPosition->y = fModelHeight - pOwner->m_vLocalPos.y + pvPosition->y;
    return pvPosition;
}

namespace
{
    // SSkillEffectTarget::wKind bit 0: the target sits at the top of the model (m_fModelHeight added).
    const WORD kTargetAtModelTop = 0x01;

    // The model transform of pModel without its translation.
    void GetRotationTransform(ICompoundObj* pModel, D3DXMATRIX* pTransform)
    {
        *pTransform = *static_cast<const D3DXMATRIX*>(pModel->GetTransform());
        pTransform->_41 = 0.0f;
        pTransform->_42 = 0.0f;
        pTransform->_43 = 0.0f;
    }
}

// 0xA4A680
float ComputeSkillAttachmentTransform(CICharactor* pOwner, const SSkillEffectTarget* pTarget, D3DXMATRIX* pTransform)
{
    if (!pTarget->pName && !pTarget->pOffset)
    {
        // No node and no offset: the model's (the ride's model's) rotation, the identity without a model.
        ICompoundObj* pModel = NULL;
        if (CICharactor* pRide = pOwner->GetRideObject())
            pModel = pRide->m_pAnimation->m_pAnim;
        else if (pOwner->m_pAnimation)
            pModel = pOwner->m_pAnimation->m_pAnim;
        if (pModel)
            GetRotationTransform(pModel, pTransform);
        else
            D3DXMatrixIdentity(pTransform);
        if (pTarget->wKind & kTargetAtModelTop)
            pTransform->_42 += pOwner->m_fModelHeight;
        return 0.0f;
    }

    for (;;)
    {
        ICompoundObj* pModel = pOwner->m_pAnimation->m_pAnim;
        *pTransform = *static_cast<const D3DXMATRIX*>(pModel->GetTransform());
        const float fModelY = pTransform->_42;
        pTransform->_41 = 0.0f;
        pTransform->_42 = 0.0f;
        pTransform->_43 = 0.0f;

        // The offset, scaled by the owner and turned with the model.
        Vector3 vOffset;
        if (pTarget->pOffset)
        {
            Vector3 vScaled;
            vScaled.x = pTarget->pOffset->x * pOwner->m_fScale;
            vScaled.y = pTarget->pOffset->y * pOwner->m_fScale;
            vScaled.z = pTarget->pOffset->z * pOwner->m_fScale;
            Vector3::TransformCoord(&vOffset, &vScaled, reinterpret_cast<const Matrix44*>(pTransform));
        }

        if (pTarget->pName)
        {
            const D3DXMATRIX* pNode = static_cast<const D3DXMATRIX*>(pModel->FindNodeTransform(*pTarget->pName));
            if (!pNode)
            {
                // A node the model lacks is looked up on the ride.
                CICharactor* pRide = pOwner->GetRideObject();
                if (pRide)
                {
                    pOwner = pRide;
                    continue;
                }
            }
            else
            {
                // ICompoundObj slot 8 is the model's scale here: the node matrix is unscaled by it.
                const float fScale = pModel->GetAnimationSpeed();
                if (fScale <= 0.0f || fScale == 1.0f)
                {
                    *pTransform = *pNode * *pTransform;
                }
                else
                {
                    D3DXMATRIX matNode;
                    D3DXMatrixScaling(&matNode, 1.0f / fScale, 1.0f / fScale, 1.0f / fScale);   // 0xA49FA0
                    matNode *= *pNode;                                                        // 0x9EC9D0
                    matNode._41 = pNode->_41;
                    matNode._42 = pNode->_42;
                    matNode._43 = pNode->_43;
                    *pTransform = matNode * *pTransform;
                }
                if (!(pTarget->wKind & SSkillEffectTarget::KIND_KEEP_NODE_ROTATION))
                {
                    // Only the node's position: the rotation part becomes the identity.
                    const float fX = pTransform->_41, fY = pTransform->_42, fZ = pTransform->_43;
                    D3DXMatrixIdentity(pTransform);
                    pTransform->_41 = fX;
                    pTransform->_42 = fY;
                    pTransform->_43 = fZ;
                }
            }
        }

        if (pTarget->pOffset)
        {
            pTransform->_41 += vOffset.x;
            pTransform->_42 += vOffset.y;
            pTransform->_43 += vOffset.z;
        }
        if (pTarget->wKind & kTargetAtModelTop)
            pTransform->_42 += pOwner->m_fModelHeight;
        // Relative to the owner's world height.
        pTransform->_42 = fModelY - pOwner->m_vWorldPos.y + pTransform->_42;
        return fModelY;
    }
}
