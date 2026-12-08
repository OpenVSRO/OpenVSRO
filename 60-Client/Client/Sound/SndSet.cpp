#include "SndSet.h"

#include "BSLib/BSDebug.h"                 // BSAssertDialog
#include "GFXFileManager/JArchiveFm.h"

namespace
{
    const char kSrcFile[] =
        "D:\Project\SilkroadOnline\TOOLS & PLUGINS\SimpleViewer\objengine\IResModData.cpp";
}

// 0x11146D0 (static initialiser 0xD7A820)
CMemPool<0x5330303032340000ui64, SndSet, 1000, 1> g_poolSndSet;

// 0xC5F630
SndSet::~SndSet()
{
    for (LVector<SndTrack*>::Type::iterator it = Tracks.begin(); it != Tracks.end(); ++it)
        g_poolSndTrack.Delete(*it);
}

// 0xC5DDA0
void SndSet::SetAttenuation(LONG lVolume)
{
    for (LVector<SndTrack*>::Type::iterator it = Tracks.begin(); it != Tracks.end(); ++it)
        (*it)->SetAttenuation(lVolume);
}

// 0xC5DD40
void SndSet::SetDistanceRange(float fMinDistance, float fMaxDistance)
{
    for (LVector<SndTrack*>::Type::iterator it = Tracks.begin(); it != Tracks.end(); ++it)
        (*it)->SetDistanceRange(fMinDistance, fMaxDistance);
}

// 0xC60410
int SndSet::Save(CJArchiveFm* pArchive) const
{
    int nTrackNum = (int)Tracks.size();
    if (nTrackNum > MAX_SOUND_TRACK_PER_ANI
        && !BSAssertDialog(817, kSrcFile, "nTrackNum <= MAX_SOUND_TRACK_PER_ANI"))
    {
        __debugbreak();
    }
    pArchive->WriteValue(nTrackNum);
    for (LVector<SndTrack*>::Type::const_iterator it = Tracks.begin(); it != Tracks.end(); ++it)
        (*it)->Save(pArchive);
    return 1;
}

// 0xC62FF0
int SndSet::Load(CJArchiveFm* pArchive, SPrimSoundDesc* pDesc)
{
    int nTrackNum;
    pArchive->ReadValue(nTrackNum);
    if ((unsigned)nTrackNum > (unsigned)MAX_SOUND_TRACK_PER_ANI
        && !BSAssertDialog(836, kSrcFile, "(nTrackNum >= 0) && ( nTrackNum <= MAX_SOUND_TRACK_PER_ANI)"))
    {
        __debugbreak();
    }
    Tracks.reserve(nTrackNum);
    Tracks.resize(nTrackNum, NULL);
    for (int i = 0; i < nTrackNum; ++i)
    {
        SndTrack* pTrack = g_poolSndTrack.New();
        pTrack->Load(pArchive, pDesc);              // the result is not checked
        Tracks[i] = pTrack;
    }
    return 1;
}

// 0xC63160
void SndSet::CopyFrom(const SndSet* pSource)
{
    int nTrackNum = (int)pSource->Tracks.size();
    if (nTrackNum > MAX_SOUND_TRACK_PER_ANI
        && !BSAssertDialog(862, kSrcFile, "nTrackNum <= MAX_SOUND_TRACK_PER_ANI"))
    {
        __debugbreak();
    }
    Tracks.resize(nTrackNum, NULL);
    for (int i = 0; i < nTrackNum; ++i)
    {
        const SndTrack* pSourceTrack = pSource->Tracks[i];
        SndTrack* pTrack = g_poolSndTrack.New();
        pTrack->CopyFrom(pSourceTrack);
        Tracks[i] = pTrack;
    }
}
