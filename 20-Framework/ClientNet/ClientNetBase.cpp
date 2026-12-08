#include "ClientNetBase.h"

#include "BSNet/Session/Session.h"

// Launcher 0x4b8530 / 0x4b8534, sro_client 0xEE5D80 / 0xEE5D84.
DWORD g_dwNetIoTaskID = NETENGINE_TASK_IO;
DWORD g_dwClientTaskID = 0x01000000;
