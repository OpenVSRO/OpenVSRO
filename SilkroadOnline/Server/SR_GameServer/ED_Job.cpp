#include "SR_GameServer/ED_Job.h"
#include "SR_GameServer/EDA_ShowMsg.h"
#include "SR_GameServer/Object/GObjPC_MsgHandler_SpecialCommand.h"

#include "BSLib/BSDebug.h"
#include "BSNet/Msg.h"
#include <new>

// ED_Job.cpp: the jobs of the event daemon and their actions (part 44).

// ---------------------------------------------------------------------------------------------
// ED_Job

void ED_Job::DeleteAction(ED_Action* pAction)
{
    if (!pAction)
        return;
    switch (pAction->m_nType)
    {
    case ED_ACTION_SPAWN_GOBJ:
        delete static_cast<EDA_SpawnGObj*>(pAction);
        break;
    case ED_ACTION_SHOW_MSG:
        delete static_cast<EDA_ShowMsg*>(pAction);
        break;
    default:
        BSAssertFail();
        ::operator delete(pAction);
        break;
    }
}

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
        DeleteAction(m_vecAction[i]);
    m_vecAction.clear();
}
