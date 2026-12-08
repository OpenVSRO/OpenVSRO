#include "ShardManager.h"

// _WinMain@16 (0x40ba30)
int WINAPI WinMain(HINSTANCE hInstance, HINSTANCE, LPSTR lpCmdLine, int)
{
    g_pServerApp = &g_ShardManager;
    return ServerFramework::CServerApp::Startup(hInstance, lpCmdLine);
}
