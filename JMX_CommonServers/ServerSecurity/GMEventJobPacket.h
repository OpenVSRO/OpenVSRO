#pragma once

struct ServerSecurity_EventJobCursor
{
    const unsigned char* data;
    unsigned int size;
    unsigned int position;
};

static inline bool ServerSecurity_EventJobSkip(ServerSecurity_EventJobCursor* cursor,
                                               unsigned int count)
{
    if (!cursor || cursor->position > cursor->size
        || count > cursor->size - cursor->position)
        return false;
    cursor->position += count;
    return true;
}

static inline bool ServerSecurity_EventJobReadByte(ServerSecurity_EventJobCursor* cursor,
                                                   unsigned char* value)
{
    if (!cursor || !value || !ServerSecurity_EventJobSkip(cursor, 1))
        return false;
    *value = cursor->data[cursor->position - 1];
    return true;
}

static inline bool ServerSecurity_EventJobReadWord(ServerSecurity_EventJobCursor* cursor,
                                                   unsigned int* value)
{
    if (!cursor || !value || cursor->position > cursor->size
        || cursor->size - cursor->position < 2)
        return false;
    *value = (unsigned int)cursor->data[cursor->position]
        | ((unsigned int)cursor->data[cursor->position + 1] << 8);
    cursor->position += 2;
    return true;
}

static inline bool ServerSecurity_EventJobReadDword(ServerSecurity_EventJobCursor* cursor,
                                                    unsigned int* value)
{
    if (!cursor || !value || cursor->position > cursor->size
        || cursor->size - cursor->position < 4)
        return false;
    *value = (unsigned int)cursor->data[cursor->position]
        | ((unsigned int)cursor->data[cursor->position + 1] << 8)
        | ((unsigned int)cursor->data[cursor->position + 2] << 16)
        | ((unsigned int)cursor->data[cursor->position + 3] << 24);
    cursor->position += 4;
    return true;
}

static inline bool ServerSecurity_EventJobSkipString(ServerSecurity_EventJobCursor* cursor)
{
    unsigned int length = 0;
    return ServerSecurity_EventJobReadWord(cursor, &length)
        && ServerSecurity_EventJobSkip(cursor, length);
}

static inline bool ServerSecurity_EventJobSkipPosition(ServerSecurity_EventJobCursor* cursor)
{
    return ServerSecurity_EventJobSkip(cursor, 14);
}

static inline bool ServerSecurity_EventJobValidateSpawn(
    ServerSecurity_EventJobCursor* cursor)
{
    unsigned char kind = 0;
    unsigned char positionMode = 0;
    unsigned int mode = 0;
    unsigned char count = 0;

    if (!ServerSecurity_EventJobSkipPosition(cursor)
        || !ServerSecurity_EventJobReadByte(cursor, &kind)
        || !ServerSecurity_EventJobSkip(cursor, 1))
        return false;

    if (kind == 1)
        return ServerSecurity_EventJobSkip(cursor, 8);
    if (kind != 0 || !ServerSecurity_EventJobReadDword(cursor, &mode))
        return false;

    if (mode == 0)
    {
        if (!ServerSecurity_EventJobSkip(cursor, 3))
            return false;
    }
    else if (mode == 1)
    {
        if (!ServerSecurity_EventJobReadByte(cursor, &count)
            || count > 140
            || !ServerSecurity_EventJobSkip(cursor, (unsigned int)count * 4))
            return false;
    }
    else
    {
        return false;
    }

    if (!ServerSecurity_EventJobReadByte(cursor, &positionMode)
        || (!positionMode && !ServerSecurity_EventJobSkipPosition(cursor)))
        return false;
    return ServerSecurity_EventJobSkip(cursor, 12);
}

static inline bool ServerSecurity_EventJobValidateShowMessage(
    ServerSecurity_EventJobCursor* cursor)
{
    unsigned char count = 0;
    if (!ServerSecurity_EventJobSkip(cursor, 1)
        || !ServerSecurity_EventJobReadByte(cursor, &count)
        || count > 10)
        return false;
    for (unsigned int i = 0; i < count; ++i)
        if (!ServerSecurity_EventJobSkipString(cursor))
            return false;
    return true;
}

static inline bool ServerSecurity_ValidateEventJobPacket(const unsigned char* data,
                                                        unsigned int size)
{
    if (!data)
        return false;
    ServerSecurity_EventJobCursor cursor;
    cursor.data = data;
    cursor.size = size;
    cursor.position = 0;

    unsigned int version = 0;
    unsigned int nameLength = 0;
    unsigned char actionCount = 0;
    if (!ServerSecurity_EventJobReadDword(&cursor, &version)
        || version != 100
        || !ServerSecurity_EventJobReadWord(&cursor, &nameLength)
        || !ServerSecurity_EventJobSkip(&cursor, nameLength)
        || !ServerSecurity_EventJobSkip(&cursor, 13)
        || !ServerSecurity_EventJobReadByte(&cursor, &actionCount))
        return false;

    for (unsigned int i = 0; i < actionCount; ++i)
    {
        unsigned char type = 0;
        if (!ServerSecurity_EventJobReadByte(&cursor, &type))
            return false;
        if (type == 0)
        {
            if (!ServerSecurity_EventJobValidateSpawn(&cursor))
                return false;
        }
        else if (type == 1)
        {
            if (!ServerSecurity_EventJobValidateShowMessage(&cursor))
                return false;
        }
        else
        {
            return false;
        }
    }
    return true;
}
