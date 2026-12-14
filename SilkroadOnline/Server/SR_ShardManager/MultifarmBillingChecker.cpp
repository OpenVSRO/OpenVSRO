#include "SR_ShardManager/MultifarmBillingChecker.h"

#include "BSLib/BSDebug.h"
#include "ServerFramework/ServerDataExtern.h"
#include "SR_ShardManager/ShardExtern.h"
#include "SR_ShardManager/CgiCallForMuiltiFarmMgr.h"

BS_IMPLEMENT_DYNCREATE(CMultifarmBillingServerActivatedChecker,
                       &ServerFramework::CServerProcessBase::classCServerProcessBase)

CMultifarmBillingServerActivatedChecker::CMultifarmBillingServerActivatedChecker()
{
}

CMultifarmBillingServerActivatedChecker::~CMultifarmBillingServerActivatedChecker()
{
}

DWORD CMultifarmBillingServerActivatedChecker::Run(volatile LONG* pbStop, int)
{
    // Retained task type for compatibility; there is no external HTTP billing service.
    return 0;
}
