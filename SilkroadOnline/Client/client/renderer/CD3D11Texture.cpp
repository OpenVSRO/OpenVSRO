#include "CD3D11Texture.h"
#include "CD3D11Surface.h"
#include <d3d9.h>
#include <stdlib.h>
#include <string.h>
#include <functional>
#include <map>
#include <string>
#include <utility>
#include <vector>
#include <emmintrin.h>
#include <intrin.h>
#include <tmmintrin.h>

namespace
{
    bool MapFormat(D3DFORMAT format, DXGI_FORMAT* dxgi, UINT* blockSide, UINT* blockBytes)
    {
        *blockSide = 1;
        switch (format)
        {
        case D3DFMT_A8R8G8B8: *dxgi = DXGI_FORMAT_B8G8R8A8_UNORM; *blockBytes = 4; return true;
        case D3DFMT_X8R8G8B8: *dxgi = DXGI_FORMAT_B8G8R8X8_UNORM; *blockBytes = 4; return true;
        case D3DFMT_R5G6B5:  *dxgi = DXGI_FORMAT_B5G6R5_UNORM;  *blockBytes = 2; return true;
        // The remaining 16-bit colour formats need Windows 8 or later.
        case D3DFMT_A1R5G5B5: *dxgi = DXGI_FORMAT_B5G5R5A1_UNORM; *blockBytes = 2; return true;
        case D3DFMT_A4R4G4B4: *dxgi = DXGI_FORMAT_B4G4R4A4_UNORM; *blockBytes = 2; return true;
        case D3DFMT_V8U8:     *dxgi = DXGI_FORMAT_R8G8_SNORM;     *blockBytes = 2; return true;
        default: break;
        }
        *blockSide = 4;
        switch (format)
        {
        case D3DFMT_DXT1: *dxgi = DXGI_FORMAT_BC1_UNORM; *blockBytes = 8;  return true;
        case D3DFMT_DXT2:           // premultiplied alpha, sampled like DXT3
        case D3DFMT_DXT3: *dxgi = DXGI_FORMAT_BC2_UNORM; *blockBytes = 16; return true;
        case D3DFMT_DXT4:
        case D3DFMT_DXT5: *dxgi = DXGI_FORMAT_BC3_UNORM; *blockBytes = 16; return true;
        default: return false;
        }
    }

    // The DDS file header (after the "DDS " magic), as DWORDs.
    enum
    {
        DDS_SIZE = 0, DDS_HEIGHT = 2, DDS_WIDTH = 3, DDS_MIPCOUNT = 6,
        DDS_PF_FLAGS = 19, DDS_PF_FOURCC = 20, DDS_PF_BITS = 21,
        DDS_PF_RMASK = 22, DDS_PF_GMASK = 23, DDS_PF_BMASK = 24, DDS_PF_AMASK = 25,
        DDS_DEPTH = 5, DDS_CAPS2 = 27, DDS_HEADER_DWORDS = 31
    };
    const DWORD DDS_MAGIC = 0x20534444;             // "DDS "
    const DWORD DDPF_ALPHA_PIXELS = 0x1;
    const DWORD DDPF_FOURCC_FLAG = 0x4;
    const DWORD DDPF_PALETTEINDEXED8_FLAG = 0x20;
    const DWORD DDPF_RGB_FLAG = 0x40;
    const DWORD DDPF_BUMPDUDV = 0x80000;
    const DWORD DDS_CUBE = 0x200;
    const DWORD DDS_ALL_FACES = 0xfc00;
    const DWORD DDS_VOLUME = 0x200000;

    UINT ChainLength(UINT side)
    {
        UINT levels = 1;
        for (; side > 1; side >>= 1)
            ++levels;
        return levels;
    }

    UINT PowerOfTwo(UINT side)
    {
        UINT result = 1;
        while (result < side)
            result <<= 1;
        return result;
    }

    // Bilinear, texel centres to texel centres.
    void Stretch(const DWORD* from, UINT width, UINT height, DWORD* to, UINT wide, UINT high)
    {
        for (UINT y = 0; y < high; ++y)
        {
            float v = (y + 0.5f) * height / high - 0.5f;
            v = v < 0.0f ? 0.0f : v;
            const UINT y0 = static_cast<UINT>(v), y1 = y0 + 1 < height ? y0 + 1 : y0;
            const float fy = v - y0;
            for (UINT x = 0; x < wide; ++x)
            {
                float u = (x + 0.5f) * width / wide - 0.5f;
                u = u < 0.0f ? 0.0f : u;
                const UINT x0 = static_cast<UINT>(u), x1 = x0 + 1 < width ? x0 + 1 : x0;
                const float fx = u - x0;
                DWORD result = 0;
                for (int shift = 0; shift < 32; shift += 8)
                {
                    const float top = ((from[y0 * width + x0] >> shift) & 0xff) * (1.0f - fx) +
                                      ((from[y0 * width + x1] >> shift) & 0xff) * fx;
                    const float bottom = ((from[y1 * width + x0] >> shift) & 0xff) * (1.0f - fx) +
                                         ((from[y1 * width + x1] >> shift) & 0xff) * fx;
                    result |= static_cast<DWORD>(top * (1.0f - fy) + bottom * fy + 0.5f) << shift;
                }
                to[y * wide + x] = result;
            }
        }
    }

    // Four-entry colour palette of a DXT block as A8R8G8B8. DXT1 three-colour mode leaves its
    // fourth entry transparent black; DXT2..5 palettes leave the alpha byte clear until it is ORed in.
    void BlockColors(const WORD c[2], bool alphaBlock, DWORD color[4])
    {
        const int r0 = c[0] >> 11, g0 = (c[0] >> 5) & 63, b0 = c[0] & 31;
        const int r1 = c[1] >> 11, g1 = (c[1] >> 5) & 63, b1 = c[1] & 31;
        const int cr0 = (r0 << 3) | (r0 >> 2), cg0 = (g0 << 2) | (g0 >> 4), cb0 = (b0 << 3) | (b0 >> 2);
        const int cr1 = (r1 << 3) | (r1 >> 2), cg1 = (g1 << 2) | (g1 >> 4), cb1 = (b1 << 3) | (b1 >> 2);
        const bool three = !alphaBlock && c[0] <= c[1];
        color[0] = (static_cast<DWORD>(cr0) << 16) | (static_cast<DWORD>(cg0) << 8) | cb0;
        color[1] = (static_cast<DWORD>(cr1) << 16) | (static_cast<DWORD>(cg1) << 8) | cb1;
        if (three)
        {
            color[2] = (static_cast<DWORD>((cr0 + cr1) / 2) << 16) |
                       (static_cast<DWORD>((cg0 + cg1) / 2) << 8) | ((cb0 + cb1) / 2);
            color[3] = 0;
        }
        else
        {
            color[2] = (static_cast<DWORD>((2 * cr0 + cr1) / 3) << 16) |
                       (static_cast<DWORD>((2 * cg0 + cg1) / 3) << 8) | ((2 * cb0 + cb1) / 3);
            color[3] = (static_cast<DWORD>((cr0 + 2 * cr1) / 3) << 16) |
                       (static_cast<DWORD>((cg0 + 2 * cg1) / 3) << 8) | ((cb0 + 2 * cb1) / 3);
        }
        if (!alphaBlock)
        {
            color[0] |= 0xFF000000;
            color[1] |= 0xFF000000;
            color[2] |= 0xFF000000;
            if (!three)
                color[3] |= 0xFF000000;
        }
    }

    // Lookup tables for the SSSE3 full-block path: one pshufb control row per 8-bit colour index
    // row, and two DXT2/3 alpha-only dwords per 8-bit alpha nibble pair.
    struct DecodeTables
    {
        __declspec(align(16)) BYTE shuffle[256][16];
        __declspec(align(16)) BYTE alpha[256][8];

        DecodeTables()
        {
            for (int b = 0; b < 256; ++b)
            {
                for (int p = 0; p < 4; ++p)
                {
                    const int index = (b >> (2 * p)) & 3;
                    for (int c = 0; c < 4; ++c)
                        shuffle[b][p * 4 + c] = static_cast<BYTE>(index * 4 + c);
                }
                memset(alpha[b], 0, sizeof(alpha[b]));
                alpha[b][3] = static_cast<BYTE>((b & 15) * 17);
                alpha[b][7] = static_cast<BYTE>((b >> 4) * 17);
            }
        }
    };

    const DecodeTables& Tables()
    {
        static const DecodeTables tables;
        return tables;
    }

    bool DetectSsse3()
    {
        int info[4];
        __cpuid(info, 1);
        return (info[2] & (1 << 9)) != 0;
    }

    bool HasSsse3()
    {
        static const bool supported = DetectSsse3();
        return supported;
    }

    // DXT1/2/3 images: full 4 x 4 blocks expand a whole row through one palette shuffle, edge
    // blocks keep the scalar bounds-checked path.
    void DecodeBlocksFast(const BYTE* from, D3DFORMAT format, UINT width, UINT height, DWORD* to)
    {
        const bool alphaBlock = format != D3DFMT_DXT1;
        const UINT blockBytes = alphaBlock ? 16 : 8;
        const DecodeTables& tables = Tables();
        for (UINT by = 0; by < height; by += 4)
        {
            const bool fullHeight = by + 4 <= height;
            for (UINT bx = 0; bx < width; bx += 4)
            {
                const BYTE* block = from;
                from += blockBytes;
                unsigned __int64 alphaBits = 0;
                if (alphaBlock)
                {
                    memcpy(&alphaBits, block, 8);
                    block += 8;
                }
                WORD c[2];
                DWORD indices;
                memcpy(c, block, 4);
                memcpy(&indices, block + 4, 4);
                DWORD color[4];
                BlockColors(c, alphaBlock, color);
                if (fullHeight && bx + 4 <= width)
                {
                    DWORD* dst = to + by * width + bx;
                    const __m128i palette = _mm_setr_epi32(color[0], color[1], color[2], color[3]);
                    if (!alphaBlock)
                    {
                        for (int row = 0; row < 4; ++row, dst += width)
                        {
                            const BYTE bits = static_cast<BYTE>(indices >> (8 * row));
                            const __m128i mask = _mm_load_si128(
                                reinterpret_cast<const __m128i*>(tables.shuffle[bits]));
                            _mm_storeu_si128(reinterpret_cast<__m128i*>(dst), _mm_shuffle_epi8(palette, mask));
                        }
                    }
                    else
                    {
                        for (int row = 0; row < 4; ++row, dst += width)
                        {
                            const BYTE bits = static_cast<BYTE>(indices >> (8 * row));
                            const __m128i mask = _mm_load_si128(
                                reinterpret_cast<const __m128i*>(tables.shuffle[bits]));
                            __m128i pixel = _mm_shuffle_epi8(palette, mask);
                            const unsigned rowBits = static_cast<unsigned>(alphaBits >> (16 * row)) & 0xffff;
                            const __m128i low = _mm_loadl_epi64(
                                reinterpret_cast<const __m128i*>(tables.alpha[rowBits & 0xff]));
                            const __m128i high = _mm_loadl_epi64(
                                reinterpret_cast<const __m128i*>(tables.alpha[rowBits >> 8]));
                            pixel = _mm_or_si128(pixel, _mm_unpacklo_epi64(low, high));
                            _mm_storeu_si128(reinterpret_cast<__m128i*>(dst), pixel);
                        }
                    }
                }
                else
                {
                    for (UINT i = 0; i < 16; ++i)
                    {
                        const UINT x = bx + i % 4, y = by + i / 4;
                        if (x >= width || y >= height)
                            continue;
                        DWORD value = color[(indices >> (2 * i)) & 3];
                        if (alphaBlock)
                            value |= (static_cast<DWORD>((alphaBits >> (4 * i)) & 15) * 17) << 24;
                        to[y * width + x] = value;
                    }
                }
            }
        }
    }

    // A DXT1..5 image as A8R8G8B8.
    void DecodeBlocks(const BYTE* from, D3DFORMAT format, UINT width, UINT height, DWORD* to)
    {
        if ((format == D3DFMT_DXT1 || format == D3DFMT_DXT2 || format == D3DFMT_DXT3) && HasSsse3())
        {
            DecodeBlocksFast(from, format, width, height, to);
            return;
        }
        const bool alphaBlock = format != D3DFMT_DXT1;
        const bool ramp = format == D3DFMT_DXT4 || format == D3DFMT_DXT5;
        const UINT blockBytes = alphaBlock ? 16 : 8;
        for (UINT by = 0; by < height; by += 4)
        {
            const bool fullHeight = by + 4 <= height;
            for (UINT bx = 0; bx < width; bx += 4)
            {
                const BYTE* block = from;
                from += blockBytes;
                unsigned __int64 alphaBits = 0;
                DWORD alpha8[8];            // DXT4/5 ramp entries, shifted into place
                if (alphaBlock)
                {
                    memcpy(&alphaBits, block, 8);
                    if (ramp)
                    {
                        BYTE a[8] = { block[0], block[1] };
                        for (int i = 2; i < 8; ++i)
                            a[i] = a[0] > a[1] ? static_cast<BYTE>(((8 - i) * a[0] + (i - 1) * a[1]) / 7)
                                 : i < 6 ? static_cast<BYTE>(((6 - i) * a[0] + (i - 1) * a[1]) / 5)
                                 : i == 6 ? 0 : 255;
                        for (int i = 0; i < 8; ++i)
                            alpha8[i] = static_cast<DWORD>(a[i]) << 24;
                    }
                    block += 8;
                }
                WORD c[2];
                DWORD indices;
                memcpy(c, block, 4);
                memcpy(&indices, block + 4, 4);
                DWORD color[4];
                BlockColors(c, alphaBlock, color);
                if (fullHeight && bx + 4 <= width)
                {
                    DWORD* dst = to + by * width + bx;
                    if (!alphaBlock)
                    {
                        for (int row = 0; row < 4; ++row, dst += width)
                        {
                            const DWORD bits = indices >> (8 * row);
                            dst[0] = color[bits & 3];
                            dst[1] = color[(bits >> 2) & 3];
                            dst[2] = color[(bits >> 4) & 3];
                            dst[3] = color[(bits >> 6) & 3];
                        }
                    }
                    else if (!ramp)
                    {
                        for (int row = 0; row < 4; ++row, dst += width)
                        {
                            const unsigned rowBits = static_cast<unsigned>(alphaBits >> (16 * row)) & 0xffff;
                            const DWORD bits = indices >> (8 * row);
                            dst[0] = color[bits & 3] | ((rowBits & 0xf) * 17u << 24);
                            dst[1] = color[(bits >> 2) & 3] | (((rowBits >> 4) & 0xf) * 17u << 24);
                            dst[2] = color[(bits >> 4) & 3] | (((rowBits >> 8) & 0xf) * 17u << 24);
                            dst[3] = color[(bits >> 6) & 3] | (((rowBits >> 12) & 0xf) * 17u << 24);
                        }
                    }
                    else
                    {
                        for (int row = 0; row < 4; ++row, dst += width)
                        {
                            const unsigned __int64 rb = alphaBits >> (16 + 12 * row);
                            const DWORD bits = indices >> (8 * row);
                            dst[0] = color[bits & 3] | alpha8[rb & 7];
                            dst[1] = color[(bits >> 2) & 3] | alpha8[(rb >> 3) & 7];
                            dst[2] = color[(bits >> 4) & 3] | alpha8[(rb >> 6) & 7];
                            dst[3] = color[(bits >> 6) & 3] | alpha8[(rb >> 9) & 7];
                        }
                    }
                }
                else
                {
                    for (UINT i = 0; i < 16; ++i)
                    {
                        const UINT x = bx + i % 4, y = by + i / 4;
                        if (x >= width || y >= height)
                            continue;
                        const DWORD bits = indices >> (2 * i);
                        DWORD value = color[bits & 3];
                        if (alphaBlock)
                        {
                            if (ramp)
                                value |= alpha8[(alphaBits >> (16 + 3 * i)) & 7];
                            else
                                value |= (static_cast<DWORD>((alphaBits >> (4 * i)) & 15) * 17) << 24;
                        }
                        to[y * width + x] = value;
                    }
                }
            }
        }
    }

    // A scratch target for DecodeBlocks, which writes every texel. One buffer is kept per thread:
    // a fresh vector per texture would zero-fill every byte and return its pages on destruction.
    DWORD* DecodeBuffer(size_t count)
    {
        struct Scratch
        {
            DWORD* data;
            size_t capacity;
            Scratch() : data(NULL), capacity(0) {}
            ~Scratch() { free(data); }
        };
        thread_local Scratch scratch;
        if (count > scratch.capacity)
        {
            free(scratch.data);
            scratch.data = static_cast<DWORD*>(malloc(count * sizeof(DWORD)));
            scratch.capacity = scratch.data ? count : 0;
        }
        return scratch.data;
    }

    // The next mip level of a 32-bit image: each texel the average of the four above (an odd side
    // repeats its last row or column).
    DWORD* HalfSize(const DWORD* image, UINT width, UINT height)
    {
        const UINT halfWidth = width > 1 ? width / 2 : 1;
        const UINT halfHeight = height > 1 ? height / 2 : 1;
        DWORD* result = static_cast<DWORD*>(malloc(static_cast<size_t>(halfWidth) * halfHeight * 4));
        if (!result)
            return NULL;
        for (UINT y = 0; y < halfHeight; ++y)
        {
            const UINT y0 = 2 * y, y1 = 2 * y + 1 < height ? 2 * y + 1 : y0;
            for (UINT x = 0; x < halfWidth; ++x)
            {
                const UINT x0 = 2 * x, x1 = 2 * x + 1 < width ? 2 * x + 1 : x0;
                const DWORD four[4] = { image[y0 * width + x0], image[y0 * width + x1],
                                        image[y1 * width + x0], image[y1 * width + x1] };
                DWORD texel = 0;
                for (int shift = 0; shift < 32; shift += 8)
                {
                    UINT sum = 2;
                    for (int i = 0; i < 4; ++i)
                        sum += (four[i] >> shift) & 0xff;
                    texel |= (sum / 4) << shift;
                }
                result[y * halfWidth + x] = texel;
            }
        }
        return result;
    }

    // The channel selected by mask, scaled to 8 bits.
    BYTE Channel(DWORD texel, DWORD mask)
    {
        if (!mask)
            return 0;
        DWORD shift = 0;
        while (!((mask >> shift) & 1))
            ++shift;
        const DWORD max = mask >> shift;
        return static_cast<BYTE>((static_cast<unsigned __int64>((texel & mask) >> shift) * 255 +
                                  max / 2) / max);
    }

    struct ChannelTable
    {
        BYTE value[256];
        DWORD shift;
    };

    // The 256-entry form of Channel() for masks that span at most 8 bits.
    bool BuildChannelTable(ChannelTable* table, DWORD mask)
    {
        memset(table->value, 0, sizeof(table->value));
        table->shift = 0;
        if (!mask)
            return true;
        while (!((mask >> table->shift) & 1))
            ++table->shift;
        const DWORD max = mask >> table->shift;
        if (max > 255)
            return false;
        for (DWORD v = 0; v <= max; ++v)
            table->value[v] = static_cast<BYTE>((v * 255 + max / 2) / max);
        return true;
    }

    // Expands 16-bit masked colour texels to A8R8G8B8/X8R8G8B8; false when Channel() is needed.
    bool Convert16Bit(const BYTE* from, size_t texels, DWORD r, DWORD g, DWORD b, DWORD a, DWORD* to)
    {
        ChannelTable table[4];
        if (!BuildChannelTable(&table[0], r) || !BuildChannelTable(&table[1], g) ||
            !BuildChannelTable(&table[2], b) || !BuildChannelTable(&table[3], a))
            return false;
        for (size_t i = 0; i < texels; ++i)
        {
            WORD texel;
            memcpy(&texel, from + i * 2, sizeof(texel));
            const DWORD alpha = a ? table[3].value[(texel & a) >> table[3].shift] : 0xff;
            to[i] = (alpha << 24) |
                    (static_cast<DWORD>(table[0].value[(texel & r) >> table[0].shift]) << 16) |
                    (static_cast<DWORD>(table[1].value[(texel & g) >> table[1].shift]) << 8) |
                    table[2].value[(texel & b) >> table[2].shift];
        }
        return true;
    }
}

namespace
{
    // Bounded cache of immutable 2D GPU textures keyed by packed record. The 128 KiB entry cap
    // keeps the repeated small textures; the 128 MiB budget holds the route working set without
    // LRU eviction churn. A wrapper that unlocks after a write detaches first (DetachShared).
    const size_t kSharedTextureBudgetBytes = 128u * 1024u * 1024u;
    const size_t kSharedTextureMaxEntryBytes = 128u * 1024u;

    struct SharedTextureKey
    {
        ID3D11Device* pDevice;
        const void* pOwner;
        std::string path;
        DWORD offset;
        UINT flags;
    };

    struct SharedTextureKeyView
    {
        ID3D11Device* pDevice;
        const void* pOwner;
        const char* path;
        DWORD offset;
        UINT flags;
    };

    struct SharedTextureKeyLess
    {
        typedef void is_transparent;

        bool operator()(const SharedTextureKey& a, const SharedTextureKey& b) const
        {
            if (a.pDevice != b.pDevice)
                return std::less<ID3D11Device*>()(a.pDevice, b.pDevice);
            if (a.pOwner != b.pOwner)
                return std::less<const void*>()(a.pOwner, b.pOwner);
            if (a.offset != b.offset)
                return a.offset < b.offset;
            if (a.flags != b.flags)
                return a.flags < b.flags;
            return a.path < b.path;
        }

        bool operator()(const SharedTextureKey& a, const SharedTextureKeyView& b) const
        {
            if (a.pDevice != b.pDevice)
                return std::less<ID3D11Device*>()(a.pDevice, b.pDevice);
            if (a.pOwner != b.pOwner)
                return std::less<const void*>()(a.pOwner, b.pOwner);
            if (a.offset != b.offset)
                return a.offset < b.offset;
            if (a.flags != b.flags)
                return a.flags < b.flags;
            return strcmp(a.path.c_str(), b.path) < 0;
        }

        bool operator()(const SharedTextureKeyView& a, const SharedTextureKey& b) const
        {
            if (a.pDevice != b.pDevice)
                return std::less<ID3D11Device*>()(a.pDevice, b.pDevice);
            if (a.pOwner != b.pOwner)
                return std::less<const void*>()(a.pOwner, b.pOwner);
            if (a.offset != b.offset)
                return a.offset < b.offset;
            if (a.flags != b.flags)
                return a.flags < b.flags;
            return strcmp(a.path, b.path.c_str()) < 0;
        }
    };

    struct SharedTextureEntry
    {
        ID3D11Texture2D* pTexture;
        ID3D11ShaderResourceView* pView;
        size_t gpuBytes;
        UINT width;
        UINT height;
        UINT levels;
        D3DFORMAT format;
        UINT blockSide;
        UINT blockBytes;
        UINT pitch;
        DXGI_FORMAT dxgi;
        ID3D11Device* pDevice;      // key fields, used to erase the map node on eviction
        const void* pOwner;
        const char* pPath;
        DWORD offset;
        UINT flags;
        SharedTextureEntry* pPrev;
        SharedTextureEntry* pNext;

        SharedTextureEntry()
            : pTexture(NULL), pView(NULL), gpuBytes(0), width(0), height(0), levels(0),
              format(D3DFMT_UNKNOWN), blockSide(1), blockBytes(0), pitch(0), dxgi(DXGI_FORMAT_UNKNOWN),
              pDevice(NULL), pOwner(NULL), pPath(NULL), offset(0), flags(0), pPrev(NULL), pNext(NULL)
        {
        }
    };

    typedef std::map<SharedTextureKey, SharedTextureEntry, SharedTextureKeyLess> SharedTextureMap;

    class CSharedTextureCache
    {
    public:
        CSharedTextureCache()
            : m_budgetBytes(kSharedTextureBudgetBytes), m_maxEntryBytes(kSharedTextureMaxEntryBytes),
              m_committedBytes(0), m_pHead(NULL), m_pTail(NULL)
        {
            InitializeCriticalSection(&m_cs);
        }

        bool TryGet(const SharedTextureKeyView& key, SharedTextureEntry* pOut)
        {
            EnterCriticalSection(&m_cs);
            SharedTextureMap::iterator it = m_entries.find(key);
            if (it == m_entries.end())
            {
                LeaveCriticalSection(&m_cs);
                return false;
            }
            SharedTextureEntry& entry = it->second;
            *pOut = entry;
            pOut->pPrev = pOut->pNext = NULL;
            pOut->pTexture->AddRef();
            pOut->pView->AddRef();
            if (entry.pPrev)
            {
                Unlink(&entry);
                PushFront(&entry);
            }
            LeaveCriticalSection(&m_cs);
            return true;
        }

        bool Insert(const SharedTextureKeyView& view, ID3D11Texture2D* pTexture,
                    ID3D11ShaderResourceView* pView, size_t gpuBytes, UINT width, UINT height,
                    UINT levels, D3DFORMAT format, UINT blockSide, UINT blockBytes, UINT pitch,
                    DXGI_FORMAT dxgi)
        {
            if (!pTexture || !pView || !view.pDevice || !view.path || gpuBytes == 0 ||
                gpuBytes > m_maxEntryBytes)
                return false;

            SharedTextureKey key;
            key.pDevice = view.pDevice;
            key.pOwner = view.pOwner;
            key.offset = view.offset;
            key.flags = view.flags;
            try
            {
                key.path.assign(view.path);
            }
            catch (...)
            {
                return false;
            }

            EnterCriticalSection(&m_cs);
            if (m_entries.find(view) != m_entries.end())
            {
                LeaveCriticalSection(&m_cs);
                return false;
            }
            SharedTextureEntry entry;
            entry.pTexture = pTexture;
            entry.pView = pView;
            entry.gpuBytes = gpuBytes;
            entry.width = width;
            entry.height = height;
            entry.levels = levels;
            entry.format = format;
            entry.blockSide = blockSide;
            entry.blockBytes = blockBytes;
            entry.pitch = pitch;
            entry.dxgi = dxgi;
            entry.pDevice = view.pDevice;
            entry.pOwner = view.pOwner;
            entry.offset = view.offset;
            entry.flags = view.flags;
            pTexture->AddRef();
            pView->AddRef();
            try
            {
                std::pair<SharedTextureMap::iterator, bool> inserted =
                    m_entries.emplace(std::move(key), entry);
                if (!inserted.second)
                {
                    pTexture->Release();
                    pView->Release();
                    LeaveCriticalSection(&m_cs);
                    return false;
                }
                SharedTextureEntry& stored = inserted.first->second;
                stored.pPath = inserted.first->first.path.c_str();
                PushFront(&stored);
            }
            catch (...)
            {
                pTexture->Release();
                pView->Release();
                LeaveCriticalSection(&m_cs);
                return false;
            }
            m_committedBytes += gpuBytes;
            while (m_committedBytes > m_budgetBytes && m_pTail)
                EvictTail();
            LeaveCriticalSection(&m_cs);
            return true;
        }

        void Clear()
        {
            EnterCriticalSection(&m_cs);
            SharedTextureEntry* entry = m_pHead;
            while (entry)
            {
                SharedTextureEntry* next = entry->pNext;
                entry->pTexture->Release();
                entry->pView->Release();
                entry = next;
            }
            m_entries.clear();
            m_pHead = NULL;
            m_pTail = NULL;
            m_committedBytes = 0;
            LeaveCriticalSection(&m_cs);
        }

    private:
        void PushFront(SharedTextureEntry* entry)
        {
            entry->pPrev = NULL;
            entry->pNext = m_pHead;
            if (m_pHead)
                m_pHead->pPrev = entry;
            else
                m_pTail = entry;
            m_pHead = entry;
        }

        void Unlink(SharedTextureEntry* entry)
        {
            if (entry->pPrev)
                entry->pPrev->pNext = entry->pNext;
            else
                m_pHead = entry->pNext;
            if (entry->pNext)
                entry->pNext->pPrev = entry->pPrev;
            else
                m_pTail = entry->pPrev;
            entry->pPrev = entry->pNext = NULL;
        }

        void EvictTail()
        {
            SharedTextureEntry* victim = m_pTail;
            Unlink(victim);
            const SharedTextureKeyView key = { victim->pDevice, victim->pOwner, victim->pPath,
                                               victim->offset, victim->flags };
            ID3D11Texture2D* pTexture = victim->pTexture;
            ID3D11ShaderResourceView* pView = victim->pView;
            const size_t gpuBytes = victim->gpuBytes;
            SharedTextureMap::iterator it = m_entries.find(key);
            if (it != m_entries.end())
                m_entries.erase(it);
            m_committedBytes -= gpuBytes;
            pTexture->Release();
            pView->Release();
        }

        CRITICAL_SECTION m_cs;
        SharedTextureMap m_entries;
        SharedTextureEntry* m_pHead;
        SharedTextureEntry* m_pTail;
        size_t m_budgetBytes;
        size_t m_maxEntryBytes;
        size_t m_committedBytes;
    };

    CSharedTextureCache& SharedTextureCache()
    {
        static CSharedTextureCache* s_pCache = new CSharedTextureCache();
        return *s_pCache;
    }

    bool MakeSharedTextureView(ID3D11Device* device, const CD3D11TextureShareKey* pShare,
                               bool fullMipChain, bool allowGpuMips, SharedTextureKeyView* pView)
    {
        if (!device || !pShare || !pShare->pszPath)
            return false;
        pView->pDevice = device;
        pView->pOwner = pShare->pOwner;
        pView->path = pShare->pszPath;
        pView->offset = pShare->dwOffset;
        pView->flags = (fullMipChain ? 1u : 0u) | (allowGpuMips ? 2u : 0u);
        return true;
    }

    size_t SharedTextureBytes(UINT width, UINT height, UINT levels, UINT blockSide, UINT blockBytes)
    {
        size_t total = 0;
        for (UINT level = 0; level < levels; ++level)
        {
            const UINT w = (width >> level) > 0 ? (width >> level) : 1;
            const UINT h = (height >> level) > 0 ? (height >> level) : 1;
            const UINT cols = (w + blockSide - 1) / blockSide;
            const UINT rows = (h + blockSide - 1) / blockSide;
            total += static_cast<size_t>(cols) * rows * blockBytes;
        }
        return total;
    }
}

CD3D11Texture::CD3D11Texture()
    : m_references(1), m_lod(0), m_context(NULL), m_texture(NULL), m_view(NULL), m_target(NULL), m_volume(NULL), m_is2D(true),
      m_lockOnDemand(false), m_sharedTexture(false), m_deferred(false), m_levels(0), m_bits(NULL), m_width(0), m_height(0),
      m_pitch(0), m_blockSide(1), m_blockBytes(0), m_format(D3DFMT_UNKNOWN), m_dxgi(DXGI_FORMAT_UNKNOWN), m_locked(false)
{
}

CD3D11Texture::~CD3D11Texture()
{
    if (m_view) m_view->Release();
    if (m_target) m_target->Release();
    if (m_volume) m_volume->Release();
    if (m_texture) m_texture->Release();
    if (m_context) m_context->Release();
    free(m_bits);
}

CD3D11Texture* CD3D11Texture::Create(ID3D11Device* device, UINT width, UINT height, UINT levels,
                                     D3DFORMAT format)
{
    DXGI_FORMAT dxgi;
    UINT blockSide, blockBytes;
    if (!device || !width || !height || !MapFormat(format, &dxgi, &blockSide, &blockBytes))
        return NULL;

    CD3D11Texture* result = new CD3D11Texture;
    result->m_width = width;
    result->m_height = height;
    result->m_format = format;
    result->m_dxgi = dxgi;
    result->m_blockSide = blockSide;
    result->m_blockBytes = blockBytes;
    result->m_pitch = (width + blockSide - 1) / blockSide * blockBytes;
    result->m_levels = levels;
    result->m_bits = static_cast<BYTE*>(
        calloc((height + blockSide - 1) / blockSide, result->m_pitch));
    if (!result->m_bits)
    {
        delete result;
        return NULL;
    }
    device->GetImmediateContext(&result->m_context);
    result->m_deferred = true;
    return result;
}

CD3D11Texture* CD3D11Texture::CreateRenderTarget(ID3D11Device* device, UINT width, UINT height,
                                                 D3DFORMAT format)
{
    DXGI_FORMAT dxgi;
    switch (format)
    {
    case D3DFMT_A8R8G8B8: dxgi = DXGI_FORMAT_B8G8R8A8_UNORM; break;
    case D3DFMT_X8R8G8B8: dxgi = DXGI_FORMAT_B8G8R8X8_UNORM; break;
    case D3DFMT_A1R5G5B5:
    case D3DFMT_X1R5G5B5: dxgi = DXGI_FORMAT_B5G5R5A1_UNORM; break;
    default: return NULL;
    }
    if (!device || !width || !height)
        return NULL;
    D3D11_TEXTURE2D_DESC desc = {};
    desc.Width = width;
    desc.Height = height;
    desc.MipLevels = desc.ArraySize = 1;
    desc.Format = dxgi;
    desc.SampleDesc.Count = 1;
    desc.BindFlags = D3D11_BIND_SHADER_RESOURCE | D3D11_BIND_RENDER_TARGET;

    CD3D11Texture* result = new CD3D11Texture;
    result->m_width = width;
    result->m_height = height;
    result->m_format = format;
    if (FAILED(device->CreateTexture2D(&desc, NULL, &result->m_texture)) ||
        FAILED(device->CreateShaderResourceView(result->m_texture, NULL, &result->m_view)) ||
        FAILED(device->CreateRenderTargetView(result->m_texture, NULL, &result->m_target)))
    {
        delete result;
        return NULL;
    }
    device->GetImmediateContext(&result->m_context);
    return result;
}

CD3D11Texture* CD3D11Texture::CreateFromDDS(ID3D11Device* device, const void* data, size_t size,
                                            bool fullMipChain, bool allowGpuMips,
                                            const CD3D11TextureShareKey* pShare)
{
    const size_t headerBytes = 4 + DDS_HEADER_DWORDS * 4;
    if (!device || !data || size < headerBytes)
        return NULL;
    DWORD magic, header[DDS_HEADER_DWORDS];
    memcpy(&magic, data, sizeof(magic));
    memcpy(header, static_cast<const BYTE*>(data) + 4, sizeof(header));
    if (magic != DDS_MAGIC || header[DDS_SIZE] != DDS_HEADER_DWORDS * 4)
        return NULL;

    const bool cube = (header[DDS_CAPS2] & DDS_CUBE) != 0;
    const bool volume = (header[DDS_CAPS2] & DDS_VOLUME) != 0;
    if (cube && (volume || (header[DDS_CAPS2] & DDS_ALL_FACES) != DDS_ALL_FACES))
        return NULL;
    UINT width = header[DDS_WIDTH];
    UINT height = header[DDS_HEIGHT];
    const UINT depth = volume ? header[DDS_DEPTH] : 1;
    const UINT limit = volume ? D3D11_REQ_TEXTURE3D_U_V_OR_W_DIMENSION : D3D11_REQ_TEXTURE2D_U_OR_V_DIMENSION;
    if (!width || !height || !depth || width > limit || height > limit || depth > limit ||
        (cube && width != height))
        return NULL;
    UINT fileLevels = header[DDS_MIPCOUNT] ? header[DDS_MIPCOUNT] : 1;
    UINT largest = width > height ? width : height;
    if (depth > largest)
        largest = depth;
    UINT fullChain = ChainLength(largest);
    if (fileLevels > fullChain)
        return NULL;

    const DWORD flags = header[DDS_PF_FLAGS];
    const DWORD r = header[DDS_PF_RMASK], g = header[DDS_PF_GMASK], b = header[DDS_PF_BMASK];
    const DWORD a = (flags & DDPF_ALPHA_PIXELS) ? header[DDS_PF_AMASK] : 0;
    const DWORD bits = header[DDS_PF_BITS];

    D3DFORMAT format = D3DFMT_UNKNOWN;
    UINT convertBytes = 0;          // source bytes per texel when it has to be converted
    bool palettized = false;
    if (flags & DDPF_FOURCC_FLAG)
        format = static_cast<D3DFORMAT>(header[DDS_PF_FOURCC]);
    else if ((flags & DDPF_PALETTEINDEXED8_FLAG) && bits == 8)
    {
        // D3DX expands an 8-bit palette image to X8R8G8B8, ignoring the palette alpha byte.
        format = D3DFMT_X8R8G8B8;
        convertBytes = 1;
        palettized = true;
    }
    else if ((flags & DDPF_BUMPDUDV) && bits == 16)
        format = D3DFMT_V8U8;
    else if (flags & DDPF_RGB_FLAG)
    {
        if (bits == 32 && r == 0x00ff0000 && g == 0x0000ff00 && b == 0x000000ff)
            format = a ? D3DFMT_A8R8G8B8 : D3DFMT_X8R8G8B8;
        else if (bits == 16 && r == 0xf800 && g == 0x07e0 && b == 0x001f && a == 0)
            format = D3DFMT_R5G6B5;
        else if (bits == 16 && r == 0x7c00 && g == 0x03e0 && b == 0x001f && a == 0x8000)
            format = D3DFMT_A1R5G5B5;
        else if (bits == 16 && r == 0x0f00 && g == 0x00f0 && b == 0x000f && a == 0xf000)
            format = D3DFMT_A4R4G4B4;
        else if (bits == 16 || bits == 24 || bits == 32)
        {
            format = a ? D3DFMT_A8R8G8B8 : D3DFMT_X8R8G8B8;
            convertBytes = bits / 8;
        }
    }

    // B5G6R5_UNORM has no GPU mip generation; a single-level 2D R5G6B5 image that needs its full
    // chain keeps the old expansion to X8R8G8B8 and generated mips.
    if (format == D3DFMT_R5G6B5 && fullMipChain && !cube && !volume && fileLevels == 1 &&
        fullChain > 1)
    {
        format = D3DFMT_X8R8G8B8;
        convertBytes = 2;
    }

    DXGI_FORMAT dxgi;
    UINT blockSide, blockBytes;
    if (!MapFormat(format, &dxgi, &blockSide, &blockBytes))
        return NULL;

    const size_t paletteBytes = palettized ? 256 * 4 : 0;
    if (size - headerBytes < paletteBytes)
        return NULL;
    DWORD palette[256];
    if (palettized)
    {
        const BYTE* entry = static_cast<const BYTE*>(data) + headerBytes;
        for (UINT i = 0; i < 256; ++i, entry += 4)
            palette[i] = 0xff000000u | (static_cast<DWORD>(entry[0]) << 16) |
                         (static_cast<DWORD>(entry[1]) << 8) | entry[2];
    }
    const BYTE* source = static_cast<const BYTE*>(data) + headerBytes + paletteBytes;
    size_t left = size - headerBytes - paletteBytes;

    SharedTextureKeyView cacheKey;
    const bool cacheable = !cube && !volume &&
        MakeSharedTextureView(device, pShare, fullMipChain, allowGpuMips, &cacheKey);
    if (cacheable)
    {
        SharedTextureEntry cached;
        if (SharedTextureCache().TryGet(cacheKey, &cached))
        {
            CD3D11Texture* result = new CD3D11Texture;
            result->m_width = cached.width;
            result->m_height = cached.height;
            result->m_format = cached.format;
            result->m_dxgi = cached.dxgi;
            result->m_blockSide = cached.blockSide;
            result->m_blockBytes = cached.blockBytes;
            result->m_pitch = cached.pitch;
            result->m_is2D = true;
            result->m_lockOnDemand = true;
            result->m_sharedTexture = true;
            result->m_texture = cached.pTexture;
            result->m_view = cached.pView;
            device->GetImmediateContext(&result->m_context);
            return result;
        }
    }
    // D3DX completes a DXT chain by decoding and compressing again; here the texture becomes
    // A8R8G8B8 instead.
    std::vector<DWORD> decoded;
    // D3DX's default loads also round a 2D image's sides up to powers of two and stretch it; the game
    // rejects a material texture without that (some are 252 wide, and a Niya Remains texture is
    // 248 x 256 with stored mips). D3DX rebuilds the chain from the stretched top level.
    const UINT wide = PowerOfTwo(width), high = PowerOfTwo(height);
    if (fullMipChain && !cube && !volume && (wide != width || high != height))
    {
        std::vector<DWORD> texels(static_cast<size_t>(width) * height);
        if (blockSide == 4)
        {
            if (static_cast<size_t>((width + 3) / 4) * ((height + 3) / 4) * blockBytes > left)
                return NULL;
            DecodeBlocks(source, format, width, height, &texels[0]);
            format = D3DFMT_A8R8G8B8;
        }
        else
        {
            const UINT bytes = convertBytes ? convertBytes : blockBytes;
            if ((!palettized && !(flags & DDPF_RGB_FLAG)) || texels.size() * bytes > left)
                return NULL;
            if (palettized)
            {
                for (size_t i = 0; i < texels.size(); ++i)
                    texels[i] = palette[source[i]];
            }
            else if (bytes != 2 || !Convert16Bit(source, texels.size(), r, g, b, a, &texels[0]))
            {
                const BYTE* from = source;
                for (size_t i = 0; i < texels.size(); ++i, from += bytes)
                {
                    DWORD texel = 0;
                    memcpy(&texel, from, bytes);
                    texels[i] = (a ? static_cast<DWORD>(Channel(texel, a)) << 24 : 0xff000000u) |
                                (Channel(texel, r) << 16) | (Channel(texel, g) << 8) | Channel(texel, b);
                }
            }
            format = a ? D3DFMT_A8R8G8B8 : D3DFMT_X8R8G8B8;
        }
        decoded.resize(static_cast<size_t>(wide) * high);
        Stretch(&texels[0], width, height, &decoded[0], wide, high);
        width = wide;
        height = high;
        fullChain = ChainLength(wide > high ? wide : high);
        convertBytes = 0;
        palettized = false;
        source = reinterpret_cast<const BYTE*>(&decoded[0]);
        left = decoded.size() * 4;
        fileLevels = 1;
        MapFormat(format, &dxgi, &blockSide, &blockBytes);
    }
    else if (fullMipChain && !cube && !volume && fileLevels == 1 && fullChain > 1 && blockSide == 4)
    {
        if (static_cast<size_t>((width + 3) / 4) * ((height + 3) / 4) * blockBytes > left)
            return NULL;
        const size_t count = static_cast<size_t>(width) * height;
        DWORD* pixels = DecodeBuffer(count);
        if (!pixels)
            return NULL;
        DecodeBlocks(source, format, width, height, pixels);
        source = reinterpret_cast<const BYTE*>(pixels);
        left = count * 4;
        format = D3DFMT_A8R8G8B8;
        MapFormat(format, &dxgi, &blockSide, &blockBytes);
    }
    const bool generate = fullMipChain && !cube && !volume && fileLevels == 1 &&
                          (format == D3DFMT_A8R8G8B8 || format == D3DFMT_X8R8G8B8);
    const UINT levels = generate ? fullChain : fileLevels;
    const UINT faces = cube ? 6 : 1;
    // GenerateMips covers every format this function expands a chain for, so the hardware builds
    // the levels after a single top-level upload instead of the CPU halving and uploading them all.
    // The loader thread leaves it off: it shares the immediate context with the render thread.
    const bool gpuMips = allowGpuMips && generate && levels > 1;
    const UINT uploadLevels = gpuMips ? 1 : levels;
    // A plain 2D upload whose subresources all come straight from the source data can be handed to
    // CreateTexture2D at creation instead of one UpdateSubresource per level.
    const bool direct = !volume && !cube && convertBytes == 0 && !(generate && levels > 1);
    std::vector<D3D11_SUBRESOURCE_DATA> initData;
    if (direct)
    {
        initData.resize(levels);
        const BYTE* p = source;
        size_t remain = left;
        for (UINT level = 0; level < levels; ++level)
        {
            const UINT levelWidth = width >> level ? width >> level : 1;
            const UINT levelHeight = height >> level ? height >> level : 1;
            const UINT columns = (levelWidth + blockSide - 1) / blockSide;
            const UINT rows = (levelHeight + blockSide - 1) / blockSide;
            const UINT pitch = columns * blockBytes;
            const size_t sourceBytes = static_cast<size_t>(pitch) * rows;
            if (sourceBytes > remain)
                return NULL;
            initData[level].pSysMem = p;
            initData[level].SysMemPitch = pitch;
            initData[level].SysMemSlicePitch = static_cast<UINT>(sourceBytes);
            p += sourceBytes;
            remain -= sourceBytes;
        }
    }

    CD3D11Texture* result = new CD3D11Texture;
    result->m_width = width;
    result->m_height = height;
    result->m_format = format;
    result->m_blockSide = blockSide;
    result->m_blockBytes = blockBytes;
    result->m_pitch = (width + blockSide - 1) / blockSide * blockBytes;
    result->m_is2D = !cube && !volume;
    // Only a plain 2D texture can be locked; its top level is read back on the first Lock.
    result->m_lockOnDemand = result->m_is2D;

    HRESULT hr;
    if (volume)
    {
        D3D11_TEXTURE3D_DESC desc = {};
        desc.Width = width;
        desc.Height = height;
        desc.Depth = depth;
        desc.MipLevels = levels;
        desc.Format = dxgi;
        desc.BindFlags = D3D11_BIND_SHADER_RESOURCE;
        hr = device->CreateTexture3D(&desc, NULL, &result->m_volume);
    }
    else
    {
        D3D11_TEXTURE2D_DESC desc = {};
        desc.Width = width;
        desc.Height = height;
        desc.MipLevels = levels;
        desc.ArraySize = faces;
        desc.Format = dxgi;
        desc.SampleDesc.Count = 1;
        desc.BindFlags = D3D11_BIND_SHADER_RESOURCE;
        desc.MiscFlags = cube ? D3D11_RESOURCE_MISC_TEXTURECUBE : 0;
        if (gpuMips)
        {
            desc.BindFlags |= D3D11_BIND_RENDER_TARGET;
            desc.MiscFlags |= D3D11_RESOURCE_MISC_GENERATE_MIPS;
        }
        hr = device->CreateTexture2D(&desc, direct ? &initData[0] : NULL, &result->m_texture);
    }
    ID3D11Resource* resource = volume ? static_cast<ID3D11Resource*>(result->m_volume)
                                      : static_cast<ID3D11Resource*>(result->m_texture);
    if (SUCCEEDED(hr))
        hr = device->CreateShaderResourceView(resource, NULL, &result->m_view);
    if (FAILED(hr))
    {
        delete result;
        return NULL;
    }
    device->GetImmediateContext(&result->m_context);

    DWORD* previous = NULL;         // the level above, while generating
    bool good = true;
    for (UINT face = 0; !direct && good && face < faces; ++face)
    {
        for (UINT level = 0; good && level < uploadLevels; ++level)
        {
            const UINT levelWidth = width >> level ? width >> level : 1;
            const UINT levelHeight = height >> level ? height >> level : 1;
            const UINT levelDepth = depth >> level ? depth >> level : 1;
            const UINT columns = (levelWidth + blockSide - 1) / blockSide;
            const UINT rows = (levelHeight + blockSide - 1) / blockSide;
            const UINT pitch = columns * blockBytes;
            const UINT slice = pitch * rows;
            const size_t texels = static_cast<size_t>(levelWidth) * levelHeight * levelDepth;

            const BYTE* upload = source;
            DWORD* made = NULL;
            if (level < fileLevels)
            {
                const size_t sourceBytes = convertBytes ? texels * convertBytes
                                                        : static_cast<size_t>(slice) * levelDepth;
                if (sourceBytes > left)
                {
                    good = false;
                    break;
                }
                if (convertBytes)
                {
                    made = static_cast<DWORD*>(malloc(texels * 4));
                    if (!made)
                    {
                        good = false;
                        break;
                    }
                    if (palettized)
                    {
                        for (size_t i = 0; i < texels; ++i)
                            made[i] = palette[source[i]];
                    }
                    else if (convertBytes != 2 || !Convert16Bit(source, texels, r, g, b, a, made))
                    {
                        const BYTE* from = source;
                        for (size_t i = 0; i < texels; ++i, from += convertBytes)
                        {
                            DWORD texel = 0;
                            memcpy(&texel, from, convertBytes);
                            made[i] = (a ? static_cast<DWORD>(Channel(texel, a)) << 24 : 0xff000000u) |
                                      (Channel(texel, r) << 16) | (Channel(texel, g) << 8) | Channel(texel, b);
                        }
                    }
                    upload = reinterpret_cast<const BYTE*>(made);
                }
                source += sourceBytes;
                left -= sourceBytes;
            }
            else
            {
                made = HalfSize(previous, width >> (level - 1) ? width >> (level - 1) : 1,
                                height >> (level - 1) ? height >> (level - 1) : 1);
                if (!made)
                {
                    good = false;
                    break;
                }
                upload = reinterpret_cast<const BYTE*>(made);
            }

            result->m_context->UpdateSubresource(resource, level + face * levels, NULL, upload, pitch, slice);
            if (!gpuMips && generate && level + 1 < levels)
            {
                DWORD* keep = static_cast<DWORD*>(malloc(slice));
                if (keep)
                    memcpy(keep, upload, slice);
                else
                    good = false;
                free(previous);
                previous = keep;
            }
            free(made);
        }
    }
    free(previous);
    if (!good)
    {
        result->Release();
        return NULL;
    }
    if (gpuMips)
        result->m_context->GenerateMips(result->m_view);
    if (cacheable)
    {
        const size_t gpuBytes = SharedTextureBytes(width, height, levels, blockSide, blockBytes);
        if (SharedTextureCache().Insert(cacheKey, result->m_texture, result->m_view, gpuBytes,
                                        width, height, levels, format, blockSide, blockBytes,
                                        result->m_pitch, dxgi))
            result->m_sharedTexture = true;
    }
    return result;
}

void CD3D11Texture::Release()
{
    if (!InterlockedDecrement(&m_references))
        delete this;
}

DWORD CD3D11Texture::GetLevelCount() const
{
    if (m_deferred && !m_texture)
    {
        if (m_levels)
            return m_levels;
        DWORD levels = 1;
        for (UINT size = m_width > m_height ? m_width : m_height; size > 1; size >>= 1)
            ++levels;
        return levels;
    }
    if (!m_texture)
        return 1;
    D3D11_TEXTURE2D_DESC desc;
    m_texture->GetDesc(&desc);
    return desc.MipLevels;
}

DWORD CD3D11Texture::SetLOD(DWORD lod)
{
    const DWORD old = m_lod;
    if (!Realize())
        return old;
    const DWORD levels = GetLevelCount();
    if (lod >= levels)
        lod = levels - 1;
    if (lod == m_lod || !m_texture || !m_view || !m_is2D)
        return old;
    // A view that starts at the level: draws that have the old one bound keep it.
    D3D11_SHADER_RESOURCE_VIEW_DESC desc;
    m_view->GetDesc(&desc);
    if (desc.ViewDimension != D3D11_SRV_DIMENSION_TEXTURE2D)
        return old;
    desc.Texture2D.MostDetailedMip = lod;
    desc.Texture2D.MipLevels = levels - lod;
    ID3D11Device* device = NULL;
    m_texture->GetDevice(&device);
    ID3D11ShaderResourceView* view = NULL;
    if (SUCCEEDED(device->CreateShaderResourceView(m_texture, &desc, &view)))
    {
        m_view->Release();
        m_view = view;
        m_lod = lod;
    }
    device->Release();
    return old;
}

HRESULT CD3D11Texture::GetLevelDesc(UINT level, D3DSURFACE_DESC* desc) const
{
    if (!desc || level >= GetLevelCount())
        return D3DERR_INVALIDCALL;
    memset(desc, 0, sizeof(*desc));
    desc->Format = m_format;
    desc->Type = D3DRTYPE_SURFACE;
    desc->Pool = D3DPOOL_MANAGED;
    desc->Width = max(1u, m_width >> level);
    desc->Height = max(1u, m_height >> level);
    return S_OK;
}

HRESULT CD3D11Texture::GetSurfaceLevel(UINT level, CD3D11Surface** surface)
{
    if (!surface || level)
        return D3DERR_INVALIDCALL;
    *surface = CD3D11Surface::OfTexture(this);
    return *surface ? S_OK : E_FAIL;
}

bool CD3D11Texture::EnsureBits()
{
    if (m_bits)
        return true;
    if (!m_texture || !m_context || !m_is2D)
        return false;
    // A GPU texture cannot be mapped: copy its top level into a staging texture and read that.
    D3D11_TEXTURE2D_DESC desc;
    m_texture->GetDesc(&desc);
    desc.MipLevels = 1;
    desc.ArraySize = 1;
    desc.Usage = D3D11_USAGE_STAGING;
    desc.BindFlags = 0;
    desc.CPUAccessFlags = D3D11_CPU_ACCESS_READ;
    desc.MiscFlags = 0;
    ID3D11Device* device = NULL;
    m_texture->GetDevice(&device);
    ID3D11Texture2D* staging = NULL;
    HRESULT hr = device ? device->CreateTexture2D(&desc, NULL, &staging) : E_FAIL;
    if (device)
        device->Release();
    if (FAILED(hr))
        return false;
    m_context->CopySubresourceRegion(staging, 0, 0, 0, 0, m_texture, 0, NULL);
    D3D11_MAPPED_SUBRESOURCE mapped;
    hr = m_context->Map(staging, 0, D3D11_MAP_READ, 0, &mapped);
    if (SUCCEEDED(hr))
    {
        const UINT rows = (m_height + m_blockSide - 1) / m_blockSide;
        m_bits = static_cast<BYTE*>(malloc(static_cast<size_t>(rows) * m_pitch));
        if (m_bits)
        {
            for (UINT y = 0; y < rows; ++y)
                memcpy(m_bits + y * m_pitch,
                       static_cast<const BYTE*>(mapped.pData) + y * mapped.RowPitch, m_pitch);
        }
        m_context->Unmap(staging, 0);
    }
    staging->Release();
    return m_bits != NULL;
}

HRESULT CD3D11Texture::LockRect(UINT level, D3DLOCKED_RECT* locked, const RECT* rect, DWORD)
{
    return level ? D3DERR_INVALIDCALL : Lock(locked, rect);
}

HRESULT CD3D11Texture::UnlockRect(UINT level)
{
    return level ? D3DERR_INVALIDCALL : Unlock();
}

HRESULT CD3D11Texture::Lock(D3DLOCKED_RECT* locked, const RECT* rect)
{
    if (!locked || m_locked || (!m_bits && !m_lockOnDemand))
        return E_UNEXPECTED;
    // Only the origin of the rect matters: the whole level is uploaded on Unlock. (The font code
    // passes a width as rect->right, which D3D9 accepts.)
    LONG left = rect ? rect->left : 0;
    LONG top = rect ? rect->top : 0;
    if (left < 0 || top < 0 || static_cast<UINT>(left) >= m_width ||
        static_cast<UINT>(top) >= m_height || left % m_blockSide || top % m_blockSide)
        return E_INVALIDARG;
    if (!m_bits && !EnsureBits())
        return E_UNEXPECTED;
    locked->Pitch = m_pitch;
    locked->pBits = m_bits + top / m_blockSide * m_pitch + left / m_blockSide * m_blockBytes;
    m_locked = true;
    return S_OK;
}

// An empty texture is created on the GPU on its first use, with everything written to the
// system-memory copy so far as its contents. Until then nothing can observe it: the resource handle
// never left this class.
bool CD3D11Texture::Realize() const
{
    if (!m_deferred || m_texture)
        return m_texture != NULL;
    if (!m_bits || !m_context)
        return false;
    D3D11_TEXTURE2D_DESC desc = {};
    desc.Width = m_width;
    desc.Height = m_height;
    desc.MipLevels = m_levels;
    desc.ArraySize = 1;
    desc.Format = m_dxgi;
    desc.SampleDesc.Count = 1;
    desc.Usage = D3D11_USAGE_DEFAULT;
    desc.BindFlags = D3D11_BIND_SHADER_RESOURCE;
    ID3D11Device* device = NULL;
    m_context->GetDevice(&device);
    ID3D11Texture2D* texture = NULL;
    ID3D11ShaderResourceView* view = NULL;
    HRESULT hr = device ? device->CreateTexture2D(&desc, NULL, &texture) : E_FAIL;
    if (SUCCEEDED(hr) && texture)
        hr = device->CreateShaderResourceView(texture, NULL, &view);
    if (device)
        device->Release();
    if (FAILED(hr) || !texture || !view)
    {
        if (view) view->Release();
        if (texture) texture->Release();
        return false;
    }
    m_texture = texture;
    m_view = view;
    // The copy holds the current texels: the initial zeros if never locked, or the last Unlock.
    m_context->UpdateSubresource(m_texture, 0, NULL, m_bits, m_pitch, 0);
    return true;
}

ID3D11Texture2D* CD3D11Texture::Resource() const
{
    Realize();
    return m_texture;
}

ID3D11ShaderResourceView* CD3D11Texture::View() const
{
    Realize();
    return m_view;
}

bool CD3D11Texture::DetachShared()
{
    if (!m_texture || !m_context || !m_bits)
        return false;
    D3D11_TEXTURE2D_DESC desc;
    m_texture->GetDesc(&desc);
    ID3D11Device* device = NULL;
    m_texture->GetDevice(&device);
    if (!device)
        return false;
    ID3D11Texture2D* texture = NULL;
    HRESULT hr = device->CreateTexture2D(&desc, NULL, &texture);
    if (SUCCEEDED(hr) && texture)
    {
        m_context->CopyResource(texture, m_texture);
        m_context->UpdateSubresource(texture, 0, NULL, m_bits, m_pitch, 0);
        ID3D11ShaderResourceView* view = NULL;
        if (m_lod == 0)
            hr = device->CreateShaderResourceView(texture, NULL, &view);
        else
        {
            D3D11_SHADER_RESOURCE_VIEW_DESC viewDesc = {};
            viewDesc.Format = desc.Format;
            viewDesc.ViewDimension = D3D11_SRV_DIMENSION_TEXTURE2D;
            viewDesc.Texture2D.MostDetailedMip = m_lod;
            viewDesc.Texture2D.MipLevels = desc.MipLevels > m_lod ? desc.MipLevels - m_lod : 1;
            hr = device->CreateShaderResourceView(texture, &viewDesc, &view);
        }
        if (SUCCEEDED(hr) && view)
        {
            if (m_view)
                m_view->Release();
            m_texture->Release();
            m_texture = texture;
            m_view = view;
            m_sharedTexture = false;
            device->Release();
            return true;
        }
        if (view)
            view->Release();
        texture->Release();
    }
    device->Release();
    return false;
}

HRESULT CD3D11Texture::Unlock()
{
    if (!m_locked)
        return E_UNEXPECTED;
    // A deferred texture uploads its copy once when first used.
    if (m_texture)
    {
        // A shared DDS texture becomes private before this write so other holders keep the
        // published contents.
        if (m_sharedTexture && !DetachShared())
        {
            m_locked = false;
            return E_FAIL;
        }
        m_context->UpdateSubresource(m_texture, 0, NULL, m_bits, m_pitch, 0);
    }
    m_locked = false;
    return S_OK;
}

void CD3D11Texture::ClearSharedCache()
{
    SharedTextureCache().Clear();
}
