#pragma once

#include <windows.h>

struct sSMCLoginCreds
{
    char szUsername[64];
    char szPassword[64];
    char szKey[64];
};

bool ShowSMCLoginDialog(HWND hParent, sSMCLoginCreds& inoutCreds, const char* pszEndpointInfo = NULL);
