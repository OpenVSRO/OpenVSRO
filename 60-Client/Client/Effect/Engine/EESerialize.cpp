#include "EESerialize.h"

#include "Client/Effect/EasyFx/EFGlobal.h"   // GetEFAnimationName, AcquireEFAnimationByName

// 0xC9A300
IEESaveArchive& operator<<(IEESaveArchive& archive, CPrimAnimation* const& pAnimation)
{
    LString name;
    GetEFAnimationName(pAnimation, name);
    archive.WriteString(name);
    return archive;
}

// 0xC9A580
CJArchiveFm& operator>>(CJArchiveFm& archive, CPrimAnimation*& pAnimation)
{
    LString name;
    archive.ReadString(name);
    pAnimation = AcquireEFAnimationByName(name);
    return archive;
}
