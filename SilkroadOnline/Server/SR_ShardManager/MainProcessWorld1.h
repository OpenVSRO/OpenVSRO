#pragma once

#include <winsock2.h>
#include <windows.h>

#include <vector>

class CClimateManager;
class CMainProcess;

// World parts of the main process (CMainProcess functions of the original that work on other
// objects; free functions here, the main process calls them).


// TempleSeth_OpenGameWorld (0x416ea0, CMainProcess::OnMsg_7CE6): opens a layer of
// INS_TEMPLE_SETH and returns its world and layer ID. FALSE when it cannot.
BOOL TempleSeth_OpenGameWorld(WORD* pwWorldID, WORD* pwLayerID);

// UniqueSpawn_BroadcastL3Uniques_34BB (0x414450, CMainProcess::OnMsg_34BB and
// CShardSJ_UniqueSpawn::OnBegin): byFlag 0 spawns the eight level 3 uniques at their five
// places each (0x34BB to every game server), 1 asks the global manager (0x2327).
void UniqueSpawn_BroadcastL3Uniques_34BB(BYTE byFlag);

struct sPunishmentSlot;

// A punishment period of the 0x6317 request (16 bytes).
struct sPunishmentPeriod
{
    DWORD   adw[4];
    // sPunishment_SetSlot (0x41b380, CMainProcess::OnMsg_6317): slot nType - 3 of aSlots.
    void SetSlot(int nType, sPunishmentSlot* aSlots) const;
};

#pragma pack(push, 1)
// One slot of the punishment list: set flag and period (17 bytes).
struct sPunishmentSlot
{
    BYTE                bSet;       // +0
    sPunishmentPeriod   period;     // +1
};
#pragma pack(pop)
