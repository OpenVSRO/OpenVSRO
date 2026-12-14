#include "CEEGlobalData.h"

#include "IEESaveArchive.h"
#include "EESerialize.h"
#include "GFXFileManager/JArchiveFm.h"

#include <stdexcept>
#include <stdlib.h>   // free (0xB42C7C) - the mapped values are released with free(), not delete

// 0x0CA8280
CEEGlobalData::CEEGlobalData(SEETypeRegistry* pRegistry)
    : m_pRegistry(pRegistry)
{
    // The compiler installs the vptr and default-constructs m_mapParam (the original's head-sentinel
    // alloc 0xCA3D00 + size=0). Only the trailing scalar is zeroed here.
    m_nFrameCount = 0;
}

// 0x0CA7A60
CEEGlobalData::~CEEGlobalData()
{
    // Free the mapped values, then m_mapParam's member dtor erases the tree and frees the head
    // sentinel (the inlined recursive erase 0xCA59D0 + pool-free of the 48-byte head).
    FreeAllValues();
}

// 0x0CA5620
void CEEGlobalData::FreeAllValues()
{
    for (LMap<LString, IEEParameter*>::Type::iterator it = m_mapParam.begin();
         it != m_mapParam.end(); ++it)
    {
        // The original releases the value with free(), not delete - preserved exactly.
        free(it->second);
    }
    m_mapParam.clear();
}

// 0x0CA82F0
IEEParameter* CEEGlobalData::GetOrCreate(const LString& name)
{
    // 1. Already built? Return the stored value.
    LMap<LString, IEEParameter*>::Type::iterator it = m_mapParam.find(name);
    if (it != m_mapParam.end())
        return it->second;

    // 2. Otherwise look the name up in the registry's parameter factories; miss -> nothing to build.
    LMap<LString, SEETypeRegistry::PFN_CreateParameter>::Type::iterator itCreator =
        m_pRegistry->m_parameterTypes.find(name);
    if (itCreator == m_pRegistry->m_parameterTypes.end())
        return 0;

    // 3. Build the value through the registered creator and store it under the same name.
    SEETypeRegistry::PFN_CreateParameter creator = itCreator->second;
    IEEParameter* pParam = creator(0);
    m_mapParam[name] = pParam;
    return pParam;
}

// 0x0CA4240
IEEParameter* CEEGlobalData::FindParameter(const LString& name)
{
    LMap<LString, IEEParameter*>::Type::iterator it = m_mapParam.find(name);
    return it == m_mapParam.end() ? NULL : it->second;
}

// 0x0CA39F0
void CEEGlobalData::EvaluateParameters()
{
    for (LMap<LString, IEEParameter*>::Type::iterator it = m_mapParam.begin(); it != m_mapParam.end(); ++it)
        it->second->Evaluate(this);
}

// 0x0CA56C0
void* CEEGlobalData::GetValue(const char* name)
{
    LMap<LString, IEEParameter*>::Type::iterator it = m_mapParam.find(LString(name));
    if (it == m_mapParam.end())
        return 0;
    return it->second->GetValue();
}

// 0x0CA45F0
IEESaveArchive& operator<<(IEESaveArchive& archive, CEEGlobalData& globalData)
{
    archive.Write(&globalData.m_nFrameCount, 4);
    DWORD dwCount = (DWORD)globalData.m_mapParam.size();
    archive.Write(&dwCount, 4);
    for (LMap<LString, IEEParameter*>::Type::iterator it = globalData.m_mapParam.begin();
         it != globalData.m_mapParam.end(); ++it)
    {
        LString name(it->first);
        DWORD dwLength = (DWORD)name.size();
        archive.Write(&dwLength, 4);
        archive.Write(name.c_str(), dwLength);
        if (dwLength)
            it->second->Save(&archive);
    }
    return archive;
}

// 0x0CA85F0
CJArchiveFm& operator>>(CJArchiveFm& archive, CEEGlobalData& globalData)
{
    ReadEffectBytes(archive, &globalData.m_nFrameCount, sizeof(globalData.m_nFrameCount));
    if (globalData.m_nFrameCount < 0)
        throw std::invalid_argument("negative effect frame count");
    globalData.FreeAllValues();
    DWORD dwCount;
    ReadEffectBytes(archive, &dwCount, sizeof(dwCount));
    for (; dwCount; --dwCount)
    {
        LString name;
        ReadEffectName(archive, name);
        IEEParameter* pParam = globalData.GetOrCreate(name);
        if (!pParam)
            throw std::invalid_argument(name.c_str());
        pParam->Load(&archive);
    }
    return archive;
}

// 0x0CBE4F0
void* CEEGlobalData::GetOrCreateValue(const char* name)
{
    return GetOrCreate(LString(name))->GetValue();
}
