#include "Messenger.h"

#include <string>

#include "BSLib/BSDebug.h"
#include "BSNet/IBSNet.h"
#include "BSNet/Msg/Msg.h"
#include "ClientNet/MassiveMsg.h"     // g_pBSNet
#include "ServerFramework/ServerDataExtern.h"   // LogPrintf
#include "ServerCommon/ShardDB.h"
#include "SR_GameServer/AsyncQuery/AsyncQuery_CharDataLoader.h"          // AQ_CharDataLoader
#include "SR_GameServer/GameServerExtern.h"    // CMainProcess::SendToShardManager
#include "SR_GameServer/Object/GObjPC.h"
#include "SR_GameServer/MainProcess.h"
#include "SR_GameServer/OverlappedJobMgr.h"
#include "SR_GameServer/Transaction.h"         // Transaction_NewMsg7C00
#include "MessengerMgr.h"

// ---------------------------------------------------------------------------------------------
// CMessenger

// 0x5D6230 / 0x5D6300: SR_ShardManager's code (CMessenger::ctor / dtor).
CMessenger::CMessenger()
{
    m_pPC = NULL;
}

CMessenger::~CMessenger()
{
}

// CMessenger::vf01 (0x5D6200): a taken messenger goes back to the pool (the Free is a tail
// jump; no reset); else "why do you about to delete already deleted !!! [CMessenger]" and an
// assert. eax is not read by the callers.
void CMessenger::Release()
{
    if (m_bInUse)
    {
        m_bInUse = 0;
        s_Pool.Free(this);
    }
    else
    {
        LogPrintf(0x2000000, "why do you about to delete already deleted !!! [%s]", "CMessenger");
        BSAssertFail();
    }
}

// sub_5D61E0
void CMessenger::FreePtr(CMessenger*& pMessenger)
{
    if (pMessenger)
    {
        if (pMessenger->m_bInUse)
        {
            pMessenger->m_bInUse = 0;
            s_Pool.Free(pMessenger);
        }
        pMessenger = NULL;
    }
}
