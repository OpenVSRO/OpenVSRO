// SInstanceEnterRequest.cpp: the quest instance question body of packet 0x3080 (see SInstanceEnterRequest.h).
#include "SInstanceEnterRequest.h"
#include "Client/Net/MsgStreamBuffer.h"

// 0x889CC0
void SInstanceEnterRequest::Read(CMsgStreamBuffer* pMsg)
{
    *pMsg >> dw00 >> by04 >> dw08 >> by0C >> by0D >> dw10 >> dw14;
    WORD wCount = 0;
    *pMsg >> wCount;
    if ( !wCount )
        return;
    vecIds.resize(wCount, 0);
    for ( WORD i = 0; i < wCount; ++i )
        *pMsg >> vecIds[i];
}
