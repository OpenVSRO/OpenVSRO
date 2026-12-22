#pragma once

#include <windows.h>

// Not in the original: the automatic masteries and skills of the skill window.
//
// - "Auto Mastery" and "Auto Skill" check boxes on the skill board, in place of the mastery name (the
//   tab already names it). Every mastery tab has its own two switches; the boxes show those of the tab
//   shown, and any number of masteries may be on. Auto Mastery raises the lowest of its masteries one
//   level at a time while the character level, the 120 cap, the race's total mastery limit and the
//   skill points allow. Auto Skill learns the next level of its masteries' skill lines, the cheapest
//   first, when the mastery level, the earlier levels, STR / INT and the skill points allow.
//
// The requests are the ones the window sends (0x70A2, 0x70A1), one at a time: the next one waits for
// the answer of the last (0xB0A2, 0xB0A1) and a short pause, so the character data is up to date; an
// error answer pauses the automation for 10 s. The boxes are saved per character in
// <client>\Setting\AutoGrowth.ini (keys AutoMasteryIds, AutoSkillIds; AutoStat.cpp keeps its own key
// in the same file).
namespace AutoSkill
{
    // CGInterface::UpdateChildrenAndOrder, every frame with a local player: the check boxes (created
    // once the window exists), the saved settings of the character, then at most one request.
    void Update();
    // CGInterface::OnDestroy: the windows are gone; forget the controls and the loaded character.
    void Reset();
    // The answer of a skill (0xB0A1) or mastery (0xB0A2) request: bSuccess is result 1.
    void OnAnswer(bool bSuccess);
}
