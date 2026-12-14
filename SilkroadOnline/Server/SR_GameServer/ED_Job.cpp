#include "SR_GameServer/ED_Job.h"
#include "SR_GameServer/EDA_ShowMsg.h"
#include "SR_GameServer/Object/GObjPC_MsgHandler_SpecialCommand.h"

#include "BSLib/BSDebug.h"
#include "BSNet/Msg.h"

// ED_Job.cpp: the jobs of the event daemon and their actions (part 44).

// ---------------------------------------------------------------------------------------------
// ED_Job

ED_Job::ED_Job()
    : m_dw24(0)
    , m_dw2C(0)
{
    Clear();
}

void ED_Job::Clear()
{
    m_strName.clear();
    for (unsigned int i = 0; i < m_vecAction.size(); ++i)
        EDA_Delete(m_vecAction[i]);
    m_vecAction.clear();
}
