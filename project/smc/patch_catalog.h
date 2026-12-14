#pragma once

// Original vSRO188 VerData catalog. Group order and versions are wire data.
struct NativePatchGroup { const char* extension; const char* description; int version; };
static const NativePatchGroup kNativePatchGroups[] = {
    { ".ban", "Animation(*.ban)", 808529970 },
    { ".bmt", "Material(*.bmt)", 808529970 },
    { ".bms", "Mesh(*.bms)", 808530224 },
    { ".bsk", "Skeleton(*.bsk)", 808529969 },
    { ".bsr", "Resource(*.bsr)", 808529977 },
    { ".cpd", "Compound(*.cpd)", 808529969 },
    { ".efp", "Particle(*.efp)", 808464432 },
    { ".ddj", "Texture(*.ddj)", 825241648 },
    { ".m", "MapMesh(*.m)", 825241648 },
    { ".o", "MapObject(*.o)", 825241649 },
    { ".t", "MapTexture(*.t)", 825241649 },
    { ".ifo", "Map Info Files(*.ifo)", 0 },
    { ".mfo", "Map Project Info(*.mfo)", 0 },
    { ".nvm", "Nav Mesh File(*.nvm)", 825241648 },
    { ".2dt", "Nav Mesh File(*.2dt)", 825241648 },
    { ".skd", "Skill Data(*.skd)", 0 },
    { ".txt", "Text(*.txt)", 0 },
    { ".vsh", "Vertex Shader(*.vsh)", 0 },
    { ".psh", "Pixel Shader(*.psh)", 0 },
    { ".c", "Shader(*.c)", 0 },
    { ".wav", "Wave(*.wav)", 0 },
    { ".mp3", "Mp3(*.mp3)", 0 },
    { ".dll", "Dll(*.dll)", 0 },
    { ".exe", "Exe(*.exe)", 0 },
    { ".ttf", "True Type Font(*.ttf)", 0 },
    { ".pdb", "Program Debug Info(*.pdb)", 0 },
    { ".ogg", "Ogg File(*.ogg)", 0 },
    { ".dof", "Dungeon File(*.dof)", 808529969 },
    { ".o2", "MapObject(*.o2)", 825241649 },
    { ".dat", "Data File(*.dat)", 0 },
    { ".des", "NProtect DES File(*.des)", 0 },
    { ".ini", "NProtect INI File(*.ini)", 0 },
};
static const char* const kNativePatchPacks[] = { "data", "map", "media", "music", "particles" };
