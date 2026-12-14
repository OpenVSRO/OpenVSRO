#pragma once

#include <windows.h>
#include <stddef.h>
#include <d3d9.h>
#include <d3dx9tex.h>        // D3DXIMAGE_INFO
#include "BSLib/PoolStl.h"   // LString : the client's pooled (allocator_nonthread) std::string

// CDDJFile (RTTI .?AVCDDJFile@@, vftable 0x00E08904). Root class, no base. One virtual slot (the
// scalar deleting destructor). A DDJ texture file loaded through D3DX for one-off texture work (the
// caller builds a CDDJD3D device first and passes its device and the window to the constructor).
// sizeof 0x50 (the caller's stack frame of CDDJFile + CDDJD3D at 0xB8CA20 holds it as 80 bytes).
class CDDJFile
{
public:
    // 0x00B8C8E0: default construct - empty string, no device or window, a DXT1 2D texture image info.
    CDDJFile();
    // 0x00B8C990: stores the device at +0x24 and the window at +0x20.
    CDDJFile(IDirect3DDevice9* pDevice, HWND hWnd);
    // 0x00B8EAD0 (scalar deleting destructor 0x00B8C970): release both textures and reset the name to
    // empty.
    virtual ~CDDJFile();

    // 0x00B8D600: zero the two texture pointers and +0x44; returns 0.
    int InitializeResourceState();

    // 0x00B8DCE0: the pixel format of level 0 of pTexture (a volume texture when the image has a depth,
    // a cube texture when the cube flag is set, a 2D texture otherwise).
    D3DFORMAT GetTextureFormat(IDirect3DBaseTexture9* pTexture);
    // 0x00B8DDC0: copies every mip level of pSrc into pDst with D3DX (cube: the face given; volume: the
    // volume levels; 2D: the surface levels). Always 0.
    int CopyTextureLevels(D3DCUBEMAP_FACES face, IDirect3DBaseTexture9* pSrc, IDirect3DBaseTexture9* pDst);
    // 0x00B8EB60: reads a .ddj (20 byte "JMXV" header skipped) or .dds file into the shared scratch
    // buffer and creates the texture of its resource type (2D, volume or cube) on the device. FALSE (after
    // a message box) when the file cannot be read or D3DX refuses it.
    BOOL LoadFromFile(const char* pszFileName);

public:
    LString                 m_name;             // +0x04  file name as given to LoadFromFile
    HWND                    m_hWnd;             // +0x20  owner of the message boxes
    IDirect3DDevice9*       m_pDevice;          // +0x24
    D3DXIMAGE_INFO          m_ImageInfo;        // +0x28  Width, Height, Depth, MipLevels, Format, ...
    DWORD                   m_dwCubeFlag;       // +0x44  nonzero for a cube texture (0xFE00 after load)
    IDirect3DBaseTexture9*  m_pTexture;         // +0x48  released and nulled by the destructor
    IDirect3DBaseTexture9*  m_pTexture2;        // +0x4C  released and nulled by the destructor
};

C_ASSERT(offsetof(CDDJFile, m_name) == (sizeof(void*) == 8 ? 8 : 0x04));
C_ASSERT(offsetof(CDDJFile, m_hWnd) == (sizeof(void*) == 8 ? 40 : 0x20));
C_ASSERT(offsetof(CDDJFile, m_pDevice) == (sizeof(void*) == 8 ? 48 : 0x24));
C_ASSERT(offsetof(CDDJFile, m_ImageInfo) == (sizeof(void*) == 8 ? 56 : 0x28));
C_ASSERT(offsetof(CDDJFile, m_dwCubeFlag)  == (sizeof(void*) == 8 ? 84 : 0x44));
C_ASSERT(offsetof(CDDJFile, m_pTexture) == (sizeof(void*) == 8 ? 88 : 0x48));
C_ASSERT(offsetof(CDDJFile, m_pTexture2) == (sizeof(void*) == 8 ? 96 : 0x4C));
C_ASSERT(sizeof(CDDJFile) == (sizeof(void*) == 8 ? 104 : 0x50));
