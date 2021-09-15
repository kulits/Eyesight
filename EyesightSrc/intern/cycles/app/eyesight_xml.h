
#ifndef __EYESIGHT_XML_H__
#define __EYESIGHT_XML_H__

#include "graph/node_xml.h"
#include "util/util_transform.h"
#include <string>
#include <set>
#include "app/eyesight_standalone_defines.h"
#include "app/eyesight_version.h"
#include "kernel/svm/svm_types.h"
#include "util/util_image.h"
#include "movie/movie_format.h"
#include "movie/image_format.h"

CCL_NAMESPACE_BEGIN

class BufferParams;
class Material;
class Mesh;
class Postprocess;
class PostprocessGraph;
class Scene;
class SessionParams;
class Shader;
class BoundBox;
class ShaderGraph;

struct EnvironmentMapInfo
{
    std::string         m_strFilepath;
    float3              m_f3Color;
    float               m_fLightingEffect;
    NodeEnvironmentProjection
                        m_eProjection;
    Transform           m_tfm;
    int                 m_max_bounces;
    int                 m_samples;

    EnvironmentMapInfo();

    bool                is_mergeable(const EnvironmentMapInfo& rhs_) const;
    bool                merge(const EnvironmentMapInfo& rhs_);
    bool                is_valid() const { return m_f3Color.x > 0.f || m_f3Color.y > 0.f || m_f3Color.z > 0.f; }
};


//{{ robobeg: 2018-07-27
//struct XMLReadState : public XMLReader
struct XMLReadState
//}} robobeg: 2018-07-27
{
    Scene*              scene;		/* scene pointer */
    Postprocess*        postprocess;
    PostprocessGraph*   postprocessGraph;
    Transform           tfm;		/* current transform state */
    string              base;		/* base path to current file*/
    //float               dicing_rate;	/* current dicing rate */
    bool                animation;

    std::vector<EnvironmentMapInfo>
                        vecEnvMapInfo;
    std::vector<std::string>
                        vecStrParam;
    EnvironmentMapInfo  envMapBackground;
//{{ robobeg : DEBUGGING
    //std::multimap<ustring, Mesh*>		
    //                    mapMeshes;
//}} robobeg : DEBUGGING
    Mesh*               pUnitSphere;
    Mesh*               pUnitCircle;
    Mesh*               pUnitSquare;

    SessionParams&      session_params;
    BufferParams&       buffer_params;
    int                 coption_samples;

    int                 resolution_x;
    int                 resolution_y;
    int                 buffer_x;
    int                 buffer_y;
//{{ robobeg: 2018-03-14, MESH_LIGHT_SAMPLING_WEIGHT
    int                 mesh_light_sampling_weight;
//}} robobeg: 2018-03-14, MESH_LIGHT_SAMPLING_WEIGHT
    std::string         strActivePreset;
    bool                bPresetProcessed;
    float3              vPresetEuler;
    std::string         strActivePostprocess;
    std::string         strActiveCamera;
    bool                bShowLight;
    bool                bUseAnimatedSeed;

    uint                uResourceImportFlags;
    //bool                bColladaClockwiseWinding;
    bool                bCameraSetted;

    int                 include_level;
    ShaderGraph*        background_shader_graph;
    int                 background_sample_map_resolution;
    std::map<ustring, pugi::xml_node>
                        mapXmlGroup;
    std::vector<pugi::xml_document*>
                        vecXmlDoc;
    vector<MovieFormat>  vecMovieFormat;
    vector<ImageFormat>  vecImageFormat;

    float               fLightIntensity;
    float3              vLightColor;
                       
//{{ azureheaven: 20190228, spot control
	std::string			strNodeIdToHide;
//}} azureheaven: 20190228, spot control

    enum EErrorType
    {
        ERROR_UNKNOWN = 0,
        ERROR_XML_PARSER = 1,
        ERROR_COLLADA_PARSER = 2,
        ERROR_RENDER_DEVICE = 3,
        ERROR_NUMS
    };

    XMLReadState(SessionParams& s_, BufferParams& b_);

    virtual ~XMLReadState();

    bool                register_material_shader(ustring ustrMaterialName, Shader* pShader, bool bReplace = false);
    Shader*             create_shader();
    Shader*             clone_shader(const Shader& refShader);
    Shader*             find_material(const char* pszMaterialName);
    Shader*             find_material(ustring ustrMaterialName);
    void                mark_used_shader(Shader* pShader );
    bool                check_used_shader(Shader* pShader);
    void                add_environment_map(const EnvironmentMapInfo& info);

    void                report_error(EErrorType eErrorType, const std::string& strError);
    void                report_warning(EErrorType eErrorType, const std::string& strError);
    void                report_xml_error(const std::string& strError);
    void                report_xml_warning(const std::string& strError);
    void                report_collada_error(const std::string& strError);
    void                report_collada_warning(const std::string& strWarniong);
    bool                has_error_reported() const { return bError; }

private:

    std::map<ustring, Shader*>
                        mapMaterials;
    std::set<Shader*>   m_setShadersCreated;
    std::set<Shader*>   m_setShadersUsed;
    bool                bError;

};

struct XmlReadFileParam
{
    Scene*                   scene;
    Postprocess*             postprocess;
    std::string              strExeBase;
    std::string              strFilepath;
    std::vector<std::string> vecExtraPath;
    std::vector<DaeFileInfo> vecDaeFilepath;
    std::vector<std::string> vecStrParam;
    SessionParams&           session_params;        // INOUT
    BufferParams&            buffer_params;         // INOUT
    uint                     uResourceImportFlags;
    bool                     bAnimation;
    bool                     bUseAnimatedSeed;      // INOUT
    float                    fTimeStart;
    float                    fTimeEnd;
    int                      iFrameStart;           // INOUT
    int                      iFrameEnd;             // INOUT
    int                      iFrameCurrent;         // INOUT
    float                    fSubFrame;
    int                      iFps;                  // INOUT
    float                    fFpsBase;              // INOUT
    std::string              strMoviePreset;
    vector<MovieFormat>&     vecMovieFormat;        // INOUT
    std::string             strImagePreset;
    vector<ImageFormat>&     vecImageFormat;        // INOUT
    //bool                     bColladaClockwise;
    std::string              strPreset;
    float3                   vPresetEuler;
    std::string              strPostprocess;
    std::string              strCamera;
    ECameraModType           eCameraModType;
    EGroundType              eGroundType;
    float3                   vGroundColor;
    std::string              strGroundMaterial;
    float                    fGroundHeight;
    bool                     bAbsGroundHeight;
    bool                     bShowLight;
    EnvironmentMapInfo       envMap;
    float                    fLightIntensity;
    float3                   vLightColor;
//{{ azureheaven: 20190228, spot control
	std::string				 strNodeIdToHide;
//}} azureheaven: 20190228, spot control

    XmlReadFileParam(SessionParams& session_params_, BufferParams& buffer_params_, vector<MovieFormat>& vecMovieFormats_, vector<ImageFormat>& vecImageFormats_)
        : scene(nullptr)
        , postprocess(nullptr)
        , session_params(session_params_)
        , buffer_params(buffer_params_)
        , uResourceImportFlags(0)
        , bAnimation(false)
        , bUseAnimatedSeed(false)
        , fTimeStart(0.f)
        , fTimeEnd(0.f)
        , iFrameStart(0)
        , iFrameEnd(0)
        , iFrameCurrent(0)
        , fSubFrame(0.f)
        , iFps(0)
        , fFpsBase(1.f)
        , vecMovieFormat(vecMovieFormats_)
        , vecImageFormat(vecImageFormats_)
        //, bColladaClockwise(false)
        , eCameraModType(CAMERA_MOD_NONE)
        , eGroundType(GROUND_NONE)
        , vGroundColor(make_float3(1,1,1))
        , fGroundHeight(0.f)
        , bAbsGroundHeight(false)
        , bShowLight(false)
        , fLightIntensity(1.f)
        , vLightColor(make_float3(1,1,1))
//{{ azureheaven: 20190228, spot control
		, strNodeIdToHide()
//}} azureheaven: 20190228, spot control
        , vecStrParam()    
    {
    }
};


bool xml_read_file(XmlReadFileParam& param);

/* macros for importing */

#define RAD2DEGF(_rad) ((float)(_rad) * (float)(180.0 / M_PI))
#define DEG2RADF(_deg) ((float)(_deg) * (float)(M_PI / 180.0))



CCL_NAMESPACE_END

#endif /* __EYESIGHT_XML_H__ */
