#pragma once

#include <windows.h>
#include <stddef.h>          // offsetof
#include "BSLib/PoolStl.h"   // LWString / LHashMap
#include "SGuildRecord.h"

// CGuildManager (RTTI .?AVCGuildManager@@; original D:\vss-od\Silkroad\Client\client\GuildManager.cpp): the
// shared, reference counted guild records (SGuildRecord) of every guild the client knows by name: the label
// "[guild name]" drawn over its members, the emblem pictures of the guild and of its union, and the name of
// the guild the local player is joining. The one instance is g_guildManager (0x00EEEF70, constructed by the
// static initialiser 0xD75DE5, destroyed at exit by 0xD7CD50). sizeof 0x48; the vftable (0xDE171C) holds
// only the scalar deleting destructor (slot 0, 0x9A4430).
class CGuildManager
{
public:
    // 0x9A3E50 (the guild name freed, the hash map destroyed: bucket vector, node list and its head);
    // scalar deleting thunk 0x9A4430 (slot 0, frees via free). The records themselves are not freed here.
    virtual ~CGuildManager();

public:
    // 0x9A4F00: vptr, an empty hash map, an empty name.
    CGuildManager();

    // 0x9A2D70: a copy of the name of the guild the local player is joining.
    LWString GetGuildName() const;
    // 0x9A2E30 (index AssignWStringByValue): set the name of the guild the local player is joining.
    void SetGuildName(LWString strName);

    // 0x9A4F40 (`retn 8`): the shared record of the guild pName: one more reference when it exists, else a
    // new record (reference 1, no emblems, label "[name]" in the colour of the guild's relation to the local
    // player: allied, hostile or neutral) filed in the hash. dwGuildId is only stored for a new record.
    SGuildRecord* AcquireGuild(const LWString* pName, DWORD dwGuildId);
    // 0x9A4650 (`retn 4`): drop one reference of pGuild (it must be filed). With the last one the emblems are
    // released, the fortress of the guild is told (NotifyBoundControls with no emblems), the label and the
    // record are deleted and the hash entry erased. The references left (0 when the record is gone).
    int ReleaseGuild(SGuildRecord* pGuild);
    // 0x9A4780 (`retn 0x14`): update the filed record of the guild pName (0 when none): the guild id (when
    // the name and the id are set), the union id, and the emblem pictures: a revision of 0 clears the emblem,
    // -1 leaves it, another revision requests the .crb picture (the guild's by dwCrestRevision, the union's
    // by dwUnionCrestRevision). The fortress of the guild is told about the emblems. 1 when the guild is
    // known.
    int UpdateGuildEmblems(const LWString* pName, DWORD dwGuildId, DWORD dwCrestRevision, DWORD dwUnionId,
                           DWORD dwUnionCrestRevision);
    // 0x9A4450: recolour every label (allied 0xFFA0FE68, hostile 0xFFFF0000, else 0xFF66B9FF), then the
    // label of the local player's own guild (0xFFFEAD2E).
    void UpdateGuildNameColors();

public:
    LHashMap<LWString, SGuildRecord*>::Type m_hashGuild;      // +0x04 the records by guild name
    LWString                              m_strGuildName;   // +0x2C the guild the local player is joining

private:
    CGuildManager(const CGuildManager&);              // not defined
    CGuildManager& operator=(const CGuildManager&);   // not defined
};

C_ASSERT(sizeof(LHashMap<LWString, SGuildRecord*>::Type) == (sizeof(void*) == 8 ? 64 : 0x28));
C_ASSERT(sizeof(CGuildManager) == (sizeof(void*) == 8 ? 104 : 0x48));
C_ASSERT(offsetof(CGuildManager, m_hashGuild) == (sizeof(void*) == 8 ? 8 : 0x04));
C_ASSERT(offsetof(CGuildManager, m_strGuildName) == (sizeof(void*) == 8 ? 72 : 0x2C));

// 0x00EEEF70: the guild manager.
extern CGuildManager g_guildManager;
