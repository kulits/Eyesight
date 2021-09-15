#ifndef __EYESIGHT_STANDALONE_DEFINES_H__
#define __EYESIGHT_STANDALONE_DEFINES_H__

#include <string>
#include "util/util_types.h"

CCL_NAMESPACE_BEGIN

enum EResourceImportFlag
{
    RESOURCE_IMPORT_COLLADA_OBJECT = 1,
    RESOURCE_IMPORT_COLLADA_CAMERA = 2,
    RESOURCE_IMPORT_COLLADA_LIGHT = 4,
    RESOURCE_IMPORT_XML_LIGHT = 8,
};

enum EGroundType
{
    GROUND_NONE = 0,
    GROUND_VISIBLE = 1,
    GROUND_SHADOW_CATCHER = 2,
    GROUND_NUM_TYPES
};

enum ECameraModType
{
    CAMERA_MOD_NONE = 0,
    CAMERA_MOD_NEARFAR = 1,
    CAMERA_MOD_VIEWALL = 2,
};

struct DaeFileInfo
{
    std::string         m_strFilepath;
    bool                m_bClockwise;
    float3              m_f3Translation;
    float3              m_f3Rotation;
    float               m_fScale;
    float               m_fMaterialScale;
    float               m_fAOScale;
    bool                m_bOverlapTolerant;

    DaeFileInfo()
        : m_strFilepath()
        , m_bClockwise(false)
        , m_f3Translation(make_float3(0, 0, 0))
        , m_f3Rotation(make_float3(0, 0, 0))
        , m_fScale(1.f)
        , m_fMaterialScale(1.f)
        , m_fAOScale(1.f)
        , m_bOverlapTolerant(false)
    {
    }
};


CCL_NAMESPACE_END

#endif  __EYESIGHT_STANDALONE_DEFINES_H__