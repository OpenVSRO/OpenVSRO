#pragma once

#include <windows.h>

// Not in the original: the automatic stat points of the character window.
//
// - A check box between the Str / Int label and its button; one of them at a time. Every free stat
//   point goes into the ticked stat.
//
// The request is the one the window sends (0x7050 / 0x7051), one at a time: the next one waits for
// the answer of the last (0xB050) and a short pause, so the character data is up to date; an error
// answer pauses the automation for 10 s. The box is saved per character in
// <client>\Setting\AutoGrowth.ini (key AutoStat; AutoSkill.cpp keeps its own keys in the same file).
namespace AutoStat
{
    // CGInterface::UpdateChildrenAndOrder, every frame with a local player: the check boxes (created
    // once the window exists), the saved setting of the character, then at most one request.
    void Update();
    // CGInterface::OnDestroy: the windows are gone; forget the controls and the loaded character.
    void Reset();
    // The answer of a stat point request (0xB050): bSuccess is result 1.
    void OnAnswer(bool bSuccess);
}
