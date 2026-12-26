#pragma once

// The precompiled header of the framework and the common servers (targets.py): BSLib\Pch.h and
// the framework headers most of their sources include. A source still includes what it uses
// (PCH=0 and CI check that).
#include "BSLib/Pch.h"

#include "BSNet/NetEngine.h"
#include "Common/Framework/MassiveMsg.h"
#include "ServerFramework/CertArch.h"
#include "ServerFramework/ServerApp.h"
#include "ServerFramework/ServerBody.h"
#include "ServerFramework/ServerConfig.h"
#include "ServerFramework/ServerProcess.h"
