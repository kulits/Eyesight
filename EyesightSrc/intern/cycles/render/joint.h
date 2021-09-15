#ifndef __JOINT_H__
#define __JOINT_H__

#include <utility>
#include <set>
#include "util/util_transform.h"
#include "util/util_vector.h"
#include "graph/node.h"
#include "render/anitransform.h"

CCL_NAMESPACE_BEGIN

class AniEntity;
class Scene;

class Joint : public Node
{
public:
    NODE_DECLARE

    vector<AniTransform> m_vecAniTransform;
    vector<std::pair<Transform,Node*>> 
                        m_vecChildNodes;

    bool                visible;
    static const ustring
                        s_visible;
                        
    /*CONSTRUCTOR*/     Joint();
    /*DESTRUCTOR*/ virtual ~Joint();

    virtual void        evaluate(float, const AniEntity*, Scene*);

    void                apply(Scene* pScene, bool bParentVisible = true);
    void                evaluate(const Transform& tfmParent, float t, Scene* pScene, bool bParentVisible = true );
    void                prepare_motion_blur(std::set<float>& setMotionTimes_, bool bAnimate = false);
    void                evaluate_motion_blur(const Transform& tfmParent, float t, float relative_time, Scene* pScene);
};


CCL_NAMESPACE_END

#endif /* __JOINT_H__ */