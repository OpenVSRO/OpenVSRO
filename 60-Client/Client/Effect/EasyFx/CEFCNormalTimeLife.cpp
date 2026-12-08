#include "CEFCNormalTimeLife.h"

// 0xE0F8CC
const SEERuntimeClass CEFCNormalTimeLife::classCEFCNormalTimeLife =
    { "CEFCNormalTimeLife", sizeof(CEFCNormalTimeLife), &CEFCNormalTimeLife::CreateObject, &CEFController::classCEFController };

// 0xCBB060
CEEObject* CEFCNormalTimeLife::CreateObject()
{
    return new CEFCNormalTimeLife;
}

// 0xCB92D0
const SEERuntimeClass* CEFCNormalTimeLife::GetRuntimeClass()
{
    return &classCEFCNormalTimeLife;
}

// 0xCB92E0
void CEFCNormalTimeLife::Apply()
{
    m_pOwner->m_extinctCommand.SetSource("NormalTimeExtinct", 0);
}
