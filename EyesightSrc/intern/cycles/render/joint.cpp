#include "render/joint.h"
#include "render/anientity.h"
#include "render/animation.h"
#include "render/camera.h"
#include "render/light.h"
#include "render/object.h"
#include "util/util_foreach.h"


CCL_NAMESPACE_BEGIN

/*static*/ const ustring    Joint::s_visible("visible");

NODE_DEFINE(Joint)
{
    NodeType *type = NodeType::add("joint", create);

    SOCKET_BOOLEAN(visible, "Visible", true);

    return type;
}

Joint::Joint()
    : Node(node_type)
{
}

Joint::~Joint()
{
    foreach(auto& jnode, m_vecChildNodes)
    {
        if (jnode.second && jnode.second->get_type() == Joint::node_type)
        {
            delete jnode.second;
        }
    }
    m_vecChildNodes.clear();
}


void Joint::evaluate(float t, const AniEntity* pAniEntity, Scene* pScene)
{
    if (pAniEntity == nullptr || pScene == nullptr)
        return;
    if (pAniEntity->m_pNode != this || pAniEntity->m_vecAniProperties.empty() == true)
        return;

    float fEval = 0.f;
    foreach(const AniProperty& aniprop, pAniEntity->m_vecAniProperties)
    {
        if (aniprop.m_pAnimation == nullptr)
            continue;
        aniprop.m_pAnimation->evaluate(t, &fEval, 1);
        fEval *= aniprop.m_fFactor;
        if (aniprop.m_ustrProperty == Joint::s_visible)
        {
            visible = (fEval >= 0.5f) ? true : false;
        }
    }
}

void    Joint::apply(Scene* pScene, bool bParentVisible)
{
    bool bMyVisible = bParentVisible && visible;

    foreach(auto& jnode, m_vecChildNodes)
    {
        if (!jnode.second)
            continue;
        Node* pNode = jnode.second;
        if (pNode->get_type() == Camera::node_type)
        {
        }
        else if (pNode->get_type() == Light::node_type)
        {
            Light* pLight = static_cast<Light*>(pNode);
            if (pLight->visible != bMyVisible)
            {
                pLight->visible = bMyVisible;
                pLight->tag_update(pScene);
            }
//{{ robobeg: 2018-08-12
            if (pLight->dummy != nullptr && pLight->dummy->visible != bMyVisible)
            {
                pLight->dummy->visible = bMyVisible;
                pLight->dummy->tag_update(pScene);
            }
//}} robobeg: 2018-08-12
        }
        else if (pNode->get_type() == Object::node_type)
        {
            Object* pObject = static_cast<Object*>(pNode);
            if (pObject->visible != bMyVisible)
            {
                pObject->visible = bMyVisible;
                pObject->tag_update(pScene);
            }
        }
        else if (pNode->get_type() == Joint::node_type)
        {
            Joint* pJoint = static_cast<Joint*>(pNode);
            pJoint->apply(pScene, bMyVisible);
        }
    }
}


void    Joint::evaluate(const Transform& tfmParent, float t, Scene* pScene, bool bParentVisible )
{
    Transform tfmCurrent = tfmParent;

    foreach( AniTransform& aniTransform, m_vecAniTransform)
    {
        tfmCurrent = tfmCurrent * aniTransform.evaluate(t);
    }

    bool bMyVisible = bParentVisible && visible;

    Transform tfmNode;
    foreach(auto& jnode, m_vecChildNodes)
    {
        if (!jnode.second)
            continue;
        tfmNode = tfmCurrent * jnode.first;
        Node* pNode = jnode.second;
        if (pNode->get_type() == Camera::node_type)
        {
            Camera* pCamera = static_cast<Camera*>(pNode);
            if (pCamera->tfm != tfmNode)
            {
                pCamera->tfm = tfmNode;
                pCamera->update_matrix();
//{{ robobeg: 2018-05-11
                pCamera->motion.resize(3);
                pCamera->motion[0] = pCamera->motion[1] = pCamera->motion[2] = pCamera->matrix;
//}} robobeg: 2018-05-11
                pCamera->tag_update();
            }
        }
        else if (pNode->get_type() == Light::node_type)
        {
            bool bModified = false;
            Light* pLight = static_cast<Light*>(pNode);
            if (pLight->tfm != tfmNode)
            {
                pLight->tfm = tfmNode;
                pLight->update_shader_after_tfm(pScene);
                bModified = true;
            }
            if (pLight->visible != bMyVisible)
            {
                pLight->visible = bMyVisible;
                bModified = true;
            }
            if ( bModified == true )
            {
                pLight->tag_update(pScene);
            }
//{{ robobeg: 2018-08-12
            if (pLight->dummy != nullptr)
            {
                bool bDummyModified = false;
                float fVisualSize = max(0.f, (pLight->use_visual_size) ? pLight->visual_size : pLight->size);
                float fYRatio = 1.f;
                if (pLight->use_size_y)
                {
                    fYRatio = (pLight->size > 0.f) ? (pLight->size_y / pLight->size) : 1.f;
                }
                Transform tfmDummy = transform_clear_scale(pLight->tfm) * transform_scale(fVisualSize, fVisualSize*fYRatio, fVisualSize);
                if (pLight->dummy->tfm != tfmDummy)
                {
                    pLight->dummy->tfm = tfmDummy;
                    bDummyModified = true;
                }
                if (pLight->dummy->visible != bMyVisible)
                {
                    pLight->dummy->visible = bMyVisible;
                    bDummyModified = true;
                }
                if ( bDummyModified == true )
                {
                    pLight->dummy->tag_update(pScene);
                }
            }
//}} robobeg: 2018-08-12
        }
        else if (pNode->get_type() == Object::node_type)
        {
            bool bModified = false;
            Object* pObject = static_cast<Object*>(pNode);

            if (pObject->tfm != tfmNode)
            {

                pObject->tfm = tfmNode;
//{{ robobeg: 2018-05-11
                pObject->motion.clear();
//}} robobeg: 2018-05-11
                bModified = true;
            }
            if (pObject->visible != bMyVisible)
            {
                pObject->visible = bMyVisible;
                bModified = true;
            }
            if ( bModified == true )
            {
                pObject->tag_update(pScene);
            }
        }
        else if (pNode->get_type() == Joint::node_type)
        {
            Joint* pJoint = static_cast<Joint*>(pNode);
            pJoint->evaluate(tfmNode, t, pScene, bMyVisible);
        }
    }
}


void    Joint::prepare_motion_blur(std::set<float>& setMotionTimes_, bool bAnimate)
{
    if (m_vecAniTransform.empty() == false)
        bAnimate = true;

    foreach(auto& jnode, m_vecChildNodes)
    {
        Node* pNode = jnode.second;
        if (pNode == nullptr )
            continue;
        if (pNode->get_type() == Object::node_type)
        {
            Object* pObject = static_cast<Object*>(pNode);
            pObject->motion.clear();
            pObject->motion.resize(pObject->motion_steps, transform_empty());
            if (pObject->motion_steps)
            {
                pObject->motion[pObject->motion_steps / 2] = pObject->tfm;
                for (uint step = 0; step < pObject->motion_steps; step++)
                {
                    setMotionTimes_.insert(pObject->motion_time(step));
                }
            }
        }
        else if (pNode->get_type() == Joint::node_type)
        {
            Joint* pJoint = static_cast<Joint*>(pNode);
            pJoint->prepare_motion_blur(setMotionTimes_, bAnimate);
        }
    }
}


void    Joint::evaluate_motion_blur(const Transform& tfmParent, float t, float relative_time, Scene* pScene)
{
    Transform tfmCurrent = tfmParent;

    foreach(AniTransform& aniTransform, m_vecAniTransform)
    {
        tfmCurrent = tfmCurrent * aniTransform.evaluate(t);
    }

    Transform tfmNode;
    foreach(auto& jnode, m_vecChildNodes)
    {
        if (!jnode.second)
            continue;
        tfmNode = tfmCurrent * jnode.first;
        Node* pNode = jnode.second;
        if (pNode->get_type() == Camera::node_type)
        {
            Camera* pCamera = static_cast<Camera*>(pNode);
            if (relative_time == 0.f)
            {
                pCamera->tfm = tfmNode;
                pCamera->update_matrix();
            }
            int motion_step = pCamera->motion_step(relative_time);
            if (motion_step >= 0 && motion_step < (int)pCamera->motion.size())
            {
                pCamera->motion[motion_step] = Camera::calc_matrix(tfmNode, pCamera->type, pCamera->panorama_type);
            }
        }
        else if (pNode->get_type() == Object::node_type)
        {
            bool bModified = false;
            Object* pObject = static_cast<Object*>(pNode);
            if (pObject->use_motion())
            {
                int time_index = pObject->motion_step(relative_time);
                if (time_index >= 0 && time_index < (int) pObject->motion.size())
                {
                    pObject->motion[time_index] = tfmNode;
                }
                bModified = true;
            }
            if (bModified == true)
            {
                pObject->tag_update(pScene);
            }
        }
        else if (pNode->get_type() == Joint::node_type)
        {
            Joint* pJoint = static_cast<Joint*>(pNode);
            pJoint->evaluate_motion_blur(tfmNode, t, relative_time, pScene);
        }
    }
}


CCL_NAMESPACE_END