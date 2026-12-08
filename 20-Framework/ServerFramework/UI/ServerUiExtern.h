#pragma once

#include <windows.h>

// Parts of the server application used by the server window classes.

namespace ServerFramework
{
class CServerFrameWindow;
}

// 0x4F9CA0: ServerFrameworkRes.dll (menu 0x65, architecture view icons 0x66..0x71).
extern HMODULE g_hServerFrameworkRes;

// LogLevel_ToString (0x443e20): name of the level in the high byte of the log flags.
const char* LogLevel_ToString(DWORD dwFlags);

// ReportLog_Save (0x45c8e0): writes the log list of the server window to
// "<module dir>\ReportLog_[<service>][<date time>].txt".
void ReportLog_Save(ServerFramework::CServerFrameWindow* pFrame);

// The server window calls the application object (0x4F9C9C) directly: CustomDump (virtual slot
// 15), OnControlMsg for message 0x9000 (slot 16), and in the 2011 framework (AgentServer)
// OnFrameCommand / OnSuspectedUserCommand (slots 16 and 17).
