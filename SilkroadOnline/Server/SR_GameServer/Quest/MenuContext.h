#pragma once

#include <windows.h>

// Local dialog state. Quest IDs and timers remain fixed-width; handlers are native addresses.
struct PC_MENU_CONTEXT
{
    BYTE m_abState[12];
    DWORD m_dwQuestID;
    DWORD_PTR m_dwHandler;
    DWORD m_dwCountdown;
};

C_ASSERT(FIELD_OFFSET(PC_MENU_CONTEXT, m_dwQuestID) == 12);
C_ASSERT(FIELD_OFFSET(PC_MENU_CONTEXT, m_dwHandler) == 16);
C_ASSERT(FIELD_OFFSET(PC_MENU_CONTEXT, m_dwCountdown) == (sizeof(void*) == 8 ? 24 : 20));
C_ASSERT(sizeof(PC_MENU_CONTEXT) == (sizeof(void*) == 8 ? 32 : 24));
