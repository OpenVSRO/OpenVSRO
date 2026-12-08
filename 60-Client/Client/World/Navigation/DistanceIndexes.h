#pragma once

#include <windows.h>
#include "Landscape/MapEngine/fast_multi_map.h"

// The two distance-sorted entity indexes (file-scope globals of CPSilkroad.cpp, constant-initialised: the
// fast_multi_map<DWORD, DWORD> vftable 0xDD2C68, duplicates allowed; the exit stubs 0xD7C6F0 / 0xD7C6D0
// free the arenas). CGame::LoadGameData gives each a 10000-node arena; CICPlayer::OnTimer (both) and
// CPSilkroad::OnTimer (the camera one) rebuild them: key = distance * 10, value = the entity id
// (CIEntity::m_dwEntityId). CGame's render-phase hook 0x84C700 hands them to the world in phase 2: the
// player index to the shadow decals (IMAP slot 24), the camera index to the character draws, farthest
// first (IMAP slot 12, SWorld::SetCameraDistanceIndex).
extern fast_multi_map<DWORD, DWORD> g_distanceToPlayerIndex;    // 0x00EC24C0 by distance to the local character
extern fast_multi_map<DWORD, DWORD> g_distanceToCameraIndex;    // 0x00EC24E4 by distance to the camera
