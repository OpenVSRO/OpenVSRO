#include "GEventDaemon.h"

#include "BSLib/BSDebug.h"
#include "SR_GameServer/Object/GObjMob.h"              // g_pEventDaemonMgr

// EventDaemonMgr.cpp (0x611530 .. 0x611850 of SR_GameServer): the construction and destruction
// of the event daemon manager. Its other members are in GEventDaemon.cpp by their addresses.

// 0xD6A9AC (set by the constructor sub_6116F0, cleared by the destructor sub_611770).

// 0xD15574: sub_6116F0 is its dynamic initializer.
CEventDaemonMgr g_EventDaemonMgr;

// sub_6116F0: the map is built after 0xD6A9AC is set; nothing reads it in between.
CEventDaemonMgr::CEventDaemonMgr()
{
}

// sub_611770 (the body of the scalar deleting destructor vf00 0x6117E0): the daemons leave the
// game, then the map (sub_611800); the global is cleared after the map in the binary, here
// before the member destructor (nothing runs in between).
CEventDaemonMgr::~CEventDaemonMgr()
{
    RemoveAllDaemons();
}
