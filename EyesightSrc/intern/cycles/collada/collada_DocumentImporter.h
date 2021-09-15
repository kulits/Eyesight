

#ifndef __COLLADA_DOCUMENTIMPORTER_H__
#define __COLLADA_DOCUMENTIMPORTER_H__

#include <list>
#include <map>
#include <set>
#include <memory>

#include "COLLADAFWAnimationCurve.h"
#include "COLLADAFWAnimationList.h"
#include "COLLADAFWColor.h"
#include "COLLADAFWController.h"
#include "COLLADAFWEffect.h"
#include "COLLADAFWEffectCommon.h"
#include "COLLADAFWILoader.h"
#include "COLLADAFWImage.h"
#include "COLLADAFWInstanceCamera.h"
#include "COLLADAFWInstanceGeometry.h"
#include "COLLADAFWInstanceLight.h"
#include "COLLADAFWIWriter.h"
#include "COLLADAFWMaterial.h"
#include "COLLADAFWMesh.h"
#include "COLLADAFWMorphController.h"
#include "COLLADAFWNode.h"
#include "COLLADAFWSkinController.h"
//{{ azureheaven : 2019-01-21, Subdivision
#include "COLLADAFWPolygons.h"
//}} azureheaven : 2019-01-21, Subdivision


#include "collada/collada_ExtraTags.h"
#include "collada/collada_ImportSettings.h"
#include "collada/collada_internal.h"

#include "kernel/svm/svm_types.h"
#include "util/util_texture.h"
#include "util/util_vector.h"
#include "util/util_transform.h"

#include "render/anientity.h"


//struct bContext;

CCL_NAMESPACE_BEGIN

struct XMLReadState;
class Scene;
class Object;
class Camera;
class Light;
class Image;
class Shader;
class Mesh;
class Joint;
class Animation;

// get node name, or fall back to original id if not present (name is optional)




/** Importer class. */
class ColladaDocumentImporter : COLLADAFW::IWriter
{
public:
    //! Enumeration to denote the stage of import
    //enum ImportStage {
    //	General,		//!< First pass to collect all data except controller
    //	Controller,		//!< Second pass to collect controller data
    //};
    /** Constructor */
    //DocumentImporter(bContext *C, const ImportSettings *import_settings);
    /*CONSTRUCTOR*/     ColladaDocumentImporter(XMLReadState *C, const ColladaImportSettings *import_settings);

    /** Destructor */
    /*DESTRUCTOR*/      ~ColladaDocumentImporter();

    /** Function called by blender UI */
    bool                import();


    /**
     * This method will be called if an error in the loading process occurred and the loader cannot
     * continue to load. The writer should undo all operations that have been performed.
     * \param errorMessage A message containing informations about the error that occurred.
     */
    void                cancel(const COLLADAFW::String& errorMessage);

    /** This is the method called. The writer hast to prepare to receive data.*/
    void                start();

    /** This method is called after the last write* method. No other methods will be called after this.*/
    void                finish();

    bool                writeGlobalAsset(const COLLADAFW::FileInfo*);
    std::string         get_import_version(const COLLADAFW::FileInfo *asset);

    bool                writeScene(const COLLADAFW::Scene*);
    bool                writeVisualScene(const COLLADAFW::VisualScene*);
    bool                writeLibraryNodes(const COLLADAFW::LibraryNodes*);

    bool                writeMaterial(const COLLADAFW::Material*);
    bool                writeEffect(const COLLADAFW::Effect*);
    bool                writeCamera(const COLLADAFW::Camera*);
    bool                writeGeometry(const COLLADAFW::Geometry*);
    bool                writeImage(const COLLADAFW::Image*);
    bool                writeLight(const COLLADAFW::Light*);

    bool                writeAnimation(const COLLADAFW::Animation*);
    bool                writeAnimationList(const COLLADAFW::AnimationList*);
    bool                writeSkinControllerData(const COLLADAFW::SkinControllerData*);
    bool                writeController(const COLLADAFW::Controller*);
    bool                writeFormulas(const COLLADAFW::Formulas*);
    bool                writeKinematicsScene(const COLLADAFW::KinematicsScene*);

    /** Add element and data for UniqueId */
    //bool addExtraTags(const COLLADAFW::UniqueId &uid, ExtraTags *extra_tags);
    /** Get an extisting ExtraTags for uid */
    const ExtraTags*    findExtraTags(const COLLADAFW::UniqueId &uid);
    ExtraTags*          getExtraTags(const COLLADAFW::UniqueId &uid);
    //bool                is_armature(COLLADAFW::Node * node);

    COLLADAFW::ILoader* getLoader() { return m_mLoader;  }

private:

    /** these should not be here */
    //Object*             create_camera_object(COLLADAFW::InstanceCamera*, Scene*);
    //Object*             create_lamp_object(COLLADAFW::InstanceLight*, Scene*);
    //{{ robobeg : 2017-11-07
    //Object* create_instance_node(Object*, COLLADAFW::Node*, COLLADAFW::Node*, Scene*, bool);
    //void    create_instance_node(COLLADAFW::Node*, const Transform& trParent, Scene*, bool);
    //}} robobeg : 2017-11-07
    //void create_constraints(ExtraTags *et, Object *ob);
    //{{ robobeg : 2017-11-07
    //std::vector<Object *> *write_node(COLLADAFW::Node*, COLLADAFW::Node*, Scene*, Object*, bool);

    bool                _bind_property_animation(vector<AniProperty>& vec, ustring ustrID, float fFactor, const std::string& strName, const COLLADAFW::UniqueId& uid, const COLLADAFW::Animatable* pAnimatable);
    bool                _bind_extra_property_animation(vector<AniProperty>& vec, ustring ustrID, float fFactor, const std::string& strName, const COLLADAFW::UniqueId& uid, const ExtraTags& tags);
    bool                _bind_extra_property_animation(vector<AniProperty>& vec, ustring ustrID, float fFactor, const std::string& strName, const COLLADAFW::UniqueId& uid, const ExtraTags::ExtraTag& tag);

    struct MaterialInfo;
//{{ azureheaven : 2019-01-21, Subdivision
    //Mesh*               _register_mesh(const COLLADAFW::Mesh* mesh, std::map<COLLADAFW::MaterialId, size_t>& setMatId);
	struct MeshInfo;
	bool                _register_mesh(MeshInfo& info, const COLLADAFW::Mesh* mesh);
	int					_get_vert_count(const COLLADAFW::Polygons *mp, int iIndex = 0);
//}} azureheaven : 2019-01-21, Subdivision
    struct CameraInfo;
    bool                _register_camera(CameraInfo& info, const COLLADAFW::Camera* pColCamera);
    struct LightInfo;
    bool                _register_light(LightInfo& info, const COLLADAFW::Light* pColLight);
    struct MaterialBinding;
    MaterialBinding*    _prepare_mesh_material_binding(const COLLADAFW::InstanceGeometry*, const COLLADAFW::Node* node
//{{ azureheaven : 2019-01-21, Subdivision
														, bool bSubdivision
//}} azureheaven : 2019-01-21, Subdivision
	);

    struct TexInfo;
    typedef std::map<std::string, TexInfo> TexInfoMap;
    bool                _extract_koginfo_tex_info(const COLLADAFW::EffectCommon* common, const COLLADAFW::Texture& texture, TexInfoMap& map_);
    float3              _extract_koglego_shader_color(const COLLADAFW::Effect* effect);
    TexInfoMap          _extract_koglego_shader_info(const COLLADAFW::Effect* effect);

    Shader*             _create_material_shader(const COLLADAFW::Effect* effect);
    Shader*             _modify_material_shader(const TexInfoMap& map, const ExtraTags* et, Shader* pShader);
//{{ 20180124, azureheaven, Extra Material Infomations 
    Shader*             _modify_material_shader(const float3& vColor, Shader* pShader);
//}} 20180124, azureheaven, Extra Material Infomations 
    Object*             _create_mesh_object(const COLLADAFW::InstanceGeometry*, const COLLADAFW::Node* node, const std::string& name, const Transform& tfmCurrent);
    Light*              _create_light(const COLLADAFW::InstanceLight*, const COLLADAFW::Node* node, const Transform& tfmCurrent);
    Camera*             _create_camera(const COLLADAFW::InstanceCamera*, const COLLADAFW::Node* node, const Transform& tfmCurrent);
    Joint*              _process_node_transforms(const COLLADAFW::Node *node, Transform& trCurrent, Joint* pParentJoint, Transform& trAccum);
    void                _create_scene_from_node(const COLLADAFW::Node*, const Transform& trParent, Joint* pParentJoint, Transform trAccum);
    //}} robobeg : 2017-11-07

    //}} robobeg : 2017-11-07
    //MTex*               create_texture(COLLADAFW::EffectCommon*, COLLADAFW::Texture&, Material*, int, TexIndexTextureArrayMap&);
    //void              write_profile_COMMON(COLLADAFW::EffectCommon*, Material*);

    //void                _translate_anim_recursive(const COLLADAFW::Node*, const COLLADAFW::Node*);
    //void                _translate_animations(const COLLADAFW::Node *node);

    void                _write_node_library(const COLLADAFW::Node*);

    void                _report_unknown_reference(const COLLADAFW::Object* object, const std::string& id);
    void                _report_unknown_reference(const COLLADAFW::UniqueId& uid, const COLLADAFW::Object* object, const std::string& id);
    void                _report_duplicated_reference(const COLLADAFW::Object* object, const std::string& id);

private:

    const ColladaImportSettings *import_settings;

    /** Current import stage we're in. */
    //ImportStage mImportStage;
    COLLADAFW::ILoader* m_mLoader;

    //bContext *mContext;
    XMLReadState        *mContext;

    ColladaUnitConverter
                        m_unitConverter;
    //ArmatureImporter armature_importer;
    //ColladaMeshImporter m_meshImporter;
    //AnimationImporter anim_importer;

    /** TagsMap typedef for uid_tags_map. */
    //typedef std::map<std::string, ExtraTags*> TagsMap;
    /** Tags map of unique id as a string and ExtraTags instance. */
    //TagsMap             uid_tags_map;
    typedef std::map<COLLADAFW::UniqueId, ExtraTags>    
                        ExtraTagsMap;
    ExtraTagsMap        m_map_Uid_ExtraTags;

    //std::map<COLLADAFW::UniqueId, Shader*> uid_material_map;
    //std::map<COLLADAFW::UniqueId, Shader*> uid_effect_map;

    std::map<COLLADAFW::UniqueId, const COLLADAFW::Effect*>
                        m_map_Uid_Effect;

    struct TexInfo
    {
        std::string     m_strImagePath;
        InterpolationType
            m_interpolation;
        ExtensionType   m_extension;
        std::string     m_strUVMap;

        TexInfo()
            : m_interpolation(INTERPOLATION_LINEAR)
            , m_extension(EXTENSION_REPEAT)
        {}
    };



    struct MaterialInfo
    {
        std::string     m_strMateriaName;
        COLLADAFW::UniqueId
                        m_uidEffect;
        Shader*         m_pCyclesShader;

        /*CONSTRUCTOR*/ MaterialInfo()
                            : m_strMateriaName()
                            , m_pCyclesShader(nullptr)
                        {
                        }
    };

    std::map<COLLADAFW::UniqueId, MaterialInfo >
                        m_map_Uid_Material;

    std::map<std::string, COLLADAFW::UniqueId>
                        m_map_id_image;
    std::map<COLLADAFW::UniqueId, std::string>
                        m_map_Uid_Image;

    //std::map<COLLADAFW::UniqueId, Camera*> uid_camera_map;
    struct CameraInfo
    {
        const COLLADAFW::Camera*
                        m_pColCamera;
        Camera*         m_pCyclesCamera;
        int             m_iResolutionX;
        int             m_iResolutionY;
        int             m_iBufferX;
        int             m_iBufferY;

        /*CONSTRUCTOR*/ CameraInfo()
            : m_pColCamera(nullptr)
            , m_pCyclesCamera(nullptr)
            , m_iResolutionX(1)
            , m_iResolutionY(1)
            , m_iBufferX(0)
            , m_iBufferY(0)
        {}

        /*CONSTRUCTOR*/ CameraInfo(CameraInfo&& rhs_)
            : m_pColCamera(rhs_.m_pColCamera)
            , m_pCyclesCamera(rhs_.m_pCyclesCamera)
            , m_iResolutionX(rhs_.m_iResolutionX)
            , m_iResolutionY(rhs_.m_iResolutionY)
            , m_iBufferX(rhs_.m_iBufferX)
            , m_iBufferY(rhs_.m_iBufferY)
        {
            rhs_.m_pCyclesCamera = nullptr;
        }
        /*CONSTRUCTOR*/ CameraInfo(const CameraInfo&) = delete;
        CameraInfo&     operator=(const CameraInfo&) = delete;
        /*DESTRUCTOR*/  ~CameraInfo();
        CameraInfo&     operator=(CameraInfo&& rhs_);
    };

    std::map<COLLADAFW::UniqueId, CameraInfo>
                        m_map_Uid_Camera;

    struct LightInfo
    {
        const COLLADAFW::Light*
                        m_pColLight;
        Light*          m_pCyclesLight;
        //float3          m_f3Color;
        //float           m_fLightingEffect;
        //std::string     m_strFilepath;
        //NodeEnvironmentProjection
        //                m_eProjection;

        /*CONSTRUCTOR*/ LightInfo()
                            : m_pColLight(nullptr)
                            , m_pCyclesLight(nullptr)
                            //, m_f3Color(make_float3(0, 0, 0))
                            //, m_fLightingEffect(1.f)
                            //, m_strFilepath()
                            //, m_eProjection(NODE_ENVIRONMENT_EQUIRECTANGULAR)
                        {
                        }
        /*CONSTRUCTOR*/ LightInfo(LightInfo&& rhs_)
                            : m_pColLight(rhs_.m_pColLight)
                            , m_pCyclesLight(rhs_.m_pCyclesLight)
                            //, m_f3Color(rhs_.m_f3Color)
                            //, m_fLightingEffect(rhs_.m_fLightingEffect)
                            //, m_strFilepath(std::move(rhs_.m_strFilepath))
                            //, m_eProjection(rhs_.m_eProjection)
                        {
                            rhs_.m_pColLight = nullptr;
                            rhs_.m_pCyclesLight = nullptr;
                        }
        /*CONSTRUCTOR*/ LightInfo(const LightInfo&) = delete;
        LightInfo&      operator=(const LightInfo&) = delete;
        /*DESTRUCTOR*/  ~LightInfo();
        LightInfo&      operator=(LightInfo&& rhs_);
    };
    //std::map<COLLADAFW::UniqueId, Lamp*> uid_lamp_map;
    std::map<COLLADAFW::UniqueId, LightInfo>
                        m_map_Uid_Light;
    //std::map<Material*, TexIndexTextureArrayMap> material_texture_mapping_map;

    //std::multimap<COLLADAFW::UniqueId, Object*> object_map;

    struct MaterialBinding
    {
        std::vector<COLLADAFW::UniqueId>
                        m_vecBinding;
        Mesh*           m_pCyclesMesh;

        /*CONSTRUCTOR*/ MaterialBinding()
                            : m_vecBinding()
                            , m_pCyclesMesh(nullptr)
                        {
                        }

        /*CONSTRUCTOR*/ MaterialBinding(MaterialBinding&& rhs_)
                            : m_vecBinding(std::move(rhs_.m_vecBinding))
                            , m_pCyclesMesh(rhs_.m_pCyclesMesh)
                        {
                            rhs_.m_pCyclesMesh = nullptr;
                        }
        /*CONSTRUCTOR*/ MaterialBinding(const MaterialBinding&) = delete;
        MaterialBinding& operator = (const MaterialBinding&) = delete;
        MaterialBinding& operator = (MaterialBinding&& rhs_)
                        {
                            if (this != &rhs_)
                            {
                                m_pCyclesMesh = rhs_.m_pCyclesMesh;
                                rhs_.m_pCyclesMesh = nullptr;
                                m_vecBinding.swap(rhs_.m_vecBinding);
                            }
                            return *this;
                        }

        bool            operator == (const MaterialBinding& rhs_) const;
        bool            operator < (const MaterialBinding& rhs_) const;
    };

    struct MeshInfo
    {
        Mesh*           m_pCyclesMesh;
//{{ azureheaven : 2019-01-21, Subdivision
		Mesh*           m_pCyclesSubdMesh;
//}} azureheaven : 2019-01-21, Subdivision
        std::map<COLLADAFW::MaterialId, size_t>
                        m_mapMaterialIdIndex;
        std::list<MaterialBinding>
                        m_listMaterialBinding;

        /*CONSTRUCTOR*/ MeshInfo()
                            : m_pCyclesMesh( nullptr )
//{{ azureheaven : 2019-01-21, Subdivision
							, m_pCyclesSubdMesh( nullptr )
//}} azureheaven : 2019-01-21, Subdivision
                            , m_mapMaterialIdIndex()
                            , m_listMaterialBinding()
                        {
                        }
        /*CONSTRUCTOR*/ MeshInfo(const MeshInfo& rhs) = delete;
        /*CONSTRUCTOR*/ MeshInfo(MeshInfo&& rhs_)
                            : m_pCyclesMesh(rhs_.m_pCyclesMesh)
//{{ azureheaven : 2019-01-21, Subdivision
							, m_pCyclesSubdMesh( rhs_.m_pCyclesSubdMesh )
//}} azureheaven : 2019-01-21, Subdivision
                            , m_mapMaterialIdIndex(std::move(rhs_.m_mapMaterialIdIndex))
                            , m_listMaterialBinding(std::move(rhs_.m_listMaterialBinding))
                        {
                            rhs_.m_pCyclesMesh = nullptr;
//{{ azureheaven : 2019-01-21, Subdivision
							rhs_.m_pCyclesSubdMesh = nullptr;
//}} azureheaven : 2019-01-21, Subdivision
                        }
        /*DESTRUCTOR*/  ~MeshInfo();
        MeshInfo&       operator = (const MeshInfo& rhs) = delete;
        MeshInfo&       operator = (MeshInfo&& rhs);
    };

    std::map<COLLADAFW::UniqueId, MeshInfo>
                        m_map_Uid_Mesh;

    std::map<COLLADAFW::UniqueId, const Animation*>
                        m_map_Uid_Animation;

    std::map<COLLADAFW::UniqueId, const COLLADAFW::AnimationList*>
                        m_map_Uid_AnimationList;

    std::map<COLLADAFW::UniqueId, const COLLADAFW::Node*>
                        m_map_Uid_Node;

	//std::vector<const COLLADAFW::VisualScene*> vscenes;
    std::map<COLLADAFW::UniqueId, const COLLADAFW::VisualScene*> 
                        m_map_Uid_VisualScene;

	//std::vector<Object*> libnode_ob;
    COLLADAFW::UniqueId m_uidColVisualScene;
	
	//std::map<COLLADAFW::UniqueId, const COLLADAFW::Node*> 
 //                       m_map_Uid_RootJoint; // find root joint by child joint uid, for bone tree evaluation during resampling
	//std::map<COLLADAFW::UniqueId, const COLLADAFW::Object*> FW_object_map;



	std::string         import_from_version;
};

CCL_NAMESPACE_END


#endif
