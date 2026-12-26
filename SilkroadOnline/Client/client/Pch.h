#pragma once

// The precompiled header of the client (targets.py): BSLib\Pch.h and the headers that take most
// of the compile time of its sources (the window classes, the world and the game data). A source
// still includes what it uses (PCH=0 and CI check that).
#include "BSLib/Pch.h"

#include <dbghelp.h>    // before BSDebug.h, which then declares g_pfnMiniDumpWriteDump (client.cpp)

#include "EngineCommon/EngineMath.h"
#include "EngineCommon/MemPoolManager.h"
#include "client/CObjChild.h"
#include "client/CGWnd.h"
#include "client/CIFWnd.h"
#include "client/CTextBoard.h"
#include "client/CInterfaceResource.h"
#include "Landscape/MapEngine/SWorld.h"
#include "client/CICPlayer.h"
#include "client/CGlobalDataManager.h"
#include "client/CGInterface.h"
#include "client/ClientNet.h"
#include "client/CSOItem.h"
#include "client/CGame.h"
#include "client/CTextStringManager.h"
