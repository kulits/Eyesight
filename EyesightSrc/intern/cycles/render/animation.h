#ifndef __ANIMATION_H__
#define __ANIMATION_H__

#include "util/util_types.h"
#include "util/util_vector.h"

CCL_NAMESPACE_BEGIN

class Animation
{
public:
    enum EInterpolationType
    {
        INTERPOLATION_STEP,
        INTERPOLATION_LINEAR,
        INTERPOLATION_BEZIER,
        INTERPOLATION_HERMITE,
        INTERPOLATION_BSPLINE,
        INTERPOLATION_MIXED,
    };

    size_t              m_szDimension;
    EInterpolationType
                        m_eInterpolationType;
    vector<EInterpolationType>
                        m_veceInterpolationType;
    vector<float>       m_vecfInput;
    vector<float>       m_vecfOutputs;
    vector<float>       m_vecfInTangents;
    vector<float>       m_vecfOutTangents;

    /*CONSTRUCTOR*/     Animation();
    /*CONSTRUCTOR*/     Animation(const Animation& _rhs);
    /*CONSTRUCTOR*/     Animation(Animation&& _rhs);

    /*DESTRUCTOR*/ virtual ~Animation();
                        
    Animation&          operator = (const Animation& _rhs);
    Animation&          operator = (Animation&& _rhs);


    size_t              get_dimension() const { return m_szDimension; }
    size_t              get_num_keys() const { return m_vecfInput.size(); }
    EInterpolationType  get_interpolation_type() const { return m_eInterpolationType; }
    bool                is_hermite() const;
    bool                is_bspline() const;
    size_t              find_index(float t, float& remainder) const;
    float               get_input(size_t i) const;
    EInterpolationType  get_interpolation_type(size_t i) const;
    void                get_output(size_t i, float* pArray, size_t szArray) const;
    void                get_intangent(size_t i, float* pArray, size_t szArray) const;
    void                get_outtangent(size_t i, float* pArray, size_t szArray) const;
    void                evaluate(float t, float* pArray, size_t szArray) const;
};

CCL_NAMESPACE_END

#endif /* __ANIMATION_H__ */