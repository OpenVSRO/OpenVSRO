#include "SGuildInfo.h"

// 0x99BD90: the four names start empty and the four maps are built; the clears then reset the
// scalars (guild id 0, +0x04 0, +0x05 1, +0x08 / +0x0C / +0x14 0; +0x10 is left as it is).
SGuildInfo::SGuildInfo()
    : dwGuildId(0), by04(0), byLevel(1), dw08(0), dwGuildPoints(0), bySoldierAbilities(0), dwFortressId(0)
{
    ClearMembers();
    ClearAllianceGuilds();
    ClearHostileGuilds();
    ClearVotes();
}

// 0x9959E0
void SGuildInfo::ClearMembers()
{
    for (LMap<DWORD, SGuildMember*>::Type::iterator it = mapMembers.begin(); it != mapMembers.end(); ++it)
        delete it->second;
    mapMembers.clear();

    dwGuildId = 0;
    byLevel   = 1;
    by04      = 0;
    strName.clear();
    strMasterName.clear();
    strNoticeTitle.clear();
    dwGuildPoints = 0;
    dw08         = 0;
    dwFortressId = 0;
}

// 0x995AF0
void SGuildInfo::ClearAllianceGuilds()
{
    for (LMap<DWORD, SAllianceGuild*>::Type::iterator it = mapAllianceGuilds.begin();
         it != mapAllianceGuilds.end(); ++it)
        delete it->second;
    mapAllianceGuilds.clear();
}

// 0x9929C0
void SGuildInfo::ClearHostileGuilds()
{
    for (LMap<DWORD, SHostileGuildInfo*>::Type::iterator it = mapHostileGuilds.begin();
         it != mapHostileGuilds.end(); ++it)
        delete it->second;
    mapHostileGuilds.clear();
}

// 0x995C30
void SGuildInfo::ClearVotes()
{
    for (LMap<DWORD, SGuildVote*>::Type::iterator it = mapVotes.begin(); it != mapVotes.end(); ++it)
        delete it->second;
    mapVotes.clear();
}
