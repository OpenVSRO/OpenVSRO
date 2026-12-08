#include "AITactics.h"

#include "BSLib/BSDebug.h"
#include "SR_GameServer/RefClassFactory.h"

// AIMsg.cpp: AI::CFactoryObj and AI::CAIMsg, the reference counted messages the monsters send
// each other (CGameAI's factory +9C hands them out, AI::CTactics::SetMsg / ProcessMsg read them).

AI::CAIMsg::CAIMsg()
{
    m_wType = 0;
    m_dwCapacity = 0x100;
    m_nReadPos = 0;
    m_nSize = 0;
    m_bReading = 0;
}

AI::CAIMsg::~CAIMsg()
{
}

int AI::CAIMsg::Reset()
{
    m_nReadPos = 0;
    m_nSize = 0;
    m_bReading = 0;
    return 0;
}
