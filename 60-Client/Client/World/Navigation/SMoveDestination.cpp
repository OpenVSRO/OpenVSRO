#include "Client/Object/Character/SICharInfo.h"

#include "Client/Net/MsgStreamBuffer.h"    // CMsgStreamBuffer::ReadBytes (0x4F7220)

// 0x8A5640
void SMoveDestination::Read(CMsgStreamBuffer* pMsg, BOOL bWithRunFlag)
{
    pMsg->ReadBytes(&moveDestMode, 1);
    if ( bWithRunFlag )
        pMsg->ReadBytes(&runFlag, 1);

    if ( moveDestMode )
    {
        pMsg->ReadBytes(&destRegion, 2);
        if ( (short)destRegion >= 0 )
        {
            destX = 0;
            destY = 0;
            destZ = 0;
            short nX, nY, nZ;
            pMsg->ReadBytes(&nX, 2);
            pMsg->ReadBytes(&nY, 2);
            pMsg->ReadBytes(&nZ, 2);
            destX = nX;
            destY = nY;
            destZ = nZ;
        }
        else
        {
            pMsg->ReadBytes(&destX, 4);
            pMsg->ReadBytes(&destY, 4);
            pMsg->ReadBytes(&destZ, 4);
        }
    }
    else
    {
        pMsg->ReadBytes(&angleFlag, 1);
        WORD wAngle;
        pMsg->ReadBytes(&wAngle, 2);
        destAngle = (float)((double)wAngle / 65535.0 * 360.0 * 0.01745329238474369);
    }
}
