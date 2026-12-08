#include "DownloadServer.h"

// _WinMain@16 (0x401330)
int WINAPI WinMain(HINSTANCE hInstance, HINSTANCE, LPSTR lpCmdLine, int)
{
    g_pServerApp = &g_DownloadServer;
    return ServerFramework::CServerApp::Startup(hInstance, lpCmdLine);
}
