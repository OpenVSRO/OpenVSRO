#include "CEEProgram.h"

#include <stdlib.h>

#include "CEEGlobalData.h"
#include "IEECommand.h"

// Free every command of a frame list and empty it (inline in the destructor and RebuildCommands).
static void FreeFrameCommands(LList<IEECommand*>::Type& commands)
{
    for (LList<IEECommand*>::Type::iterator it = commands.begin(); it != commands.end(); )
    {
        free(*it);  // commands have no destructor; the blocks are freed only
        it = commands.erase(it);
    }
}

// 0xCC3700
CEEProgram::CEEProgram(CEEGlobalData* pGlobalData)
    : CEESourceList(pGlobalData)
{
}

// 0xCA8960
CEEProgram::~CEEProgram()
{
    for (size_t i = 0; i < m_frameCommands.size(); ++i)
        FreeFrameCommands(m_frameCommands[i]);
    m_frameCommands.clear();
}

// 0xCA9070
void CEEProgram::RebuildCommands()
{
    EvaluateSources();

    for (size_t i = 0; i < m_frameCommands.size(); ++i)
        FreeFrameCommands(m_frameCommands[i]);
    m_frameCommands.clear();
    m_frameCommands.resize(m_pGlobalData->m_nFrameCount, LList<IEECommand*>::Type());

    for (LList<SEESourceRecord*>::Type::iterator it = m_sources.begin(); it != m_sources.end(); ++it)
    {
        SEESourceRecord* pRecord = *it;
        int nFirst;
        int nLast;
        float fStep;
        if (!pRecord->GetFrameRange(&nFirst, &fStep, &nLast))
            continue;

        int nIndex = 0;
        for (double fFrame = nFirst; fFrame <= nLast; fFrame += fStep)
        {
            IEECommand* pCommand = pRecord->CreateCommand();
            if (pCommand)
            {
                m_frameCommands[static_cast<size_t>(fFrame)].push_back(pCommand);
                pCommand->m_nIndex = nIndex++;
            }
        }
    }
}
