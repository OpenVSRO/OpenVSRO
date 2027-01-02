#include "CD3D11Buffer.h"
#include <d3d9.h>           // D3DUSAGE_DYNAMIC, D3DLOCK_DISCARD
#include <stdlib.h>
#include <string.h>         // memset, memcpy
#include <map>

namespace
{
// Regions are loaded and discarded repeatedly. Recycling small static system-memory copies avoids
// allocating and faulting the same amount of memory for every new set of geometry; the zero-fill
// and whole-buffer rules above still decide what a new buffer exposes.
const UINT kPoolBlock = 256;
const UINT kPoolMaxLength = 64 * 1024;
const UINT kPoolClassCount = kPoolMaxLength / kPoolBlock;
const UINT kPoolMaxBytes = 32 * 1024 * 1024;

BYTE* s_poolHead[kPoolClassCount];
UINT s_poolBytes;
LONG s_poolLock;

void LockPool()
{
    while (InterlockedCompareExchange(&s_poolLock, 1, 0) != 0)
        Sleep(0);
}

void UnlockPool()
{
    InterlockedExchange(&s_poolLock, 0);
}

BYTE* AllocStaticBytes(UINT length)
{
    if (length > kPoolMaxLength)
        return static_cast<BYTE*>(malloc(length));
    const UINT cls = (length - 1) / kPoolBlock;
    const UINT capacity = (cls + 1) * kPoolBlock;
    LockPool();
    BYTE* bytes = s_poolHead[cls];
    if (bytes)
    {
        BYTE* next;
        memcpy(&next, bytes, sizeof(next));
        s_poolHead[cls] = next;
        s_poolBytes -= capacity;
    }
    UnlockPool();
    if (bytes)
        return bytes;
    return static_cast<BYTE*>(malloc(capacity));
}

void FreeStaticBytes(BYTE* bytes, UINT length)
{
    if (length > kPoolMaxLength)
    {
        free(bytes);
        return;
    }
    const UINT cls = (length - 1) / kPoolBlock;
    const UINT capacity = (cls + 1) * kPoolBlock;
    LockPool();
    const bool cached = s_poolBytes + capacity <= kPoolMaxBytes;
    if (cached)
    {
        BYTE* head = s_poolHead[cls];
        memcpy(bytes, &head, sizeof(head));
        s_poolHead[cls] = bytes;
        s_poolBytes += capacity;
    }
    UnlockPool();
    if (!cached)
        free(bytes);
}

// Released static D3D11 buffers are recycled by (immediate context, bind flags, length). Geometry
// loads create the same small buffers repeatedly while regions change, and uploading into an
// existing buffer with UpdateSubresource is much cheaper than another CreateBuffer.
const UINT kGpuPoolMaxBytes = 32 * 1024 * 1024;
const UINT kGpuPoolMaxLength = 64 * 1024;

struct GpuPoolKey
{
    ID3D11DeviceContext* context;
    UINT bindFlags;
    UINT length;
};

struct GpuPoolKeyLess
{
    bool operator()(const GpuPoolKey& a, const GpuPoolKey& b) const
    {
        if (a.context != b.context)
            return a.context < b.context;
        if (a.bindFlags != b.bindFlags)
            return a.bindFlags < b.bindFlags;
        return a.length < b.length;
    }
};

struct GpuPoolEntry
{
    GpuPoolKey key;
    ID3D11Buffer* buffer;
    GpuPoolEntry* keyPrev;
    GpuPoolEntry* keyNext;
    GpuPoolEntry* lruPrev;
    GpuPoolEntry* lruNext;
};

typedef std::map<GpuPoolKey, GpuPoolEntry*, GpuPoolKeyLess> GpuPoolMap;

class CGpuBufferPool
{
public:
    CGpuBufferPool() : m_bytes(0), m_lruHead(NULL), m_lruTail(NULL)
    {
        InitializeCriticalSection(&m_cs);
    }

    bool Take(const GpuPoolKey& key, ID3D11Buffer** out)
    {
        EnterCriticalSection(&m_cs);
        GpuPoolMap::iterator it = m_heads.find(key);
        if (it == m_heads.end())
        {
            LeaveCriticalSection(&m_cs);
            return false;
        }
        GpuPoolEntry* entry = it->second;
        if (entry->keyNext)
        {
            entry->keyNext->keyPrev = NULL;
            it->second = entry->keyNext;
        }
        else
            m_heads.erase(it);
        UnlinkLru(entry);
        m_bytes -= entry->key.length;
        LeaveCriticalSection(&m_cs);
        *out = entry->buffer;
        free(entry);
        return true;
    }

    void Put(const GpuPoolKey& key, ID3D11Buffer* buffer)
    {
        if (!buffer)
            return;
        if (!key.context || !key.length || key.length > kGpuPoolMaxLength ||
            key.length > kGpuPoolMaxBytes)
        {
            buffer->Release();
            return;
        }
        GpuPoolEntry* entry = static_cast<GpuPoolEntry*>(malloc(sizeof(GpuPoolEntry)));
        if (!entry)
        {
            buffer->Release();
            return;
        }
        entry->key = key;
        entry->buffer = buffer;
        entry->keyPrev = entry->keyNext = NULL;
        entry->lruPrev = entry->lruNext = NULL;

        GpuPoolEntry* evicted = NULL;
        EnterCriticalSection(&m_cs);
        while (m_lruTail && m_bytes + key.length > kGpuPoolMaxBytes)
        {
            GpuPoolEntry* victim = m_lruTail;
            GpuPoolMap::iterator vit = m_heads.find(victim->key);
            if (victim->keyPrev)
                victim->keyPrev->keyNext = victim->keyNext;
            else if (vit != m_heads.end())
            {
                if (victim->keyNext)
                    vit->second = victim->keyNext;
                else
                    m_heads.erase(vit);
            }
            if (victim->keyNext)
                victim->keyNext->keyPrev = victim->keyPrev;
            UnlinkLru(victim);
            m_bytes -= victim->key.length;
            victim->lruNext = evicted;
            evicted = victim;
        }
        GpuPoolMap::iterator it = m_heads.find(key);
        if (it != m_heads.end())
        {
            GpuPoolEntry* head = it->second;
            head->keyPrev = entry;
            entry->keyNext = head;
            it->second = entry;
        }
        else
            m_heads[key] = entry;
        PushLruFront(entry);
        m_bytes += key.length;
        LeaveCriticalSection(&m_cs);

        while (evicted)
        {
            GpuPoolEntry* next = evicted->lruNext;
            evicted->buffer->Release();
            free(evicted);
            evicted = next;
        }
    }

    void Clear()
    {
        EnterCriticalSection(&m_cs);
        GpuPoolMap old;
        old.swap(m_heads);
        GpuPoolEntry* entry = m_lruHead;
        m_lruHead = m_lruTail = NULL;
        m_bytes = 0;
        LeaveCriticalSection(&m_cs);
        while (entry)
        {
            GpuPoolEntry* next = entry->lruNext;
            entry->buffer->Release();
            free(entry);
            entry = next;
        }
    }

private:
    void PushLruFront(GpuPoolEntry* entry)
    {
        entry->lruPrev = NULL;
        entry->lruNext = m_lruHead;
        if (m_lruHead)
            m_lruHead->lruPrev = entry;
        else
            m_lruTail = entry;
        m_lruHead = entry;
    }

    void UnlinkLru(GpuPoolEntry* entry)
    {
        if (entry->lruPrev)
            entry->lruPrev->lruNext = entry->lruNext;
        else
            m_lruHead = entry->lruNext;
        if (entry->lruNext)
            entry->lruNext->lruPrev = entry->lruPrev;
        else
            m_lruTail = entry->lruPrev;
        entry->lruPrev = entry->lruNext = NULL;
    }

    CRITICAL_SECTION m_cs;
    GpuPoolMap m_heads;
    UINT m_bytes;
    GpuPoolEntry* m_lruHead;
    GpuPoolEntry* m_lruTail;
};

CGpuBufferPool& GpuBufferPool()
{
    static CGpuBufferPool* s_pool = new CGpuBufferPool();
    return *s_pool;
}

ID3D11Buffer* TakeGpuBuffer(ID3D11DeviceContext* context, UINT bindFlags, UINT length)
{
    ID3D11Buffer* buffer = NULL;
    const GpuPoolKey key = { context, bindFlags, length };
    GpuBufferPool().Take(key, &buffer);
    return buffer;
}

void RecycleGpuBuffer(ID3D11DeviceContext* context, UINT bindFlags, UINT length,
                      ID3D11Buffer* buffer)
{
    const GpuPoolKey key = { context, bindFlags, length };
    GpuBufferPool().Put(key, buffer);
}
}

CD3D11Buffer::CD3D11Buffer()
    : m_context(NULL), m_buffer(NULL), m_bytes(NULL), m_length(0), m_bindFlags(0),
      m_lockedSize(0), m_format(D3DFMT_UNKNOWN), m_discarded(false), m_zeroFilled(false), m_fullLock(false)
{
}

CD3D11Buffer::~CD3D11Buffer()
{
    if (m_buffer)
    {
        if (m_bytes)
            RecycleGpuBuffer(m_context, m_bindFlags, m_length, m_buffer);
        else
            m_buffer->Release();
    }
    if (m_context) m_context->Release();
    if (m_bytes)
        FreeStaticBytes(m_bytes, m_length);
}

CD3D11Buffer* CD3D11Buffer::Create(ID3D11Device* device, UINT length, DWORD usage, UINT bind,
                                   D3DFORMAT format)
{
    if (!device || !length)
        return NULL;
    CD3D11Buffer* result = new CD3D11Buffer;
    result->m_length = length;
    result->m_format = format;
    result->m_bindFlags = bind;

    const bool dynamic = (usage & D3DUSAGE_DYNAMIC) != 0;
    if (dynamic)
    {
        D3D11_BUFFER_DESC desc = {};
        desc.ByteWidth = length;
        desc.Usage = D3D11_USAGE_DYNAMIC;
        desc.BindFlags = bind;
        desc.CPUAccessFlags = D3D11_CPU_ACCESS_WRITE;
        if (FAILED(device->CreateBuffer(&desc, NULL, &result->m_buffer)))
        {
            delete result;
            return NULL;
        }
    }
    else
    {
        result->m_bytes = AllocStaticBytes(length);
        if (!result->m_bytes)
        {
            delete result;
            return NULL;
        }
    }
    device->GetImmediateContext(&result->m_context);
    return result;
}

// The static GPU buffer is created or taken from the recycle pool here, the first time it is bound,
// with the system-memory copy as its contents. Until then nothing can observe it: the resource
// handle never left this class.
ID3D11Buffer* CD3D11Buffer::Realize() const
{
    if (!m_buffer && m_bytes && m_context)
    {
        // A whole-buffer lock is a caller overwrite; otherwise preserve the zeroed initial contents.
        if (!m_zeroFilled && !m_fullLock)
        {
            memset(m_bytes, 0, m_length);
            m_zeroFilled = true;
        }
        ID3D11Buffer* buffer = TakeGpuBuffer(m_context, m_bindFlags, m_length);
        if (buffer)
        {
            m_context->UpdateSubresource(buffer, 0, NULL, m_bytes, 0, 0);
            m_buffer = buffer;
        }
        else
        {
            D3D11_BUFFER_DESC desc = {};
            desc.ByteWidth = m_length;
            desc.Usage = D3D11_USAGE_DEFAULT;
            desc.BindFlags = m_bindFlags;
            const D3D11_SUBRESOURCE_DATA data = { m_bytes, 0, 0 };
            ID3D11Device* device = NULL;
            m_context->GetDevice(&device);
            if (device)
            {
                if (FAILED(device->CreateBuffer(&desc, &data, &m_buffer)))
                    m_buffer = NULL;
                device->Release();
            }
        }
    }
    return m_buffer;
}

CD3D11Buffer* CD3D11Buffer::CreateVertexBuffer(ID3D11Device* device, UINT length, DWORD usage)
{
    return Create(device, length, usage, D3D11_BIND_VERTEX_BUFFER, D3DFMT_UNKNOWN);
}

CD3D11Buffer* CD3D11Buffer::CreateIndexBuffer(ID3D11Device* device, UINT length, DWORD usage,
                                              D3DFORMAT format)
{
    if (format != D3DFMT_INDEX16 && format != D3DFMT_INDEX32)
        return NULL;
    return Create(device, length, usage, D3D11_BIND_INDEX_BUFFER, format);
}

void CD3D11Buffer::Release()
{
    delete this;
}

void CD3D11Buffer::ClearGpuPool()
{
    GpuBufferPool().Clear();
}

ID3D11Buffer* CD3D11Buffer::Resource() const
{
    return Realize();
}

HRESULT CD3D11Buffer::Lock(UINT offset, UINT size, void** data, DWORD flags)
{
    if (!data || m_lockedSize)
        return E_UNEXPECTED;
    if (offset >= m_length || size > m_length - offset)
        return E_INVALIDARG;
    if (!size)
        size = m_length - offset;

    if (m_bytes)
    {
        if (!m_zeroFilled && !m_fullLock)
        {
            if (offset == 0 && size == m_length)
                m_fullLock = true;
            else
            {
                // A partial first write keeps the zeroed initial contents for the rest.
                memset(m_bytes, 0, m_length);
                m_zeroFilled = true;
            }
        }
        *data = m_bytes + offset;
    }
    else
    {
        const D3D11_MAP map = (flags & D3DLOCK_DISCARD) || !m_discarded ? D3D11_MAP_WRITE_DISCARD
                                                                        : D3D11_MAP_WRITE_NO_OVERWRITE;
        D3D11_MAPPED_SUBRESOURCE mapped;
        HRESULT hr = m_context->Map(m_buffer, 0, map, 0, &mapped);
        if (FAILED(hr))
            return hr;
        m_discarded = true;
        *data = static_cast<BYTE*>(mapped.pData) + offset;
    }
    m_lockedSize = size;
    return S_OK;
}

HRESULT CD3D11Buffer::Unlock()
{
    if (!m_lockedSize)
        return E_UNEXPECTED;
    if (m_bytes)
    {
        // Not realized yet: the first bind creates the buffer from the current copy.
        if (m_buffer)
        {
            // The system-memory copy is always complete, and a full-buffer upload is faster than a
            // boxed partial UpdateSubresource on the tested driver.
            m_context->UpdateSubresource(m_buffer, 0, NULL, m_bytes, 0, 0);
        }
    }
    else
        m_context->Unmap(m_buffer, 0);
    m_lockedSize = 0;
    return S_OK;
}

HRESULT CD3D11Buffer::GetDesc(D3DINDEXBUFFER_DESC* desc) const
{
    if (!desc)
        return E_INVALIDARG;
    memset(desc, 0, sizeof(*desc));
    desc->Format = m_format;
    desc->Type = D3DRTYPE_INDEXBUFFER;
    desc->Size = m_length;
    return S_OK;
}
