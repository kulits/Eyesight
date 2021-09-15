#include "render/animation.h"
#include <vector>

#include "util/util_math.h"

#include <algorithm>

CCL_NAMESPACE_BEGIN

Animation::Animation()
: m_szDimension(0)
, m_eInterpolationType(INTERPOLATION_LINEAR)
{
}

Animation::Animation(const Animation& _rhs)
    : m_szDimension(_rhs.m_szDimension)
    , m_eInterpolationType(_rhs.m_eInterpolationType)
    , m_vecfInput(_rhs.m_vecfInput)
    , m_vecfOutputs(_rhs.m_vecfOutputs)
    , m_vecfInTangents(_rhs.m_vecfInTangents)
    , m_vecfOutTangents(_rhs.m_vecfOutTangents)
{
}

Animation::Animation(Animation&& _rhs)
    : m_szDimension(_rhs.m_szDimension)
    , m_eInterpolationType(_rhs.m_eInterpolationType)
    , m_vecfInput(std::move(_rhs.m_vecfInput))
    , m_vecfOutputs(std::move(_rhs.m_vecfOutputs))
    , m_vecfInTangents(std::move(_rhs.m_vecfInTangents))
    , m_vecfOutTangents(std::move(_rhs.m_vecfOutTangents))
{
}

/*virtual*/
Animation::~Animation()
{
}

Animation&          Animation::operator = (const Animation& _rhs)
{
    if (this != &_rhs)
    {
        m_szDimension = _rhs.m_szDimension;
        m_eInterpolationType = _rhs.m_eInterpolationType;
        m_vecfInput = _rhs.m_vecfInput;
        m_vecfOutputs = _rhs.m_vecfOutputs;
        m_vecfInTangents = _rhs.m_vecfInTangents;
        m_vecfOutTangents = _rhs.m_vecfOutTangents;
    }
    return *this;
}

Animation&          Animation::operator = (Animation&& _rhs)
{
    if (this != &_rhs)
    {
        m_szDimension = _rhs.m_szDimension;
        m_eInterpolationType = _rhs.m_eInterpolationType;
        m_vecfInput.swap(_rhs.m_vecfInput);
        m_vecfOutputs.swap(_rhs.m_vecfOutputs);
        m_vecfInTangents.swap(_rhs.m_vecfInTangents);
        m_vecfOutTangents.swap(_rhs.m_vecfOutTangents);
    }
    return *this;
}


size_t                Animation::find_index(float t, float& remainder) const
{
    size_t szNumKeys = m_vecfInput.size();
    if (szNumKeys == 0 )
    {
        remainder = 0.f;
        return 0;
    }
    auto iter = std::upper_bound(m_vecfInput.begin(), m_vecfInput.end(), t);
    if (iter == m_vecfInput.end())
    {
        remainder = 0.f;
        return szNumKeys - 1;
    }
    if (iter == m_vecfInput.begin())
    {
        remainder = 0.f;
        return 0;
    }
    size_t i = iter - m_vecfInput.begin();
    float a = m_vecfInput[i - 1];
    float b = m_vecfInput[i];
    remainder = (t - a) / (b - a);
    return i - 1;
}

float               Animation::get_input(size_t i) const
{
    if (m_vecfInput.empty() == true)
        return 0.f;
    if (i >= m_vecfInput.size())
        i = m_vecfInput.size() - 1;
    return m_vecfInput[i];
}


Animation::EInterpolationType   Animation::get_interpolation_type(size_t i) const
{
    if (m_eInterpolationType != INTERPOLATION_MIXED)
        return m_eInterpolationType;
    if (m_veceInterpolationType.empty() == true)
        return INTERPOLATION_STEP;
    if (i >= m_veceInterpolationType.size())
        i = m_veceInterpolationType.size() - 1;
    return m_veceInterpolationType[i];
}


bool    Animation::is_hermite() const
{
    if (m_eInterpolationType == INTERPOLATION_HERMITE)
        return true;
    if (m_eInterpolationType == INTERPOLATION_MIXED)
    {
        size_t szMinSize = min(m_vecfInput.size(), m_veceInterpolationType.size());
        for (size_t i = 0; i < szMinSize; i++)
            if (m_veceInterpolationType[i] == INTERPOLATION_HERMITE)
                return true;
    }
    return false;
}


bool    Animation::is_bspline() const
{
    if (m_eInterpolationType == INTERPOLATION_BSPLINE)
        return true;
    if (m_eInterpolationType == INTERPOLATION_MIXED)
    {
        size_t szMinSize = min(m_vecfInput.size(), m_veceInterpolationType.size());
        for (size_t i = 0; i < szMinSize; i++)
            if (m_veceInterpolationType[i] == INTERPOLATION_BSPLINE)
                return true;
    }
    return false;
}


void                Animation::get_output(size_t i, float* pArray, size_t szArray) const
{
    if (pArray == nullptr || szArray == 0)
        return;
    size_t sz = 0;
    size_t szOutputNums = m_vecfOutputs.size() / m_szDimension;
    if (szOutputNums > 0)
    {
        if (i >= szOutputNums)
            i = szOutputNums - 1;
        size_t szMin = min(szArray, m_szDimension);
        for (; sz < szMin; sz++)
            pArray[sz] = m_vecfOutputs[i*m_szDimension + sz];
    }
    for (; sz < szArray; sz++)
        pArray[sz] = 0.f;
}

void                Animation::get_intangent(size_t i, float* pArray, size_t szArray) const
{
    if (pArray == nullptr || szArray == 0)
        return;
    size_t sz = 0;
    size_t szOutputNums = m_vecfInTangents.size() / m_szDimension;
    if (szOutputNums > 0)
    {
        if (i >= szOutputNums)
            i = szOutputNums - 1;
        size_t szMin = min(szArray, m_szDimension);
        for (; sz < szMin; sz++)
            pArray[sz] = m_vecfInTangents[i*m_szDimension + sz];
    }
    for (; sz < szArray; sz++)
        pArray[sz] = 0.f;
}

void                Animation::get_outtangent(size_t i, float* pArray, size_t szArray) const
{
    if (pArray == nullptr || szArray == 0)
        return;
    size_t sz = 0;
    size_t szOutputNums = m_vecfOutTangents.size() / m_szDimension;
    if (szOutputNums > 0)
    {
        if (i >= szOutputNums)
            i = szOutputNums - 1;
        size_t szMin = min(szArray, m_szDimension);
        for (; sz < szMin; sz++)
            pArray[sz] = m_vecfOutTangents[i*m_szDimension + sz];
    }
    for (; sz < szArray; sz++)
        pArray[sz] = 0.f;
}

void                Animation::evaluate(float t, float* pArray, size_t szArray) const
{
    if (pArray == nullptr || szArray == 0)
        return;
    size_t sz = 0;
    size_t szNumKeys = m_vecfInput.size();
    if (szNumKeys == 0)
    {
        std::fill(pArray, pArray + szArray, 0.f);
        return;
    }
    else if (szNumKeys == 1)
    {
        get_output(0, pArray, szArray);
        return;
    }
    size_t i = 0;
    float remainder = 0.f;
    i = find_index(t, remainder);
    if (i + 1 >= szNumKeys )
    {
        get_output(szNumKeys - 1, pArray, szArray);
        return;
    }
    switch (get_interpolation_type(i))
    {
    case INTERPOLATION_LINEAR:
        {
            std::vector<float> A;
            std::vector<float> B;
            A.resize(m_szDimension);
            B.resize(m_szDimension);
            get_output(i, A.data(), m_szDimension);
            get_output(i+1, B.data(), m_szDimension);
            for (; sz < szArray; sz++)
                pArray[sz] = lerp(A[sz], B[sz], remainder);
        }
        break;
    case INTERPOLATION_BEZIER:
        {
            std::vector<float> A;
            std::vector<float> B;
            std::vector<float> C;
            std::vector<float> D;
            A.resize(m_szDimension);
            B.resize(m_szDimension);
            C.resize(m_szDimension);
            D.resize(m_szDimension);
            get_output(i, A.data(), m_szDimension);
            get_outtangent(i, B.data(), m_szDimension);
            get_intangent(i+1, C.data(), m_szDimension);
            get_output(i + 1, D.data(), m_szDimension);
            for (; sz < szArray; sz++)
                pArray[sz] = bezier(A[sz], B[sz], C[sz], D[sz], remainder);
        }
        break;
    case INTERPOLATION_HERMITE:
        {
            std::vector<float> A;
            std::vector<float> B;
            std::vector<float> C;
            std::vector<float> D;
            A.resize(m_szDimension);
            B.resize(m_szDimension);
            C.resize(m_szDimension);
            D.resize(m_szDimension);
            get_output(i, A.data(), m_szDimension);
            get_outtangent(i, B.data(), m_szDimension);

            get_intangent(i + 1, C.data(), m_szDimension);
            get_output(i + 1, D.data(), m_szDimension);
            for (size_t j = 0; j < m_szDimension; j++)
            {
                B[j] = A[j] + (1.f / 3.f)*B[j];
                C[j] = D[j] - (1.f / 3.f)*C[j];
            }
            for (; sz < szArray; sz++)
                pArray[sz] = bezier(A[sz], B[sz], C[sz], D[sz], remainder);
        }
        break;
    case INTERPOLATION_BSPLINE:
        {
            std::vector<float> A;
            std::vector<float> B;
            std::vector<float> C;
            std::vector<float> D;
            A.resize(m_szDimension);
            B.resize(m_szDimension);
            C.resize(m_szDimension);
            D.resize(m_szDimension);
            get_output(i, B.data(), m_szDimension);
            get_output(i + 1, C.data(), m_szDimension);
            if (i == 0)
            {
                for (size_t j = 0; j < m_szDimension; j++)
                    A[j] = 2.f*B[j] - C[j];
            }
            else
                get_output(i - 1, A.data(), m_szDimension);
            if (i == szNumKeys - 1)
            {
                for (size_t j = 0; j < m_szDimension; j++)
                    D[j] = 2.f*C[j] - B[j];
            }
            else
                get_output(i + 1, D.data(), m_szDimension);
            for (; sz < szArray; sz++)
                pArray[sz] = bspline(A[sz], B[sz], C[sz], D[sz], remainder);
        }
        break;
    default:
    //case INTERPOLATION_STEP:
        get_output(i, pArray, szArray);
        return;
    }
    for (; sz < szArray; sz++)
        pArray[sz] = 0.f;
}



CCL_NAMESPACE_END