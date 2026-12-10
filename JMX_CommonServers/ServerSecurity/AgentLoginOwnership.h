#pragma once

inline bool AgentSecurity_ValidateLoginResponse(unsigned int dwExpectedSessionID,
                                                unsigned int dwActualSessionID,
                                                unsigned int dwExpectedJID,
                                                unsigned int dwResponseJID,
                                                unsigned int* pdwCleanupJID)
{
    if (!pdwCleanupJID)
        return false;

    *pdwCleanupJID = 0;
    if (!dwExpectedSessionID || dwExpectedSessionID != dwActualSessionID)
        return false;
    *pdwCleanupJID = dwExpectedJID;
    return dwExpectedJID == dwResponseJID;
}
