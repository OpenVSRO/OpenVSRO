#include "CEFCDiffuseGraph.h"

#include "CEFStoredObject.h"
#include "Client/Effect/Engine/EESerialize.h"

// 0xE0F91C
const SEERuntimeClass CEFCDiffuseGraph::classCEFCDiffuseGraph =
    { "CEFCDiffuseGraph", sizeof(CEFCDiffuseGraph), &CEFCDiffuseGraph::CreateObject, &CEFController::classCEFController };

// 0xCC0680
CEFCDiffuseGraph::CEFCDiffuseGraph()
    : m_pDiffuseGraph(NULL)
{
}

// 0xCC0740
CEFCDiffuseGraph::~CEFCDiffuseGraph()
{
}

// 0xCC0AE0
CEEObject* CEFCDiffuseGraph::CreateObject()
{
    return new CEFCDiffuseGraph;
}

// 0xCB9590
const SEERuntimeClass* CEFCDiffuseGraph::GetRuntimeClass()
{
    return &classCEFCDiffuseGraph;
}

// 0xCBC790
void CEFCDiffuseGraph::Save(IEESaveArchive* pArchive)
{
    *pArchive << m_alphaGraph << m_colorGraph;
}

// 0xCC0140
void CEFCDiffuseGraph::Load(CJArchiveFm* pArchive)
{
    *pArchive >> m_alphaGraph >> m_colorGraph;
}

// 0xCBF430: a key of the node's diffuse graph at every key time of the colour curve (its RGB, the
// alpha curve sampled there, 0xFF without alpha keys) and of the alpha curve (its alpha, the RGB of the
// colour curve sampled there, white without colour keys).
void CEFCDiffuseGraph::ApplyLinks()
{
    m_pDiffuseGraph = static_cast<DiffuseGraph*>(m_pOwner->m_globalData.GetOrCreateValue("BlendDiffuseGraph"));

    for (DiffuseGraph::KeyMap::const_iterator it = m_colorGraph.m_keys.begin(); it != m_colorGraph.m_keys.end(); ++it)
    {
        unsigned char byAlpha = 0xFF;
        m_alphaGraph.Evaluate(it->first, &byAlpha);
        DWORD dwDiffuse = ((DWORD)byAlpha << 24) | (it->second & 0x00FFFFFF);
        m_pDiffuseGraph->InsertKey(it->first, &dwDiffuse);
    }
    for (AlphaGraph::KeyMap::const_iterator it = m_alphaGraph.m_keys.begin(); it != m_alphaGraph.m_keys.end(); ++it)
    {
        DWORD dwDiffuse = 0xFFFFFFFF;
        m_colorGraph.Evaluate(it->first, &dwDiffuse);
        dwDiffuse = (dwDiffuse & 0x00FFFFFF) | ((DWORD)it->second << 24);
        m_pDiffuseGraph->InsertKey(it->first, &dwDiffuse);
    }
}
