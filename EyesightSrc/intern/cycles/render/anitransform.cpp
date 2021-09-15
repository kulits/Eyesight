#include "render/anitransform.h"
#include "render/animation.h"
#include "util/util_foreach.h"
#include "util/util_types.h"
#include "util/util_math.h"

CCL_NAMESPACE_BEGIN

AniTransform::AniTransform()
{
    m_tfmBase = m_tfm = transform_identity();
    m_dtfm = decomposedtransform_identity();
    m_vAxis = make_float3(1.f, 0.f, 0.f);
}


AniTransform::AniTransform(const Transform& tfmBase, const Transform& tfmLocal)
{
    m_tfmBase = tfmBase;
    m_tfm = tfmBase * tfmLocal;
    transform_decompose(&m_dtfm, &tfmLocal);
    m_vAxis = make_float3(1.f, 0.f, 0.f);
}


AniTransform::AniTransform(const Transform& tfmBase, const Transform& tfmLocal, const float3& vAxis)
{
    m_tfmBase = tfmBase;
    m_tfm = tfmBase * tfmLocal;
    transform_decompose(&m_dtfm, &tfmLocal);
    m_vAxis = vAxis;
}

AniTransform::AniTransform(const AniTransform& rhs_)
    : m_tfmBase(rhs_.m_tfmBase)
    , m_tfm(rhs_.m_tfm)
    , m_dtfm(rhs_.m_dtfm)
    , m_vecAniBindings(rhs_.m_vecAniBindings)
    , m_vAxis(rhs_.m_vAxis)
{
}


AniTransform::AniTransform(AniTransform&& rhs_)
    : m_tfmBase(rhs_.m_tfmBase)
    , m_tfm(rhs_.m_tfm)
    , m_dtfm(rhs_.m_dtfm)
    , m_vecAniBindings(std::move(rhs_.m_vecAniBindings))
    , m_vAxis(rhs_.m_vAxis)
{
}

AniTransform&       AniTransform::operator = (const AniTransform& rhs_)
{
    if (this != &rhs_)
    {
        m_tfmBase = rhs_.m_tfmBase;
        m_tfm = rhs_.m_tfm;
        m_dtfm = rhs_.m_dtfm;
        m_vecAniBindings = rhs_.m_vecAniBindings;
        m_vAxis = rhs_.m_vAxis;
    }
    return *this;
}


AniTransform&       AniTransform::operator = (AniTransform&& rhs_)
{
    if (this != &rhs_)
    {
        m_tfmBase = rhs_.m_tfmBase;
        m_tfm = rhs_.m_tfm;
        m_dtfm = rhs_.m_dtfm;
        m_vecAniBindings.swap(rhs_.m_vecAniBindings);
        m_vAxis = rhs_.m_vAxis;
    }
    return *this;
}

Transform AniTransform::evaluate(float t)
{
    bool bModified = false;

    foreach(AniBinding& aniBinding, m_vecAniBindings)
    {
        if (aniBinding.m_pAnimation == nullptr)
            continue;
        switch (aniBinding.m_eAnimationType)
        {
        case ANIMATION_TRANSLATE_XYZ:
            {
                float3 f3;
                aniBinding.m_pAnimation->evaluate(t, &f3.x, 3);
                f3 *= aniBinding.m_fFactor;
                if (f3 != float4_to_float3(m_dtfm.y) )
                {
                    m_dtfm.y.x = f3.x;
                    m_dtfm.y.y = f3.y;
                    m_dtfm.y.z = f3.z;
                    bModified = true;
                }
            }
            break;
        case ANIMATION_TRANSLATE_X:
            {
                float fEval = 0.f;
                aniBinding.m_pAnimation->evaluate(t, &fEval, 1);
                fEval *= aniBinding.m_fFactor;
                if (fEval != m_dtfm.y.x)
                {
                    m_dtfm.y.x = fEval;
                    bModified = true;
                }
            }
            break;
        case ANIMATION_TRANSLATE_Y:
            {
                float fEval = 0.f;
                aniBinding.m_pAnimation->evaluate(t, &fEval, 1);
                fEval *= aniBinding.m_fFactor;
                if (fEval != m_dtfm.y.y)
                {
                    m_dtfm.y.y = fEval;
                    bModified = true;
                }
            }
            break;
        case ANIMATION_TRANSLATE_Z:
            {
                float fEval = 0.f;
                aniBinding.m_pAnimation->evaluate(t, &fEval, 1);
                fEval *= aniBinding.m_fFactor;
                if (fEval != m_dtfm.y.z)
                {
                    m_dtfm.y.z = fEval;
                    bModified = true;
                }
            }
            break;
        case ANIMATION_SCALE_XYZ:
            {
                float3 f3;
                aniBinding.m_pAnimation->evaluate(t, &f3.x, 3);
                f3 *= aniBinding.m_fFactor;
                if (f3.x != m_dtfm.y.w || 0.f != m_dtfm.z.z || 0.f != m_dtfm.w.y
                    || 0.f != m_dtfm.z.x || f3.y != m_dtfm.z.w || 0.f != m_dtfm.w.z
                    || 0.f != m_dtfm.z.y || 0.f != m_dtfm.w.x || f3.z != m_dtfm.w.w)
                {
                    m_dtfm.y.w = f3.x;  m_dtfm.z.z = m_dtfm.w.y = 0.f;
                    m_dtfm.z.x = 0.f;  m_dtfm.z.w = f3.y;  m_dtfm.w.z = 0.f;
                    m_dtfm.z.y = m_dtfm.w.x = 0.f;  m_dtfm.w.w = f3.z;
                    bModified = true;
                }
            }
            break;
        case ANIMATION_SCALE_X:
            {
                float fEval = 0.f;
                aniBinding.m_pAnimation->evaluate(t, &fEval, 1);
                fEval *= aniBinding.m_fFactor;
                if (fEval != m_dtfm.y.w || m_dtfm.z.z != 0.f || m_dtfm.w.y != 0.f)
                {
                    m_dtfm.y.w = fEval;
                    m_dtfm.z.z = 0.f;
                    m_dtfm.w.y = 0.f;
                    bModified = true;
                }
            }
            break;
        case ANIMATION_SCALE_Y:
            {
                float fEval = 0.f;
                aniBinding.m_pAnimation->evaluate(t, &fEval, 1);
                fEval *= aniBinding.m_fFactor;
                if (m_dtfm.z.x != 0.f || m_dtfm.z.w != fEval || m_dtfm.w.z != 0.f)
                {
                    m_dtfm.z.x = 0.f;
                    m_dtfm.z.w = fEval;
                    m_dtfm.w.z = 0.f;
                    bModified = true;
                }
            }
            break;
        case ANIMATION_SCALE_Z:
            {
                float fEval = 0.f;
                aniBinding.m_pAnimation->evaluate(t, &fEval, 1);
                fEval *= aniBinding.m_fFactor;
                if ( m_dtfm.z.y != 0.f || m_dtfm.w.x != 0.f || m_dtfm.w.w != 0.f )
                {
                    m_dtfm.z.y = 0.f;
                    m_dtfm.w.x = 0.f;
                    m_dtfm.w.w = fEval;
                    bModified = true;
                }
            }
            break;
        case ANIMATION_ANGLE:
            {
                float fEval = 0.f;
                aniBinding.m_pAnimation->evaluate(t, &fEval, 1);
                fEval *= aniBinding.m_fFactor;
                float4 quat = quat_rotate(fEval, m_vAxis);
                if (quat != m_dtfm.x )
                {
                    m_dtfm.x = quat;
                    bModified = true;
                }
            }
            break;

        case ANIMATION_AXISANGLE:
            {
                float4  f4A;
                float remainder;
                size_t szIndex = aniBinding.m_pAnimation->find_index(t, remainder);
                switch (aniBinding.m_pAnimation->get_interpolation_type(szIndex))
                {
                case Animation::INTERPOLATION_STEP:
                    {
                        aniBinding.m_pAnimation->get_output(szIndex, &f4A.x, 4);
                        f4A = quat_rotate(f4A.w * aniBinding.m_fFactor, float4_to_float3(f4A));
                    }
                    break;
                case Animation::INTERPOLATION_BEZIER:
                    {
                        float4 f4B, f4C, f4D;
                        aniBinding.m_pAnimation->get_output(szIndex, &f4A.x, 4);
                        aniBinding.m_pAnimation->get_outtangent(szIndex, &f4B.x, 4);
                        aniBinding.m_pAnimation->get_intangent(szIndex + 1, &f4C.x, 4);
                        aniBinding.m_pAnimation->get_output(szIndex + 1, &f4D.x, 4);
                        float4 quatA = quat_rotate(f4A.w * aniBinding.m_fFactor, float4_to_float3(f4A));
                        float4 quatB = quat_rotate(f4B.w * aniBinding.m_fFactor, float4_to_float3(f4B));
                        float4 quatC = quat_rotate(f4A.w * aniBinding.m_fFactor, float4_to_float3(f4C));
                        float4 quatD = quat_rotate(f4B.w * aniBinding.m_fFactor, float4_to_float3(f4D));
                        f4A = quat_bezier(quatA, quatB, quatC, quatD, remainder);
                    }
                    break;
                default:
                //case Animation::INTERPOLATION_LINEAR:
                    {
                        float4 f4B;
                        aniBinding.m_pAnimation->get_output(szIndex, &f4A.x, 4);
                        aniBinding.m_pAnimation->get_output(szIndex + 1, &f4B.x, 4);
                        float4 quatA = quat_rotate(f4A.w * aniBinding.m_fFactor, float4_to_float3(f4A));
                        float4 quatB = quat_rotate(f4B.w * aniBinding.m_fFactor, float4_to_float3(f4B));
                        f4A = quat_lerp(quatA, quatB, remainder);
                    }
                    break;
                }//switch
                if (f4A != m_dtfm.x)
                {
                    m_dtfm.x = f4A;
                    bModified = true;
                }
            }
            break;
        case ANIMATION_MATRIX4X3:
            {
                DecomposedTransform dtfm;
                float remainder;
                size_t szIndex = aniBinding.m_pAnimation->find_index(t, remainder);
                switch (aniBinding.m_pAnimation->get_interpolation_type(szIndex))
                {
                case Animation::INTERPOLATION_STEP:
                    {
                        Transform tfm;
                        aniBinding.m_pAnimation->get_output(szIndex, &tfm.x.x, 12);
                        transform_decompose(&dtfm, &tfm);
                    }
                    break;
                case Animation::INTERPOLATION_BEZIER:
                    {
                        Transform tfmA, tfmB, tfmC, tfmD;
                        aniBinding.m_pAnimation->get_output(szIndex, &tfmA.x.x, 12);
                        aniBinding.m_pAnimation->get_outtangent(szIndex, &tfmB.x.x, 12);
                        aniBinding.m_pAnimation->get_intangent(szIndex + 1, &tfmC.x.x, 12);
                        aniBinding.m_pAnimation->get_output(szIndex + 1, &tfmD.x.x, 12);
                        DecomposedTransform dtfmB, dtfmC, dtfmD;
                        transform_decompose(&dtfm, &tfmA);
                        transform_decompose(&dtfmB, &tfmB);
                        transform_decompose(&dtfmC, &tfmC);
                        transform_decompose(&dtfmD, &tfmD);
                        dtfm.x = quat_bezier(dtfm.x, dtfmB.x, dtfmC.x, dtfmD.x, remainder);
                        dtfm.y = bezier(dtfm.y, dtfmB.y, dtfmC.y, dtfmD.y, remainder);
                        dtfm.z = bezier(dtfm.z, dtfmB.z, dtfmC.z, dtfmD.z, remainder);
                        dtfm.w = bezier(dtfm.w, dtfmB.w, dtfmC.w, dtfmD.w, remainder);
                    }
                    break;
                default:
                //case Animation::INTERPOLATION_LINEAR:
                    {
                        Transform tfmA, tfmB;
                        aniBinding.m_pAnimation->get_output(szIndex, &tfmA.x.x, 12);
                        aniBinding.m_pAnimation->get_output(szIndex + 1, &tfmB.x.x, 12);
                        DecomposedTransform dtfmB;
                        transform_decompose(&dtfm, &tfmA);
                        transform_decompose(&dtfmB, &tfmB);
                        dtfm.x = quat_lerp(dtfm.x, dtfmB.x, remainder);
                        dtfm.y = lerp(dtfm.y, dtfmB.y, remainder);
                        dtfm.z = lerp(dtfm.z, dtfmB.z, remainder);
                        dtfm.w = lerp(dtfm.w, dtfmB.w, remainder);
                    }
                    break;
                }//switch
                if ( dtfm.x != m_dtfm.x || dtfm.y != m_dtfm.y || dtfm.z != m_dtfm.z || dtfm.w != m_dtfm.w )
                {
                    m_dtfm = dtfm;
                    bModified = true;
                }
            }
            break;
        case ANIMATION_LOOKAT:
            {
                vector<float> vec;
                vec.resize(12);
                aniBinding.m_pAnimation->evaluate(t, vec.data(), 12);
                float3 f3Pos = make_float3(vec[0], vec[1], vec[2]);
                float3 f3Focus = make_float3(vec[3], vec[4], vec[5]);
                float3 f3Up = make_float3(vec[6], vec[7], vec[8]);
                Transform tfm = transform_lookat(f3Pos, f3Focus, f3Up);
                DecomposedTransform dtfm;
                transform_decompose(&dtfm, &tfm);
                if (dtfm.x != m_dtfm.x || dtfm.y != m_dtfm.y || dtfm.z != m_dtfm.z || dtfm.w != m_dtfm.w)
                {
                    m_dtfm = dtfm;
                    bModified = true;
                }
            }
            break;
        }
    }

    if (bModified)
    {
        transform_compose(&m_tfm, &m_dtfm);
        m_tfm = m_tfmBase * m_tfm;
    }
    return m_tfm;
}


CCL_NAMESPACE_END