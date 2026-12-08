#include "SGInterfaceAutoMatchQueue.h"
#include "CInterfaceNetSender.h"   // g_InterfaceNetSender (0x00EECBF4)

// 0x7897B0
SGInterfaceAutoMatchQueue::SGInterfaceAutoMatchQueue()
{
    Reset();
}

// 0x786E20
void SGInterfaceAutoMatchQueue::Reset()
{
    bActive = 0;
    nNext = 0;
    vecIds.clear();
}

// 0x786E70
BOOL SGInterfaceAutoMatchQueue::ProcessNext()
{
    if ( bActive )
    {
        if ( nNext < (int)vecIds.size() )
            g_InterfaceNetSender.SendPartyMatchJoinRequest(vecIds[nNext]);
        else
            bActive = 0;
        ++nNext;
        if ( bActive )
            return TRUE;
    }
    Reset();
    return FALSE;
}
