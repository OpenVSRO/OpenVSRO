// VerData tables extracted from the original VerData.dll (0x86 build):
// the pak-name pointer table at VA 0x1000BA24 and the 32-entry extension
// table at VA 0x1000BA50 ({extension, description, version}).
#pragma once

static const char* const g_aszVerDataPakNames[5] =
{
    "Data",
    "Map",
    "Media",
    "Music",
    "Particles",
};

struct VERDATA_EXT_ENTRY
{
    const char* pszExt;
    const char* pszDescription;
    unsigned int nVersion;
};

static const VERDATA_EXT_ENTRY g_aVerDataExtTable[32] =
{
    { "ban", "Animation(*.ban)", 0x30313032 },
    { "bmt", "Material(*.bmt)", 0x30313032 },
    { "bms", "Mesh(*.bms)", 0x30313130 },
    { "bsk", "Skeleton(*.bsk)", 0x30313031 },
    { "bsr", "Resource(*.bsr)", 0x30313039 },
    { "cpd", "Compound(*.cpd)", 0x30313031 },
    { "efp", "Particle(*.efp)", 0x30303030 },
    { "ddj", "Texture(*.ddj)", 0x31303030 },
    { "m", "MapMesh(*.m)", 0x31303030 },
    { "o", "MapObject(*.o)", 0x31303031 },
    { "t", "MapTexture(*.t)", 0x31303031 },
    { "ifo", "Map Info Files(*.ifo)", 0x00000000 },
    { "mfo", "Map Project Info(*.mfo)", 0x00000000 },
    { "nvm", "Nav Mesh File(*.nvm)", 0x31303030 },
    { "2dt", "Nav Mesh File(*.2dt)", 0x31303030 },
    { "skd", "Skill Data(*.skd)", 0x00000000 },
    { "txt", "Text(*.txt)", 0x00000000 },
    { "vsh", "Vertex Shader(*.vsh)", 0x00000000 },
    { "psh", "Pixel Shader(*.psh)", 0x00000000 },
    { "c", "Shader(*.c)", 0x00000000 },
    { "wav", "Wave(*.wav)", 0x00000000 },
    { "mp3", "Mp3(*.mp3)", 0x00000000 },
    { "dll", "Dll(*.dll)", 0x00000000 },
    { "exe", "Exe(*.exe)", 0x00000000 },
    { "ttf", "True Type Font(*.ttf)", 0x00000000 },
    { "pdb", "Program Debug Info(*.pdb)", 0x00000000 },
    { "ogg", "Ogg File(*.ogg)", 0x00000000 },
    { "dof", "Dungeon File(*.dof)", 0x30313031 },
    { "o2", "MapObject(*.o2)", 0x31303031 },
    { "dat", "Data File(*.dat)", 0x00000000 },
    { "des", "NProtect DES File(*.des)", 0x00000000 },
    { "ini", "NProtect INI File(*.ini)", 0x00000000 },
};
