#include "CEESourceList.h"

#include <stdlib.h>

#include "IEEParameter.h"
#include "IEESaveArchive.h"
#include "GFXFileManager/JArchiveFm.h"
#include "SEECommandType.h"

// 0xCA4510
CEESourceList::CEESourceList(CEEGlobalData* pGlobalData)
    : CEEProgramBase(pGlobalData)
{
}

// 0xCA3A90
CEESourceList::~CEESourceList()
{
    for (LList<SEESourceRecord*>::Type::iterator it = m_sources.begin(); it != m_sources.end(); )
    {
        SEESourceRecord* pRecord = *it;
        if (pRecord)
        {
            // Records and their parameters are released as raw blocks (no destructor).
            if (pRecord->m_pParam)
                free(pRecord->m_pParam);
            free(pRecord);
        }
        it = m_sources.erase(it);
    }
}

// 0xCA2A90
void CEESourceList::EvaluateSources()
{
    for (LList<SEESourceRecord*>::Type::iterator it = m_sources.begin(); it != m_sources.end(); ++it)
    {
        SEESourceRecord* pRecord = *it;
        if (pRecord->m_pParam)
            pRecord->m_pParam->Evaluate(pRecord);
    }
}

// 0xCA1100
void CEESourceList::RebuildCommands()
{
}

// 0xCA67F0
SEESourceRecord* CEESourceList::AddSource(const char* name, BYTE byOption)
{
    SEESourceRecord* pRecord = new SEESourceRecord(m_pGlobalData);
    pRecord->BindName(name);
    if (!pRecord->m_pType)
    {
        delete pRecord;     // an unknown command name is not added
        return NULL;
    }
    pRecord->SetOption(byOption);

    if (pRecord->m_pType->m_bUnique)
    {
        for (LList<SEESourceRecord*>::Type::iterator it = m_sources.begin(); it != m_sources.end(); ++it)
        {
            // The unique type is there: the new record goes (released as the destructor releases them).
            if ((*it)->m_pType->m_name.compare(name) == 0)
            {
                if (pRecord->m_pParam)
                    free(pRecord->m_pParam);
                free(pRecord);
                return *it;
            }
        }
    }

    m_sources.push_back(pRecord);
    RebuildCommands();
    return pRecord;
}

// 0xCA6910
SEESourceRecord* CEESourceList::AddSourceWithRange(const char* name, BYTE byOption, BYTE byRangeMode,
                                                   float fStart, float fStep, float fEnd)
{
    SEESourceRecord* pRecord = new SEESourceRecord(m_pGlobalData);
    pRecord->BindName(name);
    if (!pRecord->m_pType)
    {
        delete pRecord;     // an unknown command name is not added
        return NULL;
    }
    pRecord->SetOption(byOption);
    pRecord->m_byRangeMode = byRangeMode;
    pRecord->m_fStart = fStart;
    pRecord->m_fStep = fStep;
    pRecord->m_fEnd = fEnd;

    if (pRecord->m_pType->m_bUnique)
    {
        for (LList<SEESourceRecord*>::Type::iterator it = m_sources.begin(); it != m_sources.end(); ++it)
        {
            // As in AddSource; the existing record keeps its old range.
            if ((*it)->m_pType->m_name.compare(name) == 0)
            {
                if (pRecord->m_pParam)
                    free(pRecord->m_pParam);
                free(pRecord);
                return *it;
            }
        }
    }

    m_sources.push_back(pRecord);
    RebuildCommands();
    return pRecord;
}

// 0xCA6B70
void CEESourceList::CopySourcesTo(CEESourceList* pDest)
{
    for (LList<SEESourceRecord*>::Type::iterator it = m_sources.begin(); it != m_sources.end(); ++it)
    {
        SEESourceRecord* pRecord = *it;
        SEESourceRecord* pCopy = pDest->AddSourceWithRange(pRecord->m_pType->m_name.c_str(),
            pRecord->m_byOption, pRecord->m_byRangeMode, pRecord->m_fStart, pRecord->m_fStep, pRecord->m_fEnd);
        if (pCopy && pRecord->m_pParam)
            pRecord->m_pParam->CopyTo(pCopy->m_pParam);
    }
    pDest->RebuildCommands();
}

// 0xCA6780
void CEESourceList::LoadSource(CJArchiveFm* pArchive)
{
    SEESourceRecord* pRecord = new SEESourceRecord(m_pGlobalData);
    m_sources.push_back(pRecord);
    pRecord->Load(pArchive);
}

// 0xCA3290
void CEESourceList::ClearSources()
{
    for (LList<SEESourceRecord*>::Type::iterator it = m_sources.begin(); it != m_sources.end(); )
    {
        SEESourceRecord* pRecord = *it;
        if (pRecord)
        {
            if (pRecord->m_pParam)
                free(pRecord->m_pParam);
            free(pRecord);
        }
        it = m_sources.erase(it);
    }
    m_sources.clear();
    RebuildCommands();
}

// 0xCA2B00
IEESaveArchive& operator<<(IEESaveArchive& archive, CEESourceList& program)
{
    DWORD dwCount = (DWORD)program.m_sources.size();
    archive.Write(&dwCount, sizeof(dwCount));
    for (LList<SEESourceRecord*>::Type::iterator it = program.m_sources.begin(); it != program.m_sources.end(); ++it)
        (*it)->Save(&archive);
    return archive;
}

// 0xCA7280
CJArchiveFm& operator>>(CJArchiveFm& archive, CEESourceList& program)
{
    program.ClearSources();
    DWORD dwCount;
    archive.ReadValue(dwCount);
    for (; dwCount; --dwCount)
        program.LoadSource(&archive);
    program.RebuildCommands();
    return archive;
}
