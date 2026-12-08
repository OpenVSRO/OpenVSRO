#include "CDx3DSoundListener.h"
#include "CDxSound.h"   // owner: Get3DListenerInterface

// 0xC5AA10
CDx3DSoundListener::CDx3DSoundListener()
{
    m_p3DListener = NULL;   // m_params is left uninitialised, as in the original
}

// 0xC5ABE0 (+ 0xC5ACB0 scalar-deleting thunk).
CDx3DSoundListener::~CDx3DSoundListener()
{
    Release();
}

// 0xC5AA20
void CDx3DSoundListener::Release()
{
    if (m_p3DListener)
    {
        m_p3DListener->Release();
        m_p3DListener = NULL;
    }
}

// 0xC5AA40 (a chunk reached by the CDxSound adjustor thunk 0xBF7980)
BOOL CDx3DSoundListener::CommitDeferredSettings()
{
    return m_p3DListener && m_p3DListener->CommitDeferredSettings() == DS_OK;   // slot 17
}

// 0xC5AA60
void CDx3DSoundListener::SetPosition(const D3DXVECTOR3* pPos, DWORD dwApply)
{
    if (m_p3DListener)
    {
        m_params.vPosition.x = pPos->x;
        m_params.vPosition.y = pPos->y;
        m_params.vPosition.z = pPos->z;
        m_p3DListener->SetPosition(pPos->x, pPos->y, pPos->z, dwApply);   // slot 14
    }
}

// 0xC5AB40
void CDx3DSoundListener::SetOrientation(const D3DXVECTOR3* pFront, const D3DXVECTOR3* pTop, DWORD dwApply)
{
    if (m_p3DListener)
    {
        m_params.vOrientFront.x = pFront->x;
        m_params.vOrientFront.y = pFront->y;
        m_params.vOrientFront.z = pFront->z;
        m_params.vOrientTop.x = pTop->x;
        m_params.vOrientTop.y = pTop->y;
        m_params.vOrientTop.z = pTop->z;
        m_p3DListener->SetOrientation(pFront->x, pFront->y, pFront->z,
                                      pTop->x, pTop->y, pTop->z, dwApply);  // slot 13
    }
}

// 0xC5ABF0
BOOL CDx3DSoundListener::Create(CDxSound* pDxSound)
{
    BOOL bOk = pDxSound->Get3DListenerInterface(&m_p3DListener);
    if (m_p3DListener)
    {
        m_params.dwSize = sizeof(DS3DLISTENER);   // 0x40
        m_p3DListener->GetAllParameters(&m_params);
        m_params.vPosition.x = m_params.vPosition.y = m_params.vPosition.z = 0.0f;
        m_params.vVelocity.x = m_params.vVelocity.y = m_params.vVelocity.z = 0.0f;
        m_p3DListener->SetAllParameters(&m_params, DS3D_IMMEDIATE);
    }
    return bOk;
}
