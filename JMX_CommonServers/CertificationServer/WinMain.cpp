#include "CertificationServer.h"

#include <process.h>

#include "ServerFramework/ServerApp.h"

// _WinMain@16
int WINAPI WinMain(HINSTANCE hInstance, HINSTANCE, LPSTR lpCmdLine, int)
{
    g_pServerApp = &g_CertificationServer;
    return ServerFramework::CServerApp::Startup(hInstance, lpCmdLine);
}
