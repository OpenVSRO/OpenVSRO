#include "SPrimSoundDesc.h"

#include "GFXFileManager/JArchiveFm.h"

// 0xBBE470
void SPrimSoundDesc::Write(CJArchiveFm* pArchive) const
{
    pArchive->WriteValue(dwFlags);
    pArchive->WriteValue(dwBufferCount);
    pArchive->WriteValue(lVolume);
    pArchive->WriteValue(fMinDistance);
    pArchive->WriteValue(fMaxDistance);
    pArchive->WriteValue(fReserved14);
    pArchive->WriteValue(guid3DAlgorithm);
    pArchive->WriteValue(dwMode);
}

// 0xBBE240
void SPrimSoundDesc::Read(CJArchiveFm* pArchive)
{
    pArchive->ReadValue(dwFlags);
    pArchive->ReadValue(dwBufferCount);
    pArchive->ReadValue(lVolume);
    pArchive->ReadValue(fMinDistance);
    pArchive->ReadValue(fMaxDistance);
    pArchive->ReadValue(fReserved14);
    pArchive->ReadValue(guid3DAlgorithm);
    pArchive->ReadValue(dwMode);
}
