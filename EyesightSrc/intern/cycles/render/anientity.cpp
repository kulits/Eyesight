#include "graph/node.h"
#include "render/anientity.h"
#include "render/camera.h"
#include "render/light.h"
#include "render/shader.h"


CCL_NAMESPACE_BEGIN

void    AniEntity::evaluate(float t, Scene* pScene)
{
    if (m_pNode == nullptr)
        return;

    m_pNode->evaluate(t, this, pScene);
}

CCL_NAMESPACE_END