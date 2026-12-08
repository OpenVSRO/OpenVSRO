#include "CEFCNormalTimeLoopLife.h"

// 0xE0F8BC
const SEERuntimeClass CEFCNormalTimeLoopLife::classCEFCNormalTimeLoopLife =
    { "CEFCNormalTimeLoopLife", sizeof(CEFCNormalTimeLoopLife), &CEFCNormalTimeLoopLife::CreateObject, &CEFController::classCEFController };

// 0xCBB030
CEEObject* CEFCNormalTimeLoopLife::CreateObject()
{
    return new CEFCNormalTimeLoopLife;
}

// 0xCB92A0
const SEERuntimeClass* CEFCNormalTimeLoopLife::GetRuntimeClass()
{
    return &classCEFCNormalTimeLoopLife;
}

// 0xCB92B0
void CEFCNormalTimeLoopLife::Apply()
{
    m_pOwner->m_extinctCommand.SetSource("NormalTimeLoop", 0);
}
