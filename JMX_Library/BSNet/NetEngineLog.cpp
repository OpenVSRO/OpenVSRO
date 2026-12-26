#include "NetEngineLog.h"

#include "BSNet/NetEngine.h"

#include <stdarg.h>
#include <strsafe.h>

// AgentServer 0x46cff0, sro_client 0x4A17A0: nothing without an engine; formatting and the receiver run under a
// structured exception handler that ignores faults.
void NetEngineLog(DWORD dwFlags, const char* pszFormat, ...)
{
    if (!g_pNetEngine)
        return;
    PFN_NETENGINE_LOG pfnLog = NetEngine_Cast(g_pNetEngine)->m_Config.pfnLog;
    if (!pfnLog)
        return;

    __try
    {
        char szText[1024];
        va_list args;
        va_start(args, pszFormat);
        StringCchVPrintfA(szText, 0x400, pszFormat, args);
        va_end(args);
        pfnLog(dwFlags, "%s", szText);
    }
    __except (EXCEPTION_EXECUTE_HANDLER)
    {
    }
}
