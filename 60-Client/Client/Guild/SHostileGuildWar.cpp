#include "SHostileGuildWar.h"

// 0x98CA20: chains the base ctor, then zeroes the 5 own POD fields. The original also builds and
// immediately destroys a stack SHostileGuildInfo temp (a compiler artifact with no data effect);
// the plain base-init here reproduces its result.
SHostileGuildWar::SHostileGuildWar()
    : SHostileGuildInfo()
    , byWarFlag(0)
    , dwScoreMine(0)
    , dwScoreOther(0)
    , dwField38(0)
    , dwField3C(0)
{
    byPad2D[0] = byPad2D[1] = byPad2D[2] = 0;
}

// 0x98B020 (dtor body): own members are POD; tail-chains the base dtor. Deleting dtor 0x98B9C0 runs
// this then free(this) when flagged.
SHostileGuildWar::~SHostileGuildWar()
{
}
