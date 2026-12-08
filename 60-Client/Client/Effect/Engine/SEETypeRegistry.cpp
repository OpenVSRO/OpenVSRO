#include "SEETypeRegistry.h"

#include <string.h>

// 0x01119E58
SEETypeRegistry g_EETypeRegistry;

// 0xCA8080
void SEETypeRegistry::RegisterParameter(const char* name, PFN_CreateParameter pfnCreate)
{
    m_parameterTypes[LString(name)] = pfnCreate;
}

// 0xCA8140
void SEETypeRegistry::RegisterCommand(const char* name, bool bUnique, const char* bindingName,
                                      const char* parameterType, SEECommandType::PFN_CreateCommand pfnCreate)
{
    SEECommandType& type = m_commandTypes[LString(name)];
    type.m_name = name;
    type.m_bUnique = bUnique;
    if (bindingName)
        type.m_bindingName = bindingName;
    if (parameterType)
        type.m_parameterType = parameterType;
    type.m_pfnCreate = pfnCreate;
}

// 0xCA41E0
SEETypeRegistry::PFN_CreateParameter* SEETypeRegistry::FindParameterType(const LString& name)
{
    LMap<LString, PFN_CreateParameter>::Type::iterator it = m_parameterTypes.find(name);
    if (it == m_parameterTypes.end())
        return NULL;
    return &it->second;
}

// 0xCA4180
SEECommandType* SEETypeRegistry::FindCommandType(const LString& name)
{
    LMap<LString, SEECommandType>::Type::iterator it = m_commandTypes.find(name);
    if (it == m_commandTypes.end())
        return NULL;
    return &it->second;
}
