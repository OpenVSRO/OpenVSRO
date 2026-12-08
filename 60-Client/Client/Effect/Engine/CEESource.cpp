#include "CEESource.h"

#include <stdlib.h>

#include "IEEParameter.h"

// 0xCA1B50
CEESource::CEESource(CEEGlobalData* pGlobalData)
    : CEEProgramBase(pGlobalData), m_record(pGlobalData)
{
}

// 0xCA1B80
CEESource::~CEESource()
{
    m_record.m_pType = NULL;
    m_record.m_byOption = 0;
    if (m_record.m_pParam)
    {
        free(m_record.m_pParam);    // parameters have no destructor; the block is freed only
        m_record.m_pParam = NULL;
    }
}

// 0xCA10D0
void CEESource::EvaluateSources()
{
    if (m_record.m_pParam)
        m_record.m_pParam->Evaluate(&m_record);
}

// 0xCA5810
void CEESource::SetSource(const char* name, BYTE byOption)
{
    m_record.BindName(name);
    m_record.SetOption(byOption);
    RebuildCommands();
}

// 0xCA2A70
IEESaveArchive& operator<<(IEESaveArchive& archive, CEESource& program)
{
    program.m_record.Save(&archive);
    return archive;
}

// 0xCA57E0
CJArchiveFm& operator>>(CJArchiveFm& archive, CEESource& program)
{
    program.RebuildCommands();
    program.m_record.Load(&archive);
    program.RebuildCommands();
    return archive;
}
