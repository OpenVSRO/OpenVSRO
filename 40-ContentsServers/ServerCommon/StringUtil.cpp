#include "StringUtil.h"

static const char s_szWhiteSpace[] = " \t\n";

std::string String_TrimLeft(std::string str)
{
    str.erase(0, str.find_first_not_of(s_szWhiteSpace, 0, 3));
    return str;
}

std::string String_TrimRight(std::string str)
{
    str.erase(str.find_last_not_of(s_szWhiteSpace, std::string::npos, 3) + 1);
    return str;
}

std::string String_Trim(std::string str)
{
    str = String_TrimLeft(str);
    return String_TrimRight(str);
}

void String_Split(const std::string& str, std::string strDelims,
                  std::vector<std::string>* pTokens)
{
    std::string::size_type nBegin = str.find_first_not_of(strDelims.c_str(), 0, strDelims.size());
    std::string::size_type nEnd = str.find_first_of(strDelims.c_str(), nBegin, strDelims.size());
    std::string strToken;
    while (nEnd != std::string::npos || nBegin != std::string::npos)
    {
        strToken = str.substr(nBegin, nEnd - nBegin);
        strToken = String_Trim(strToken);
        pTokens->push_back(strToken);
        nBegin = str.find_first_not_of(strDelims.c_str(), nEnd, strDelims.size());
        nEnd = str.find_first_of(strDelims.c_str(), nBegin, strDelims.size());
    }
}
