#include "GObjMoverByDest.h"

#include <math.h>

#include "BSLib/BSDebug.h"
#include "GObjMoverByCmd.h"
#include "EngineCommon/EngineMath.h"
#include "SR_GameServer/GameWorld/GameWorldExtern.h"

#include "SR_GameServer/Skill/GSkillObject.h"
#include "ServerFramework/ServerDataExtern.h"
#include "SR_GameServer/GameServerExtern.h"
#include "GObjChar.h"
#include "GObjFactory.h"
#include "GObjPoolT.h"
#include "SR_GameServer/ZoeZoeRnd.h"
#include "SR_GameServer/Skill/SkillData.h"
#include "ServerCommon/ByteStream.h"
#include "ServerCommon/RefData/ReferenceData.h"

// g_SkillObjectPool (0xCCEE70) is defined in GSkillObject.cpp: its pool ctor 0x48DEB0 lies in
// that file's range (LINKGAP pass: the second definition here was removed).

// sub_48C950 (sub_489DE0, TypeID 5-2): a skill object from the pool, Reset (slot 0) and taken
// (+0x140).
CGObj* GObjPool_New5_2()
{
    return GObjPool_New(g_SkillObjectPool);
}
