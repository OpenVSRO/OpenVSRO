#include "ModDataFactory.h"
#include "EngineCommon/MemPool.h"   // CMemPool<tag,T,count,flag>: the modifier-data pools
#include <new>                      // placement new (CMemPool::New)
#include "ModDataMtrl.h"
#include "ModDataTexAni.h"
#include "ModDataMultiTex.h"
#include "ModDataMultiTexRev.h"
#include "ModDataParticle.h"
#include "ModDataEnvMap.h"
#include "ModDataBumpEnv.h"
#include "ModDataSound.h"
#include "ModDataDyVertex.h"
#include "ModDataDyJoint.h"
#include "ModDataDyLattice.h"
#include "ModDataProgEquipPow.h"

// The modifier-data pools (static initialisers 0xD798D0..0xD79BB0, destroyed at exit by 0xD7E810..0xD7E8C0).
CMemPool<0x5330303032350000ui64, ModDataMtrl,         1000, 1> g_modDataMtrlPool;           // 0x1113B18 "S00025"
CMemPool<0x5330303032360000ui64, ModDataTexAni,       1000, 1> g_modDataTexAniPool;         // 0x1113B70 "S00026"
CMemPool<0x5330303032370000ui64, ModDataMultiTex,     1000, 1> g_modDataMultiTexPool;       // 0x1113BC8 "S00027"
CMemPool<0x5330303032380000ui64, ModDataMultiTexRev,  1000, 1> g_modDataMultiTexRevPool;    // 0x1113C20 "S00028"
CMemPool<0x5330303032390000ui64, ModDataParticle,     1000, 1> g_modDataParticlePool;       // 0x1113C78 "S00029"
CMemPool<0x5330303033300000ui64, ModDataEnvMap,       1000, 1> g_modDataEnvMapPool;         // 0x1113CD0 "S00030"
CMemPool<0x5330303033310000ui64, ModDataBumpEnv,      1000, 1> g_modDataBumpEnvPool;        // 0x1113D28 "S00031"
CMemPool<0x5330303033320000ui64, ModDataSound,        1000, 1> g_modDataSoundPool;          // 0x1113D80 "S00032"
CMemPool<0x5330303033330000ui64, ModDataDyVertex,     1000, 1> g_modDataDyVertexPool;       // 0x1113DD8 "S00033"
CMemPool<0x5330303033340000ui64, ModDataDyJoint,      1000, 1> g_modDataDyJointPool;        // 0x1113E30 "S00034"
CMemPool<0x5330303033350000ui64, ModDataDyLattice,    1000, 1> g_modDataDyLatticePool;      // 0x1113E88 "S00035"
CMemPool<0x5330303033360000ui64, ModDataProgEquipPow, 1000, 1> g_modDataProgEquipPowPool;   // 0x1113EE0 "S00036"


// 0xC0B460
IModData* CreateModData(int nClassId)
{
    const WORD wCategory = HIWORD(nClassId);
    const WORD wVariant = LOWORD(nClassId);
    switch (wCategory)
    {
    case 0:
        return wVariant == 0 ? g_modDataMtrlPool.New() : NULL;         // 0xC0A520
    case 1:
        if (wVariant == 0) return g_modDataTexAniPool.New();           // ctor 0xC04330
        if (wVariant == 1) return g_modDataMultiTexPool.New();
        if (wVariant == 2) return g_modDataMultiTexRevPool.New();
        return NULL;
    case 3:
        return wVariant == 0 ? g_modDataParticlePool.New() : NULL;     // 0xC0AF10
    case 4:
        if (wVariant == 0) return g_modDataEnvMapPool.New();
        if (wVariant == 1) return g_modDataBumpEnvPool.New();            // 0xC0A590
        return NULL;
    case 5:
        return wVariant == 0 ? g_modDataSoundPool.New() : NULL;        // 0xC0B3F0
    case 6:
        if (wVariant == 0) return g_modDataDyVertexPool.New();
        if (wVariant == 1) return g_modDataDyJointPool.New();
        if (wVariant == 2) return g_modDataDyLatticePool.New();
        return NULL;
    case 7:
        return wVariant == 0 ? g_modDataProgEquipPowPool.New() : NULL;
    default:
        return NULL;   // category 2 has no modifier data
    }
}

// 0xC061E0
void DestroyModData(IModData* pMod)
{
    const WORD wCategory = HIWORD(pMod->m_header);
    const WORD wVariant = LOWORD(pMod->m_header);
    switch (wCategory)
    {
    case 0:
        if (wVariant == 0) g_modDataMtrlPool.Delete(static_cast<ModDataMtrl*>(pMod));                    // 0xC04B60
        break;
    case 1:
        if (wVariant == 0) g_modDataTexAniPool.Delete(static_cast<ModDataTexAni*>(pMod));                // 0xC04C60
        else if (wVariant == 1) g_modDataMultiTexPool.Delete(static_cast<ModDataMultiTex*>(pMod));       // 0xC04D60
        else if (wVariant == 2) g_modDataMultiTexRevPool.Delete(static_cast<ModDataMultiTexRev*>(pMod)); // 0xC04E60
        break;
    case 3:
        if (wVariant == 0) g_modDataParticlePool.Delete(static_cast<ModDataParticle*>(pMod));            // 0xC04F60
        break;
    case 4:
        if (wVariant == 0) g_modDataEnvMapPool.Delete(static_cast<ModDataEnvMap*>(pMod));                // 0xC05060
        else if (wVariant == 1) g_modDataBumpEnvPool.Delete(static_cast<ModDataBumpEnv*>(pMod));       // 0xC05160
        break;
    case 5:
        if (wVariant == 0) g_modDataSoundPool.Delete(static_cast<ModDataSound*>(pMod));                  // 0xC05260
        break;
    case 6:
        if (wVariant == 0) g_modDataDyVertexPool.Delete(static_cast<ModDataDyVertex*>(pMod));            // 0xC05360
        else if (wVariant == 1) g_modDataDyJointPool.Delete(static_cast<ModDataDyJoint*>(pMod));         // 0xC05460
        else if (wVariant == 2) g_modDataDyLatticePool.Delete(static_cast<ModDataDyLattice*>(pMod));     // 0xC05560
        break;
    case 7:
        if (wVariant == 0) g_modDataProgEquipPowPool.Delete(static_cast<ModDataProgEquipPow*>(pMod));    // 0xC05660
        break;
    }
}
