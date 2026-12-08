#include "Landscape/MapEngine/SWorld.h"   // first: winsock2.h before windows.h (as NetProcessInObject.cpp)
#include "ConsoleLocalMessage.h"
#include "Client/Net/MsgStreamBuffer.h"
#include "Client/Net/CNetProcessIn.h"               // CNetProcessIn::SpawnObject (0x8A6BD0)
#include "Client/Object/CIGIDObject.h"
#include "Client/Object/Character/CICPlayer.h"                   // g_pLocalPlayer
#include "Client/CGFXMainFrame.h"               // g_pMainFrame (0x0110F7D0): the current process
#include "Client/CProcess.h"
#include "BSLib/BSDebug.h"               // BSDebugOutput / BSAssertDialog
#include <intrin.h>                      // __debugbreak

namespace
{
    const char kSourceFile[] = "D:\\vss-od\\Silkroad\\Client\\client\\IFConsole.cpp";

    const WORD MSG_OBJECT_LIST     = 0x3019;   // a group-spawn stream
    const BYTE OBJECT_LIST_SPAWN   = 1;
    const BYTE OBJECT_LIST_DESPAWN = 2;

    // 0xD879D0 (EUC-KR): "***** Big trouble. Told to destroy My Player."
    const char kDespawnOwnPlayer[] =
        "***** \xC5\xAB\xC0\xCF\xB3\xB5\xB4\xD9. My Player\xB8\xA6 \xBC\xD2\xB8\xEA\xC7\xCF\xB6\xF3\xB0\xED "
        "\xBF\xD4\xB4\xD9.";
}

// 0x53BAA0
void DespawnConsoleObject(CMsgStreamBuffer* pList)
{
    DWORD dwGID = 0;
    *pList >> dwGID;
    if ( g_pLocalPlayer && g_pLocalPlayer->m_dwGID == dwGID )
        BSDebugOutput(kDespawnOwnPlayer);
    CIGIDObject::GetGidObjectChecked(dwGID, kSourceFile, 1718)->Despawn(0);
}

// 0x53BB00
void ProcessConsoleObjectList(CMsgStreamBuffer* pList)
{
    BYTE byKind = 0;
    *pList >> byKind;
    switch ( byKind )
    {
    case OBJECT_LIST_SPAWN:
    {
        WORD wCount = 0;
        *pList >> wCount;
        for ( ; wCount; --wCount )
            CNetProcessIn::SpawnObject(pList, FALSE);
        break;
    }
    case OBJECT_LIST_DESPAWN:
    {
        WORD wCount = 0;
        *pList >> wCount;
        for ( ; wCount; --wCount )
            DespawnConsoleObject(pList);
        break;
    }
    case 0:
        if ( !BSAssertDialog(1745, kSourceFile, "byListSub") )
            __debugbreak();
        break;
    }
}

// 0x53BBA0
void DispatchConsoleMessage(CMsgStreamBuffer* pMsg)
{
    if ( pMsg->m_wMsgID == MSG_OBJECT_LIST )
        ProcessConsoleObjectList(pMsg);
    else
        g_pMainFrame->m_pProcess->ReturnZeroForArgument(pMsg);   // the process's message handler
}
