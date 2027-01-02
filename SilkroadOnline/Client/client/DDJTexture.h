#pragma once

#include "client/renderer/GfxTypes.h"
#include <windows.h>
#include <d3d9.h>                   // IDirect3DDevice9, IDirect3DTexture9
#include "BSLib/PoolStl.h"          // LString

class IFileManager;

// DDJTexture: the free functions of the DDJ texture translation unit (0xB8BCB0 .. 0xB8CDC0, beside
// CDDJMem / CDDJFile): the shared texture scratch buffer and the main-thread DDJ texture loaders.
// (The worker-thread twins are CTextureLoadingManager members.)

// 0x0110F5F4 / 0x0110F5F8: the texture scratch buffer (CGlobalObj's 4 MB block) and its size.
extern BYTE* g_pDDJScratchBuffer;
extern int   g_nDDJScratchBufferSize;

// 0xB8BCB0 (index SetScratchBuffer; CGlobalObj's constructor): publish the scratch buffer. pBuffer.
BYTE* SetScratchBuffer(BYTE* pBuffer, int nSize);
// 0xB8BCD0 / 0xB8BCE0 (inline accessors): the scratch buffer and its size.
inline BYTE* GetScratchBuffer()     { return g_pDDJScratchBuffer; }
inline int   GetScratchBufferSize() { return g_nDDJScratchBufferSize; }

// 0xB8BCF0 (index CreateDirect3DTexture): pDevice->CreateTexture(nWidth, nHeight, nLevels, 0, format,
// pool); NULL on failure.
GfxTexture* CreateDirect3DTexture(GfxDevice* pDevice, UINT nWidth, UINT nHeight, UINT nLevels,
                                         D3DFORMAT format, D3DPOOL pool);
// 0xB8C310 (index LoadTextureFromStream): the texture of the DDJ record (SDDJRecord) at hFile's
// position, read into the texture scratch buffer: bFlag creates a plain texture with D3DX's defaults,
// otherwise the image's size, mip levels and format in the managed pool; volume and cube images give
// those textures. NULL on failure (on dx9, a message box when D3DX cannot read the image; on dx11
// the DDS is validated by CD3D11Texture).
GfxTexture* CreateTextureFromDDJStream(GfxDevice* pDevice, IFileManager* pFM, HANDLE hFile,
                                              BOOL bFlag);
// 0xB8C740 (index LoadJmxDdjTextureFromFileSystem; CGame's media / particle texture callbacks,
// CTextureRuntime::LoadSync): open strPath of pFM, check the "JMXV" magic of the 12-byte header and
// build the texture from the rest. NULL when the file cannot be opened, is not a JMXV file or cannot
// be loaded.
GfxTexture* LoadJmxDdjTextureFromFileSystem(GfxDevice* pDevice, IFileManager* pFM,
                                                   const LString& strPath, BOOL bFlag);
