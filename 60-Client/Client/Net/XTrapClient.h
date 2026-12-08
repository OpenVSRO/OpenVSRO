#pragma once

#include <windows.h>

// The X-TRAP anti-cheat client library (XTrap4Client, linked statically into the original exe at
// 0xB78EE0 .. 0xB8xxxx; its log lines read "[X-TRAP] %s %s"). The library is third-party code and is
// not part of this repository, so its two entry points the client calls are stand-ins: the client
// runs without the anti-cheat module (a server without X-TRAP never sends the 0x2113 challenge).

// 0xB78EE0 (InitInstance, right after the main window exists): install the module's alive callback
// and start its keep-alive check.
// TODO(port): 0xB78EE0 body not recovered (third-party X-TRAP library).
inline int XTrap_C_KeepAlive()
{
    return 0;
}

// 0xB78FD0 (CGame::PumpClientMessages, packet 0x2113): the module's answer to the server's 1024-byte
// challenge pChallenge, written to pResponse (128 bytes); uMethod is the protection mask (19).
// TODO(port): 0xB78FD0 body not recovered (third-party X-TRAP library); the response stays zeroed.
inline int XTrap_CS_Step2(const BYTE* /*pChallenge*/, BYTE* /*pResponse*/, unsigned int /*uMethod*/)
{
    return 0;
}
