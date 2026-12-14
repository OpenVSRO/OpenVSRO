#pragma once

#include <windows.h>
#include <stddef.h>           // offsetof
#include <d3dx9math.h>        // D3DXVECTOR3
#include "BSLib/PoolStl.h"    // LMap, LString

// SSkillUsage (map value, 0x0C; no RTTI, name ours): how many of the local player's script-started
// effects of a counted skill run (the skill's 'lnks' parameter limits them). FindSkill hands it out;
// CIFSlotWithHelp shows nMaxCount - nCount.
struct SSkillUsage
{
    DWORD   dwSkillId;      // +0x00
    DWORD   nMaxCount;      // +0x04 the skill's lnks[2]
    DWORD   nCount;         // +0x08 the running effects of the skill
};
C_ASSERT(sizeof(SSkillUsage) == 0x0C);

// SSkillRunTimeEntry (map value, 0x38; constructor 0x9BE240, copy 0x9BE570; no RTTI, name ours): an
// object a skill placed in the world (a trap, a summoned spot), keyed by its GID, with its place -
// the world map draws it with the hunting point sign (CNIFWorldMap::DrawHuntingPointMarkers).
struct SSkillRunTimeEntry
{
    // 0x9BE240: everything zero, the name empty.
    SSkillRunTimeEntry() : dwGID(0), dwToken(0), vPos(0.0f, 0.0f, 0.0f), fAngle(0.0f), wRegionId(0) {}

    DWORD       dwGID;      // +0x00 the placed object
    DWORD       dwToken;    // +0x04 the skill's buff token (RemoveSkillById)
    LString     strName;    // +0x08
    D3DXVECTOR3 vPos;       // +0x24 its position in its region
    float       fAngle;     // +0x30 its yaw
    WORD        wRegionId;  // +0x34
    WORD        wPad36;
};
C_ASSERT(offsetof(SSkillRunTimeEntry, strName)   == 0x08);
C_ASSERT(offsetof(SSkillRunTimeEntry, vPos) == (sizeof(void*) == 8 ? 40 : 0x24));
C_ASSERT(offsetof(SSkillRunTimeEntry, fAngle) == (sizeof(void*) == 8 ? 52 : 0x30));
C_ASSERT(offsetof(SSkillRunTimeEntry, wRegionId) == (sizeof(void*) == 8 ? 56 : 0x34));
C_ASSERT(sizeof(SSkillRunTimeEntry) == (sizeof(void*) == 8 ? 64 : 0x38));

// CSkillRunTimeManager (RTTI .?AVCSkillRunTimeManager@@, SkillRunTimeManager.cpp): the interface's
// book of running skills (CGInterface +0x780, operator new(0x24) in CGInterface's constructor): the
// counted skills' running effect counts and the objects skills placed in the world. vftable: slot 0
// the scalar deleting destructor 0x9C03C0. sizeof 0x24.
class CSkillRunTimeManager
{
public:
    typedef LMap<DWORD, SSkillUsage>::Type          UsageMap;
    typedef LMap<DWORD, SSkillRunTimeEntry>::Type   EntryMap;

    // 0x9C0320
    CSkillRunTimeManager();
    // slot 0: real destructor 0x9C0270 (scalar deleting 0x9C03C0).
    virtual ~CSkillRunTimeManager();

    // 0x9BEFD0: every counted skill's running count back to 0.
    void ResetSkillCounts();
    // 0x9BF9E0: start counting the skill dwSkillId (a skill with a 'lnks' limit): its running
    // script effects on the local player.
    void RegisterSkillUsage(DWORD dwSkillId);
    // 0x9BFB00: stop counting the skill dwSkillId.
    void RemoveSkill(DWORD dwSkillId);
    // 0x9BFB50: the skill dwSkillId is counted.
    bool HasSkill(DWORD dwSkillId);
    // 0x9BFB90: recount the skill dwSkillId's running effects; none left: stop counting it.
    void RefreshSkillCount(DWORD dwSkillId);
    // 0x9BFCB0: the count of the skill dwSkillId; NULL when it is not counted.
    SSkillUsage* FindSkill(DWORD dwSkillId);
    // 0x9BFD10: remember the object dwGID a skill placed (its token and name), at the object's
    // current place when it exists; an object already known is left.
    void RegisterSkillEntry(DWORD dwGID, DWORD dwToken, const LString* pstrName);
    // 0x9BFED0: forget the first placed object of the buff token dwToken.
    void RemoveSkillById(DWORD dwToken);
    // 0x9BFF40: the place of the placed object dwGID (when known).
    void SetSkillPosition(DWORD dwGID, WORD wRegionId, D3DXVECTOR3 vPos, float fAngle);

    // 0x9BDF30 / 0x9BD900 (inline): any placed object / the placed objects.
    bool HasEntries() const { return !m_mapEntries.empty(); }
    EntryMap& GetEntries() { return m_mapEntries; }

public:
    DWORD       m_dw04;         // +0x04 (ctor 0)
    DWORD       m_dw08;         // +0x08 (ctor 0)
    UsageMap    m_mapUsage;     // +0x0C skill id -> its running count
    EntryMap    m_mapEntries;   // +0x18 object GID -> the placed object

private:
    CSkillRunTimeManager(const CSkillRunTimeManager&);              // not defined
    CSkillRunTimeManager& operator=(const CSkillRunTimeManager&);   // not defined
};

C_ASSERT(offsetof(CSkillRunTimeManager, m_mapUsage) == (sizeof(void*) == 8 ? 16 : 0x0C));
C_ASSERT(offsetof(CSkillRunTimeManager, m_mapEntries) == (sizeof(void*) == 8 ? 32 : 0x18));
C_ASSERT(sizeof(CSkillRunTimeManager) == (sizeof(void*) == 8 ? 48 : 0x24));
