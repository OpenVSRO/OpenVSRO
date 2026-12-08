#include "CEEProgramBase.h"

#include "CEEGlobalData.h"

// 0xCA19E0
CEEProgramBase::CEEProgramBase(CEEGlobalData* pGlobalData)
{
    m_pRegistry = pGlobalData->m_pRegistry;
    m_pGlobalData = pGlobalData;
}

// 0xCA1A00
CEEProgramBase::~CEEProgramBase()
{
}

// 0xCA1A10
void CEEProgramBase::EvaluateSources()
{
}
