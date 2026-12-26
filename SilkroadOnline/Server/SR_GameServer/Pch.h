#pragma once

// The precompiled header of SR_GameServer (targets.py): BSLib\Pch.h and the few headers of the
// game that two thirds of its sources include and that take most of their compile time. A source
// still includes what it uses (PCH=0 and CI check that).
#include "BSLib/Pch.h"

#include "ServerCommon/ReferenceData.h"
#include "ServerCommon/InstanceRecords.h"
#include "ServerCommon/ShardDB.h"
#include "NavMesh_new/RegionManagerBody.h"
#include "SR_GameServer/Game.h"
#include "SR_GameServer/GameAI.h"
#include "SR_GameServer/GameWorld.h"
#include "SR_GameServer/GObjPC.h"
#include "SR_GameServer/MainProcess.h"
#include "SR_GameServer/Transaction.h"
#include "SR_GameServer/Quest/NormalEvent.h"
#include "SR_GameServer/Quest/QuestTemplates.h"
#include "SR_GameServer/Quest/QuestScriptUtil.h"
