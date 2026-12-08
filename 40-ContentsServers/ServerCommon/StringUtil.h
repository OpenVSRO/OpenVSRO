#pragma once

#include <string>
#include <vector>

// String helpers of the server library (0x6c9300 .. 0x6c9580 in SR_ShardManager). The strings
// go by value like in the original.

// String_TrimLeft (0x6c9300) / String_TrimRight (0x6c93b0): str without the leading / trailing
// spaces, tabs and line feeds (the set " \t\n" at 0x79a5b8).
std::string String_TrimLeft(std::string str);
std::string String_TrimRight(std::string str);
// String_Trim (0x6c9460): both.
std::string String_Trim(std::string str);

// String_Split (0x6c9580): appends the trimmed tokens of str between the characters of
// strDelims to pTokens (empty tokens between two delimiters are skipped).
void String_Split(const std::string& str, std::string strDelims,
                  std::vector<std::string>* pTokens);
