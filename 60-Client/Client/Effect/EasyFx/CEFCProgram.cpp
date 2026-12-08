#include "CEFCProgram.h"

#include "Client/Effect/Engine/CEESourceList.h"
#include "Client/Effect/Engine/SEECommandType.h"
#include "Client/Effect/Engine/IEESaveArchive.h"
#include "GFXFileManager/JArchiveFm.h"

// 0xE0F8FC
const SEERuntimeClass CEFCProgram::classCEFCProgram =
    { "CEFCProgram", sizeof(CEFCProgram), &CEFCProgram::CreateObject, &CEFController::classCEFController };

// 0xCBA630
CEFCProgram::CEFCProgram()
{
    m_pSources = NULL;
}

// 0xCB9460
CEFCProgram::~CEFCProgram()
{
    if (m_pSources)
        delete m_pSources;
}

// 0xCBB1A0
CEEObject* CEFCProgram::CreateObject()
{
    return new CEFCProgram;
}

// 0xCB9450
const SEERuntimeClass* CEFCProgram::GetRuntimeClass()
{
    return &classCEFCProgram;
}

// 0xCB9540
void CEFCProgram::Save(IEESaveArchive* pArchive)
{
    *pArchive << *m_pSources;
}

// 0xCB9560
void CEFCProgram::Load(CJArchiveFm* pArchive)
{
    *pArchive >> *m_pSources;
}

// 0xCB94C0
void CEFCProgram::Init()
{
    // BUG(CL-2048): Init also runs again for every re-load; the previous list is leaked.
    m_pSources = new CEESourceList(&m_pOwner->m_globalData);
}

// 0xCBC240
void CEFCProgram::Apply()
{
    m_pOwner->m_transformProgram.AddSource("ProgramUpdate", 0);
    for (LList<SEESourceRecord*>::Type::iterator it = m_pSources->m_sources.begin(); it != m_pSources->m_sources.end(); ++it)
    {
        const LString& name = (*it)->m_pType->m_name;
        if (name.compare("SetRVelocity") == 0)
            m_pOwner->m_bConcatenateExtraMatrix = 1;
        if (name.compare("SetShapeRotVel") == 0)
            m_pOwner->m_bComposeMatrix130 = 1;
    }
    m_pSources->CopySourcesTo(&m_pOwner->m_userProgram);
}
