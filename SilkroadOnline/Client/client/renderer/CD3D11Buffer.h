#pragma once

#include <windows.h>
#include <d3d9types.h>      // D3DFORMAT, and the D3DUSAGE_* / D3DLOCK_* bits the client passes
#include <d3d11.h>

// The D3D11 counterpart of the buffer operations in GfxBuffer.h. Not used by the game yet.
// D3DUSAGE_DYNAMIC buffers are mapped directly (D3DLOCK_DISCARD discards, any other lock must not
// overwrite what a queued draw reads, as the client's rings do not). The others keep a copy in system
// memory, so a lock sees the old bytes; the D3D11 buffer is created on the first bind from that copy,
// and later locks upload the updated copy on Unlock. Released system-memory copies and small D3D11
// buffers are recycled for later static buffers.
class CD3D11Buffer
{
public:
    static CD3D11Buffer* CreateVertexBuffer(ID3D11Device* device, UINT length, DWORD usage);
    static CD3D11Buffer* CreateIndexBuffer(ID3D11Device* device, UINT length, DWORD usage, D3DFORMAT format);
    void Release();
    static void ClearGpuPool();                        // release pooled GPU buffers on device shutdown

    // size 0 with offset 0 locks the whole buffer.
    HRESULT Lock(UINT offset, UINT size, void** data, DWORD flags);
    HRESULT Unlock();

    ID3D11Buffer* Resource() const;
    D3DFORMAT Format() const { return m_format; }       // index buffers
    UINT Length() const { return m_length; }
    HRESULT GetDesc(D3DINDEXBUFFER_DESC* desc) const;   // as IDirect3DIndexBuffer9

private:
    CD3D11Buffer();
    ~CD3D11Buffer();
    CD3D11Buffer(const CD3D11Buffer&);                  // not defined
    CD3D11Buffer& operator=(const CD3D11Buffer&);       // not defined

    static CD3D11Buffer* Create(ID3D11Device* device, UINT length, DWORD usage, UINT bind, D3DFORMAT format);
    ID3D11Buffer* Realize() const;

    ID3D11DeviceContext* m_context;
    mutable ID3D11Buffer* m_buffer;     // NULL until a static buffer is first bound
    BYTE* m_bytes;              // NULL for dynamic buffers
    UINT m_length;
    UINT m_bindFlags;
    UINT m_lockedSize;          // 0 = not locked
    D3DFORMAT m_format;
    bool m_discarded;           // a dynamic buffer has been mapped once
    mutable bool m_zeroFilled;  // the static system-memory copy has been zero-filled
    bool m_fullLock;            // a lock covered the whole static buffer (every byte overwritten)
};
