#include "CEFCScaleGraph.h"

#include "CEFStoredObject.h"
#include "Client/Effect/Engine/EESerialize.h"

// 0xE0F90C
const SEERuntimeClass CEFCScaleGraph::classCEFCScaleGraph =
    { "CEFCScaleGraph", sizeof(CEFCScaleGraph), &CEFCScaleGraph::CreateObject, &CEFController::classCEFController };

// 0xCC0470
CEFCScaleGraph::CEFCScaleGraph()
    : m_pScaleGraph(NULL), m_fValue60(0.0f), m_fValue64(1.0f)
{
}

// 0xCC0580
CEFCScaleGraph::~CEFCScaleGraph()
{
}

// 0xCC0A50
CEEObject* CEFCScaleGraph::CreateObject()
{
    return new CEFCScaleGraph;
}

// 0xCB9580
const SEERuntimeClass* CEFCScaleGraph::GetRuntimeClass()
{
    return &classCEFCScaleGraph;
}

// 0xCBC730
void CEFCScaleGraph::Save(IEESaveArchive* pArchive)
{
    *pArchive << m_graphX << m_graphY << m_graphZ << m_fValue60 << m_fValue64;
}

// 0xCC00B0
void CEFCScaleGraph::Load(CJArchiveFm* pArchive)
{
    *pArchive >> m_graphX >> m_graphY >> m_graphZ >> m_fValue60 >> m_fValue64;
}

// 0xCBFE40: a key of the node's scale graph at every key time of the three axes - that axis' key value,
// the other two axes sampled there (1.0 where an axis has no key).
void CEFCScaleGraph::ApplyLinks()
{
    m_pScaleGraph = static_cast<ScaleGraph*>(m_pOwner->m_globalData.GetOrCreateValue("BlendScaleGraph"));

    AxisGraph::KeyMap::const_iterator it;
    for (it = m_graphX.m_keys.begin(); it != m_graphX.m_keys.end(); ++it)
    {
        Vector vScale(it->second, 1.0f, 1.0f);
        m_graphY.Evaluate(it->first, &vScale.y);
        m_graphZ.Evaluate(it->first, &vScale.z);
        m_pScaleGraph->InsertKey(it->first, &vScale);
    }
    for (it = m_graphY.m_keys.begin(); it != m_graphY.m_keys.end(); ++it)
    {
        Vector vScale(1.0f, it->second, 1.0f);
        m_graphX.Evaluate(it->first, &vScale.x);
        m_graphZ.Evaluate(it->first, &vScale.z);
        m_pScaleGraph->InsertKey(it->first, &vScale);
    }
    for (it = m_graphZ.m_keys.begin(); it != m_graphZ.m_keys.end(); ++it)
    {
        Vector vScale(1.0f, 1.0f, it->second);
        m_graphX.Evaluate(it->first, &vScale.x);
        m_graphY.Evaluate(it->first, &vScale.y);
        m_pScaleGraph->InsertKey(it->first, &vScale);
    }
}
