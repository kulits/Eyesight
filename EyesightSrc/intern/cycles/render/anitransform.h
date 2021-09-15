#ifndef __ANITRANSFORM_H__
#define __ANITRANSFORM_H__

#include "util/util_transform.h"
#include "util/util_vector.h"

CCL_NAMESPACE_BEGIN

class Animation;

class AniTransform
{
public:

    enum EAnimationType
    {
        ANIMATION_TRANSLATE_XYZ,
        ANIMATION_TRANSLATE_X,
        ANIMATION_TRANSLATE_Y,
        ANIMATION_TRANSLATE_Z,
        ANIMATION_SCALE_XYZ,
        ANIMATION_SCALE_X,
        ANIMATION_SCALE_Y,
        ANIMATION_SCALE_Z,
        ANIMATION_AXISANGLE,
        ANIMATION_ANGLE,
        ANIMATION_MATRIX4X3,
        ANIMATION_LOOKAT,
    };

    Transform           m_tfmBase;
    Transform           m_tfm;
    DecomposedTransform m_dtfm;
    float3              m_vAxis;

    struct AniBinding
    {
        EAnimationType  m_eAnimationType;
        const Animation*m_pAnimation;
        float           m_fFactor;

        /*CONSTRUCTOR*/ AniBinding()
                            : m_eAnimationType(ANIMATION_TRANSLATE_XYZ)
                            , m_pAnimation(nullptr)
                            , m_fFactor(1.f)
                        {
                        }
        /*CONSTRUCTOR*/ AniBinding(EAnimationType eType, const Animation* pAni, float fFactor)
                            : m_eAnimationType(eType)
                            , m_pAnimation(pAni)
                            , m_fFactor(fFactor)
                        {
                        }
    };
    vector<AniBinding>  m_vecAniBindings;

public:

    /*CONSTRUCTOR*/     AniTransform();
    /*CONSTRUCTOR*/     AniTransform(const AniTransform&);
    /*CONSTRUCTOR*/     AniTransform(AniTransform&&);
    /*CONSTRUCTOR*/     AniTransform(const Transform& tfmBase, const Transform& tfmLocal);
    /*CONSTRUCTOR*/     AniTransform(const Transform& tfmBase, const Transform& tfmLocal, const float3& vAxis);

    AniTransform&       operator = (const AniTransform&);
    AniTransform&       operator = (AniTransform&&);

    Transform           evaluate(float t);
};

CCL_NAMESPACE_END

#endif /* __ANITRANSFORM_H__ */