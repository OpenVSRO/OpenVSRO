#include "CEFCViewMode.h"

#include "Client/Effect/Engine/IEESaveArchive.h"
#include "GFXFileManager/JArchiveFm.h"

// 0xE0F93C
const SEERuntimeClass CEFCViewMode::classCEFCViewMode =
    { "CEFCViewMode", sizeof(CEFCViewMode), &CEFCViewMode::CreateObject, &CEFController::classCEFController };

// 0xCBE190
CEFCViewMode::CEFCViewMode()
    : m_viewName("ViewNone")
{
}

// 0xCBE750
CEEObject* CEFCViewMode::CreateObject()
{
    return new CEFCViewMode;
}

// 0xCB95B0
const SEERuntimeClass* CEFCViewMode::GetRuntimeClass()
{
    return &classCEFCViewMode;
}

// 0xCBB850
void CEFCViewMode::Save(IEESaveArchive* pArchive)
{
    pArchive->WriteString(m_viewName);
}

// 0xCBE290
void CEFCViewMode::Load(CJArchiveFm* pArchive)
{
    pArchive->ReadString(m_viewName);
}

// 0xCBB1C0
void CEFCViewMode::Apply()
{
    m_pOwner->m_viewCommand.SetSource(m_viewName.c_str(), 0);
}
