#include "SHostileGuildInfo.h"

// 0x98C9B0: the LWString member constructs itself empty (res=7, len=0, buf[0]=0); the scalars zero.
SHostileGuildInfo::SHostileGuildInfo()
    : dwGuildWarID(0)
    , dwHostileGuildID(0)
    , bActive(0)
{
}

// 0x98AFE0 (dtor body); the LWString frees its pooled buffer; vslot-0 deleting dtor 0x98B9A0 runs
// this then free(this) when flagged.
SHostileGuildInfo::~SHostileGuildInfo()
{
}
