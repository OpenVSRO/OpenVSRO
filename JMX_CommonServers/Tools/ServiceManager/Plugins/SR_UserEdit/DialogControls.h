#pragma once

#include <windows.h>
#include <errno.h>
#include <limits>
#include <stddef.h>
#include <stdlib.h>
#include <string>

#include "Tools/ServiceManager/Framework/SMLog.h"

struct UserEditColumn
{
    const char* name;
    int width;
    int alignment;
};

void FillUserEditShards(HWND combo, int selection);
void AddUserEditComboItem(HWND combo, const char* name, LPARAM data);
void AddUserEditColumns(HWND list, const UserEditColumn* columns, size_t count);
LRESULT SelectUserEditComboString(HWND combo, const char* text);

// 0x1000FE90 / 0x10010000 / 0x100100B0 / 0x1001C4F0 / 0x1000FF40.
// Check the full decimal value before assigning to the destination field.
template <typename T>
bool ReadUserEditNumber(const std::string& text, T& number)
{
    if (text.empty())
        return false;
    if (text.find_first_not_of("-0123456789") != std::string::npos)
    {
        SMLog(SM_LOG_WARNING, "[%s] - Not Numeric!", text.c_str());
        return false;
    }
    char* end = NULL;
    errno = 0;
    const __int64 value = _strtoi64(text.c_str(), &end, 10);
    if (errno == ERANGE || *end || (!value && text != "0")
        || value < (std::numeric_limits<T>::min)() || value > (std::numeric_limits<T>::max)())
    {
        SMLog(SM_LOG_WARNING, "[%s] - Invalid numeric value!", text.c_str());
        return false;
    }
    number = static_cast<T>(value);
    return true;
}
