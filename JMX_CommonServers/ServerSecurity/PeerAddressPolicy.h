#pragma once

inline bool ServerSecurity_PeerAddressSatisfiesPolicy(bool bIPPolicyEnabled,
                                                       bool bAddressAvailable)
{
    return !bIPPolicyEnabled || bAddressAvailable;
}
