#include "../../JMX_CommonServers/ServerSecurity/FixedWindowRateLimiter.h"
#include "../../JMX_CommonServers/ServerSecurity/AgentLoginOwnership.h"
#include "../../JMX_CommonServers/ServerSecurity/CaptchaFailureTracker.h"
#include "../../JMX_CommonServers/ServerSecurity/GatewayLoginRateLimit.h"
#include "../../JMX_CommonServers/ServerSecurity/GMCommandPacketValidation.h"
#include "../../JMX_CommonServers/ServerSecurity/GMEventJobPacket.h"
#include "../../JMX_CommonServers/ServerSecurity/OpcodeBlacklistPolicy.h"
#include "../../JMX_CommonServers/ServerSecurity/PacketLayout.h"
#include "../../JMX_CommonServers/ServerSecurity/PeerAddressPolicy.h"
#include "../../JMX_CommonServers/ServerSecurity/PerIPConnectionLimit.h"
#include "../../JMX_CommonServers/ServerSecurity/UnsignedConfig.h"

#include <assert.h>
#include <string.h>

int main()
{
    assert(ServerSecurity_GMCommandMinimumPayloadSize(16) == 16);
    assert(ServerSecurity_GMCommandHasMinimumPayload(16, 16));
    assert(!ServerSecurity_GMCommandHasMinimumPayload(16, 15));
    assert(ServerSecurity_GMCommandHasMinimumPayload(14, 0));
    assert(!ServerSecurity_GMCommandHasMinimumPayload(1, 1));
    assert(ServerSecurity_GMSiegeJobMinimumPayloadSize(10) == 8);
    assert(ServerSecurity_GMSiegeJobMinimumPayloadSize(11) == 9);
    assert(ServerSecurity_GMSiegeJobMinimumPayloadSize(12) == 8);
    assert(ServerSecurity_GMSiegeJobMinimumPayloadSize(21) == 9);
    assert(ServerSecurity_GMSiegeJobHasMinimumPayload(11, 9));
    assert(!ServerSecurity_GMSiegeJobHasMinimumPayload(11, 8));
    assert(ServerSecurity_GMSiegeJobHasMinimumPayload(99, 0));
    const unsigned char validRentItemPayload[] = { 2, 0, 'r', '1', 4 };
    const unsigned char missingRentItemCount[] = { 2, 0, 'r', '1' };
    const unsigned char truncatedRentItemCode[] = { 3, 0, 'r', '1', 4 };
    assert(ServerSecurity_GMCommandHasLeadingStringAndTrailingBytes(
        validRentItemPayload, sizeof(validRentItemPayload), 1));
    assert(!ServerSecurity_GMCommandHasLeadingStringAndTrailingBytes(
        missingRentItemCount, sizeof(missingRentItemCount), 1));
    assert(!ServerSecurity_GMCommandHasLeadingStringAndTrailingBytes(
        truncatedRentItemCode, sizeof(truncatedRentItemCode), 1));

    const unsigned char validEmptyEventJob[] = {
        100, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0
    };
    assert(ServerSecurity_ValidateEventJobPacket(validEmptyEventJob,
                                                 sizeof(validEmptyEventJob)));
    assert(!ServerSecurity_ValidateEventJobPacket(validEmptyEventJob,
                                                  sizeof(validEmptyEventJob) - 1));

    const unsigned char validShowMessageJob[] = {
        100, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1,
        1, 0, 1, 2, 0, 'h', 'i'
    };
    assert(ServerSecurity_ValidateEventJobPacket(validShowMessageJob,
                                                 sizeof(validShowMessageJob)));
    assert(!ServerSecurity_ValidateEventJobPacket(validShowMessageJob,
                                                  sizeof(validShowMessageJob) - 1));
    for (unsigned int size = 0; size < sizeof(validShowMessageJob); ++size)
        assert(!ServerSecurity_ValidateEventJobPacket(validShowMessageJob, size));

    unsigned char invalidEventAction[sizeof(validEmptyEventJob) + 1];
    memcpy(invalidEventAction, validEmptyEventJob, sizeof(validEmptyEventJob));
    invalidEventAction[19] = 1;
    invalidEventAction[20] = 2;
    assert(!ServerSecurity_ValidateEventJobPacket(invalidEventAction,
                                                  sizeof(invalidEventAction)));

    unsigned char validSpawnJob[45];
    memset(validSpawnJob, 0, sizeof(validSpawnJob));
    memcpy(validSpawnJob, validEmptyEventJob, sizeof(validEmptyEventJob));
    validSpawnJob[19] = 1;
    validSpawnJob[20] = 0;
    validSpawnJob[35] = 1;
    assert(ServerSecurity_ValidateEventJobPacket(validSpawnJob, sizeof(validSpawnJob)));
    assert(!ServerSecurity_ValidateEventJobPacket(validSpawnJob, sizeof(validSpawnJob) - 1));
    for (unsigned int size = 0; size < sizeof(validSpawnJob); ++size)
        assert(!ServerSecurity_ValidateEventJobPacket(validSpawnJob, size));

    unsigned char invalidSpawnMode[41];
    memset(invalidSpawnMode, 0, sizeof(invalidSpawnMode));
    memcpy(invalidSpawnMode, validEmptyEventJob, sizeof(validEmptyEventJob));
    invalidSpawnMode[19] = 1;
    invalidSpawnMode[20] = 0;
    invalidSpawnMode[37] = 2;
    assert(!ServerSecurity_ValidateEventJobPacket(invalidSpawnMode,
                                                  sizeof(invalidSpawnMode)));

    unsigned char excessiveShowTextCount[23];
    memcpy(excessiveShowTextCount, validEmptyEventJob, sizeof(validEmptyEventJob));
    excessiveShowTextCount[19] = 1;
    excessiveShowTextCount[20] = 1;
    excessiveShowTextCount[22] = 11;
    assert(!ServerSecurity_ValidateEventJobPacket(excessiveShowTextCount,
                                                  sizeof(excessiveShowTextCount)));

    assert(AgentSecurity_ParseOpcodeBlacklistPolicy(NULL)
           == AGENT_OPCODE_BLACKLIST_UNCONFIGURED);
    assert(AgentSecurity_ParseOpcodeBlacklistPolicy("0")
           == AGENT_OPCODE_BLACKLIST_UNCONFIGURED);
    assert(AgentSecurity_ParseOpcodeBlacklistPolicy("1")
           == AGENT_OPCODE_BLACKLIST_BLOCKED);
    assert(AgentSecurity_ShouldBlockOpcode(AGENT_OPCODE_BLACKLIST_BLOCKED));
    assert(!AgentSecurity_ShouldBlockOpcode(AGENT_OPCODE_BLACKLIST_UNCONFIGURED));
    assert(AgentSecurity_ShouldBlockOpcode(
        AgentSecurity_ParseOpcodeBlacklistPolicy("invalid")));

    unsigned int parsedConfig = 99;
    assert(ServerSecurity_ParseUnsignedConfig("0", 100, true, &parsedConfig));
    assert(parsedConfig == 0);
    assert(!ServerSecurity_ParseUnsignedConfig("-1", 100, true, &parsedConfig));
    assert(!ServerSecurity_ParseUnsignedConfig("12bad", 100, true, &parsedConfig));
    assert(!ServerSecurity_ParseUnsignedConfig("101", 100, true, &parsedConfig));
    assert(!ServerSecurity_ParseUnsignedConfig("0", 100, false, &parsedConfig));

    const unsigned char validAgentLogin[] = {
        1, 0, 0, 0,       // token
        1, 0, 'a',        // account
        1, 0, 'p',        // password
        2,                // content
        0, 1, 2, 3, 4, 5 // client MAC
    };
    assert(ServerSecurity_HasLengthPrefixedLayout(validAgentLogin, sizeof(validAgentLogin),
                                                  4, 2, 7));
    assert(!ServerSecurity_HasLengthPrefixedLayout(validAgentLogin, sizeof(validAgentLogin) - 1,
                                                   4, 2, 7));
    const unsigned char oversizedString[] = { 1, 0, 5, 0, 'a', 'b', 9 };
    assert(!ServerSecurity_HasLengthPrefixedLayout(oversizedString, sizeof(oversizedString),
                                                   1, 1, 1));

    const unsigned char validGatewayLogin[] = { 2, 1, 0, 'a', 1, 0, 'p', 1, 0 };
    assert(ServerSecurity_HasLengthPrefixedLayout(validGatewayLogin, sizeof(validGatewayLogin),
                                                  1, 2, 2));
    assert(!ServerSecurity_HasLengthPrefixedLayout(validGatewayLogin,
                                                   sizeof(validGatewayLogin) + 1, 1, 2, 2));

    CFixedWindowRateLimiter limiter;
    unsigned int maxPackets = 0;
    unsigned int windowMs = 0;

    assert(CFixedWindowRateLimiter::ParsePolicy("25,1000", &maxPackets, &windowMs));
    assert(maxPackets == 25 && windowMs == 1000);
    assert(!CFixedWindowRateLimiter::ParsePolicy("0,1000", &maxPackets, &windowMs));
    assert(!CFixedWindowRateLimiter::ParsePolicy("25,0", &maxPackets, &windowMs));
    assert(!CFixedWindowRateLimiter::ParsePolicy("not-a-policy", &maxPackets, &windowMs));
    assert(!CFixedWindowRateLimiter::ParsePolicy("25,1000trailing", &maxPackets, &windowMs));
    assert(!CFixedWindowRateLimiter::ParsePolicy("2147483648,1000", &maxPackets, &windowMs));

    assert(!ServerSecurity_PeerAddressSatisfiesPolicy(true, false));
    assert(ServerSecurity_PeerAddressSatisfiesPolicy(false, false));
    assert(ServerSecurity_PeerAddressSatisfiesPolicy(true, true));

    CFixedWindowRateLimiter gatewaySessionLimiter;
    CFixedWindowRateLimiter gatewayIPLimiter;
    assert(ServerSecurity_GatewayLoginRateLimitAllows(
        &gatewaySessionLimiter, true, true, 55, 1, 1000, &gatewayIPLimiter, true, false,
        false, 0, 10, 0, 0, NULL));
    assert(!ServerSecurity_GatewayLoginRateLimitAllows(
        &gatewaySessionLimiter, true, true, 55, 1, 1000, &gatewayIPLimiter, true, false,
        false, 0, 11, 0, 0, NULL));
    assert(!ServerSecurity_GatewayLoginRateLimitAllows(
        &gatewaySessionLimiter, true, false, 56, 0, 0, &gatewayIPLimiter, true, true,
        false, 0, 10, 1, 1000, NULL));

    unsigned int cleanupJID = 0;
    assert(AgentSecurity_ValidateLoginResponse(7, 7, 42, 42, &cleanupJID));
    assert(cleanupJID == 42);
    assert(!AgentSecurity_ValidateLoginResponse(7, 7, 42, 99, &cleanupJID));
    assert(cleanupJID == 42);
    assert(!AgentSecurity_ValidateLoginResponse(7, 8, 42, 99, &cleanupJID));
    assert(cleanupJID == 0);
    assert(!AgentSecurity_ValidateLoginResponse(0, 0, 42, 99, &cleanupJID));
    assert(cleanupJID == 0);

    assert(limiter.Allow(1, 0x6103, 100, 2, 1000));
    assert(limiter.Allow(1, 0x6103, 101, 2, 1000));
    assert(!limiter.Allow(1, 0x6103, 102, 2, 1000));

    // Budgets are independent between sessions and opcodes.
    assert(limiter.Allow(2, 0x6103, 102, 2, 1000));
    assert(limiter.Allow(1, 0x6104, 102, 2, 1000));

    // A window resets at its exact boundary.
    assert(limiter.Allow(1, 0x6103, 1100, 2, 1000));

    // A fixed window can admit a boundary burst: two packets at 1999, then two at 2000.
    limiter.Clear();
    assert(limiter.Allow(5, 0x6103, 1000, 2, 1000));
    assert(limiter.Allow(5, 0x6103, 1999, 2, 1000));
    assert(limiter.Allow(5, 0x6103, 2000, 2, 1000));
    assert(limiter.Allow(5, 0x6103, 2000, 2, 1000));
    assert(!limiter.Allow(5, 0x6103, 2000, 2, 1000));

    // Unsigned tick subtraction handles GetTickCount() wraparound.
    limiter.Clear();
    assert(limiter.Allow(3, 0x6201, 0xFFFFFFF0U, 1, 100));
    assert(!limiter.Allow(3, 0x6201, 0x00000010U, 1, 100));
    assert(limiter.Allow(3, 0x6201, 0x00000060U, 1, 100));

    // Removing a disconnected session releases its counters.
    limiter.RemoveSession(3);
    assert(limiter.Allow(3, 0x6201, 0x00000061U, 1, 100));
    limiter.RemoveSession(3);
    limiter.RemoveSession(3);
    assert(limiter.Allow(3, 0x6201, 0x00000062U, 1, 100));

    // Invalid runtime inputs fail closed; an unconfigured rule is handled by the caller.
    assert(!limiter.Allow(0, 0x6201, 5, 1, 100));
    assert(!limiter.Allow(4, 0x6201, 5, 0, 100));
    assert(limiter.Allow(4, 0x6201, 6, 1, 100));

    // State is capped. Once expired entries are eligible, a full table is reclaimed.
    limiter.Clear();
    for (unsigned int i = 0; i < CFixedWindowRateLimiter::MAX_TRACKED_BUCKETS; ++i)
        assert(limiter.Allow(6, i, 0, 1, 100));
    bool capacityExceeded = false;
    assert(!limiter.Allow(7, 0, 50, 1, 100, &capacityExceeded));
    assert(capacityExceeded);
    capacityExceeded = true;
    assert(limiter.Allow(7, 0, 1050, 1, 100, &capacityExceeded));
    assert(!capacityExceeded);

    CPerIPConnectionLimit connectionLimit;
    assert(connectionLimit.Register(10, 0x0100007FU, 2));
    assert(connectionLimit.Register(11, 0x0100007FU, 2));
    assert(!connectionLimit.Register(12, 0x0100007FU, 2));
    assert(connectionLimit.Register(12, 0x0200007FU, 2));
    assert(!connectionLimit.Register(10, 0x0200007FU, 2));
    connectionLimit.Remove(10);
    assert(connectionLimit.Register(13, 0x0100007FU, 2));
    connectionLimit.Remove(13);
    connectionLimit.Remove(13);
    connectionLimit.Remove(12);
    assert(connectionLimit.Register(13, 0x0200007FU, 1));
    assert(!connectionLimit.Register(14, 0x0200007FU, 1));
    connectionLimit.Clear();
    assert(connectionLimit.Register(10, 0x0100007FU, 1));
    connectionLimit.Clear();
    for (unsigned int i = 1; i <= CPerIPConnectionLimit::MAX_TRACKED_SESSIONS; ++i)
        assert(connectionLimit.Register(i, 0x0100007FU,
                                        CPerIPConnectionLimit::MAX_TRACKED_SESSIONS));
    bool sessionCapacityExceeded = false;
    assert(!connectionLimit.Register(CPerIPConnectionLimit::MAX_TRACKED_SESSIONS + 1,
                                    0x0100007FU,
                                    CPerIPConnectionLimit::MAX_TRACKED_SESSIONS,
                                    &sessionCapacityExceeded));
    assert(sessionCapacityExceeded);
    connectionLimit.Remove(1);
    assert(connectionLimit.Register(CPerIPConnectionLimit::MAX_TRACKED_SESSIONS + 1,
                                    0x0100007FU,
                                    CPerIPConnectionLimit::MAX_TRACKED_SESSIONS));

    CCaptchaFailureTracker captchaFailures;
    const unsigned int tolerance = 2;
    const unsigned int blockDurationMs = 100;
    assert(!captchaFailures.AddFailure(1, 0, tolerance, blockDurationMs));
    assert(!captchaFailures.AddFailure(1, 20, tolerance, blockDurationMs));
    assert(!captchaFailures.IsBlocked(1, 20, tolerance, blockDurationMs));
    assert(!captchaFailures.AddFailure(1, 121, tolerance, blockDurationMs));
    assert(!captchaFailures.AddFailure(1, 122, tolerance, blockDurationMs));
    assert(!captchaFailures.IsBlocked(1, 122, tolerance, blockDurationMs));
    assert(!captchaFailures.AddFailure(1, 123, tolerance, blockDurationMs));
    assert(captchaFailures.IsBlocked(1, 222, tolerance, blockDurationMs));
    assert(!captchaFailures.AddFailure(1, 222, tolerance, blockDurationMs));
    assert(!captchaFailures.IsBlocked(1, 223, tolerance, blockDurationMs));
    assert(captchaFailures.GetTrackedCount() == 0);

    captchaFailures.Clear();
    assert(!captchaFailures.AddFailure(1, 0, 1, 0));
    assert(!captchaFailures.AddFailure(1, 1, 1, 0));
    assert(captchaFailures.IsBlocked(1, 0xFFFFFFFFU, 1, 0));

    captchaFailures.Clear();
    for (unsigned int i = 1; i <= CCaptchaFailureTracker::MAX_TRACKED_IPS; ++i)
        assert(!captchaFailures.AddFailure(i, 0, 100, blockDurationMs));
    assert(captchaFailures.GetTrackedCount() == CCaptchaFailureTracker::MAX_TRACKED_IPS);
    assert(captchaFailures.AddFailure(CCaptchaFailureTracker::MAX_TRACKED_IPS + 1,
                                      0, 100, blockDurationMs));
    assert(captchaFailures.IsBlocked(CCaptchaFailureTracker::MAX_TRACKED_IPS + 1,
                                     0, 100, blockDurationMs));

    captchaFailures.Clear();
    for (unsigned int i = 1; i <= CCaptchaFailureTracker::MAX_TRACKED_IPS; ++i)
        assert(!captchaFailures.AddFailure(i, 0, 100, blockDurationMs));
    assert(!captchaFailures.AddFailure(CCaptchaFailureTracker::MAX_TRACKED_IPS + 1,
                                       blockDurationMs, 100, blockDurationMs));
    assert(captchaFailures.GetTrackedCount() == 1);
    assert(!captchaFailures.IsBlocked(CCaptchaFailureTracker::MAX_TRACKED_IPS + 2,
                                      blockDurationMs, 100, blockDurationMs));
    return 0;
}
