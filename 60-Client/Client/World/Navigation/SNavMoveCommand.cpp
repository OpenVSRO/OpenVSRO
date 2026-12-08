#include "SNavMoveCommand.h"
#include "Client/Net/MsgStreamBuffer.h"   // CMsgStreamBuffer

// 0x9EBBF0
void SNavMoveCommand::Serialize(CMsgStreamBuffer* pMsg, int bWriteFlag) const
{
    CMsgStreamBuffer& msg = *pMsg;
    msg << bToPosition;
    if ( bWriteFlag )
        msg << byFlag01;
    if ( !bToPosition )
    {
        const WORD wAngle = AngleToWord(fHeading);
        msg << byHeadingKind << wAngle;
        return;
    }
    msg << wRegion;
    if ( (short)wRegion >= 0 )
    {
        // A field region: the position fits in words.
        const WORD wX = (WORD)nX;
        const WORD wY = (WORD)nY;
        const WORD wZ = (WORD)nZ;
        msg << wX << wY << wZ;
    }
    else
    {
        msg << nX << nY << nZ;
    }
}
