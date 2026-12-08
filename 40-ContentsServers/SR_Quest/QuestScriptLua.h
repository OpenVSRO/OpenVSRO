#pragma once

#include <winsock2.h>
#include <windows.h>
#include <string>

// QuestScriptLua.h: the script functions the quest scripts call (registered by sub_8706B0 into
// the script state 0xD23718 under their script names) and the file helper of the script state
// (part 203). The script functions work on the quest script data g_pQuestScriptData
// (QuestScriptData.h).

struct lua_State;
class IGObj;

// "LuaSetRealTime" (sub_86BA00): flag 0x100000 of the quest. 0 (no results).
int LuaSetRealTime(lua_State* L);
// "LuaTerminateQuestMenu" (sub_86CCB0): the player's slot 85 (TerminateMenu). 0 (no results).
int LuaTerminateQuestMenu(lua_State* L);

// sub_976670 (result in esi, path pushed; the script state's file loader sub_976A30): the
// drive, directory and file name of the path with ".LUA"; when that file cannot be opened for
// reading, the same with ".sct" (returned whether it opens or not). The extension of the path
// is dropped.
std::string ScriptState_ResolveFileName(const char* pszFullPath);

// sub_869B60 (__cdecl; QuestBase.cpp, chunk 60; the quest manager's script loading): every
// "./Script/VIETNAM/*.sct" file is run in the quest scripts' state (CScriptState::DoFile); a
// file that fails asserts and returns 0. 1 otherwise (also when no file is found).
int QuestScript_LoadFiles();
