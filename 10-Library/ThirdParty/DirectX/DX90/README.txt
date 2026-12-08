DirectX 9.0 SDK (December 2002) headers
=======================================

Release   Microsoft DirectX 9.0 SDK, December 2002 (the first DirectX 9 SDK): D3D_SDK_VERSION 31,
          DIRECT3D_VERSION / DIRECTSOUND_VERSION 0x0900. D3DX is the static d3dx9.lib of this SDK
          (no d3dx9_xx.dll yet).
Source    dx9sdk.exe (233197112 bytes, MD5 ca95dc68b0b97439ba74767d3fa34201, SHA-1
          267880280b82bae7d399fc2e15f9eaf182328380, SHA-256
          3825dec89efddf2501a66d50ccddc92030b5f9c9b207f9ade4c15ae16292a20a) from the Internet Archive
          item "dx9sdk" (https://archive.org/details/dx9sdk, published 2002-12-19). Microsoft no
          longer serves this release. MD5 and SHA-1 match the item's file record. Extracted with 7-Zip
          (no installer run); the headers are copied unchanged from its Include folder (CRLF kept:
          the repository's .gitattributes marks this folder -text).
License   DirectX SDK EULA.txt and "directx redist.txt" of the same package (Doc\DirectXEULAs), copied
          next to this file. The headers are Microsoft code under that EULA.

Files     d3d9.h d3d9types.h d3d9caps.h, d3dx9.h d3dx9anim.h d3dx9core.h d3dx9effect.h d3dx9math.h
          d3dx9math.inl d3dx9mesh.h d3dx9shader.h d3dx9shape.h d3dx9tex.h, dxfile.h (included by
          d3dx9mesh.h), ddraw.h, dsound.h. No libraries: client_lib is a static library; the exe link
          adds them later.
Used by   the client build only (Makefile CL_DEFS /IThirdParty\DirectX\DX90\Include); the servers do
          not include DirectX.

Release of the original client
------------------------------
sro_client.exe imports d3d9.dll (Direct3DCreate9), DDRAW.dll (DirectDrawCreateEx) and DSOUND.dll
(ordinal 11, DirectSoundCreate8); it has no d3dx9_xx.dll import: D3DX is the static d3dx9.lib of a
pre-DLL SDK (D3DX code and strings in .text / .rdata: "D3DX9 Shader Compiler", "D3DX9 Shader
Assembler", the D3DX registry values "DisableD3DXPSGP" / "D3DXDoNotMute", the shader profile table
vs_1_0..vs_3_sw / ps_1_0..ps_3_sw / tx_1_0, "asm_fragment"). All three Direct3DCreate9 calls
(0xB8DA68, 0xBAE3FE, 0xBB1E35) push 0x1F = 31, the D3D_SDK_VERSION of the DirectX 9.0 / 9.0a / 9.0b
headers (9.0c defines 32). The D3D sample framework in the client (CD3DApplication, D3DEnumeration
with CArrayList, "Software\Microsoft\DirectX SDK") is the pre-DXUT one of these SDKs. The profile
table has no ps_2_a / vs_2_a (added in 9.0a) and the compiler banner carries no version number: the
December 2002 DirectX 9.0 SDK.
