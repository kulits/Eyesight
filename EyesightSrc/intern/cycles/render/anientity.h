#ifndef __ANIENTITY_H__
#define __ANIENTITY_H__

#include "util/util_types.h"
#include "util/util_vector.h"
#include "util/util_param.h"

CCL_NAMESPACE_BEGIN

class Animation;
struct Node;
class Scene;

struct AniProperty
{
    ustring             m_ustrProperty;
    const Animation*    m_pAnimation;
    float               m_fFactor;
    int                 m_iIndex;

    /*CONSTRUCT*/       AniProperty()
                            : m_ustrProperty()
                            , m_pAnimation(nullptr)
                            , m_fFactor(1.f)
                            , m_iIndex(0)
                        {
                        }

    /*CONSTRUCT*/       AniProperty(ustring ustrProp_, const Animation* pAni_, float fFactor_, int iIndex_ )
                            : m_ustrProperty(ustrProp_)
                            , m_pAnimation(pAni_)
                            , m_fFactor(fFactor_)
                            , m_iIndex(iIndex_)
                        {
                        }
};
                        
class AniEntity
{
public:

    Node*               m_pNode;
    vector<AniProperty> m_vecAniProperties;

    /*CONSTRUCT*/       AniEntity()
                            : m_pNode(nullptr)
                            , m_vecAniProperties()
                        {
                        }

    /*CONSTRUCT*/       AniEntity(AniEntity&& rhs_)
                            : m_pNode(rhs_.m_pNode)
                            , m_vecAniProperties(std::move(rhs_.m_vecAniProperties))
                        {
                            rhs_.m_pNode = nullptr;
                        }

    /*CONSTRUCT*/       AniEntity(Node* pNode_, vector<AniProperty>&& vec_)
                            : m_pNode(pNode_)
                            , m_vecAniProperties(std::move(vec_))
                        {
                        }

    AniEntity&          operator = (AniEntity&& rhs_)
                        {
                            if (this != &rhs_)
                            {
                                m_pNode = rhs_.m_pNode; rhs_.m_pNode = nullptr;
                                m_vecAniProperties.swap(rhs_.m_vecAniProperties);
                            }
                            return *this;
                        }

    void                evaluate(float t, Scene* pScene);

};

CCL_NAMESPACE_END


#endif  __ANIENTITY_H__