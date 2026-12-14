#include "SEESourceRecord.h"

#include <cmath>
#include <limits.h>
#include <stdlib.h>

#include "CEEGlobalData.h"
#include "IEECommand.h"
#include "IEEParameter.h"
#include "IEESaveArchive.h"
#include "EESerialize.h"
#include "GFXFileManager/JArchiveFm.h"
#include "SEETypeRegistry.h"

// 0xCA0F20
SEESourceRecord::SEESourceRecord(CEEGlobalData* pGlobalData)
{
    m_pRegistry = pGlobalData->m_pRegistry;
    m_pGlobalData = pGlobalData;
    m_pParam = NULL;
    m_pType = NULL;
}

// 0xCA5320
void SEESourceRecord::BindName(const char* name)
{
    m_pType = NULL;
    m_byOption = 0;
    if (m_pParam)
    {
        free(m_pParam);     // parameters have no destructor; the original frees the block only
        m_pParam = NULL;
    }

    // An unknown name leaves the record unbound (m_pType NULL; the original dereferences it).
    m_pType = m_pRegistry->FindCommandType(LString(name));
    m_byOption = 0;
    if (!m_pType)
        return;
    LString parameterType(m_pType->m_parameterType);
    if (!parameterType.empty())
    {
        SEETypeRegistry::PFN_CreateParameter* pfnCreate = m_pRegistry->FindParameterType(parameterType);
        m_pParam = (*pfnCreate)(NULL);
    }
}

// 0xCA10C0
void SEESourceRecord::SetOption(BYTE byOption)
{
    if (m_pType)
        m_byOption = byOption;
}

// 0xCA0F40
int SEESourceRecord::GetFrameRange(int* pFirst, float* pStep, int* pLast)
{
    const int nFrameCount = m_pGlobalData->m_nFrameCount;
    if (!m_pType || nFrameCount <= 0 || !std::isfinite(m_fStart)
        || !std::isfinite(m_fStep) || !std::isfinite(m_fEnd))
        return 0;
    const BYTE byMode = m_byRangeMode;

    // The percent modes scale before they truncate (the original truncates the percentage first,
    // frameCount * (int)(p / 100), so any percentage below 100 gives frame 0).
    if (byMode & 1)
        *pFirst = (int)(nFrameCount * m_fStart / 100.0);
    else
        *pFirst = (int)m_fStart;

    if ((byMode >> 1) & 1)
        *pStep = (float)((double)nFrameCount * m_fStep / 100.0);
    else
        *pStep = m_fStep;

    switch ((byMode >> 2) % 5)
    {
    case 0:
        *pLast = (int)m_fEnd;
        break;
    case 1:
        *pLast = (int)(nFrameCount * m_fEnd / 100.0);
        break;
    case 2:
        *pLast = *pFirst + (int)m_fEnd;
        break;
    case 3:
        *pLast = *pFirst - (int)(nFrameCount * m_fEnd / -100.0);
        break;
    case 4:
        if (m_fEnd < 1.0)
            return 0;
        *pLast = *pFirst + (int)(m_fEnd * *pStep);
        break;
    }

    if (*pLast >= nFrameCount)
        *pLast = nFrameCount - 1;
    if (*pFirst < 0 || *pFirst > *pLast || !std::isfinite(*pStep) || *pStep < 0.000001)
        return 0;
    const double nCommands = ((double)*pLast - (double)*pFirst) / *pStep + 1;
    return nCommands <= INT_MAX ? static_cast<int>(nCommands) : 0;
}

// 0xCA4470
IEECommand* SEESourceRecord::CreateCommand()
{
    if (!m_pType)
        return NULL;

    IEECommand* pCommand = m_pType->m_pfnCreate(m_byOption);
    if (!m_pType->m_bindingName.empty())
    {
        // Commands with a global binding take it first and their own parameter second.
        pCommand->BindParameter0(m_pGlobalData->FindParameter(m_pType->m_bindingName));
        if (m_pParam)
            pCommand->BindParameter1(m_pParam);
    }
    else if (m_pParam)
    {
        pCommand->BindParameter0(m_pParam);
    }
    return pCommand;
}

// 0xCA29D0
void SEESourceRecord::Save(IEESaveArchive* pArchive)
{
    bool bBound = m_pType != NULL;
    pArchive->Write(&bBound, 1);
    if (!bBound)
        return;

    IEESaveArchive& archive = pArchive->WriteString(m_pType->m_name);
    archive.Write(&m_byOption, 1);
    archive.Write(&m_byRangeMode, 1);
    archive.Write(&m_fStart, 4);
    archive.Write(&m_fStep, 4);
    archive.Write(&m_fEnd, 4);
    if (m_pParam)
        m_pParam->Save(pArchive);
}

// 0xCA5460
void SEESourceRecord::Load(CJArchiveFm* pArchive)
{
    BYTE bBound;
    ReadEffectBytes(*pArchive, &bBound, sizeof(bBound));
    if (bBound > 1)
        throw std::invalid_argument("invalid effect command flag");
    if (!bBound)
        return;

    LString name;
    CJArchiveFm& archive = *pArchive;
    ReadEffectName(archive, name);
    archive >> m_byOption >> m_byRangeMode >> m_fStart >> m_fStep >> m_fEnd;

    // The previous parameter (if any) is not released here.
    m_pType = m_pRegistry->FindCommandType(name);
    if (!m_pType)
        throw std::invalid_argument(name.c_str());
    if (!m_pType->m_parameterType.empty())
    {
        SEETypeRegistry::PFN_CreateParameter* pfnCreate = m_pRegistry->FindParameterType(m_pType->m_parameterType);
        m_pParam = (*pfnCreate)(NULL);
        m_pParam->Load(pArchive);
    }
}
