#include "SGuildVote.h"

// 0x99D530
char SGuildVote::GetVoteCount(DWORD dwChoiceId) const
{
    for (LList<SGuildVoteChoice>::Type::const_iterator it = listChoices.begin(); it != listChoices.end(); ++it)
    {
        if (it->dwChoiceId == dwChoiceId)
            return (char)it->byCount;
    }
    return -1;
}

// 0x99D570
char SGuildVote::IncrementVoteCount(char nIndex)
{
    char nPos = 0;
    for (LList<SGuildVoteChoice>::Type::iterator it = listChoices.begin(); it != listChoices.end(); ++it, ++nPos)
    {
        if (nPos == nIndex)
            return (char)++it->byCount;
    }
    return -1;
}

// 0x99D5D0
char SGuildVote::DecrementVoteCount(char nIndex)
{
    char nPos = 0;
    for (LList<SGuildVoteChoice>::Type::iterator it = listChoices.begin(); it != listChoices.end(); ++it, ++nPos)
    {
        if (nPos == nIndex)
            return (char)--it->byCount;
    }
    return -1;
}
