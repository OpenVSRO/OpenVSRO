#pragma once

static inline unsigned int ServerSecurity_GMCommandMinimumPayloadSize(unsigned short command)
{
    switch (command)
    {
    case 1:
    case 3:
    case 5:
    case 8:
    case 13:
    case 18:
    case 22:
    case 25:
    case 26:
    case 27:
    case 29:
    case 30:
    case 31:
    case 55:
        return 2;
    case 6:
    case 7:
    case 12:
    case 20:
        return 5;
    case 10:
    case 32:
    case 33:
    case 48:
        return 1;
    case 16:
        return 16;
    case 17:
        return 2;
    case 19:
        return 4;
    case 21:
        return 4;
    case 38:
        return 3;
    case 50:
        return 2;
    default:
        return 0;
    }
}

static inline bool ServerSecurity_GMCommandHasMinimumPayload(unsigned short command,
                                                             unsigned int payloadSize)
{
    return payloadSize >= ServerSecurity_GMCommandMinimumPayloadSize(command);
}

static inline unsigned int ServerSecurity_GMSiegeJobMinimumPayloadSize(unsigned char kind)
{
    switch (kind)
    {
    case 10:
    case 12:
        return 8;
    case 11:
    case 21:
        return 9;
    default:
        return 0;
    }
}

static inline bool ServerSecurity_GMSiegeJobHasMinimumPayload(unsigned char kind,
                                                              unsigned int payloadSize)
{
    return payloadSize >= ServerSecurity_GMSiegeJobMinimumPayloadSize(kind);
}

static inline bool ServerSecurity_GMCommandHasLeadingStringAndTrailingBytes(
    const unsigned char* payload, unsigned int payloadSize, unsigned int trailingBytes)
{
    if (!payload || payloadSize < 2)
        return false;
    const unsigned int stringLength = (unsigned int)payload[0]
        | ((unsigned int)payload[1] << 8);
    if (stringLength > payloadSize - 2)
        return false;
    return payloadSize - 2 - stringLength >= trailingBytes;
}
