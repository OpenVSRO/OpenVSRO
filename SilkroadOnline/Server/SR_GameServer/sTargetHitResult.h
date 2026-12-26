#pragma once
#include <winsock2.h>
#include <windows.h>
#include <list>
#include <map>
#include <set>
#include <string>
#include <vector>

class CGObjRelation;

namespace Skill
{

// Skill::sDamageReturnData (slot 0 0x5A9C90, chunk 45; 0x30 bytes): damage a hit passes on
// (the blocks +0x70 / +0x74 / +0x78 of a target hit result; CGCharSkillBlock::
// ApplyDefenderBuffs fills them).
struct sDamageReturnData
{
    // sub_5A96A0: the two lists and the in-use byte.
    sDamageReturnData() : byInUse(0) {}
    virtual void Release();                     // 0 (sTargetHitResult.cpp)
    // sub_5A9C40 / sub_5A9C70 (pointer in esi): the pool getter (+08 / +20 and the lists
    // cleared, in-use byte set) and release (back while in use, the pointer NULL).
    static sDamageReturnData* New();
    static void Delete(sDamageReturnData** ppData);
    // sub_587430 (source in eax, this in ecx; sub_593800): the compiler-generated copy
    // assignment; the in-use byte stays (it belongs to the pool block). eax is the result of the
    // second list's insert; the only caller ignores it.
    sDamageReturnData& operator=(const sDamageReturnData& other)
    {
        dwTargetID = other.dwTargetID;
        dwSkillID = other.dwSkillID;
        dwDamage = other.dwDamage;
        dwSourceID = other.dwSourceID;
        listJID = other.listJID;
        listDamage = other.listDamage;
        return *this;
    }

    BYTE            byInUse;        // +04
    BYTE            ab05[3];        // +05
    DWORD           dwTargetID;     // +08 who takes the damage (the split: the count of listJID)
    DWORD           dwSkillID;      // +0C the attacking skill
    DWORD           dwSourceID;     // +10 who passes it on
    std::list<DWORD> listJID;       // +14 the split: the JIDs of the party members
    DWORD           dwDamage;       // +20 the sum of listDamage
    std::list<DWORD> listDamage;    // +24 one amount per hit
};

// Skill::sParasiteData (slot 0 0x5A9D30, chunk 45; 0x20 bytes).
struct sParasiteData
{
    // sub_5A9770: the set and the in-use byte. sub_5AF900: the implicit destructor (the set).
    sParasiteData() : byInUse(0) {}
    virtual void Release();                     // 0 (sTargetHitResult.cpp)
    // sub_5A9CC0 / sub_5A9D10: the pool getter (+08 .. +10 and the set cleared, in-use byte
    // set) and release (the pointer NULL).
    static sParasiteData* New();
    static void Delete(sParasiteData** ppData);

    BYTE            byInUse;        // +04
    BYTE            ab05[3];        // +05
    // Chunk 106b (sub_5830B0): the range, the last tick, the owner and the holders of the buff
    // (a std::set: its insert is sub_48F310; was a map).
    DWORD           dw08;           // +08 the range ('efr2' [2] plus 'MUER' / 'DSER')
    DWORD           dw0C;           // +0C the last 'puls' tick
    DWORD           dw10;           // +10 the game ID of the owner
    std::set<DWORD> setTarget;      // +14 the game IDs of the holders
};

// Skill::sLinkSkillData (slot 0 0x5A9DC0, chunk 45; 0x50 bytes): a link between two characters
// (0xB0BE tells the player about it).
struct sLinkSkillData
{
    // sub_5A9710: the string and the in-use byte.
    sLinkSkillData() : byInUse(0) {}
    virtual void Release();                     // 0 (sTargetHitResult.cpp)
    // sub_5A9D60 / sub_5A9DA0: the pool getter (the DWORDs and the string cleared, in-use byte
    // set) and release (the pointer NULL).
    static sLinkSkillData* New();
    static void Delete(sLinkSkillData** ppData);

    BYTE            byInUse;        // +04
    BYTE            ab05[3];        // +05
    DWORD           dwLastPulse;    // +08 the last 'puls' tick
    DWORD           dwCasterID;     // +0C the game ID of the caster
    DWORD           dwPartnerID;    // +10 the game ID of the partner (the third DWORD of 0xB0BE)
    DWORD           dwLinkActionID; // +14 the action ID of the link (the second DWORD of 0xB0BE)
    DWORD           dwBuffActionID; // +18 the action ID of the partner's buff
    std::string     strName;        // +1C the string of 0xB0BE
    CGObjRelation*  pRelation;      // +38 the relation of a 'hntp' link (ReleaseRelation)
    DWORD           dwShareCount;   // +3C 'lnks' [2]: the shares so far
    DWORD           dw40;           // +40
    DWORD           dw44;           // +44
    DWORD           dw48;           // +48
    DWORD           dw4C;           // +4C
};

}  // namespace Skill
