#pragma once

#include <windows.h>
#include "BSLib/PoolStl.h"   // LMap

class CIDecoSkill;
class CICharactor;
class CMsgStreamBuffer;

// SkillManager.cpp (the original's client\Skill\SkillManager.cpp; free cdecl functions, names from the index): the
// running skill decorations by their server instance id, and the packet handlers that reach them.

// 0x0110A8C8: instance id -> the skill decoration (RegisterSkillInstance / UnregisterSkillInstance).
typedef LMap<DWORD, CIDecoSkill*>::Type SkillInstanceMap;
extern SkillInstanceMap g_mapSkillInstances;

// 0xA55D30 (index TriggerFatalError): write to address 0 - the deliberate crash of a broken invariant.
void TriggerFatalError();
// 0xA56230: the server changed pCharactor's health by nDelta to nHealth: the hit number of nDelta (when not
// 0) is shown, and a pending health update (nHealth) is handed to the character; every hit on it that the
// running skill decorations and projectiles still have to show takes a reference on the update, so the
// health only changes once they have played.
void AttachHandleToActorActions(CICharactor* pCharactor, int nHealth, int nDelta);
// 0xA56460: TRUE when dwInstanceId is registered already - which the caller asserts against; the names of
// both casters are formatted (for a debugger) and TriggerFatalError crashes the client first.
BOOL IsSkillInstance(DWORD dwInstanceId, CIDecoSkill* pDeco);
// 0xA565B0 (index FindSkillActionById): the skill decoration of dwInstanceId (NULL: none).
CIDecoSkill* FindSkillActionById(DWORD dwInstanceId);
// 0xA56600: the skill id of the decoration of dwInstanceId (0: none).
DWORD GetSkillActionSkillId(DWORD dwInstanceId);
// 0xA56620: end the skill action dwInstanceId (a cast still running is cancelled); *pdwSkillId gets its
// skill id. 0 when there is none, else 1, or 3 for an action of the local player.
DWORD FinishSkillActionById(DWORD dwInstanceId, DWORD* pdwSkillId);
// 0xA56680 [0xB071 body]: a skill action state change: the type byte (1: the action packet, 2: cancel; other
// types carry a word), the instance id. An unknown instance skips the rest of the message (returns 0).
int HandleSkillActionPacket(CMsgStreamBuffer* pMsg);
// 0xA56720 [0x30D1 body]: the hawk of the skill action (instance id) attacks the target GID with the hit word.
void HandleSkillActionPacket2(CMsgStreamBuffer* pMsg);
// 0xA569B0: file pDeco under dwInstanceId (asserting it is not registered yet).
void RegisterSkillInstance(DWORD dwInstanceId, CIDecoSkill* pDeco);
// 0xA56570 (index MapEraseByKey): forget dwInstanceId.
void UnregisterSkillInstance(DWORD dwInstanceId);
