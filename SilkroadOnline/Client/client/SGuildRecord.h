#pragma once

#include <windows.h>
#include <stddef.h>          // offsetof
#include "BSLib/PoolStl.h"   // LWString
#include "CFTPRuntimeTexture.h"   // the emblems
#include "CGFontTexture.h"    // the guild label

// SGuildRecord: the guild record the guild manager shares between its users (CICUser::m_pGuild +0x7C4, inlined
// getter 0x9DB0F0; acquired by CGuildManager::AcquireGuild 0x9A4F40, released by ReleaseGuild 0x9A4650).
// Reference counted; created with operator new (0x3C bytes), name ours (no RTTI). The emblems are the
// downloaded .crb pictures of the guild ("G<shard>_<guild id>_<revision>.crb") and of its union
// ("A<shard>_<union id>_<revision>.crb"), requested by CGuildManager::UpdateGuildEmblems.
struct SGuildRecord
{
    DWORD             dwRefCount;                // +0x00 users of the record (1 after AcquireGuild created it)
    LWString          strName;                   // +0x04 the guild name (the key in the manager's hash)
    CGFontTexture*    pNameLabel;                // +0x20 the "[guild name]" label (CICUser::OnTransformChanged)
    DWORD             dwGuildCrestRevision;      // +0x24 revision of pGuildEmblem's picture (-1 at first, 0 none)
    DWORD             dwUnionCrestRevision;      // +0x28 revision of pUnionEmblem's picture (-1 at first, 0 none)
    DWORD             dwUnionId;                 // +0x2C the union (alliance) id of the last UpdateGuildEmblems
    DWORD             dwGuildId;                 // +0x30
    // The two emblems (NULL: none); CICUser draws them 20 / 36 px left of the label.
    CFTPRuntimeTexture* pGuildEmblem;              // +0x34
    CFTPRuntimeTexture* pUnionEmblem;              // +0x38
};
C_ASSERT(sizeof(SGuildRecord) == (sizeof(void*) == 8 ? 80 : 0x3C));
C_ASSERT(offsetof(SGuildRecord, dwRefCount)           == 0x00);
C_ASSERT(offsetof(SGuildRecord, strName) == (sizeof(void*) == 8 ? 8 : 0x04));
C_ASSERT(offsetof(SGuildRecord, pNameLabel) == (sizeof(void*) == 8 ? 40 : 0x20));
C_ASSERT(offsetof(SGuildRecord, dwGuildCrestRevision) == (sizeof(void*) == 8 ? 48 : 0x24));
C_ASSERT(offsetof(SGuildRecord, dwUnionCrestRevision) == (sizeof(void*) == 8 ? 52 : 0x28));
C_ASSERT(offsetof(SGuildRecord, dwUnionId) == (sizeof(void*) == 8 ? 56 : 0x2C));
C_ASSERT(offsetof(SGuildRecord, dwGuildId) == (sizeof(void*) == 8 ? 60 : 0x30));
C_ASSERT(offsetof(SGuildRecord, pGuildEmblem) == (sizeof(void*) == 8 ? 64 : 0x34));
C_ASSERT(offsetof(SGuildRecord, pUnionEmblem) == (sizeof(void*) == 8 ? 72 : 0x38));
