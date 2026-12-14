#include "CEEOneCommand.h"

#include <stdlib.h>

#include "CEEGlobalData.h"
#include "IEECommand.h"

// 0xCA3E20
CEEOneCommand::~CEEOneCommand()
{
    for (size_t i = 0; i < m_frameCommands.size(); ++i)
        free(m_frameCommands[i]);   // commands have no destructor; the blocks are freed only
    m_frameCommands.clear();
}

// 0xCA65E0
void CEEOneCommand::RebuildCommands()
{
    for (size_t i = 0; i < m_frameCommands.size(); ++i)
        free(m_frameCommands[i]);
    m_frameCommands.clear();
    m_frameCommands.resize(m_pGlobalData->m_nFrameCount, NULL);

    int nFirst;
    int nLast;
    float fStep;
    if (!m_record.GetFrameRange(&nFirst, &fStep, &nLast))
        return;

    int nIndex = 0;
    for (double fFrame = nFirst; fFrame <= nLast; fFrame += fStep)
    {
        IEECommand* pCommand = m_record.CreateCommand();
        if (!pCommand)
            continue;
        IEECommand*& pSlot = m_frameCommands[static_cast<size_t>(fFrame)];
        free(pSlot);
        pSlot = pCommand;
        pCommand->m_nIndex = nIndex++;
    }
}
