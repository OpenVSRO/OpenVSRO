#include "BSLib/thread/ScriptState.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <string>

CScriptState& GetEventScriptState()
{
    static CScriptState state;
    return state;
}

CScriptState& GetQuestScriptState()
{
    static CScriptState state;
    return state;
}

void CScriptState::Open()
{
    if (!m_pMainState)
    {
        m_pMainState = luaL_newstate();
        if (m_pMainState) luaL_openlibs(m_pMainState);
    }
    if (!m_pState) m_pState = m_pMainState;
}

CScriptState::CScriptState() : m_pMainState(NULL), m_pState(NULL)
{
    Open();
}

CScriptState::~CScriptState()
{
    Close();
    if (m_pMainState)
    {
        lua_State* state = m_pMainState;
        m_pMainState = NULL;
        lua_close(state);
    }
}

void CScriptState::Close()
{
    lua_State* state = m_pState;
    m_pState = NULL;
    if (m_pMainState == state) m_pMainState = NULL;
    if (state) lua_close(state);
}

BOOL CScriptState::OpenLibState()
{
    // Event objects share this temporary interpreter. Release the preceding owner once.
    if (m_pState && m_pState != m_pMainState) Close();
    lua_State* state = luaL_newstate();
    m_pState = state;
    if (!state) return FALSE;
    luaopen_base(state);
    luaopen_string(state);
    luaopen_table(state);
    return TRUE;
}

// sub_9769D0
const char* CScriptState::CheckTopString()
{
    return luaL_checklstring(m_pMainState, -1, NULL);
}

// sub_976A30
bool CScriptState::DoFile(const char* pszFullPath)
{
    std::string strFile = ScriptState_ResolveFileName(pszFullPath);
    if (luaL_loadfile(m_pMainState, strFile.c_str()) != 0)
        return false;
    if (lua_pcall(m_pMainState, 0, LUA_MULTRET, 0) != 0)
        return false;
    return true;
}

// sub_976C20
bool CScriptState::Register(lua_CFunction fn, const char* pszName)
{
    lua_pushcclosure(m_pMainState, fn, 0);
    lua_setfield(m_pMainState, LUA_GLOBALSINDEX, pszName);
    return true;
}

// sub_976670. Drive 3, the other parts 0x100 characters (_splitpath_s). Each name is built as
// ((drive + directory) + file name) + extension; the second one is assigned into the result.
std::string ScriptState_ResolveFileName(const char* pszFullPath)
{
    char szDrive[4];
    char szDir[256];
    char szFilename[256];
    char szExt[256];
    _splitpath_s(pszFullPath, szDrive, 3, szDir, 0x100, szFilename, 0x100, szExt, 0x100);

    std::string strPath = std::string(szDrive) + szDir + szFilename + ".LUA";
    FILE* pFile;
    fopen_s(&pFile, strPath.c_str(), "r");
    if (!pFile)
    {
        strPath = std::string(szDrive) + szDir + szFilename + ".sct";
        fopen_s(&pFile, strPath.c_str(), "r");
        if (!pFile)
            return strPath;
    }
    fclose(pFile);
    return strPath;
}

// sub_976B70: the pcall is the inlined lua_pcall of DoFile (no arguments, LUA_MULTRET, no
// error function).
bool CScriptState::DoString(const char* pszText)
{
    if (luaL_loadbuffer(m_pMainState, pszText, strlen(pszText), "?") != 0)
        return false;
    return lua_pcall(m_pMainState, 0, LUA_MULTRET, 0) == 0;
}

// sub_976C40
const char* CScriptState::OptString(int nArg)
{
    return luaL_optlstring(m_pMainState, nArg, NULL, NULL);
}

// sub_976C90
double CScriptState::OptNumber(int nArg, double dDefault)
{
    return luaL_optnumber(m_pMainState, nArg, dDefault);
}

// sub_976CC0
void CScriptState::PushNumber(double dValue)
{
    lua_pushnumber(m_pMainState, dValue);
}
