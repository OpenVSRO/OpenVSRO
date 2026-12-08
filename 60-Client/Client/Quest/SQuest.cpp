#include "SQuest.h"

#include "CQuestData.h"             // complete type of the cached record pointer
#include "Client/Data/RefShopLookups.h"    // g_GlobalDataManager + its quest-data finder (0x938140)

// AddQuest inlines construction and never writes +0x30; see the header note. Zeroing m_questData is a
// documented, behaviour-equivalent deviation.
SQuest::SQuest()
    : SQuestInfo(), m_questData(0)   // quirk: original leaves m_questData uninitialised
{
}

// Empty: SQuest adds no owned resources. The base ~SQuestInfo (0x008B9CC0) performs the teardown and the
// compiler generates the scalar deleting destructor (vtable slot 0, 0x008BA1B0).
SQuest::~SQuest()
{
}

// 0x008B5DB0: m_questData = g_GlobalDataManager quest-table find(m_questId). asm:
//   mov eax,[esi+4]; push eax; mov ecx, offset g_GlobalDataManager; call 0x938140; mov [esi+30h],eax
// On a lookup miss the finder returns NULL, which is stored as-is.
void SQuest::ResolveQuestData()
{
    m_questData = g_GlobalDataManager.FindQuest(m_questId);
}
