

#include <string>
#include <map>
#include <set>
#include <algorithm> // sort()
#include <utility>
#include <boost/algorithm/string.hpp>

#include "app/eyesight_xml.h"
#include "app/eyesight_version.h"

#include "Math/COLLADABUMathVector3.h"
#include "COLLADAFWAnimation.h"
#include "COLLADAFWAnimationCurve.h"
#include "COLLADAFWArrayPrimitiveType.h"
#include "COLLADAFWCamera.h"
#include "COLLADAFWColorOrTexture.h"
#include "COLLADAFWIndexList.h"
#include "COLLADAFWLibraryNodes.h"
#include "COLLADAFWLight.h"
#include "COLLADAFWLookAt.h"
#include "COLLADAFWMatrix.h"
#include "COLLADAFWMeshPrimitiveWithFaceVertexCount.h"
#include "COLLADAFWNode.h"
#include "COLLADAFWPolygons.h"
#include "COLLADAFWRoot.h"
#include "COLLADAFWRotate.h"
#include "COLLADAFWSampler.h"
#include "COLLADAFWScale.h"
#include "COLLADAFWScene.h"
#include "COLLADAFWStableHeaders.h"
#include "COLLADAFWTransformation.h"
#include "COLLADAFWTranslate.h"
#include "COLLADAFWTrifans.h"
#include "COLLADAFWTristrips.h"
#include "COLLADAFWTypes.h"
#include "COLLADAFWUniqueId.h"
#include "COLLADAFWVisualScene.h"

#include "COLLADASaxFWLLoader.h"
#include "COLLADASaxFWLIExtraDataCallbackHandler.h"


//extern "C" {
#include "util/util_bli_listbase.h"
#include "util/util_bli_math_base.h"
#include "util/util_bli_string.h"
#include "util/util_bli_utildefines.h"
#include "util/util_bli_fileops.h"

//#include "BKE_camera.h"
//#include "BKE_main.h"
//#include "BKE_lamp.h"
//#include "BKE_library.h"
//#include "BKE_texture.h"
//#include "BKE_fcurve.h"
//#include "BKE_depsgraph.h"
//#include "BKE_scene.h"
//#include "BKE_global.h"
//#include "BKE_material.h"
//#include "BKE_image.h"

#include "util/util_bli_path_util.h"

//#include "DNA_camera_types.h"
//#include "DNA_lamp_types.h"

//#include "RNA_access.h"

//#include "MEM_guardedalloc.h"
#include "util/util_aligned_malloc.h"
#include "util/util_foreach.h"
#include "util/util_hash.h"
#include "util/util_path.h"
#include "util/util_vector.h"
#include "util/util_string.h"

//#include "WM_api.h"
//#include "WM_types.h"
//
//}

#include "collada/collada_ExtraHandler.h"
#include "collada/collada_ErrorHandler.h"
#include "collada/collada_DocumentImporter.h"

#include "collada/collada_internal.h"
//#include "collada_utils.h"
#include "collada/collada_utils.h"

#include "render/anientity.h"
#include "render/animation.h"
#include "render/anitransform.h"
#include "render/camera.h"
#include "render/shader.h"
#include "render/object.h"
#include "render/mesh.h"
#include "render/graph.h"
#include "render/nodes.h"
#include "render/light.h"
#include "render/joint.h"
//{{ azureheaven : 2019-01-21, Subdivision
#include "render/session.h"
//}} azureheaven : 2019-01-21, Subdivision


CCL_NAMESPACE_BEGIN


#define  COLLADA_OBJECT_NAME_OR_ID(cobject) \
    ((cobject)->getName().empty() == false ? (cobject)->getName() : (cobject)->getOriginalId())

static int _convert_hex(char c)
{
    if (c >= '0' && c <= '9')
        return c - '0';
    if (c >= 'A' && c <= 'F')
        return (c - 'A') + 10;
    if (c >= 'a' && c <= 'f')
        return (c - 'a') + 10;
    return -1;
}

static std::string _restore_escaped_string(const std::string& str)
{
    std::string strRestored;

    strRestored.reserve(str.size());
    for (auto iter = str.begin(); iter != str.end(); )
    {
        char a = *(iter++);
        if (a == '%' && iter != str.end() )
        {
            char b = *(iter++);
            int  iHigh = _convert_hex(b);
            if (iter != str.end() && iHigh >= 0 )
            {
                char c = *(iter++);
                int iLow = _convert_hex(c);
                if (iLow >= 0)
                {
                    strRestored.push_back((char)(iHigh * 16 + iLow));
                }
                else
                {
                    strRestored.push_back('%');
                    --iter;
                    --iter;
                }
            }
            else
            {
                strRestored.push_back('%');
                --iter;
            }
        }
        else
        {
            strRestored.push_back(a);
        }
    }
    return strRestored;
}

static std::string _restore_escaped_xmltag(const std::string& str)
{
    std::string strRestored;

    strRestored.reserve(str.size());
    for (auto iter = str.begin(); iter != str.end();)
    {
        char a = *(iter++);
        if (a == ':' && iter != str.end())
        {
            char b = *(iter++);
            int  iHigh = _convert_hex(b);
            if (iter != str.end() && iHigh >= 0)
            {
                char c = *(iter++);
                int iLow = _convert_hex(c);
                if (iLow >= 0)
                {
                    strRestored.push_back((char)(iHigh * 16 + iLow));
                }
                else
                {
                    strRestored.push_back(':');
                    --iter;
                    --iter;
                }
            }
            else
            {
                strRestored.push_back(':');
                --iter;
            }
        }
        else
        {
            strRestored.push_back(a);
        }
    }
    return strRestored;
}






ColladaDocumentImporter::MeshInfo::~MeshInfo()
{
    if (m_pCyclesMesh)
        delete m_pCyclesMesh;
//{{ azureheaven : 2019-01-21, Subdivision
	if (m_pCyclesSubdMesh)
		delete m_pCyclesSubdMesh;
//}} azureheaven : 2019-01-21, Subdivision
}

ColladaDocumentImporter::MeshInfo&       ColladaDocumentImporter::MeshInfo::operator = (MeshInfo&& rhs_)
{
    if (this != &rhs_)
    {
        Mesh* pOldMesh = m_pCyclesMesh;
        m_pCyclesMesh = rhs_.m_pCyclesMesh;
        rhs_.m_pCyclesMesh = nullptr;
        m_mapMaterialIdIndex.swap(rhs_.m_mapMaterialIdIndex);
        m_listMaterialBinding.swap(rhs_.m_listMaterialBinding);
        if (pOldMesh)
            delete pOldMesh;
//{{ azureheaven : 2019-01-21, Subdivision
		pOldMesh = m_pCyclesSubdMesh;
		m_pCyclesSubdMesh = rhs_.m_pCyclesSubdMesh;
		rhs_.m_pCyclesSubdMesh = nullptr;
		if (pOldMesh)
			delete pOldMesh;
//}} azureheaven : 2019-01-21, Subdivision
    }
    return *this;
}


/*DESTRUCTOR*/  ColladaDocumentImporter::CameraInfo::~CameraInfo()
{
    if (m_pCyclesCamera)
    {
        delete m_pCyclesCamera;
        m_pCyclesCamera = nullptr;
    }
    m_pColCamera = nullptr;
}

ColladaDocumentImporter::CameraInfo&      ColladaDocumentImporter::CameraInfo::operator=(CameraInfo&& rhs_)
{
    if (this != &rhs_)
    {
        m_pColCamera = rhs_.m_pColCamera;
        rhs_.m_pColCamera = nullptr;
        Camera* pOld = m_pCyclesCamera;
        m_pCyclesCamera = rhs_.m_pCyclesCamera;
        rhs_.m_pCyclesCamera = nullptr;
        m_iResolutionX = rhs_.m_iResolutionX;
        m_iResolutionY = rhs_.m_iResolutionY;
        m_iBufferX = rhs_.m_iBufferX;
        m_iBufferY = rhs_.m_iBufferY;
        if (pOld)
            delete pOld;
    }
    return *this;
}


/*DESTRUCTOR*/  ColladaDocumentImporter::LightInfo::~LightInfo()
{
    if (m_pCyclesLight)
    {
        delete m_pCyclesLight;
        m_pCyclesLight = nullptr;
    }
}

ColladaDocumentImporter::LightInfo&      ColladaDocumentImporter::LightInfo::operator=(LightInfo&& rhs_)
{
    if (this != &rhs_)
    {
        m_pColLight = rhs_.m_pColLight;
        rhs_.m_pColLight = nullptr;
        Light* pOld = m_pCyclesLight;
        m_pCyclesLight = rhs_.m_pCyclesLight;
        rhs_.m_pCyclesLight = nullptr;
        //m_f3Color = rhs_.m_f3Color;
        //m_fLightingEffect = rhs_.m_fLightingEffect;
        //m_strFilepath.swap(rhs_.m_strFilepath);
        //m_eProjection = rhs_.m_eProjection;
        if (pOld)
            delete pOld;
    }
    return *this;
}


static unsigned    _read_extra_visibility(const ExtraTags *et, bool bDefaultCameraVisible)
{
    if (et == nullptr)
        return ~0;
    unsigned uFlags = ~0;
    if (bDefaultCameraVisible == false )
        uFlags &= ~PATH_RAY_CAMERA;

    bool bOnOff = false;

    if (et->setData(Object::s_cvisibility_camera, &bOnOff))
    {
        if (bOnOff == true)
            uFlags |= PATH_RAY_CAMERA;
        else
            uFlags &= ~PATH_RAY_CAMERA;
    }
    if (et->setData(Object::s_cvisibility_diffuse, &bOnOff) && bOnOff == false)
        uFlags &= ~PATH_RAY_DIFFUSE;
    if (et->setData(Object::s_cvisibility_glossy, &bOnOff) && bOnOff == false)
        uFlags &= ~PATH_RAY_GLOSSY;
    if (et->setData(Object::s_cvisibility_transmission, &bOnOff) && bOnOff == false)
        uFlags &= ~PATH_RAY_TRANSMIT;
    if (et->setData(Object::s_cvisibility_shadow, &bOnOff) && bOnOff == false)
        uFlags &= ~PATH_RAY_SHADOW;
    if (et->setData(Object::s_cvisibility_scatter, &bOnOff) && bOnOff == false)
        uFlags &= ~PATH_RAY_VOLUME_SCATTER;

    return uFlags;
}


/*
 * COLLADA Importer limitations:
 * - no multiple scene import, all objects are added to active scene
 */

// #define COLLADA_DEBUG
// creates empties for each imported bone on layer 2, for debugging
// #define ARMATURE_TEST

//ColladaDocumentImporter::ColladaDocumentImporter(bContext *C, const ImportSettings *import_settings) :
ColladaDocumentImporter::ColladaDocumentImporter(XMLReadState *C, const ColladaImportSettings *import_settings) :
	import_settings(import_settings),
	//mImportStage(General),
	mContext(C)
	//armature_importer(&m_unitConverter, &m_meshImporter, CTX_data_scene(C), import_settings),
	//m_meshImporter(&m_unitConverter, &armature_importer, CTX_data_scene(C))
    //m_meshImporter(m_unitConverter, C),
	//anim_importer(&m_unitConverter, &armature_importer, CTX_data_scene(C))
{
    m_mLoader = nullptr;
    m_uidColVisualScene = COLLADAFW::UniqueId::INVALID;
}

ColladaDocumentImporter::~ColladaDocumentImporter()
{
	//TagsMap::iterator etit;
	//etit = uid_tags_map.begin();
	//while (etit != uid_tags_map.end()) {
	//	delete etit->second;
	//	etit++;
	//}

    m_map_Uid_Camera.clear();
}

bool ColladaDocumentImporter::import()
{


    assert(m_mLoader == nullptr);

    ErrorHandler errorHandler;
    COLLADASaxFWL::Loader loader(&errorHandler);
    m_mLoader = &loader;
    COLLADAFW::Root root(&loader, this);
	//ExtraHandler *ehandler = new ExtraHandler(this, &(this->anim_importer));
    ColladaExtraHandler *ehandler = new ColladaExtraHandler(this);
	
    loader.registerExtraDataCallbackHandler(ehandler);

	// deselect all to select new objects
	//BKE_scene_base_deselect_all(CTX_data_scene(mContext));

    std::string mFilename = path_standardized_join(this->import_settings->pathbase, this->import_settings->filename);
	const std::string encodedFilename = bc_url_encode(mFilename);
	if (!root.loadDocument(encodedFilename)) 
    {
        mContext->report_collada_error(string_printf("COLLADA file '%s' load error.", mFilename.c_str()));
        m_mLoader = nullptr;
		delete ehandler;
		return false;
	}
	
	if (errorHandler.hasError())
    {
        mContext->report_collada_error(string_printf("COLLADA file parse error"));
        m_mLoader = nullptr;
		delete ehandler;
		return false;
	}
	
	/** TODO set up scene graph and such here */
	
	//mImportStage = Controller;
	//
	//COLLADASaxFWL::Loader loader2;
	//COLLADAFW::Root root2(&loader2, this);
	//
	//if (!root2.loadDocument(encodedFilename)) {
	//	fprintf(stderr, "COLLADAFW::Root::loadDocument() returned false on 2nd pass");
	//	delete ehandler;
	//	return false;
	//}
    m_mLoader = nullptr;
	delete ehandler;

	return true;
}

void ColladaDocumentImporter::cancel(const COLLADAFW::String& errorMessage)
{
	// TODO: if possible show error info
	//
	// Should we get rid of invisible Meshes that were created so far
	// or maybe create objects at coordinate space origin?
	//
	// The latter sounds better.
}

void ColladaDocumentImporter::start()
{
}

void ColladaDocumentImporter::finish()
{
	//if (mImportStage != General)
	//	return;

	//Main *bmain = CTX_data_main(mContext);
	// TODO: create a new scene except the selected <visual_scene> - use current blender scene for it
	//Scene *sce = CTX_data_scene(mContext);
	//m_unitConverter.calculate_scale(*sce);

	//std::vector<Object *> *objects_to_scale = new std::vector<Object *>();

	/** TODO Break up and put into 2-pass parsing of DAE */
	//std::vector<const COLLADAFW::VisualScene *>::iterator it;
	//for (it = vscenes.begin(); it != vscenes.end(); it++) 

//{{ robobeg: 2018-10-08
    //Transform unit_trans = m_unitConverter.get_scale() * m_unitConverter.get_rotation();
    Transform unit_trans = m_unitConverter.get_transform();
//}} robobeg: 2018-10-08

    if (m_map_Uid_VisualScene.size() == 1)
    {
        m_uidColVisualScene = m_map_Uid_VisualScene.begin()->first;
    }
    if (m_uidColVisualScene.isValid() == false )
    {
        mContext->report_collada_error(string_printf("visual scene is not defined"));
    }
    else
    {
		//PointerRNA sceneptr, unit_settings;
		//PropertyRNA *system, *scale;
		//
		// for scene unit settings: system, scale_length

		//RNA_id_pointer_create(&sce->id, &sceneptr);
		//unit_settings = RNA_pointer_get(&sceneptr, "unit_settings");
		//system = RNA_struct_find_property(&unit_settings, "system");
		//scale = RNA_struct_find_property(&unit_settings, "scale_length");

		//if (this->import_settings->import_units) 
  //      {
		//	
		//	switch (m_unitConverter.isMetricSystem()) {
  //              case ColladaUnitConverter::Metric:
		//			RNA_property_enum_set(&unit_settings, system, USER_UNIT_METRIC);
		//			break;
  //              case ColladaUnitConverter::Imperial:
		//			RNA_property_enum_set(&unit_settings, system, USER_UNIT_IMPERIAL);
		//			break;
		//		default:
		//			RNA_property_enum_set(&unit_settings, system, USER_UNIT_NONE);
		//			break;
		//	}
		//	float unit_factor = m_unitConverter.getLinearMeter();
		//	RNA_property_float_set(&unit_settings, scale, unit_factor);
		//	fprintf(stdout, "Collada: Adjusting Blender units to Importset units: %f.", unit_factor);

		//}

		// Write nodes to scene
		//const COLLADAFW::NodePointerArray& roots = (*it)->getRootNodes();
        auto iter = m_map_Uid_VisualScene.find(m_uidColVisualScene);
        if (iter == m_map_Uid_VisualScene.end() || iter->second == nullptr)
        {
            mContext->report_collada_error(string_printf("visual scene is not defined"));
        }
        else
        {
            const COLLADAFW::NodePointerArray& roots = iter->second->getRootNodes();
		    for (unsigned int i = 0; i < roots.getCount(); i++) 
            {
			    //std::vector<Object *> *objects_done = _create_scene_from_node(roots[i], NULL, sce, NULL, false);
                _create_scene_from_node(roots[i], unit_trans, nullptr, unit_trans);
                //if (objects_done != nullptr)
                //{
                //    objects_to_scale->insert(objects_to_scale->end(), objects_done->begin(), objects_done->end());
                //    delete objects_done;
                //}

                //_translate_anim_recursive(roots[i], nullptr);
		    }
        }

		// update scene
		//DAG_relations_tag_update(bmain);
		//WM_event_add_notifier(mContext, NC_OBJECT | ND_TRANSFORM, NULL);

        //m_meshImporter.optimize_material_assignements();

	}



//	armature_importer.set_tags_map(this->uid_tags_map);
//	armature_importer.make_armatures(mContext, *objects_to_scale);
//	armature_importer.make_shape_keys();
//	DAG_relations_tag_update(bmain);
//
//#if 0
//	armature_importer.fix_animation();
//#endif

	//for (std::vector<const COLLADAFW::VisualScene *>::iterator it = vscenes.begin(); it != vscenes.end(); it++) {
	//	const COLLADAFW::NodePointerArray& roots = (*it)->getRootNodes();

	//	for (unsigned int i = 0; i < roots.getCount(); i++) {
	//		translate_anim_recursive(roots[i], NULL, NULL);
	//	}
	//}

	//if (libnode_ob.size()) 
 //   {
	//	Scene *sce = CTX_data_scene(mContext);

	//	fprintf(stderr, "got %d library nodes to free", (int)libnode_ob.size());
	//	// free all library_nodes
	//	std::vector<Object *>::iterator it;
	//	for (it = libnode_ob.begin(); it != libnode_ob.end(); it++) {
	//		Object *ob = *it;

	//		Base *base = BKE_scene_base_find(sce, ob);
	//		if (base) {
	//			BLI_remlink(&sce->base, base);
	//			BKE_libblock_free_us(G.main, base->object);
	//			if (sce->basact == base)
	//				sce->basact = NULL;
	//			MEM_freeN(base);
	//		}
	//	}
	//	libnode_ob.clear();

	//	DAG_relations_tag_update(bmain);
	//}
	
	//bc_match_scale(objects_to_scale, m_unitConverter, !this->import_settings->import_units);

	//delete objects_to_scale;
}


//void ColladaDocumentImporter::_translate_anim_recursive(const COLLADAFW::Node *node, const COLLADAFW::Node *par )
//{
//
//	// The split in #29246, rootmap must point at actual root when
//	// calculating bones in apply_curves_as_matrix. - actual root is the root node.
//	// This has to do with inverse bind poses being world space
//	// (the sources for skinned bones' restposes) and the way
//	// non-skinning nodes have their "restpose" recursively calculated.
//	// XXX TODO: design issue, how to support unrelated joints taking
//	// part in skinning.
//	if (par && par->getType() == COLLADAFW::Node::JOINT) 
//    {
//		// par is root if there's no corresp. key in root_map
//        auto iter = m_map_Uid_RootJoint.find(par->getUniqueId());
//        if (iter == m_map_Uid_RootJoint.end())
//            m_map_Uid_RootJoint[node->getUniqueId()] = node;
//        else
//            m_map_Uid_RootJoint[node->getUniqueId()] = iter->second;
//	}
//
//#if 0
//	COLLADAFW::Transformation::TransformationType types[] = {
//		COLLADAFW::Transformation::ROTATE,
//		COLLADAFW::Transformation::SCALE,
//		COLLADAFW::Transformation::TRANSLATE,
//		COLLADAFW::Transformation::MATRIX
//	};
//
//	Object *ob;
//#endif
//	unsigned int i;
//
//	if (node->getType() == COLLADAFW::Node::JOINT && par == NULL)
//    {
//		// For Skeletons without root node we have to simulate the
//		// root node here and recursively enter the same function
//		// XXX: maybe this can be made more elegant.
//        _translate_anim_recursive(node, node);// , parob);
//	}
//	else 
//    {
//		_translate_animations(node);
//		const COLLADAFW::NodePointerArray &children = node->getChildNodes();
//		for (i = 0; i < children.getCount(); i++) {
//			_translate_anim_recursive(children[i], node);
//		}
//	}
//}

//void    ColladaDocumentImporter::_translate_animations(const COLLADAFW::Node *node)
//{
//}



/**
 * If the imported file was made with Blender, return the Blender version used,
 * otherwise return an empty std::string
 */
std::string ColladaDocumentImporter::get_import_version(const COLLADAFW::FileInfo *asset)
{
	const char AUTORING_TOOL[] = "authoring_tool";
	const std::string BLENDER("Blender ");
	const COLLADAFW::FileInfo::ValuePairPointerArray &valuePairs = asset->getValuePairArray();
	for ( size_t i = 0, count = valuePairs.getCount(); i < count; ++i)
	{
		const COLLADAFW::FileInfo::ValuePair* valuePair = valuePairs[i];
		const COLLADAFW::String& key = valuePair->first;
		const COLLADAFW::String& value = valuePair->second;
		if ( key == AUTORING_TOOL )
		{
			if (value.compare(0, BLENDER.length(), BLENDER) == 0)
			{
				// Was made with Blender, now get version string
				std::string v            = value.substr(BLENDER.length());
				std::string::size_type n = v.find(" ");
				if (n > 0) {
					return v.substr(0,n);
				}
			}
		}
	}
	return "";
}

/** When this method is called, the writer must write the global document asset.
 * \return The writer should return true, if writing succeeded, false otherwise.*/
bool ColladaDocumentImporter::writeGlobalAsset(const COLLADAFW::FileInfo *asset)
{
	m_unitConverter.read_asset(asset, this->import_settings->dae_translation, this->import_settings->dae_rotation, this->import_settings->dae_scale);
	import_from_version = get_import_version(asset);
	//anim_importer.set_import_from_version(import_from_version);
	return true;
}


void ColladaDocumentImporter::_report_unknown_reference(const COLLADAFW::Object* object, const std::string& id)
{
    COLLADAFW::UniqueId uid = object->getUniqueId();
    COLLADAFW::ClassId cid = object->getClassId();
 /*   std::string id = node.getOriginalId();
    std::string name = node.getName();*/
    mContext->report_collada_error(string_printf("object UniqueId = \"%s\" name/id==\"%s\" refers to an undefined COLLADA object(type %d).",
        uid.toAscii().c_str(),
        id.c_str(),
        cid));
}

void ColladaDocumentImporter::_report_unknown_reference(const COLLADAFW::UniqueId& uid_, const COLLADAFW::Object* object, const std::string& id)
{
    COLLADAFW::UniqueId uid = object->getUniqueId();
    COLLADAFW::ClassId cid = object->getClassId();
    /*   std::string id = node.getOriginalId();
    std::string name = node.getName();*/
    mContext->report_collada_error(string_printf("instance UniqueId = \"%s\" of object UniqueId=\"%s\" name/id==\"%s\" refers to an undefined COLLADA object(type %d).",
        uid_.toAscii().c_str(),
        uid.toAscii().c_str(),
        id.c_str(),
        cid));
}


void    ColladaDocumentImporter::_report_duplicated_reference(const COLLADAFW::Object* object, const std::string& id)
{
    COLLADAFW::UniqueId uid = object->getUniqueId();
    COLLADAFW::ClassId cid = object->getClassId();
    mContext->report_collada_error(string_printf("object UniqueId = \"%s\" name/id==\"%s\" refers to an undefined COLLADA object(type %d).",
        uid.toAscii().c_str(),
        id.c_str(),
        cid));
}


bool    ColladaDocumentImporter::_bind_property_animation(vector<AniProperty>& vec, ustring ustrID, float fFactor, const std::string& strName, const COLLADAFW::UniqueId& uid, const COLLADAFW::Animatable* pAnimatable)
{
    if (ustrID.empty() == true || pAnimatable == nullptr)
        return false;
    if (pAnimatable->getAnimationList().isValid() == false)
        return false;
    auto iter = m_map_Uid_AnimationList.find(pAnimatable->getAnimationList());
    if (iter == m_map_Uid_AnimationList.end() || iter->second == nullptr )
    {
        mContext->report_collada_error(string_printf("Couldn't bind animation to property '%s' in '%s(%s)'.", ustrID.c_str(), strName.c_str()
            , uid.toAscii().c_str()));
        return false;
    }
    const auto& bindings = iter->second->getAnimationBindings();
    size_t szCount = bindings.getCount();
    bool bBound = false;
    for (size_t i = 0; i < szCount; i++ )
    {
        auto iterAnim = m_map_Uid_Animation.find(bindings[i].animation);
        if (m_map_Uid_Animation.size() == 1)
            iterAnim = m_map_Uid_Animation.begin();
        if (iterAnim == m_map_Uid_Animation.end() || iterAnim->second == nullptr)
        {
            mContext->report_collada_error(string_printf("Couldn't find animation for property '%s' in '%s(%s)'.", ustrID.c_str(), strName.c_str()
                , uid.toAscii().c_str()));
            continue;
        }
        int iIndex = 0;
        const Animation* pAnimation = iterAnim->second;
        switch (bindings[i].animationClass)
        {
        case COLLADAFW::AnimationList::UNKNOWN_CLASS:
        case COLLADAFW::AnimationList::TIME:
        case COLLADAFW::AnimationList::POSITION_X:
        case COLLADAFW::AnimationList::COLOR_R:
        case COLLADAFW::AnimationList::ANGLE:
        case COLLADAFW::AnimationList::FLOAT:
            if (pAnimation->get_dimension() != 1)
            {
                assert(0);
                mContext->report_collada_error("binded animation is not supported");
                continue;
            }
            iIndex = 0;
            break;
        case COLLADAFW::AnimationList::POSITION_XYZ:
        case COLLADAFW::AnimationList::COLOR_RGB:
            if (pAnimation->get_dimension() != 3)
            {
                assert(0);
                mContext->report_collada_error("binded animation is not supported");
                continue;
            }
            iIndex = 0;
            break;
        case COLLADAFW::AnimationList::POSITION_Y:
        case COLLADAFW::AnimationList::COLOR_G:
            if (pAnimation->get_dimension() != 1)
            {
                assert(0);
                mContext->report_collada_error("binded animation is not supported");
                continue;
            }
            iIndex = 1;
            break;
        case COLLADAFW::AnimationList::POSITION_Z:
        case COLLADAFW::AnimationList::COLOR_B:
            if (pAnimation->get_dimension() != 1)
            {
                assert(0);
                mContext->report_collada_error("binded animation is not supported");
                continue;
            }
            iIndex = 2;
            break;
        case COLLADAFW::AnimationList::COLOR_A:
            if (pAnimation->get_dimension() != 1)
            {
                assert(0);
                mContext->report_collada_error("binded animation is not supported");
                continue;
            }
            iIndex = 3;
            break;
        case COLLADAFW::AnimationList::COLOR_RGBA:
            if (pAnimation->get_dimension() != 4)
            {
                assert(0);
                mContext->report_collada_error("binded animation is not supported");
                continue;
            }
            iIndex = 0;
            break;
        case COLLADAFW::AnimationList::MATRIX4X4:
            if (pAnimation->get_dimension() != 12 && pAnimation->get_dimension() != 16)
            {
                assert(0);
                mContext->report_collada_error("binded animation is not supported");
                continue;
            }
            iIndex = 0;
            break;
        default:
            assert(0);
            mContext->report_collada_error("binded animation is not supported");
            continue;
        }
        vec.push_back(AniProperty(ustrID, pAnimation, fFactor, iIndex));
        bBound = true;
    }
    return bBound;
}

bool    ColladaDocumentImporter::_bind_extra_property_animation(vector<AniProperty>& vec, ustring ustrID, float fFactor, const std::string& strName, const COLLADAFW::UniqueId& uid, const ExtraTags& tags)
{
    if (ustrID.empty() == true)
        return false;
    auto iter2 = tags.getTags().find(ustrID);
    if (iter2 == tags.getTags().end() || iter2->second.mAnimatable.getAnimationList().isValid() == false)
        return false;
    auto iter3 = m_map_Uid_AnimationList.find(iter2->second.mAnimatable.getAnimationList());
    if (iter3 == m_map_Uid_AnimationList.end() || iter3->second == nullptr)
    {
        mContext->report_collada_error(string_printf("Couldn't bind animation to extra property '%s' in '%s(%s)'.", ustrID.c_str(), strName.c_str()
            , uid.toAscii().c_str()));
        return false;
    }
    const auto& bindings = iter3->second->getAnimationBindings();
    size_t szCount = bindings.getCount();
    bool bBound = false;
    for (size_t i = 0; i < szCount; i++)
    {
        auto iterAnim = m_map_Uid_Animation.find(bindings[i].animation);
        if (m_map_Uid_Animation.size() == 1)
            iterAnim = m_map_Uid_Animation.begin();
        if (iterAnim == m_map_Uid_Animation.end() || iterAnim->second == nullptr)
        {
            mContext->report_collada_error(string_printf("Couldn't find animation for extra property '%s' in '%s(%s)'.", ustrID.c_str(), strName.c_str()
                , uid.toAscii().c_str()));
            continue;
        }
        int iIndex = 0;
        const Animation* pAnimation = iterAnim->second;
        switch (bindings[i].animationClass)
        {
        case COLLADAFW::AnimationList::UNKNOWN_CLASS:
        case COLLADAFW::AnimationList::TIME:
        case COLLADAFW::AnimationList::POSITION_X:
        case COLLADAFW::AnimationList::COLOR_R:
        case COLLADAFW::AnimationList::ANGLE:
        case COLLADAFW::AnimationList::FLOAT:
            if (pAnimation->get_dimension() != 1)
            {
                assert(0);
                mContext->report_collada_error("binded animation is not supported");
                continue;
            }
            iIndex = 0;
            break;
        case COLLADAFW::AnimationList::POSITION_XYZ:
        case COLLADAFW::AnimationList::COLOR_RGB:
            if (pAnimation->get_dimension() != 3)
            {
                assert(0);
                mContext->report_collada_error("binded animation is not supported");
                continue;
            }
            iIndex = 0;
            break;
        case COLLADAFW::AnimationList::POSITION_Y:
        case COLLADAFW::AnimationList::COLOR_G:
            if (pAnimation->get_dimension() != 1)
            {
                assert(0);
                mContext->report_collada_error("binded animation is not supported");
                continue;
            }
            iIndex = 1;
            break;
        case COLLADAFW::AnimationList::POSITION_Z:
        case COLLADAFW::AnimationList::COLOR_B:
            if (pAnimation->get_dimension() != 1)
            {
                assert(0);
                mContext->report_collada_error("binded animation is not supported");
                continue;
            }
            iIndex = 2;
            break;
        case COLLADAFW::AnimationList::COLOR_A:
            if (pAnimation->get_dimension() != 1)
            {
                assert(0);
                mContext->report_collada_error("binded animation is not supported");
                continue;
            }
            iIndex = 3;
            break;
        case COLLADAFW::AnimationList::COLOR_RGBA:
            if (pAnimation->get_dimension() != 4)
            {
                assert(0);
                mContext->report_collada_error("binded animation is not supported");
                continue;
            }
            iIndex = 0;
            break;
        case COLLADAFW::AnimationList::MATRIX4X4:
            if (pAnimation->get_dimension() != 12 && pAnimation->get_dimension() != 16)
            {
                assert(0);
                mContext->report_collada_error("binded animation is not supported");
                continue;
            }
            iIndex = 0;
            break;
        default:
            assert(0);
            mContext->report_collada_error("binded animation is not supported");
            continue;
        }
        vec.push_back(AniProperty(ustrID, iterAnim->second, fFactor, iIndex));
        bBound = true;
    }
    return bBound;
}


bool    ColladaDocumentImporter::_bind_extra_property_animation(vector<AniProperty>& vec, ustring ustrID, float fFactor, const std::string& strName, const COLLADAFW::UniqueId& uid, const ExtraTags::ExtraTag& tag)
{
    if (tag.mAnimatable.getAnimationList().isValid() == false)
        return false;
    auto iter3 = m_map_Uid_AnimationList.find(tag.mAnimatable.getAnimationList());
    if (iter3 == m_map_Uid_AnimationList.end() || iter3->second == nullptr)
    {
        mContext->report_collada_error(string_printf("Couldn't bind animation to extra property '%s' in '%s(%s)'.", ustrID.c_str(), strName.c_str()
            , uid.toAscii().c_str()));
        return false;
    }
    const auto& bindings = iter3->second->getAnimationBindings();
    size_t szCount = bindings.getCount();
    bool bBound = false;
    for (size_t i = 0; i < szCount; i++)
    {
        auto iterAnim = m_map_Uid_Animation.find(bindings[i].animation);
        if (m_map_Uid_Animation.size() == 1)
            iterAnim = m_map_Uid_Animation.begin();
        if (iterAnim == m_map_Uid_Animation.end() || iterAnim->second == nullptr)
        {
            mContext->report_collada_error(string_printf("Couldn't find animation for extra property '%s' in '%s(%s)'.", ustrID.c_str(), strName.c_str()
                , uid.toAscii().c_str()));
            continue;
        }
        int iIndex = 0;
        const Animation* pAnimation = iterAnim->second;
        const auto& binding = bindings[i];
        switch (binding.animationClass)
        {
        case COLLADAFW::AnimationList::UNKNOWN_CLASS:
        case COLLADAFW::AnimationList::TIME:
        case COLLADAFW::AnimationList::POSITION_X:
        case COLLADAFW::AnimationList::COLOR_R:
        case COLLADAFW::AnimationList::ANGLE:
        case COLLADAFW::AnimationList::FLOAT:
            if (pAnimation->get_dimension() != 1)
            {
                assert(0);
                mContext->report_collada_error("binded animation is not supported");
                continue;
            }
            iIndex = 0;
            break;
        case COLLADAFW::AnimationList::POSITION_XYZ:
        case COLLADAFW::AnimationList::COLOR_RGB:
            if (pAnimation->get_dimension() != 3)
            {
                assert(0);
                mContext->report_collada_error("binded animation is not supported");
                continue;
            }
            iIndex = 0;
            break;
        case COLLADAFW::AnimationList::POSITION_Y:
        case COLLADAFW::AnimationList::COLOR_G:
            if (pAnimation->get_dimension() != 1)
            {
                assert(0);
                mContext->report_collada_error("binded animation is not supported");
                continue;
            }
            iIndex = 1;
            break;
        case COLLADAFW::AnimationList::POSITION_Z:
        case COLLADAFW::AnimationList::COLOR_B:
            if (pAnimation->get_dimension() != 1)
            {
                assert(0);
                mContext->report_collada_error("binded animation is not supported");
                continue;
            }
            iIndex = 2;
            break;
        case COLLADAFW::AnimationList::COLOR_A:
            if (pAnimation->get_dimension() != 1)
            {
                assert(0);
                mContext->report_collada_error("binded animation is not supported");
                continue;
            }
            iIndex = 3;
            break;
        case COLLADAFW::AnimationList::COLOR_RGBA:
            if (pAnimation->get_dimension() != 4)
            {
                assert(0);
                mContext->report_collada_error("binded animation is not supported");
                continue;
            }
            iIndex = 0;
            break;
        case COLLADAFW::AnimationList::MATRIX4X4:
            if (pAnimation->get_dimension() != 12 && pAnimation->get_dimension() != 16)
            {
                assert(0);
                mContext->report_collada_error("binded animation is not supported");
                continue;
            }
            iIndex = 0;
            break;
        default:
            assert(0);
            mContext->report_collada_error("binded animation is not supported");
            continue;
        }
        vec.push_back(AniProperty(ustrID, iterAnim->second, fFactor, iIndex));
        bBound = true;
    }
    return bBound;
}



bool    ColladaDocumentImporter::_extract_koginfo_tex_info(const COLLADAFW::EffectCommon* common, const COLLADAFW::Texture& tex, TexInfoMap& map_)
{
    if (common == nullptr)
        return false;
    const COLLADAFW::Sampler* pSampler = nullptr;
    {
        COLLADAFW::SamplerID idSampler = tex.getSamplerId();
        if (idSampler >= common->getSamplerPointerArray().getCount())
            return false;
        pSampler = common->getSamplerPointerArray()[idSampler];
        if (pSampler == nullptr)
            return false;
    }
    std::string strSid = _restore_escaped_string( const_cast<COLLADAFW::Sampler*>(pSampler)->getSid() );
    if (strSid.empty() == true || map_.find(strSid) != map_.end() || pSampler->getSourceImage().isValid() == false )
        return false;

    TexInfo info;
    {
        auto iter = m_map_Uid_Image.find(pSampler->getSourceImage());
        if (m_map_Uid_Image.size() == 1)
            iter = m_map_Uid_Image.begin();
        if (iter == m_map_Uid_Image.end())
            return false;
        if (iter->second.empty() == true)
            return false;
        info.m_strImagePath = iter->second;
    }
    info.m_strUVMap = tex.getTexcoord();
    COLLADAFW::Sampler::SamplerFilter eMinFilter = pSampler->getMinFilter();
    COLLADAFW::Sampler::SamplerFilter eMaxFilter = pSampler->getMagFilter(); 
    COLLADAFW::Sampler::WrapMode eWrapModeS = pSampler->getWrapS();
    COLLADAFW::Sampler::WrapMode eWrapModeT = pSampler->getWrapT();
    if (eMinFilter == COLLADAFW::Sampler::SAMPLER_FILTER_NEAREST
        && eMaxFilter == COLLADAFW::Sampler::SAMPLER_FILTER_NEAREST)
        info.m_interpolation = INTERPOLATION_CLOSEST;
    else
        info.m_interpolation = INTERPOLATION_LINEAR;

    if (eWrapModeS == COLLADAFW::Sampler::WRAP_MODE_CLAMP && eWrapModeT == COLLADAFW::Sampler::WRAP_MODE_CLAMP)
        info.m_extension = EXTENSION_EXTEND;
    else if (eWrapModeS == COLLADAFW::Sampler::WRAP_MODE_NONE && eWrapModeT == COLLADAFW::Sampler::WRAP_MODE_NONE)
        info.m_extension = EXTENSION_CLIP;
    else
        info.m_extension = EXTENSION_REPEAT;

    map_.emplace(std::move(strSid), std::move(info));
    return true;
}


float3 ColladaDocumentImporter::_extract_koglego_shader_color(const COLLADAFW::Effect* effect)
{
    if (effect == nullptr)
        return make_float3(1.f, 1.f, 1.f);

    COLLADAFW::CommonEffectPointerArray common_efs = effect->getCommonEffects();
    size_t szCount = common_efs.getCount();
    if (szCount == 0)
        return make_float3(1.f, 1.f, 1.f);
    for (size_t sz = 0; sz != szCount; sz++)
    {
        COLLADAFW::EffectCommon *ef = common_efs[sz];
        if (ef == nullptr)
            continue;
        if (ef->getDiffuse().isColor())
        {
            const COLLADAFW::Color& col = ef->getDiffuse().getColor();
            return make_float3((float)col.getRed(), (float)col.getGreen(), (float)col.getBlue());
        }
    }
    return make_float3(1.f, 1.f, 1.f);
}

ColladaDocumentImporter::TexInfoMap ColladaDocumentImporter::_extract_koglego_shader_info(const COLLADAFW::Effect* effect)
{
    TexInfoMap map;

    if (effect == nullptr)
        return map;
    COLLADAFW::CommonEffectPointerArray common_efs = effect->getCommonEffects();
    size_t szCount = common_efs.getCount();
    if (szCount == 0)
        return map;

    for (size_t sz = 0; sz != szCount; sz++)
    {
        COLLADAFW::EffectCommon *ef = common_efs[sz];
        if (ef == nullptr)
            continue;
        //if (ef->getOriginalId() == EYESIGHT_DAE_PROFILE)
        {
            if (ef->getEmission().isTexture())
                _extract_koginfo_tex_info(ef, ef->getEmission().getTexture(), map);
            if (ef->getAmbient().isTexture())
                _extract_koginfo_tex_info(ef, ef->getAmbient().getTexture(), map);
            if (ef->getDiffuse().isTexture())
                _extract_koginfo_tex_info(ef, ef->getDiffuse().getTexture(), map);
            if (ef->getSpecular().isTexture())
                _extract_koginfo_tex_info(ef, ef->getSpecular().getTexture(), map);
            //if (ef->getReflective().isTexture())
            //    _extract_koginfo_tex_info(ef, ef->getReflective().getTexture(), map);
            //if (ef->getTransparent().isTexture())
            //    _extract_koginfo_tex_info(ef, ef->getTransparent().getTexture(), map);
        }
    }

    return map;
}


Shader* ColladaDocumentImporter::_modify_material_shader(const TexInfoMap& map, const ExtraTags* et, Shader* pShader_org)
{
    if (pShader_org == nullptr)
        return nullptr;
    if (map.empty() == true && (et == nullptr || et->empty() == true ))
        return pShader_org;

    Shader* pShader = mContext->clone_shader(*pShader_org);

    ShaderGraph* pGraph = pShader_org->graph->copy();
    pShader->set_graph(pGraph);

    foreach(const auto& value, map)
    {
        ShaderNode* pNode = pGraph->find_node(value.first.c_str());
        if (pNode == nullptr || pNode->get_type() != ImageTextureNode::node_type )
            continue;
        const TexInfo& info = value.second;
        ImageTextureNode* pImgTex = static_cast<ImageTextureNode*>(pNode);
        pImgTex->filename = info.m_strImagePath;
        pImgTex->interpolation = info.m_interpolation;
        pImgTex->extension = info.m_extension;
        if (ShaderInput* pInput = pNode->input("Vector"))
        {
            UVMapNode* pUVMap = static_cast<UVMapNode*>(pInput->find_prev_node(UVMapNode::node_type));
            if (pUVMap == nullptr)
            {
                if (info.m_strUVMap.empty() == false && pInput->link == nullptr )
                {
                    UVMapNode* pUVMap = new UVMapNode;
                    pGraph->add(pUVMap);
                    pUVMap->from_dupli = false;
                    pUVMap->attribute = info.m_strUVMap;
                    pGraph->connect(pUVMap->output("UV"), pInput);
                }
            }
            else
            {
                pUVMap->from_dupli = false;
                pUVMap->attribute = info.m_strUVMap;
            }
        }
    }

    if (et != nullptr && et->empty() == false )
    {
        ustring strNodeName;
        ustring strValName;
        foreach(const auto& value, et->getTags())
        {
            ustring strKey = value.first;
            const std::string& strValue = value.second.strData;
            std::string strTrimmed(strValue);
            boost::algorithm::trim(strTrimmed);
            if (strTrimmed.size() >= 2 && strTrimmed[0] == '@' && strTrimmed[1] >= '0'&& strTrimmed[1] <= '9')
            {
                int iParamIndex = atoi(strTrimmed.c_str() + 1);
                if (iParamIndex >= 0 && iParamIndex < (int)mContext->vecStrParam.size()
                    && mContext->vecStrParam[iParamIndex].empty() == false)
                    strTrimmed = mContext->vecStrParam[iParamIndex];
                else
                    continue;
            }

            ShaderNode* pNode = pGraph->find_node(strKey);
            if (pNode != nullptr && pNode->inputs.size() == 0 && pNode->type->inputs.size() == 1)
            {
                pNode->set_general(pNode->type->inputs[0], strTrimmed.c_str());
            }
            else if (pNode != nullptr && pNode->inputs.size() == 1 && pNode->inputs[0]->link == nullptr )
            {
                pNode->inputs[0]->set_general(strTrimmed.c_str());
            }
            else
            {
                auto token = strKey.find(':');
                if (token != std::string::npos)
                {
                    strNodeName = strKey.substr(0, token);
                    strValName = strKey.substr(token + 1, strKey.length());

                    pNode = pGraph->find_node(strNodeName);
                    if (pNode != nullptr)
                    {
                        ShaderInput* pInput = pNode->input(strValName);
                        if (pInput != nullptr && pInput->link == nullptr )
                        {
                            pInput->set_general(strTrimmed.c_str());
                        }
                        else if (const SocketType* pSocketType = pNode->type->find_input(strValName))
                        {
                            pNode->set_general(*pSocketType, strTrimmed.c_str());
                        }
                    }
                }
            }
        }
    }

    return pShader;
}


Shader* ColladaDocumentImporter::_modify_material_shader(const float3& vColor, Shader* pShader_org)
{
    if (pShader_org == nullptr)
        return nullptr;
    if (vColor.x >= 0.99f && vColor.y >= 0.99f && vColor.z >= 0.99f)
        return nullptr;

    Shader* pShader = mContext->clone_shader(*pShader_org);

    ShaderGraph* pGraph = pShader_org->graph->copy();
    pShader->set_graph(pGraph);

    ShaderNode* pNode = pGraph->find_node("RGB");
    if (pNode != nullptr && pNode->get_type() == ColorNode::node_type )
    {
        ColorNode* pColorNode = static_cast<ColorNode*>(pNode);
        pColorNode->value = min(vColor, make_float3(0.99f, 0.99f, 0.99f));
    }

    return pShader;
}
//}} 20180124, azureheaven, Extra Material Infomations 

Shader* ColladaDocumentImporter::_create_material_shader(const COLLADAFW::Effect* effect)
{
    if (effect == nullptr)
        return nullptr;

    COLLADAFW::CommonEffectPointerArray common_efs = effect->getCommonEffects();
    if (common_efs.getCount() < 1 || common_efs[0] == nullptr )
    {
        mContext->report_collada_error(string_printf("Couldn't find <profile_COMMON> in effect '%s(%s)'.", bc_get_dae_name(effect).c_str()
            , effect->getUniqueId().toAscii().c_str()));
        return nullptr;
    }
    COLLADAFW::EffectCommon *ef = common_efs[0];

    Shader* shader = mContext->create_shader();
    ShaderGraph *graph = new ShaderGraph();
    ShaderNode* bsdf = nullptr;
    const char* szBsdfOutput = "";

    
    float fTransparency = clamp(ef->getTransparency().getFloatValue(), 0.f, 1.f);
    if (ef->getTransparent().isColor())
    {
        fTransparency *= clamp(ef->getTransparent().getColor().getAlpha(), 0.f, 1.f);
    }
    if (fTransparency > 0.f )
    {
        if (ef->getEmission().isColor())
        {
            const COLLADAFW::Color& col = ef->getEmission().getColor();
            float3 color = make_float3((float)col.getRed(), (float)col.getGreen(), (float)col.getBlue());
            if (is_zero(color) == false)
            {
                EmissionNode* emission = new EmissionNode();
                emission->color = color;
                emission->strength = 1.f;
                graph->add(emission);
                bsdf = emission;
                szBsdfOutput = "Emission";
            }
        }

        if (ef->getDiffuse().isColor())
        {
            const COLLADAFW::Color& col = ef->getDiffuse().getColor();
            float3 color = make_float3((float)col.getRed(), (float)col.getGreen(), (float)col.getBlue());
            if (is_zero(color) == false)
            {
                BsdfNode* bsdf2 = nullptr;
                {
                    DiffuseBsdfNode* diffuse = new DiffuseBsdfNode();
                    diffuse->color = color;
                    graph->add(diffuse);
                    bsdf2 = diffuse;
                }
                if (bsdf != nullptr)
                {
                    AddClosureNode* add = new AddClosureNode;
                    graph->add(add);
                    graph->connect(bsdf->output(szBsdfOutput), add->input("Shader1"));
                    graph->connect(bsdf2->output("BSDF"), add->input("Shader2"));
                    bsdf = add;
                    szBsdfOutput = "Shader";
                }
                else
                {
                    bsdf = bsdf2;
                    szBsdfOutput = "BSDF";
                }
            }
        }
        if (ef->getSpecular().isColor())
        {

            float exponent = ef->getShininess().getFloatValue();
            const COLLADAFW::Color& col = ef->getSpecular().getColor();
            float3 color = make_float3((float)col.getRed(), (float)col.getGreen(), (float)col.getBlue());
            if (is_zero(color) == false)
            {
                BsdfNode* bsdf2 = nullptr;
                if (exponent <= 0.f)
                {
                    DiffuseBsdfNode* diffuse = new DiffuseBsdfNode();
                    diffuse->color = color;
                    graph->add(diffuse);
                    bsdf2 = diffuse;
                }
                else
                {
                    GlossyBsdfNode* glossy = new GlossyBsdfNode;
                    glossy->distribution = CLOSURE_BSDF_ASHIKHMIN_SHIRLEY_ID;
                    glossy->roughness = safe_sqrtf(2.f / (exponent + 2.f));
                    glossy->color = color;
                    graph->add(glossy);
                    bsdf2 = glossy;
                }
                if (bsdf != nullptr)
                {
                    AddClosureNode* add = new AddClosureNode;
                    graph->add(add);
                    graph->connect(bsdf->output(szBsdfOutput), add->input("Shader1"));
                    graph->connect(bsdf2->output("BSDF"), add->input("Shader2"));
                    bsdf = add;
                    szBsdfOutput = "Shader";
                }
                else
                {
                    bsdf = bsdf2;
                    szBsdfOutput = "BSDF";
                }
            }
        }
        if (ef->getReflective().isColor())
        {
            float reflectivity = clamp(ef->getReflectivity().getFloatValue(), 0.f, 1.f);

            const COLLADAFW::Color& col = ef->getReflective().getColor();
            float3 color = reflectivity * make_float3((float)col.getRed(), (float)col.getGreen(), (float)col.getBlue());
            if (is_zero(color) == false)
            {
                BsdfNode* bsdf2 = nullptr;
                {
                    GlossyBsdfNode* glossy = new GlossyBsdfNode;
                    graph->add(glossy);
                    glossy->color = color;
                    glossy->distribution = CLOSURE_BSDF_REFLECTION_ID;
                    glossy->roughness = 0.f;
                    bsdf2 = glossy;
                }
                if (bsdf != nullptr)
                {
                    AddClosureNode* add = new AddClosureNode;
                    graph->add(add);
                    graph->connect(bsdf->output(szBsdfOutput), add->input("Shader1"));
                    graph->connect(bsdf2->output("BSDF"), add->input("Shader2"));
                    bsdf = add;
                    szBsdfOutput = "Shader";
                }
                else
                {
                    bsdf = bsdf2;
                    szBsdfOutput = "BSDF";
                }
            }
        }
    }
    if (fTransparency < 1.f )
    {
        float ior = ef->getIndexOfRefraction().getFloatValue();
        if (ior <= 0.f)
            ior = 1.f;
        float3 color = make_float3(1.f, 1.f, 1.f);
        //if (ef->getTransparent().isColor() )
        //{
        //    const COLLADAFW::Color& col = ef->getTransparent().getColor();
        //    color = color * make_float3((float)col.getRed(), (float)col.getGreen(), (float)col.getBlue());
        //}
        if (is_zero(color) == false)
        {
            BsdfNode* bsdf2 = nullptr;
            if (ior == 1.f)
            {
                TransparentBsdfNode* trans = new TransparentBsdfNode;
                graph->add(trans);
                trans->color = color;
                bsdf2 = trans;
            }
            else
            {
                RefractionBsdfNode* refract = new RefractionBsdfNode;
                graph->add(refract);
                refract->color = color;
                refract->distribution = CLOSURE_BSDF_REFRACTION_ID;
                refract->roughness = 0.f;
                refract->IOR = ior;
                bsdf2 = refract;
            }
            if (bsdf != nullptr)
            {
                MixClosureNode* mix = new MixClosureNode;
                graph->add(mix);
                mix->fac = 1.f - fTransparency;
                graph->connect(bsdf->output(szBsdfOutput), mix->input("Shader1"));
                graph->connect(bsdf2->output("BSDF"), mix->input("Shader2"));
                bsdf = mix;
                szBsdfOutput = "Shader";
            }
            else
            {
                bsdf = bsdf2;
                szBsdfOutput = "BSDF";
            }
        }
    }


    ShaderNode *out = graph->output();
    if (bsdf != nullptr )
    {
        graph->connect(bsdf->output(szBsdfOutput), out->input("Surface"));
    }

    shader->set_graph(graph);
    shader->name = _restore_escaped_string(bc_get_dae_name(effect));

    return shader;
}


struct VertNormIndex
{
    int  iVert;
    int  iNorm;

    VertNormIndex()
        : iVert(-1)
        , iNorm(-1)
    {
    }

    VertNormIndex(int v, int n)
        : iVert(v)
        , iNorm(n)
    {
    }

    bool operator < (const VertNormIndex rhs_) const
    {
        if (iVert < rhs_.iVert)
            return true;
        else if (iVert == rhs_.iVert)
        {
            return iNorm < rhs_.iNorm;
        }
        return false;
    }
};

static size_t _get_stride(const COLLADAFW::MeshVertexData& arr, size_t default_stride)
{
    if (arr.getValuesCount() == 0)
        return default_stride;
    size_t stride = arr.getStride(0);
    return (stride == 0) ? default_stride : stride;
}

static size_t _get_vector_size(const COLLADAFW::MeshVertexData& arr, int stride)
{
    return arr.getValuesCount() / stride;
}

static size_t _get_offset(const COLLADAFW::MeshVertexData& arr, size_t szSet)
{
    size_t szOffset = 0;
    for (size_t sz = 0; sz < szSet; sz++)
        szOffset += arr.getLength(sz);
    return szOffset;
}


static float  _get_float(const COLLADAFW::FloatOrDoubleArray& array, unsigned int index)
{
    if (index >= array.getValuesCount())
        return 0.0f;

    if (array.getType() == COLLADAFW::MeshVertexData::DATA_TYPE_FLOAT)
        return array.getFloatValues()->getData()[index];
    else
        return (float) array.getDoubleValues()->getData()[index];
}


static float3 _get_vector( const COLLADAFW::MeshVertexData& arr, int i, int stride, int offset = 0)
{
    i *= stride;
    float3 vRet;

    if (arr.getType() == COLLADAFW::MeshVertexData::DATA_TYPE_DOUBLE)
    {
        const COLLADAFW::ArrayPrimitiveType<double> *values = arr.getDoubleValues();
        vRet.x = (float)(*values)[offset + i++];
        vRet.y = (stride >= 2) ? ((float)(*values)[offset + i++]) : 0.f;
        vRet.z = (stride >= 3) ? ((float)(*values)[offset + i++]) : 0.f;
    }
    else
    {
        const COLLADAFW::ArrayPrimitiveType<float> *values = arr.getFloatValues();
        vRet.x = (float)(*values)[i++];
        vRet.y = (stride >= 2) ? ((float)(*values)[offset + i++]) : 0.f;
        vRet.z = (stride >= 3) ? ((float)(*values)[offset + i++]) : 0.f;
    }
    return vRet;
}


bool ColladaDocumentImporter::_register_light(LightInfo& info, const COLLADAFW::Light* pColLight)
{
    if (pColLight == nullptr)
        return false;

    const ExtraTags *et = findExtraTags(pColLight->getUniqueId());
    //float constatt = pColLight->getConstantAttenuation().getValue();
    //float linatt = pColLight->getLinearAttenuation().getValue();
    //float quadatt = pColLight->getQuadraticAttenuation().getValue();
    //float d = 25.0f;
    //float att1 = 0.0f;
    //float att2 = 0.0f;
    //float e = 1.0f;

    float3  f3Emission = make_float3(0.8f, 0.8f, 0.8f);
    float   fColMax = 0.8f;

    if (pColLight->getColor().isValid())
    {
        const COLLADAFW::Color& col = pColLight->getColor();
        fColMax = f3Emission.x = max(0.f, (float)col.getRed());
        f3Emission.y = max(0.f, (float)col.getGreen() );
        fColMax = max(fColMax, f3Emission.y);
        f3Emission.z = max(0.f, (float)col.getBlue() );
        fColMax = max(fColMax, f3Emission.y);
    }

    //if (IS_EQ(linatt, 0.0f) && quadatt > 0.0f) {
    //    att2 = quadatt;
    //    d = sqrt(1.0f / quadatt);
    //}
    //// linear lightfIntensity
    //else if (IS_EQ(quadatt, 0.0f) && linatt > 0.0f) {
    //    att1 = linatt;
    //    d = (1.0f / linatt);
    //}
    //else if (IS_EQ(constatt, 1.0f)) {
    //    att1 = 1.0f;
    //}
    //else {
    //    // assuming point light (const att = 1.0);
    //    att1 = 1.0f;
    //}

    float fLinearMeter = m_unitConverter.getLinearMeter();
    float fAngularFactor = m_unitConverter.getAngularFactor();

    //d *= (1.0f / fLinearMeter);

    float fSize = 0.f;
    float fIntensity = 1.f;
    float fVisualSize = 0.f;
    float fLightingEffect = 1.f;
//{{ robobeg: 2018-08-05
    std::string strSubtype;
//}} robobeg: 2018-08-05
    std::string strFilepath;
    NodeEnvironmentProjection eProjection = NODE_ENVIRONMENT_EQUIRECTANGULAR;

    if (et && et->setData(Light::s_size, &fSize))
        fSize = max(0.f, fSize * fLinearMeter);

    info.m_pColLight = pColLight;

    switch (pColLight->getLightType())
    {
    case COLLADAFW::Light::SPOT_LIGHT:
        info.m_pCyclesLight = new Light;
        info.m_pCyclesLight->type = LIGHT_SPOT;
        info.m_pCyclesLight->spot_angle = ((float)pColLight->getFallOffAngle().getValue()) * fAngularFactor;
        info.m_pCyclesLight->spot_smooth = ((float)pColLight->getFallOffExponent().getValue());
        info.m_pCyclesLight->size = fSize;
        fIntensity = 100.f;
        if (et && et->setData(Light::s_visual_size, &fVisualSize))
        {
            info.m_pCyclesLight->use_visual_size = true;
            info.m_pCyclesLight->visual_size = max(0.f, fVisualSize * fLinearMeter);
        }
        break;
    case COLLADAFW::Light::DIRECTIONAL_LIGHT:
        info.m_pCyclesLight = new Light;
        info.m_pCyclesLight->type = LIGHT_DISTANT;
        info.m_pCyclesLight->size = fSize;
        break;
    case COLLADAFW::Light::POINT_LIGHT:
        info.m_pCyclesLight = new Light;
        info.m_pCyclesLight->type = LIGHT_POINT;
        info.m_pCyclesLight->size = fSize;
//{{ robobeg: 2018-08-05
        if (et && et->setData(Light::s_subtype, &strSubtype))
        {
            if (strSubtype == "square")
            {
                info.m_pCyclesLight->type = LIGHT_AREA;
                info.m_pCyclesLight->use_size_y = false;
            }
            else if (strSubtype == "rectangle")
            {
                info.m_pCyclesLight->type = LIGHT_AREA;
                info.m_pCyclesLight->use_size_y = true;
                float fsizey = 0.f;
                if (et->setData(Light::s_size_y, &fsizey))
                {
                    info.m_pCyclesLight->size_y = max(0.f, fsizey * fLinearMeter);
                }
                else
                    info.m_pCyclesLight->size_y = fSize;
            }
        }
//}} robobeg: 2018-08-05
        fIntensity = 100.f;
        if (et && et->setData(Light::s_visual_size, &fVisualSize))
        {
            info.m_pCyclesLight->use_visual_size = true;
            info.m_pCyclesLight->visual_size = max(0.f, fVisualSize * fLinearMeter);
        }
        break;
    case COLLADAFW::Light::AMBIENT_LIGHT:
        info.m_pCyclesLight = new Light;
        info.m_pCyclesLight->type = LIGHT_AMBIENT;
        info.m_pCyclesLight->size = 0.f;
        if ( et )
        {
            std::string strImageId;
            std::string strProjection;
            if (et->setData(Light::s_init_from, &strImageId) && strImageId.empty() == false)
            {
                auto iter = m_map_id_image.find(strImageId);
                if (iter != m_map_id_image.end() )
                {
                    auto iter2 = m_map_Uid_Image.find(iter->second);
                    if (iter2 != m_map_Uid_Image.end())
                        strFilepath = iter2->second;
                }
                if (strFilepath.empty() == true)
                {
                    mContext->report_collada_warning(string_printf("The image ID '%s' is not found."
                        , strImageId.c_str()));
                    strFilepath = "$undefined$";
                }
            }
            if (et->setData(Light::s_projection, &strProjection) && strProjection.empty() == false)
            {
                if (strProjection == "equirectangular")
                    eProjection = NODE_ENVIRONMENT_EQUIRECTANGULAR;
                else if (strProjection == "mirrorball")
                    eProjection = NODE_ENVIRONMENT_MIRROR_BALL;
                else if (strProjection == "lightprobe")
                    eProjection = NODE_ENVIRONMENT_LIGHT_PROBE;
            }
            if (et->setData(Light::s_lighting_effect, &fLightingEffect))
                fLightingEffect = max(0.f, fLightingEffect);
        }
        break;
    case COLLADAFW::Light::UNDEFINED:
        return false;
    }

    if (et && et->setData(Light::s_intensity, &fIntensity))
        fIntensity = max(0.f, fIntensity);

    assert(info.m_pCyclesLight != nullptr);
    if (info.m_pCyclesLight == nullptr)
        return false;

    if (info.m_pCyclesLight->type != LIGHT_AMBIENT)
    {
        Shader* shader = mContext->create_shader();
        ShaderGraph *graph = new ShaderGraph();
        EmissionNode *emission = new EmissionNode();
        emission->color = f3Emission;
        emission->strength = fIntensity;
        graph->add(emission);
        graph->connect(emission->output("Emission"), graph->output()->input("Surface"));
        shader->set_graph(graph);
        info.m_pCyclesLight->shader = shader;
    }
    else
    {
        Shader* shader = mContext->create_shader();
        shader->background = true;
        ShaderGraph *graph = new ShaderGraph();
        BackgroundNode* pBackground = new BackgroundNode;
        pBackground->strength = fLightingEffect;
        graph->add(pBackground);

        ShaderOutput* pCurOutput = nullptr;
        if (strFilepath.empty() == true)
        {
            MixNode* pMixNode = new MixNode;
            graph->add(pMixNode);
            pMixNode->fac = 1.f;
            pMixNode->use_clamp = false;
            pMixNode->type = NODE_MIX_MUL;
            pMixNode->color1 = f3Emission;
            pMixNode->color2 = make_float3(fIntensity, fIntensity, fIntensity);
            pCurOutput = pMixNode->output("Color");
        }
        else
        {
            MixNode* pMixNode = new MixNode;
            graph->add(pMixNode);
            pMixNode->fac = 1.f;
            pMixNode->use_clamp = false;
            pMixNode->type = NODE_MIX_MUL;
            pMixNode->color1 = f3Emission;
            pMixNode->color2 = make_float3(fIntensity, fIntensity, fIntensity);
            ShaderOutput* pColorOutput = pMixNode->output("Color");

            EnvironmentTextureNode* pEnvNode = new EnvironmentTextureNode;
            pEnvNode->filename = strFilepath;
            pEnvNode->builtin_data = nullptr;
            pEnvNode->animated = false;
            pEnvNode->use_alpha = false;
            pEnvNode->color_space = NODE_COLOR_SPACE_COLOR;
            pEnvNode->interpolation = INTERPOLATION_LINEAR;
            pEnvNode->projection = eProjection;
            pEnvNode->tex_mapping.tfm = transform_identity();
            pEnvNode->tex_mapping.transformed = true;
            graph->add(pEnvNode);
            ShaderOutput* pEnvOutput = pEnvNode->output("Color");

            MixNode* pMixNode2 = new MixNode;
            graph->add(pMixNode2);
            pMixNode2->fac = 1.f;
            pMixNode2->use_clamp = false;
            pMixNode2->type = NODE_MIX_MUL;
            graph->connect(pColorOutput, pMixNode2->input("Color1"));
            graph->connect(pEnvOutput, pMixNode2->input("Color2"));
            pCurOutput = pMixNode2->output("Color");
        }
        graph->connect(pCurOutput, pBackground->input("Color"));

        graph->connect(pBackground->output("Background"), graph->output()->input("Surface"));
        shader->set_graph(graph);
        info.m_pCyclesLight->shader = shader;
    }

    return true;
}


Light* ColladaDocumentImporter::_create_light(const COLLADAFW::InstanceLight* ilight, const COLLADAFW::Node* node, const Transform& tfmCurrent)
{
    if (ilight == nullptr || node == nullptr)
        return nullptr;

    auto iterLight = m_map_Uid_Light.find(ilight->getInstanciatedObjectId());
    if (m_map_Uid_Light.size() == 1)
        iterLight = m_map_Uid_Light.begin();
    if (iterLight == m_map_Uid_Light.end())
    {
        _report_unknown_reference(ilight->getInstanciatedObjectId(), ilight, ilight->getName());
        return nullptr;
    }
    const LightInfo& lightInfo = iterLight->second;
    assert(lightInfo.m_pCyclesLight != nullptr);
    if (lightInfo.m_pCyclesLight == nullptr)
    {
        _report_unknown_reference(ilight->getInstanciatedObjectId(), ilight, ilight->getName());
        return nullptr;
    }

    Light* newLight = new Light(*lightInfo.m_pCyclesLight);


    float fMaterialScale = import_settings->material_scale;
    bool  bOverlapTolerant = import_settings->overlap_tolerant;
    if (const ExtraTags *et = findExtraTags(node->getUniqueId()))
    {
        uint visibility = _read_extra_visibility(et, (newLight->type == LIGHT_AMBIENT) ? true : mContext->bShowLight);
        switch (newLight->type)
        {
        case LIGHT_AMBIENT:
            newLight->visibility = (visibility & PATH_RAY_CAMERA) | PATH_RAY_LIGHT_VISIBILITY;
            break;
        case LIGHT_POINT:
        case LIGHT_SPOT:
        case LIGHT_AREA:
            newLight->visibility = visibility & (PATH_RAY_CAMERA | PATH_RAY_LIGHT_VISIBILITY);
            break;
        default:
            newLight->visibility = visibility & PATH_RAY_LIGHT_VISIBILITY;
            break;
        }

        bool bOnOff = false;
        int iCount = 0;
        if (et->setData(Light::s_cast_shadow, &bOnOff))
            newLight->cast_shadow = bOnOff;
        if (et->setData(Light::s_use_mis, &bOnOff))
            newLight->use_mis = bOnOff;
        if (et->setData(Light::s_max_bounces, &iCount))
            newLight->max_bounces = iCount;
        if (et->setData(Light::s_samples, &iCount))
            newLight->samples = iCount;
 
//{{ robobeg: 2019-10-25, MATERIAL SCALE FACTOR
        float fLightMaterialScale = 1.f;
        et->setData(Object::s_material_scale, &fLightMaterialScale);
        if (fLightMaterialScale != 0.f)
            fMaterialScale *= fLightMaterialScale;

        et->setData(Object::s_overlap_tolerant, &bOverlapTolerant);
//}} robobeg: 2019-10-25, MATERIAL SCALE FACTOR
    }
//{{ robobeg: 2019-10-25, MATERIAL SCALE FACTOR
    newLight->material_scale = fMaterialScale;
    newLight->overlap_tolerant = bOverlapTolerant;

    float fIntensityScale = 1.f;

    switch (newLight->type)
    {
    case LIGHT_POINT:
    case LIGHT_SPOT:
        newLight->size *= fMaterialScale;
        newLight->visual_size *= fMaterialScale;
        fIntensityScale = fMaterialScale * fMaterialScale;
        break;
    case LIGHT_DISTANT:
        break;
    case LIGHT_AREA:
        newLight->visual_size *= fMaterialScale;
        fIntensityScale = fMaterialScale * fMaterialScale;
        break;
    }
//}} robobeg: 2019-10-25, MATERIAL SCALE FACTOR
    newLight->tfm = tfmCurrent * newLight->tfm;
    newLight->random_id = hash_int_2d(hash_string(node->getUniqueId().toAscii().c_str()), 0);

    switch (newLight->type)
    {
    case LIGHT_AMBIENT:
        if (newLight->shader != nullptr)
        {
            Shader* shader = mContext->clone_shader(*newLight->shader);
            ShaderGraph* pGraph = newLight->shader->graph->copy();
            shader->set_graph(pGraph);
            newLight->shader = shader;
            shader->tag_update(mContext->scene);
        }
        break;
    case LIGHT_POINT:
    case LIGHT_SPOT:
    case LIGHT_AREA:
        if (newLight->shader != nullptr && fIntensityScale != 1.f)
        {
            Shader* shader = mContext->clone_shader(*newLight->shader);
            ShaderGraph* pGraph = newLight->shader->graph->copy();
            EmissionNode* pEmission = static_cast<EmissionNode* > (pGraph->output()->input("Surface")->find_prev_node(EmissionNode::node_type));
            if (pEmission != nullptr)
            {
                pEmission->strength *= fIntensityScale;
            }
            shader->set_graph(pGraph);
            newLight->shader = shader;
            shader->tag_update(mContext->scene);
        }
        break;
    }
    if (newLight->shader != nullptr)
        mContext->mark_used_shader(newLight->shader);

    mContext->scene->lights.push_back(newLight);

    newLight->update_shader_after_tfm(mContext->scene);

    if ( (newLight->visibility & PATH_RAY_CAMERA) != 0 )
    {
        switch (newLight->type)
        {
        case LIGHT_POINT:
            if (mContext->pUnitSphere != nullptr)
            {
                Object* dummy_object = new Object();
                float fVisualSize = max(0.f, (newLight->use_visual_size) ? newLight->visual_size : newLight->size);
                dummy_object->tfm = transform_clear_scale(newLight->tfm) * transform_scale(fVisualSize, fVisualSize, fVisualSize);
                dummy_object->motion_steps = 0;
                dummy_object->motion.clear();
                Mesh* mesh = mContext->pUnitSphere->clone();
                if (newLight->shader != nullptr)
                    mesh->used_shaders[0] = newLight->shader;
                dummy_object->mesh = mesh;
                dummy_object->visibility &= ~(PATH_RAY_SINGULAR | PATH_RAY_REFLECT | PATH_RAY_TRANSMIT | PATH_RAY_DIFFUSE | PATH_RAY_GLOSSY | PATH_RAY_VOLUME_SCATTER | PATH_RAY_SHADOW);
                mContext->scene->meshes.push_back(mesh);
                mContext->scene->objects.push_back(dummy_object);
                newLight->dummy = dummy_object;
            }
            break;
        case LIGHT_SPOT:
            if (mContext->pUnitCircle != nullptr)
            {
                Object* dummy_object = new Object();
                float fVisualSize = max(0.f, (newLight->use_visual_size) ? newLight->visual_size : newLight->size);
                dummy_object->tfm = transform_clear_scale(newLight->tfm) * transform_scale(fVisualSize, fVisualSize, fVisualSize);
                dummy_object->motion_steps = 0;
                dummy_object->motion.clear();
                Mesh* mesh = mContext->pUnitCircle->clone();
                if (newLight->shader != nullptr)
                    mesh->used_shaders[0] = newLight->shader;
                dummy_object->mesh = mesh;
                dummy_object->visibility &= ~(PATH_RAY_SINGULAR | PATH_RAY_REFLECT | PATH_RAY_TRANSMIT | PATH_RAY_DIFFUSE | PATH_RAY_GLOSSY | PATH_RAY_VOLUME_SCATTER | PATH_RAY_SHADOW);
                mContext->scene->meshes.push_back(mesh);
                mContext->scene->objects.push_back(dummy_object);
                newLight->dummy = dummy_object;
            }
            break;
        case LIGHT_AREA:
            if (mContext->pUnitSquare != nullptr)
            {
                Object* dummy_object = new Object();
                float fVisualSize = max(0.f, (newLight->use_visual_size) ? newLight->visual_size : newLight->size);
                if (newLight->use_size_y)
                {
                    float fRatio = (newLight->size > 0.f) ? (newLight->size_y / newLight->size) : 1.f;
                    dummy_object->tfm = transform_clear_scale(newLight->tfm) * transform_scale(fVisualSize, fVisualSize * fRatio, fVisualSize);
                }
                else
                    dummy_object->tfm = transform_clear_scale(newLight->tfm) * transform_scale(fVisualSize, fVisualSize, fVisualSize);
                dummy_object->motion_steps = 0;
                dummy_object->motion.clear();
                Mesh* mesh = mContext->pUnitSquare->clone();
                if (newLight->shader != nullptr)
                    mesh->used_shaders[0] = newLight->shader;
                dummy_object->mesh = mesh;
                dummy_object->visibility &= ~(PATH_RAY_SINGULAR | PATH_RAY_REFLECT | PATH_RAY_TRANSMIT | PATH_RAY_DIFFUSE | PATH_RAY_GLOSSY | PATH_RAY_VOLUME_SCATTER | PATH_RAY_SHADOW);
                mContext->scene->meshes.push_back(mesh);
                mContext->scene->objects.push_back(dummy_object);
                newLight->dummy = dummy_object;
            }
            break;
        default:
            break;
        }
    }

    // bind animation
    if ( mContext->animation == true )
    {
        vector<AniProperty> vecAni;
        float fLinearMeter = m_unitConverter.getLinearMeter();
        float fAngularFactor = m_unitConverter.getAngularFactor();
        const COLLADAFW::Light* pColLight = lightInfo.m_pColLight;
        std::string strDaeName = bc_get_dae_name(pColLight);
        const COLLADAFW::UniqueId& uid = pColLight->getUniqueId();

        _bind_property_animation(vecAni, Light::s_color, 1.f, strDaeName, uid, &pColLight->getColor());
        switch (pColLight->getLightType())
        {
        case COLLADAFW::Light::SPOT_LIGHT:
            assert(lightInfo.m_pCyclesLight->type == LIGHT_SPOT);
            _bind_property_animation(vecAni, Light::s_falloff_angle, fAngularFactor, strDaeName, uid, &pColLight->getFallOffAngle());
            _bind_property_animation(vecAni, Light::s_falloff_exponent, 1.f, strDaeName, uid, &pColLight->getFallOffExponent());
            break;
        default:
            break;
        }

        auto iterTag = m_map_Uid_ExtraTags.find(uid);
        if (iterTag != m_map_Uid_ExtraTags.end())
        {
            const ExtraTags& tags = iterTag->second;

            //_bind_extra_property_animation(vecAni, Light::s_intensity, 1.f, strDaeName, uid, tags);
            //_bind_extra_property_animation(vecAni, Light::s_size, fLinearMeter, strDaeName, uid, tags);
            //_bind_extra_property_animation(vecAni, Light::s_lighting_effect, 1.f, strDaeName, uid, tags);
            _bind_extra_property_animation(vecAni, Light::s_intensity, fIntensityScale, strDaeName, uid, tags);
            switch (newLight->type)
            {
            case LIGHT_SPOT:
            case LIGHT_POINT:
                _bind_extra_property_animation(vecAni, Light::s_size, fLinearMeter * fMaterialScale, strDaeName, uid, tags);
                break;
            case LIGHT_DISTANT:
                _bind_extra_property_animation(vecAni, Light::s_size, fLinearMeter, strDaeName, uid, tags);
                break;
//{{ robobeg: 2018-08-05
            case LIGHT_AREA:
                _bind_extra_property_animation(vecAni, Light::s_size, fLinearMeter, strDaeName, uid, tags);
                if ( newLight->use_size_y == true )
                    _bind_extra_property_animation(vecAni, Light::s_size_y, fLinearMeter, strDaeName, uid, tags);
                break;
//}} robobeg: 2018-08-05
            case LIGHT_AMBIENT:
                _bind_extra_property_animation(vecAni, Light::s_lighting_effect, 1.f, strDaeName, uid, tags);
                break;
            default:
                break;
            }
            if (newLight->dummy != nullptr)
            {
                _bind_extra_property_animation(vecAni, Light::s_visual_size, fLinearMeter * fMaterialScale, strDaeName, uid, tags);
            }
        }

        if (vecAni.empty() == false)
        {
            AniEntity* pAniEntity = new AniEntity(newLight, std::move(vecAni));
            mContext->scene->anientities.push_back(pAniEntity);
        }
    }

    return newLight;
}





bool ColladaDocumentImporter::_register_camera(CameraInfo& info, const COLLADAFW::Camera* pColCamera)
{
    if (pColCamera == nullptr)
        return false;

    const ExtraTags *et = findExtraTags(pColCamera->getUniqueId());
    info.m_pColCamera = pColCamera;
    info.m_pCyclesCamera = new Camera;
    float fLinearMeter = m_unitConverter.getLinearMeter();
    float fAngularFactor = m_unitConverter.getAngularFactor();

    info.m_pCyclesCamera->nearclip = pColCamera->getNearClippingPlane().getValue() * fLinearMeter;
    info.m_pCyclesCamera->farclip = pColCamera->getFarClippingPlane().getValue() * fLinearMeter;
    float xaspect = 1.f, yaspect = 1.f;

    bool bHorizFit = true;

    info.m_iResolutionX = mContext->resolution_x;
    info.m_iResolutionY = mContext->resolution_y;
    info.m_iBufferX = mContext->buffer_x;
    info.m_iBufferY = mContext->buffer_y;
    int resolution_x = 0;
    int resolution_y = 0;
    if (et)
    {
        if (et->setData(Camera::s_resolution_x, &resolution_x) && resolution_x > 0 )
        {
            info.m_iResolutionX = resolution_x;
        }
        if (et->setData(Camera::s_resolution_y, &resolution_y) && resolution_y > 0 )
        {
            info.m_iResolutionY = resolution_y;
        }
    }
    float fXFov = info.m_pCyclesCamera->fov;
    float fYFov = info.m_pCyclesCamera->fov;

    COLLADAFW::Camera::DescriptionType eDescription = pColCamera->getDescriptionType();
    switch (pColCamera->getCameraType())
    {
    case COLLADAFW::Camera::PERSPECTIVE:
        info.m_pCyclesCamera->type = CAMERA_PERSPECTIVE;
        switch (eDescription)
        {
        case COLLADAFW::Camera::X_AND_Y:
            {

                fXFov = pColCamera->getXFov().getValue() * fAngularFactor;
                fYFov = pColCamera->getYFov().getValue() * fAngularFactor;

                info.m_pCyclesCamera->m_eDaeDescriptionType = Camera::X_AND_Y;
                info.m_pCyclesCamera->m_fDaeXFovOrXMag = fXFov;
                info.m_pCyclesCamera->m_fDaeYFovOrYMag = fYFov;

                float fXWidth = tanf(fXFov * 0.5f);
                float fYHeight = tanf(fYFov * 0.5f);
                if (fXWidth >= fYHeight)
                {
                    info.m_pCyclesCamera->fov = fYFov;
                    bHorizFit = true;
                    xaspect = fXWidth / fYHeight;
                    yaspect = 1.f;
                }
                else
                {
                    info.m_pCyclesCamera->fov = fXFov;
                    bHorizFit = false;
                    yaspect = fYHeight / fXWidth;
                    xaspect = 1;
                }
            }
            break;
            /* XXX correct way to do following four is probably to get also render
            * size and determine proper settings from that somehow */
        case COLLADAFW::Camera::ASPECTRATIO_AND_X:
            {
                fXFov = pColCamera->getXFov().getValue() * fAngularFactor;
                float fXoverY = (float)pColCamera->getAspectRatio().getValue();

                info.m_pCyclesCamera->m_eDaeDescriptionType = Camera::ASPECTRATIO_AND_X;
                info.m_pCyclesCamera->m_fDaeXFovOrXMag = fXFov;
                info.m_pCyclesCamera->m_fDaeAspectRatio = fXoverY;

                float fXWidth = tanf(fXFov * 0.5f);
                fYFov = 2.f * atanf(fXWidth / fXoverY);
                xaspect = fXoverY;
                yaspect = 1.f;
                info.m_pCyclesCamera->fov = fYFov;
                bHorizFit = true;
            }
            break;
        case COLLADAFW::Camera::SINGLE_X:
            {
                fXFov = pColCamera->getXFov().getValue() * fAngularFactor;

                info.m_pCyclesCamera->m_eDaeDescriptionType = Camera::SINGLE_X;
                info.m_pCyclesCamera->m_fDaeXFovOrXMag = fXFov;

                float fXWidth = tanf(fXFov * 0.5f);
                float fXoverY = 1.f;
                if (info.m_iBufferX > 0 && info.m_iBufferY > 0)
                    fXoverY = (float)info.m_iBufferX / (float)info.m_iBufferY;
                else
                    fXoverY = (float)info.m_iResolutionX / (float)info.m_iResolutionY;
                fYFov = 2.f * atanf(fXWidth / fXoverY);
                xaspect = fXoverY;
                yaspect = 1.f;
                info.m_pCyclesCamera->fov = fYFov;
                bHorizFit = true;
            }
            break;

        case COLLADAFW::Camera::ASPECTRATIO_AND_Y:
            {
                fYFov = pColCamera->getYFov().getValue() * fAngularFactor;
                float fXoverY = (float)pColCamera->getAspectRatio().getValue();

                info.m_pCyclesCamera->m_eDaeDescriptionType = Camera::ASPECTRATIO_AND_Y;
                info.m_pCyclesCamera->m_fDaeYFovOrYMag = fYFov;

                float fYHeight = tanf(fYFov * 0.5f);
                fXFov = 2.f * atanf(fYHeight * fXoverY);
                yaspect = 1.f / fXoverY;
                xaspect = 1.f;
                info.m_pCyclesCamera->fov = fXFov;
                bHorizFit = false;
            }
            break;
        case COLLADAFW::Camera::SINGLE_Y:
            {
                fYFov = pColCamera->getYFov().getValue() * fAngularFactor;

                info.m_pCyclesCamera->m_eDaeDescriptionType = Camera::SINGLE_Y;
                info.m_pCyclesCamera->m_fDaeXFovOrXMag = fYFov;

                float fYHeight = tanf(fYFov * 0.5f);
                float fXoverY = 1.f;
                if (info.m_iBufferX > 0 && info.m_iBufferY > 0)
                    fXoverY = (float)info.m_iBufferX / (float)info.m_iBufferY;
                else
                    fXoverY = (float)info.m_iResolutionX / (float)info.m_iResolutionY;
                fXFov = 2.f * atanf(fYHeight * fXoverY);
                yaspect = 1.f / fXoverY;
                xaspect = 1.f;
                info.m_pCyclesCamera->fov = fXFov;
                bHorizFit = false;
            }
            break;
        default:
        case COLLADAFW::Camera::UNDEFINED:
            // read nothing, use blender defaults.
            mContext->report_collada_error(string_printf("camera '%s' has an unsupported description type.", bc_get_dae_name(pColCamera).c_str()));
            delete info.m_pCyclesCamera;
            info.m_pCyclesCamera = nullptr;
            return false;
        }
        break;


    case COLLADAFW::Camera::ORTHOGRAPHIC:
        info.m_pCyclesCamera->type = CAMERA_ORTHOGRAPHIC;
        switch (pColCamera->getDescriptionType())
        {
        case COLLADAFW::Camera::X_AND_Y:
            {
                float fXMag = pColCamera->getXMag().getValue() * fLinearMeter;
                float fYMag = pColCamera->getYMag().getValue() * fLinearMeter;

                info.m_pCyclesCamera->m_eDaeDescriptionType = Camera::X_AND_Y;
                info.m_pCyclesCamera->m_fDaeXFovOrXMag = fXMag;
                info.m_pCyclesCamera->m_fDaeYFovOrYMag = fYMag;

                xaspect = fXMag;
                yaspect = fYMag;
                bHorizFit = fXMag >= fYMag;
            }
            break;
        case COLLADAFW::Camera::ASPECTRATIO_AND_X:
            {
                float fXMag = pColCamera->getXMag().getValue() * fLinearMeter;
                float fXoverY = (float)pColCamera->getAspectRatio().getValue();

                info.m_pCyclesCamera->m_eDaeDescriptionType = Camera::ASPECTRATIO_AND_X;
                info.m_pCyclesCamera->m_fDaeXFovOrXMag = fXMag;
                info.m_pCyclesCamera->m_fDaeAspectRatio = fXoverY;

                xaspect = fXMag;
                yaspect = fXMag / fXoverY;
                bHorizFit = true;
            }
            break;
        case COLLADAFW::Camera::SINGLE_X:
            {
                float fXMag = pColCamera->getXMag().getValue() * fLinearMeter;

                info.m_pCyclesCamera->m_eDaeDescriptionType = Camera::SINGLE_X;
                info.m_pCyclesCamera->m_fDaeXFovOrXMag = fXMag;

                float fXoverY = 1.f;
                if (info.m_iBufferX > 0 && info.m_iBufferY > 0)
                    fXoverY = (float)info.m_iBufferX / (float)info.m_iBufferY;
                else
                    fXoverY = (float)info.m_iResolutionX / (float)info.m_iResolutionY;
                xaspect = fXMag;
                yaspect = fXMag / fXoverY;
                bHorizFit = true;
            }
            break;

        case COLLADAFW::Camera::ASPECTRATIO_AND_Y:
            {
                float fYMag = pColCamera->getYMag().getValue() * fLinearMeter;
                float fXoverY = (float)pColCamera->getAspectRatio().getValue();

                info.m_pCyclesCamera->m_eDaeDescriptionType = Camera::ASPECTRATIO_AND_Y;
                info.m_pCyclesCamera->m_fDaeYFovOrYMag = fYMag;
                info.m_pCyclesCamera->m_fDaeAspectRatio = fXoverY;

                yaspect = fYMag;
                xaspect = fYMag * fXoverY;
                bHorizFit = false;
            }
            break;

        case COLLADAFW::Camera::SINGLE_Y:
            {
                float fYMag = pColCamera->getYMag().getValue() * fLinearMeter;

                info.m_pCyclesCamera->m_eDaeDescriptionType = Camera::SINGLE_Y;
                info.m_pCyclesCamera->m_fDaeXFovOrXMag = fYMag;

                float fXoverY = 1.f;
                if (info.m_iBufferX > 0 && info.m_iBufferY > 0)
                    fXoverY = (float)info.m_iBufferX / (float)info.m_iBufferY;
                else
                    fXoverY = (float)info.m_iResolutionX / (float)info.m_iResolutionY;
                yaspect = fYMag;
                xaspect = fYMag * fXoverY;
                bHorizFit = false;
            }
            break;

        /* XXX correct way to do following four is probably to get also render
        * size and determine proper settings from that somehow */
        default:
        case COLLADAFW::Camera::UNDEFINED:
            // read nothing, use blender defaults.
            mContext->report_collada_error(string_printf("camera '%s' has an unsupported description type.", bc_get_dae_name(pColCamera).c_str()));
            delete info.m_pCyclesCamera;
            info.m_pCyclesCamera = nullptr;
            return false;
        }
        break;


    // COLLADAFW::Camera::UNDEFINED_CAMERATYPE:
    default:
        mContext->report_collada_error(string_printf("camera '%s' has an undefined type.", bc_get_dae_name(pColCamera).c_str()));
        delete info.m_pCyclesCamera;
        info.m_pCyclesCamera = nullptr;
        return false;
    }//swich

    float fXoverY = xaspect / yaspect;

    if (bHorizFit == true)
    {
        if (resolution_x <= 0 && resolution_y <= 0)
            info.m_iResolutionY = max((int)(info.m_iResolutionX / fXoverY + 0.5f), 1);
        else if (resolution_x <= 0)
            info.m_iResolutionX = max((int)(info.m_iResolutionY * fXoverY + 0.5f), 1);
        else if (resolution_y <= 0)
            info.m_iResolutionY = max((int)(info.m_iResolutionX / fXoverY + 0.5f), 1);
        if (info.m_iBufferX <= 0 && info.m_iBufferY <= 0)
        {
            info.m_iBufferX = info.m_iResolutionX;
            info.m_iBufferY = max((int)(info.m_iBufferX / fXoverY + 0.5f), 1);
        }
        else if (info.m_iBufferX <= 0)
            info.m_iBufferX = max((int)(info.m_iBufferY * fXoverY + 0.5f), 1);
        else if (info.m_iBufferY <= 0)
            info.m_iBufferY = max((int)(info.m_iBufferX / fXoverY + 0.5f), 1);
    }
    else
    {
        if (resolution_x <= 0 && resolution_y <= 0)
            info.m_iResolutionX = max((int)(info.m_iResolutionY * fXoverY + 0.5f), 1);
        else if (resolution_x <= 0)
            info.m_iResolutionX = max((int)(info.m_iResolutionY * fXoverY + 0.5f), 1);
        else if (resolution_y <= 0)
            info.m_iResolutionY = max((int)(info.m_iResolutionX / fXoverY + 0.5f), 1);
        if (info.m_iBufferX <= 0 && info.m_iBufferY <= 0)
        {
            info.m_iBufferY = info.m_iResolutionY;
            info.m_iBufferX = max((int)(info.m_iBufferY * fXoverY + 0.5f), 1);
        }
        else if (info.m_iBufferX <= 0)
            info.m_iBufferX = max((int)(info.m_iBufferY * fXoverY + 0.5f), 1);
        else if (info.m_iBufferY <= 0)
            info.m_iBufferY = max((int)(info.m_iBufferX / fXoverY + 0.5f), 1);
    }

    info.m_pCyclesCamera->width = info.m_pCyclesCamera->full_width = info.m_iBufferX;
    info.m_pCyclesCamera->height = info.m_pCyclesCamera->full_height = info.m_iBufferY;

    info.m_pCyclesCamera->viewplane.left = -xaspect;
    info.m_pCyclesCamera->viewplane.right = xaspect;
    info.m_pCyclesCamera->viewplane.bottom = -yaspect;
    info.m_pCyclesCamera->viewplane.top = yaspect;

    info.m_pCyclesCamera->fov_pre = info.m_pCyclesCamera->fov_post = info.m_pCyclesCamera->fov;

    if (et)
    {
        et->setData(Camera::s_lens_mm, &info.m_pCyclesCamera->sensordepth);

        // DOF
        {
            float fApertureFStop = 0.f;
            float fApertureRadius = 0.f;
            bool bDof = false;
            if (et->setData(Camera::s_dof_aperture_fstop, &fApertureFStop) && fApertureFStop > 0.f)
            {
                fApertureFStop = ccl::max(fApertureFStop, 1e-5f);
                if (info.m_pCyclesCamera->type == CAMERA_ORTHOGRAPHIC)
                    info.m_pCyclesCamera->aperturesize = 1.0f / (2.0f*fApertureFStop);
                else
                    info.m_pCyclesCamera->aperturesize = (info.m_pCyclesCamera->sensordepth * 1e-3f) / (2.f * fApertureFStop);
                bDof = true;
            }
            else if (et->setData(Camera::s_dof_aperture_radius, &fApertureRadius) && fApertureRadius > 0.f)
            {
                info.m_pCyclesCamera->aperturesize = fApertureRadius * fLinearMeter;
                bDof = true;
            }
            if (bDof == true )
            {
                float fDofDistance = 0.f;
                if (et->setData(Camera::s_dof_distance, &fDofDistance))
                {
                    info.m_pCyclesCamera->focaldistance = fDofDistance * fLinearMeter;
                }
                et->setData(Camera::s_dof_aperture_blades, (int*)&info.m_pCyclesCamera->blades);
                float fApertureRotation = 0.f;
                if (et->setData(Camera::s_dof_aperture_rotation, &fApertureRotation))
                {
                    info.m_pCyclesCamera->bladesrotation = fApertureRotation * fAngularFactor;
                }
                et->setData(Camera::s_dof_aperture_ratio, &info.m_pCyclesCamera->aperture_ratio);
            }
            else
            {
                info.m_pCyclesCamera->aperturesize = 0.f;
            }

        }

        // PANORAMA
        std::string strPanoramaType;
        PanoramaType ePanoramaType = PANORAMA_NUM_TYPES;
        if (info.m_pCyclesCamera->type == CAMERA_PERSPECTIVE && et->setData(Camera::s_panorama_type, &strPanoramaType) )
        {
            if (strPanoramaType == "equirectangular")
                ePanoramaType = PANORAMA_EQUIRECTANGULAR;
            else if (strPanoramaType == "fisheye_equidistant")
                ePanoramaType = PANORAMA_FISHEYE_EQUIDISTANT;
            else if (strPanoramaType == "fisheye_equisolid")
                ePanoramaType = PANORAMA_FISHEYE_EQUISOLID;
            else if (strPanoramaType == "mirrorball")
                ePanoramaType = PANORAMA_MIRRORBALL;
            if (ePanoramaType != PANORAMA_NUM_TYPES)
            {
                info.m_pCyclesCamera->type = CAMERA_PANORAMA;
                info.m_pCyclesCamera->panorama_type = ePanoramaType;

                info.m_pCyclesCamera->viewplane.left = 0.f;
                info.m_pCyclesCamera->viewplane.right = 1.f;
                info.m_pCyclesCamera->viewplane.bottom = 0.f;
                info.m_pCyclesCamera->viewplane.top = 1.f;

                float fDeg = 0.f;
                et->setData(Camera::s_panorama_fisheye_lens_mm, &info.m_pCyclesCamera->fisheye_lens);
                if (et->setData(Camera::s_panorama_fisheye_fov, &fDeg))
                    info.m_pCyclesCamera->fisheye_fov = fDeg *  fAngularFactor;
                if (et->setData(Camera::s_panorama_latitude_min, &fDeg))
                    info.m_pCyclesCamera->latitude_min = fDeg * fAngularFactor;
                if (et->setData(Camera::s_panorama_latitude_max, &fDeg))
                    info.m_pCyclesCamera->latitude_max = fDeg * fAngularFactor;
                if (et->setData(Camera::s_panorama_longitude_min, &fDeg))
                    info.m_pCyclesCamera->longitude_min = fDeg * fAngularFactor;
                if (et->setData(Camera::s_panorama_longitude_max, &fDeg))
                    info.m_pCyclesCamera->longitude_max = fDeg * fAngularFactor;
            }
        }

        //  MOTION BLUR
        {
            std::string str;
            float fTime = 0.f;
            if (et->setData(Camera::s_motionblur_shutter_curve_preset, &str))
            {
                enum Camera::ShutterCurvePreset ePreset = Camera::SHUTTER_CURVE_NONE;
                if (str == "none")
                    ePreset = Camera::SHUTTER_CURVE_NONE;
                else if (str == "smooth")
                    ePreset = Camera::SHUTTER_CURVE_SMOOTH;
                else if (str == "round")
                    ePreset = Camera::SHUTTER_CURVE_ROUND;
                else if (str == "root")
                    ePreset = Camera::SHUTTER_CURVE_ROOT;
                else if (str == "sharp")
                    ePreset = Camera::SHUTTER_CURVE_SHARP;
                else if (str == "line")
                    ePreset = Camera::SHUTTER_CURVE_LINE;
                else if (str == "max")
                    ePreset = Camera::SHUTTER_CURVE_MAX;
                info.m_pCyclesCamera->shutter_curve_preset = ePreset;
            }
            if (et->setData(Camera::s_motionblur_motion_position, &str))
            {
                enum Camera::MotionPosition ePosition = Camera::MOTION_POSITION_CENTER;
                if (str == "start")
                    ePosition = Camera::MOTION_POSITION_START;
                else if (str == "end")
                    ePosition = Camera::MOTION_POSITION_END;
                else if (str == "center")
                    ePosition = Camera::MOTION_POSITION_CENTER;
                info.m_pCyclesCamera->motion_position = ePosition;
            }
            if (et->setData(Camera::s_motionblur_rolling_shutter_type, &str))
            {
                enum Camera::RollingShutterType eType = Camera::ROLLING_SHUTTER_NONE;
                if (str == "none" )
                    eType = Camera::ROLLING_SHUTTER_NONE;
                else if (str == "top")
                    eType = Camera::ROLLING_SHUTTER_TOP;
                info.m_pCyclesCamera->rolling_shutter_type = eType;
            }
            if (et->setData(Camera::s_motionblur_shuttertime, &fTime))
            {
                fTime = max(fTime, 0.f);
                info.m_pCyclesCamera->rolling_shutter_duration = fTime;
            }
        }
    }

    info.m_pCyclesCamera->sensorwidth = tanf(fXFov * 0.5f) * info.m_pCyclesCamera->sensordepth * 2.f;
    info.m_pCyclesCamera->sensorheight = tanf(fYFov * 0.5f) * info.m_pCyclesCamera->sensordepth * 2.f;

    return true;
}


Camera* ColladaDocumentImporter::_create_camera(const COLLADAFW::InstanceCamera* icamera, const COLLADAFW::Node* node, const Transform& tfmCurrent)
{
    if (icamera == nullptr || node == nullptr || mContext->bCameraSetted == true)
        return nullptr;

    auto iterCamera = m_map_Uid_Camera.find(icamera->getInstanciatedObjectId());
    if (m_map_Uid_Camera.size() == 1)
        iterCamera = m_map_Uid_Camera.begin();
    if (iterCamera == m_map_Uid_Camera.end() || iterCamera->second.m_pCyclesCamera == nullptr)
    {
        _report_unknown_reference(icamera->getInstanciatedObjectId(), icamera, icamera->getName());
        return nullptr;
    }

    *mContext->scene->camera = *iterCamera->second.m_pCyclesCamera;
    if (iterCamera->second.m_iResolutionX > 0)
        mContext->resolution_x = iterCamera->second.m_iResolutionX;
    if (iterCamera->second.m_iResolutionY > 0)
        mContext->resolution_y = iterCamera->second.m_iResolutionY;
    if (mContext->buffer_x <= 0)
        mContext->buffer_x = iterCamera->second.m_iBufferX;
    if (mContext->buffer_y <= 0)
        mContext->buffer_y = iterCamera->second.m_iBufferY;
    mContext->scene->camera->tfm = tfmCurrent;
    mContext->scene->camera->update_matrix();
    mContext->scene->camera->motion.resize(3);
    mContext->scene->camera->motion[0] = mContext->scene->camera->motion[1] = mContext->scene->camera->motion[2] = mContext->scene->camera->matrix;

    float fMaterialScale = import_settings->material_scale;
    if (const ExtraTags *et = findExtraTags(node->getUniqueId()))
    {
//{{ robobeg: 2019-10-25, MATERIAL SCALE FACTOR
        float fCameraMaterialScale = 1.f;
        et->setData(Object::s_material_scale, &fCameraMaterialScale);
        if (fCameraMaterialScale != 0.f)
            fMaterialScale *= fCameraMaterialScale;
//}} robobeg: 2019-10-25, MATERIAL SCALE FACTOR
    }
//{{ robobeg: 2019-10-25, MATERIAL SCALE FACTOR
    mContext->scene->camera->material_scale = fMaterialScale;
    //}} robobeg: 2019-10-25, MATERIAL SCALE FACTOR

    {
        mContext->scene->camera->nearclip *= fMaterialScale;
        mContext->scene->camera->farclip *= fMaterialScale;
        switch (mContext->scene->camera->type)
        {
        case CAMERA_ORTHOGRAPHIC:
            mContext->scene->camera->m_fDaeXFovOrXMag *= fMaterialScale;
            mContext->scene->camera->m_fDaeYFovOrYMag *= fMaterialScale;
            mContext->scene->camera->viewplane.left *= fMaterialScale;
            mContext->scene->camera->viewplane.right *= fMaterialScale;
            mContext->scene->camera->viewplane.bottom *= fMaterialScale;
            mContext->scene->camera->viewplane.top *= fMaterialScale;
            break;
        }
        mContext->scene->camera->aperturesize *= fMaterialScale;
        mContext->scene->camera->focaldistance *= fMaterialScale;
    }

    mContext->bCameraSetted = true;



    // bind animation
    if (mContext->animation == true)
    {
        vector<AniProperty> vecAni;
        float fLinearMeter = m_unitConverter.getLinearMeter();
        float fAngularFactor = m_unitConverter.getAngularFactor();
        const COLLADAFW::Camera* pColCamera = iterCamera->second.m_pColCamera;
        std::string strDaeName = bc_get_dae_name(pColCamera);
        const COLLADAFW::UniqueId& uid = pColCamera->getUniqueId();

        _bind_property_animation(vecAni, Camera::s_znear, fLinearMeter * fMaterialScale, strDaeName, uid, &pColCamera->getNearClippingPlane());
        _bind_property_animation(vecAni, Camera::s_zfar, fLinearMeter * fMaterialScale, strDaeName, uid, &pColCamera->getFarClippingPlane());
        COLLADAFW::Camera::DescriptionType eDescription = pColCamera->getDescriptionType();
        switch (pColCamera->getCameraType())
        {
        case COLLADAFW::Camera::PERSPECTIVE:
            assert(mContext->scene->camera->type == CAMERA_PERSPECTIVE || mContext->scene->camera->type == CAMERA_PANORAMA);
            switch (eDescription)
            {
            case COLLADAFW::Camera::X_AND_Y:
                _bind_property_animation(vecAni, Camera::s_xfov, fAngularFactor, strDaeName, uid, &pColCamera->getXFov());
                _bind_property_animation(vecAni, Camera::s_yfov, fAngularFactor, strDaeName, uid, &pColCamera->getYFov());
                break;
            case COLLADAFW::Camera::ASPECTRATIO_AND_X:
                _bind_property_animation(vecAni, Camera::s_xfov, fAngularFactor, strDaeName, uid, &pColCamera->getXFov());
                _bind_property_animation(vecAni, Camera::s_aspect_ratio, 1.f, strDaeName, uid, &pColCamera->getAspectRatio());
                break;
            case COLLADAFW::Camera::SINGLE_X:
                _bind_property_animation(vecAni, Camera::s_xfov, fAngularFactor, strDaeName, uid, &pColCamera->getXFov());
                break;
            case COLLADAFW::Camera::ASPECTRATIO_AND_Y:
                _bind_property_animation(vecAni, Camera::s_yfov, fAngularFactor, strDaeName, uid, &pColCamera->getYFov());
                _bind_property_animation(vecAni, Camera::s_aspect_ratio, 1.f, strDaeName, uid, &pColCamera->getAspectRatio());
                break;
            case COLLADAFW::Camera::SINGLE_Y:
                _bind_property_animation(vecAni, Camera::s_yfov, fAngularFactor, strDaeName, uid, &pColCamera->getYFov());
                break;
            default:
                break;
            }
            break;
        case COLLADAFW::Camera::ORTHOGRAPHIC:
            assert(mContext->scene->camera->type == CAMERA_ORTHOGRAPHIC);
            switch (eDescription)
            {
            case COLLADAFW::Camera::X_AND_Y:
                _bind_property_animation(vecAni, Camera::s_xmag, fLinearMeter * fMaterialScale, strDaeName, uid, &pColCamera->getXMag());
                _bind_property_animation(vecAni, Camera::s_ymag, fLinearMeter * fMaterialScale, strDaeName, uid, &pColCamera->getYMag());
                break;
            case COLLADAFW::Camera::ASPECTRATIO_AND_X:
                _bind_property_animation(vecAni, Camera::s_xmag, fLinearMeter * fMaterialScale, strDaeName, uid, &pColCamera->getXMag());
                _bind_property_animation(vecAni, Camera::s_aspect_ratio, 1.f, strDaeName, uid, &pColCamera->getAspectRatio());
                break;
            case COLLADAFW::Camera::SINGLE_X:
                _bind_property_animation(vecAni, Camera::s_xmag, fLinearMeter * fMaterialScale, strDaeName, uid, &pColCamera->getXMag());
                break;
            case COLLADAFW::Camera::ASPECTRATIO_AND_Y:
                _bind_property_animation(vecAni, Camera::s_ymag, fLinearMeter * fMaterialScale, strDaeName, uid, &pColCamera->getYMag());
                _bind_property_animation(vecAni, Camera::s_aspect_ratio, 1.f, strDaeName, uid, &pColCamera->getAspectRatio());
                break;
            case COLLADAFW::Camera::SINGLE_Y:
                _bind_property_animation(vecAni, Camera::s_ymag, fLinearMeter * fMaterialScale, strDaeName, uid, &pColCamera->getYMag());
                break;
            default:
                break;
            }
            break;
        default:
            assert(0);
            break;
        }//switch
        auto iterTag = m_map_Uid_ExtraTags.find(pColCamera->getUniqueId());
        if (iterTag != m_map_Uid_ExtraTags.end() )
        {
            const ExtraTags& tags = iterTag->second;
            _bind_extra_property_animation(vecAni, Camera::s_lens_mm, 1.f, strDaeName, uid, tags);
            _bind_extra_property_animation(vecAni, Camera::s_dof_aperture_fstop, 1.f, strDaeName, uid, tags);
            _bind_extra_property_animation(vecAni, Camera::s_dof_aperture_radius, fLinearMeter * fMaterialScale, strDaeName, uid, tags);
            _bind_extra_property_animation(vecAni, Camera::s_dof_distance, fLinearMeter * fMaterialScale, strDaeName, uid, tags);
            _bind_extra_property_animation(vecAni, Camera::s_dof_aperture_blades, 1.f, strDaeName, uid, tags);
            _bind_extra_property_animation(vecAni, Camera::s_dof_aperture_rotation, fAngularFactor, strDaeName, uid, tags);
            _bind_extra_property_animation(vecAni, Camera::s_dof_aperture_ratio, 1.f, strDaeName, uid, tags);

            if (mContext->scene->camera->type == CAMERA_PANORAMA)
            {
                _bind_extra_property_animation(vecAni, Camera::s_panorama_fisheye_lens_mm, 1.f, strDaeName, uid, tags);
                _bind_extra_property_animation(vecAni, Camera::s_panorama_fisheye_fov, fAngularFactor, strDaeName, uid, tags);
                _bind_extra_property_animation(vecAni, Camera::s_panorama_latitude_min, fAngularFactor, strDaeName, uid, tags);
                _bind_extra_property_animation(vecAni, Camera::s_panorama_latitude_max, fAngularFactor, strDaeName, uid, tags);
                _bind_extra_property_animation(vecAni, Camera::s_panorama_longitude_min, fAngularFactor, strDaeName, uid, tags);
                _bind_extra_property_animation(vecAni, Camera::s_panorama_longitude_max, fAngularFactor, strDaeName, uid, tags);
            }
        }

        if (vecAni.empty() == false)
        {
            AniEntity* pAniEntity = new AniEntity(mContext->scene->camera, std::move(vecAni));
            mContext->scene->anientities.push_back(pAniEntity);
        }
    }
	
////{{ azureheaven : 2019-01-21, Subdivision
#ifndef WITH_CYCLES_STANDALONE
    *mContext->scene->dicing_camera = *mContext->scene->camera;
    mContext->scene->dicing_camera->update(mContext->scene);
#endif  WITH_CYCLES_STANDALONE
////}} azureheaven : 2019-01-21, Subdivision
    return mContext->scene->camera;
}



//{{ azureheaven : 2019-01-21, Subdivision
//Mesh* ColladaDocumentImporter::_register_mesh(const COLLADAFW::Mesh* pColladaMesh, std::map<COLLADAFW::MaterialId, size_t>& mapMatId)
bool ColladaDocumentImporter::_register_mesh(MeshInfo& info, const COLLADAFW::Mesh* pColladaMesh)
//}} azureheaven : 2019-01-21, Subdivision
{
    std::map<VertNormIndex, size_t> mapVertNorm;
	
//{{ azureheaven : 2019-01-21, Subdivision
	std::map<COLLADAFW::MaterialId, size_t>& mapMatId = info.m_mapMaterialIdIndex;

	size_t uNumFaces = 0;
	size_t uNumNgons = 0;
	size_t uNumCorners = 0;
//}} azureheaven : 2019-01-21, Subdivision
    size_t uNumTriangles = 0;
    bool bHasUV = false;
    bool bHasNormal = false;

	mapMatId.clear();

    std::string strMeshName = _restore_escaped_string(bc_get_dae_name(pColladaMesh));

    const COLLADAFW::MeshVertexData& colVertices = pColladaMesh->getPositions(); 

    const COLLADAFW::MeshVertexData& colNormals = pColladaMesh->getNormals();
    const COLLADAFW::MeshVertexData& colUVs = pColladaMesh->getUVCoords();
    const COLLADAFW::MeshPrimitiveArray& mesPrimitives = pColladaMesh->getMeshPrimitives();

    size_t szStrideVertices = _get_stride(colVertices, 3);
    size_t uNumVertices = _get_vector_size(colVertices, szStrideVertices);
    size_t szStrideNormals = _get_stride(colNormals, 3);
    size_t uNumNormals = _get_vector_size(colNormals, szStrideNormals);
    size_t szNumUVLayers = colUVs.getNumInputInfos();
    size_t uNumPrimitives = mesPrimitives.getCount();

    if (uNumVertices == 0 || uNumPrimitives == 0)
//{{ azureheaven : 2019-01-21, Subdivision
        //return nullptr;
		return false;
//}} azureheaven : 2019-01-21, Subdivision

    std::vector<bool> vecUVcheck;
    vecUVcheck.resize(szNumUVLayers, false);

    for (size_t i = 0; i < uNumPrimitives; i++)
    {
        COLLADAFW::MeshPrimitive* mp = mesPrimitives[i];
        const COLLADAFW::UIntValuesArray& positionIndices = mp->getPositionIndices();
        size_t positionIndicesCount = positionIndices.getCount();
        const COLLADAFW::UIntValuesArray& normalIndices = mp->getNormalIndices();
        size_t normalIndicesCount = normalIndices.getCount();
        COLLADAFW::IndexListArray& index_list_array_uvcoord = mp->getUVCoordIndicesArray();
        //COLLADAFW::IndexListArray& index_list_array_vcolor = mp->getColorIndicesArray();
        size_t uvIndicesNum = index_list_array_uvcoord.getCount();
        //size_t colorIndicesNum = index_list_array_vcolor.getCount();

        size_t uTriCount = 0;
//{{ azureheaven : 2019-01-21, Subdivision
		size_t uFaceCount = 0;
		size_t uCornerCount = 0;
//}} azureheaven : 2019-01-21, Subdivision
        switch (mp->getPrimitiveType())
        {
        case COLLADAFW::MeshPrimitive::TRIANGLES:
            {
                const COLLADAFW::Polygons *mpvc = (const COLLADAFW::Polygons *)mp;
                uTriCount = mpvc->getFaceCount();
                if (uTriCount == 0)
                    continue;
                if (uTriCount > positionIndicesCount / 3)
                {
                    mContext->report_collada_error(string_printf("mesh '%s' is invalid", strMeshName.c_str()));
//{{ azureheaven : 2019-01-21, Subdivision
					//return nullptr;
					return false;
//}} azureheaven : 2019-01-21, Subdivision
                }
                uNumTriangles += uTriCount;
//{{ azureheaven : 2019-01-21, Subdivision
				uNumFaces += uTriCount;
				uNumNgons += uTriCount; // Triangle은 모두 N-gon
				uNumCorners += uTriCount * 3;
//}} azureheaven : 2019-01-21, Subdivision
                bool bNorm = false;
                if (uTriCount <= normalIndicesCount / 3)
                    bNorm = bHasNormal = true;
                for (size_t t = 0; t < uTriCount; t++)
                {
                    unsigned p0 = positionIndices[t * 3];
                    unsigned p1 = positionIndices[t * 3 + 1];
                    unsigned p2 = positionIndices[t * 3 + 2];
                    if (p0 >= uNumVertices || p1 >= uNumVertices || p2 >= uNumVertices)
                    {
                        mContext->report_collada_error(string_printf("mesh '%s' is invalid", strMeshName.c_str()));
//{{ azureheaven : 2019-01-21, Subdivision
						//return nullptr;
						return false;
//}} azureheaven : 2019-01-21, Subdivision
                    }
                    if (bNorm == true)
                    {
                        unsigned n0 = normalIndices[t * 3];
                        unsigned n1 = normalIndices[t * 3 + 1];
                        unsigned n2 = normalIndices[t * 3 + 2];
                        if (n0 >= uNumNormals || n1 >= uNumNormals || n2 >= uNumNormals)
                        {
                            mContext->report_collada_error(string_printf("mesh '%s' is invalid", strMeshName.c_str()));
//{{ azureheaven : 2019-01-21, Subdivision
							//return nullptr;
							return false;
//}} azureheaven : 2019-01-21, Subdivision
                        }
                        mapVertNorm.emplace(VertNormIndex(p0, n0), 0);
                        mapVertNorm.emplace(VertNormIndex(p1, n1), 0);
                        mapVertNorm.emplace(VertNormIndex(p2, n2), 0);
                    }
                    else
                    {
                        mapVertNorm.emplace(VertNormIndex(p0, -1), 0);
                        mapVertNorm.emplace(VertNormIndex(p1, -1), 0);
                        mapVertNorm.emplace(VertNormIndex(p2, -1), 0);
                    }
                }
                mapMatId.emplace(mp->getMaterialId(), 0);

                for (size_t szUV = 0; szUV < uvIndicesNum; szUV++)
                {
                    COLLADAFW::IndexList& index_list = *index_list_array_uvcoord[szUV];
                    if (uTriCount > index_list.getIndices().getCount() / 3 )
                        continue;
                    size_t szSet = pColladaMesh->getUVSetIndexByName(index_list.getName());
                    if (szSet < szNumUVLayers)
                        vecUVcheck[szSet] = true;
                }
            }
            break;

        case COLLADAFW::MeshPrimitive::TRIANGLE_FANS:
            {
                const COLLADAFW::Trifans *trifans = (const COLLADAFW::Trifans *)mp;
                const COLLADAFW::UIntValuesArray& faceVertexCountArray = trifans->getGroupedVerticesVertexCountArray();
                size_t szCount = faceVertexCountArray.getCount();
                size_t nextTrifansStartIndex = 0;
                bool bValid = false;

                for (size_t k = 0; k < szCount; k++)
                {
                    unsigned int faceVertexCount = faceVertexCountArray[k];
                    if (faceVertexCount >= 3 && positionIndicesCount >= nextTrifansStartIndex + faceVertexCount )
                    {
                        uTriCount = faceVertexCount - 2;
                        uNumTriangles += uTriCount;
//{{ azureheaven : 2019-01-21, Subdivision
                        uNumFaces += uTriCount;
                        uNumNgons += uTriCount; // Triangle은 모두 N-gon
                        uNumCorners += uTriCount * 3;
//}} azureheaven : 2019-01-21, Subdivision
                        bValid = true;
                        bool bNorm = false;
                        if (normalIndicesCount >= nextTrifansStartIndex + faceVertexCount)
                            bNorm = bHasNormal = true;
                        unsigned p0 = positionIndices[nextTrifansStartIndex];
                        unsigned n0 = 0;
                        if (p0 >= uNumVertices)
                        {
                            mContext->report_collada_error(string_printf("mesh '%s' is invalid", strMeshName.c_str()));
//{{ azureheaven : 2019-01-21, Subdivision
							//return nullptr;
							return false;
//}} azureheaven : 2019-01-21, Subdivision
                        }
                        if (bNorm == true)
                        {
                            n0 = normalIndices[nextTrifansStartIndex];
                            if (n0 >= uNumNormals)
                            {
                                mContext->report_collada_error(string_printf("mesh '%s' is invalid", strMeshName.c_str()));
//{{ azureheaven : 2019-01-21, Subdivision
								//return nullptr;
								return false;
//}} azureheaven : 2019-01-21, Subdivision
                            }
                            mapVertNorm.emplace(VertNormIndex(p0, n0), 0);
                        }
                        else
                        {
                            mapVertNorm.emplace(VertNormIndex(p0, -1), 0);
                        }
                        for (size_t j = nextTrifansStartIndex + 2; j < nextTrifansStartIndex + faceVertexCount; ++j)
                        {
                            unsigned p1 = positionIndices[j - 1];
                            unsigned p2 = positionIndices[j];
                            if (p1 >= uNumVertices || p2 >= uNumVertices)
                            {
                                mContext->report_collada_error(string_printf("mesh '%s' is invalid", strMeshName.c_str()));
//{{ azureheaven : 2019-01-21, Subdivision
								//return nullptr;
								return false;
//}} azureheaven : 2019-01-21, Subdivision
                            }
                            if (bNorm == true)
                            {
                                unsigned n1 = normalIndices[j - 1];
                                unsigned n2 = normalIndices[j];
                                if (n1 >= uNumNormals || n2 >= uNumNormals)
                                {
                                    mContext->report_collada_error(string_printf("mesh '%s' is invalid", strMeshName.c_str()));
//{{ azureheaven : 2019-01-21, Subdivision
									//return nullptr;
									return false;
//}} azureheaven : 2019-01-21, Subdivision
                                }
                                if (j == nextTrifansStartIndex + 2)
                                    mapVertNorm.emplace(VertNormIndex(p1, n1), 0);
                                mapVertNorm.emplace(VertNormIndex(p2, n2), 0);
                            }
                            else
                            {
                                if (j == nextTrifansStartIndex + 2)
                                    mapVertNorm.emplace(VertNormIndex(p1, -1), 0);
                                mapVertNorm.emplace(VertNormIndex(p2, -1), 0);
                            }
                        }
                        for (size_t szUV = 0; szUV < uvIndicesNum; szUV++)
                        {
                            COLLADAFW::IndexList& index_list = *index_list_array_uvcoord[szUV];
                            if (index_list.getIndices().getCount() >= nextTrifansStartIndex + faceVertexCount)
                            {
                                size_t szSet = pColladaMesh->getUVSetIndexByName(index_list.getName());
                                if (szSet < szNumUVLayers)
                                    vecUVcheck[szSet] = true;
                            }
                        }
                    }
                    nextTrifansStartIndex += faceVertexCount;
                }
                if (bValid == true )
                {
                    mapMatId.emplace(mp->getMaterialId(), 0);
                }
            }
            break;

        case COLLADAFW::MeshPrimitive::TRIANGLE_STRIPS:
            {
                const COLLADAFW::Tristrips *tristrips = (const COLLADAFW::Tristrips *)mp;
                const COLLADAFW::UIntValuesArray& faceVertexCountArray = tristrips->getGroupedVerticesVertexCountArray();
                size_t szCount = faceVertexCountArray.getCount();
                size_t nextTrifansStartIndex = 0;
                bool bValid = false;

                for (size_t k = 0; k < szCount; k++)
                {
                    unsigned int faceVertexCount = faceVertexCountArray[k];
                    if (faceVertexCount >= 3 && positionIndicesCount >= nextTrifansStartIndex + faceVertexCount)
                    {
                        uTriCount = faceVertexCount - 2;
                        uNumTriangles += uTriCount;
//{{ azureheaven : 2019-01-21, Subdivision
                        uNumFaces += uTriCount;
                        uNumNgons += uTriCount; // Triangle은 모두 N-gon
                        uNumCorners += uTriCount * 3;
//}} azureheaven : 2019-01-21, Subdivision
                        bValid = true;
                        bool bNorm = false;
                        if (normalIndicesCount >= nextTrifansStartIndex + faceVertexCount)
                            bNorm = bHasNormal = true;
                        unsigned n0 = 0;

                        for (size_t j = nextTrifansStartIndex + 2; j < nextTrifansStartIndex + faceVertexCount; ++j)
                        {
                            unsigned p0 = positionIndices[j - 2];
                            unsigned p1 = positionIndices[j - 1];
                            unsigned p2 = positionIndices[j];
                            if (p0 >= uNumVertices || p1 >= uNumVertices || p2 >= uNumVertices)
                            {
                                mContext->report_collada_error(string_printf("mesh '%s' is invalid", strMeshName.c_str()));
//{{ azureheaven : 2019-01-21, Subdivision
								//return nullptr;
								return false;
//}} azureheaven : 2019-01-21, Subdivision
                            }
                            if (bNorm == true)
                            {
                                unsigned n0 = normalIndices[j - 2];
                                unsigned n1 = normalIndices[j - 1];
                                unsigned n2 = normalIndices[j];
                                if (n0 >= uNumNormals || n1 >= uNumNormals || n2 >= uNumNormals )
                                {
                                    mContext->report_collada_error(string_printf("mesh '%s' is invalid", strMeshName.c_str()));
//{{ azureheaven : 2019-01-21, Subdivision
									//return nullptr;
									return false;
//}} azureheaven : 2019-01-21, Subdivision
                                }
                                if (j == nextTrifansStartIndex + 2)
                                {
                                    mapVertNorm.emplace(VertNormIndex(p0, n0), 0);
                                    mapVertNorm.emplace(VertNormIndex(p1, n1), 0);
                                }
                                mapVertNorm.emplace(VertNormIndex(p2, n2), 0);
                            }
                            else
                            {
                                if (j == nextTrifansStartIndex + 2)
                                {
                                    mapVertNorm.emplace(VertNormIndex(p0, -1), 0);
                                    mapVertNorm.emplace(VertNormIndex(p1, -1), 0);
                                }
                                mapVertNorm.emplace(VertNormIndex(p2, -1), 0);
                            }
                        }
                        for (size_t szUV = 0; szUV < uvIndicesNum; szUV++)
                        {
                            COLLADAFW::IndexList& index_list = *index_list_array_uvcoord[szUV];
                            if (index_list.getIndices().getCount() >= nextTrifansStartIndex + faceVertexCount)
                            {
                                size_t szSet = pColladaMesh->getUVSetIndexByName(index_list.getName());
                                if (szSet < szNumUVLayers)
                                    vecUVcheck[szSet] = true;
                            }
                        }
                    }
                    nextTrifansStartIndex += faceVertexCount;
                }
                if (bValid == true)
                {
                    mapMatId.emplace(mp->getMaterialId(), 0);
                }
            }
            break;
			
//{{ azureheaven : 2019-01-21, Subdivision
		case COLLADAFW::MeshPrimitive::POLYGONS:
		case COLLADAFW::MeshPrimitive::POLYLIST:
		{
			const COLLADAFW::Polygons *mpvc = (const COLLADAFW::Polygons *)mp;
			uFaceCount = mpvc->getFaceCount();
			if (uFaceCount == 0)
				continue;

			size_t uCornerOffset = 0;
			for (size_t t = 0; t < uFaceCount; t++)
			{
				uCornerCount = _get_vert_count(mpvc, t);
				bool bNorm = false;
				if (uCornerOffset + uCornerCount <= normalIndicesCount)
					bNorm = bHasNormal = true;
				if (uCornerOffset + uCornerCount > positionIndicesCount)
				{
					mContext->report_collada_error(string_printf("mesh '%s' is invalid", strMeshName.c_str()));
//{{ azureheaven : 2019-01-21, Subdivision
					//return nullptr;
					return false;
//}} azureheaven : 2019-01-21, Subdivision
				}
				for (size_t p = 0; p < uCornerCount; p++)
				{
					unsigned p0 = positionIndices[uCornerOffset + p];
					if (p0 >= uNumVertices)
					{
						mContext->report_collada_error(string_printf("mesh '%s' is invalid", strMeshName.c_str()));
//{{ azureheaven : 2019-01-21, Subdivision
						//return nullptr;
						return false;
//}} azureheaven : 2019-01-21, Subdivision
					}
					if (bNorm == true)
					{
						unsigned n0 = normalIndices[uCornerOffset + p];
						mapVertNorm.emplace(VertNormIndex(p0, n0), 0);
					}
					else
						mapVertNorm.emplace(VertNormIndex(p0, -1), 0);
				}
				uCornerOffset += uCornerCount;
				uNumNgons += uCornerCount == 4 ? 0 : 1;
			}
			mapMatId.emplace(mp->getMaterialId(), 0);

			for (size_t szUV = 0; szUV < uvIndicesNum; szUV++)
			{
				COLLADAFW::IndexList& index_list = *index_list_array_uvcoord[szUV];
				if (uCornerOffset > index_list.getIndices().getCount())
					continue;
				size_t szSet = pColladaMesh->getUVSetIndexByName(index_list.getName());
				if (szSet < szNumUVLayers)
					vecUVcheck[szSet] = true;
			}

			uNumFaces += uFaceCount;
			uNumCorners += uCornerOffset;
		}
		break;
//}} azureheaven : 2019-01-21, Subdivision
        default:
            break;
        }
    }

    size_t szNumActualVerts = 0;
    size_t szNumActualMats = 0;
    std::vector<VertNormIndex>  vecSizeVertNorm;
    vecSizeVertNorm.reserve(mapVertNorm.size());
    {
        foreach(auto& value, mapMatId)
        {
            value.second = szNumActualMats;
            szNumActualMats++;
        }
        foreach(auto& value, mapVertNorm)
        {
            value.second = szNumActualVerts;
            vecSizeVertNorm.push_back(value.first);
            szNumActualVerts++;
        }
    }

    if (szNumActualVerts == 0 || uNumFaces == 0)
    {
        return false;
    }
	
//{{ azureheaven : 2019-01-21, Subdivision
    //Mesh* pMesh = new Mesh();
	info.m_pCyclesMesh = new Mesh();
	info.m_pCyclesSubdMesh = new Mesh();
	Mesh* pMesh = info.m_pCyclesMesh;
	Mesh* pSubdMesh = info.m_pCyclesSubdMesh;
//}} azureheaven : 2019-01-21, Subdivision
    pMesh->name = strMeshName;
    pMesh->reserve_mesh(szNumActualVerts, uNumTriangles);
//{{ azureheaven : 2019-01-21, Subdivision
	pSubdMesh->name = strMeshName + "Tess";
	pSubdMesh->reserve_mesh(szNumActualVerts, 0);
	pSubdMesh->reserve_subd_faces(uNumFaces, uNumNgons, uNumCorners);

	int requested_geometry_flags = Mesh::GEOMETRY_NONE;
	//if (render_layer.use_surfaces) 
	{
		requested_geometry_flags |= Mesh::GEOMETRY_TRIANGLES;
	}

	pMesh->geometry_flags = requested_geometry_flags;
    pSubdMesh->geometry_flags = requested_geometry_flags;
    //}} azureheaven : 2019-01-21, Subdivision

    {
        int i = 0;
        foreach(auto& value, mapVertNorm)
        {
            float3 v = _get_vector(colVertices, value.first.iVert, szStrideVertices);
            pMesh->add_vertex(v);
            //{{ azureheaven : 2019-01-21, Subdivision
            pSubdMesh->add_vertex(v);
            //}} azureheaven : 2019-01-21, Subdivision
            i++;
        }
    }
	
//{{ azureheaven : 2019-01-21, Subdivision
	//vector<size_t> vecTriOffsszTriangleOffsetets;
	//vecTriOffsets.resize(uNumPrimitives, 0);
	//size_t szTriangleOffset = 0;
	vector<int> vi;
	vector<size_t> vecCornerOffsets;
	vecCornerOffsets.resize(uNumPrimitives, 0);
	size_t szCornerOffset = 0;
//}} azureheaven : 2019-01-21, Subdivision
    for (size_t i = 0; i < uNumPrimitives; i++)
    {
        COLLADAFW::MeshPrimitive* mp = mesPrimitives[i];
        const COLLADAFW::UIntValuesArray& positionIndices = mp->getPositionIndices();
        size_t positionIndicesCount = positionIndices.getCount();
        const COLLADAFW::UIntValuesArray& normalIndices = mp->getNormalIndices();
        size_t normalIndicesCount = normalIndices.getCount();
        size_t uTriCount = 0;
//{{ azureheaven : 2019-01-21, Subdivision
		size_t uFaceCount = 0;
		//vecTriOffsets[i] = szTriangleOffset;
		vecCornerOffsets[i] = szCornerOffset;
//}} azureheaven : 2019-01-21, Subdivision
        switch (mp->getPrimitiveType())
        {
        case COLLADAFW::MeshPrimitive::TRIANGLES:
            {
                const COLLADAFW::Polygons *mpvc = (const COLLADAFW::Polygons *)mp;
                uTriCount = mpvc->getFaceCount();
                if (uTriCount == 0)
                    continue;
                bool bNorm = false;
                if (uTriCount <= normalIndicesCount / 3)
                    bNorm = true;
                auto iterMat = mapMatId.find(mp->getMaterialId());
//{{ azureheaven : 2019-01-21, Subdivision
				vi.resize(3);
//}} azureheaven : 2019-01-21, Subdivision
                for (size_t t = 0; t < uTriCount; t++)
                {
                    VertNormIndex v0(positionIndices[t * 3], (bNorm == true) ? normalIndices[t * 3] : -1);
                    VertNormIndex v1(positionIndices[t * 3 + 1], (bNorm == true) ? normalIndices[t * 3 + 1] : -1);
                    VertNormIndex v2(positionIndices[t * 3 + 2], (bNorm == true) ? normalIndices[t * 3 + 2] : -1);
                    std::map<VertNormIndex, size_t>::const_iterator iter0 = mapVertNorm.find(v0);
                    std::map<VertNormIndex, size_t>::const_iterator iter1 = mapVertNorm.find(v1);
                    std::map<VertNormIndex, size_t>::const_iterator iter2 = mapVertNorm.find(v2);
                    if (this->import_settings->dae_clockwise == true )
                        pMesh->add_triangle(iter0->second, iter2->second, iter1->second, iterMat->second, true);
                    else
                        pMesh->add_triangle(iter0->second, iter1->second, iter2->second, iterMat->second, true);
//{{ azureheaven : 2019-01-21, Subdivision
					//szTriangleOffset++;
					szCornerOffset += 3;

					vi[0] = iter0->second;
					vi[1] = iter1->second;
					vi[2] = iter2->second;
					pSubdMesh->add_subd_face(&vi[0], 3, iterMat->second, true);
//}} azureheaven : 2019-01-21, Subdivision
                }
            }
            break;
        case COLLADAFW::MeshPrimitive::TRIANGLE_FANS:
            {
                const COLLADAFW::Trifans* trifans = (const COLLADAFW::Trifans*)mp;
                const COLLADAFW::UIntValuesArray& faceVertexCountArray = trifans->getGroupedVerticesVertexCountArray();
                size_t szCount = faceVertexCountArray.getCount();
                size_t nextTrifansStartIndex = 0;
                auto iterMat = mapMatId.find(mp->getMaterialId());
//{{ azureheaven : 2019-01-21, Subdivision
                vi.resize(3);
//}} azureheaven : 2019-01-21, Subdivision
                for (size_t k = 0; k < szCount; k++)
                {
                    unsigned int faceVertexCount = faceVertexCountArray[k];
                    if (faceVertexCount >= 3 && positionIndicesCount >= nextTrifansStartIndex + faceVertexCount)
                    {
                        bool bNorm = false;
                        if (normalIndicesCount >= nextTrifansStartIndex + faceVertexCount)
                            bNorm = true;
                        unsigned p0 = positionIndices[nextTrifansStartIndex];
                        VertNormIndex v0(p0, (bNorm == true) ? normalIndices[nextTrifansStartIndex] : -1);
                        std::map<VertNormIndex, size_t>::const_iterator iter0 = mapVertNorm.find(v0);
                        std::map<VertNormIndex, size_t>::const_iterator iter1, iter2;

                        for (size_t j = nextTrifansStartIndex + 2; j < nextTrifansStartIndex + faceVertexCount; ++j)
                        {
                            if (j == nextTrifansStartIndex + 2)
                            {
                                VertNormIndex v1(positionIndices[j - 1], (bNorm == true) ? normalIndices[j - 1] : -1);
                                iter1 = mapVertNorm.find(v1);
                            }
                            else
                                iter1 = iter2;
                            VertNormIndex v2(positionIndices[j], (bNorm == true) ? normalIndices[j] : -1);
                            iter2 = mapVertNorm.find(v2);
                            if (this->import_settings->dae_clockwise == true)
                                pMesh->add_triangle(iter0->second, iter2->second, iter1->second, iterMat->second, true);
                            else
                                pMesh->add_triangle(iter0->second, iter1->second, iter2->second, iterMat->second, true);
                            pMesh++;
//{{ azureheaven : 2019-01-21, Subdivision
                            //szTriangleOffset++;
                            szCornerOffset += 3;

                            vi[0] = iter0->second;
                            vi[1] = iter1->second;
                            vi[2] = iter2->second;
                            pSubdMesh->add_subd_face(&vi[0], 3, iterMat->second, true);
//}} azureheaven : 2019-01-21, Subdivision
                        }
                    }
                    nextTrifansStartIndex += faceVertexCount;
                }
            }
            break;

        case COLLADAFW::MeshPrimitive::TRIANGLE_STRIPS:
            {
                const COLLADAFW::Tristrips* tristrips = (const COLLADAFW::Tristrips*)mp;
                const COLLADAFW::UIntValuesArray& faceVertexCountArray = tristrips->getGroupedVerticesVertexCountArray();
                size_t szCount = faceVertexCountArray.getCount();
                size_t nextTrifansStartIndex = 0;
                auto iterMat = mapMatId.find(mp->getMaterialId());
//{{ azureheaven : 2019-01-21, Subdivision
                vi.resize(3);
//}} azureheaven : 2019-01-21, Subdivision
                for (size_t k = 0; k < szCount; k++)
                {
                    unsigned int faceVertexCount = faceVertexCountArray[k];
                    bool bToggle = false;
                    if (faceVertexCount >= 3 && positionIndicesCount >= nextTrifansStartIndex + faceVertexCount)
                    {
                        bool bNorm = false;
                        if (normalIndicesCount >= nextTrifansStartIndex + faceVertexCount)
                            bNorm = true;
                        unsigned p0 = positionIndices[nextTrifansStartIndex];
                        std::map<VertNormIndex, size_t>::const_iterator iter0, iter1, iter2;
                        for (size_t j = nextTrifansStartIndex + 2; j < nextTrifansStartIndex + faceVertexCount; ++j)
                        {
                            if (j == nextTrifansStartIndex + 2)
                            {
                                VertNormIndex v0(positionIndices[j - 2], (bNorm == true) ? normalIndices[j - 2] : -1);
                                VertNormIndex v1(positionIndices[j - 1], (bNorm == true) ? normalIndices[j - 1] : -1);
                                iter0 = mapVertNorm.find(v0);
                                iter1 = mapVertNorm.find(v1);
                            }
                            else
                            {
                                iter0 = iter1;
                                iter1 = iter2;
                            }
                            VertNormIndex v2(positionIndices[j], (bNorm == true) ? normalIndices[j] : -1);
                            iter2 = mapVertNorm.find(v2);
                            if (bToggle == this->import_settings->dae_clockwise)
                                pMesh->add_triangle(iter0->second, iter1->second, iter2->second, iterMat->second, true);
                            else
                                pMesh->add_triangle(iter0->second, iter2->second, iter1->second, iterMat->second, true);
                            bToggle = !bToggle;
//{{ azureheaven : 2019-01-21, Subdivision
                            //szTriangleOffset++;
                            szCornerOffset += 3;

                            vi[0] = iter0->second;
                            vi[1] = iter1->second;
                            vi[2] = iter2->second;
                            pSubdMesh->add_subd_face(&vi[0], 3, iterMat->second, true);
//}} azureheaven : 2019-01-21, Subdivision
                        }
                    }
                    nextTrifansStartIndex += faceVertexCount;
                }
            }
            break;
			
//{{ azureheaven : 2019-01-21, Subdivision
		// Todo: Support Polylist for untessellated mesh
		case COLLADAFW::MeshPrimitive::POLYGONS:
		case COLLADAFW::MeshPrimitive::POLYLIST:
		    {
			    const COLLADAFW::Polygons *mpvc = (const COLLADAFW::Polygons *)mp;
			    uFaceCount = mpvc->getFaceCount();
			    if (uFaceCount == 0)
				    continue;
			    auto iterMat = mapMatId.find(mp->getMaterialId());

			    size_t uVertCount = 0;
			    for (size_t t = 0; t < uFaceCount; t++)
			    {
				    int iVertCount = _get_vert_count(mpvc, t);

				    bool bNorm = false;
				    if (uVertCount + iVertCount <= normalIndicesCount)
					    bNorm = true;

				    vi.resize(iVertCount);
				    if (this->import_settings->dae_clockwise)
				    {
					    for (int v = iVertCount - 1; v >= 0; v--)
					    {
						    VertNormIndex v0(positionIndices[uVertCount + v], (bNorm == true) ? normalIndices[uVertCount + v] : -1);
						    std::map<VertNormIndex, size_t>::const_iterator iter0 = mapVertNorm.find(v0);
						    vi[v] = iter0->second;
					    }
				    }
				    else
				    {
					    for (int v = 0; v < iVertCount; v++)
					    {
						    VertNormIndex v0(positionIndices[uVertCount + v], (bNorm == true) ? normalIndices[uVertCount + v] : -1);
						    std::map<VertNormIndex, size_t>::const_iterator iter0 = mapVertNorm.find(v0);
						    vi[v] = iter0->second;
					    }
				    }
				    pSubdMesh->add_subd_face(&vi[0], iVertCount, iterMat->second, true);

				    uVertCount += iVertCount;
				    szCornerOffset += iVertCount;
			    }
		    }
			break;
//}} azureheaven : 2019-01-21, Subdivision

        default:
            break;
        }
    }


    //if (bHasNormal == true)
    {
        pMesh->skip_transform_apply = true;
        pMesh->add_face_normals();

        /* static vertex normals */
        unsigned triangles_size = pMesh->num_triangles();
        unsigned vert_size = pMesh->verts.size();
        if (!pMesh->attributes.find(ATTR_STD_VERTEX_NORMAL) && triangles_size )
        {
            /* get attributes */
            Attribute *attr_fN = pMesh->attributes.find(ATTR_STD_FACE_NORMAL);
            Attribute *attr_vN = pMesh->attributes.add(ATTR_STD_VERTEX_NORMAL);

            float3 *fN = attr_fN->data_float3();
            float3 *vN = attr_vN->data_float3();

            /* compute vertex normals */
            attr_vN->zero_data();

            size_t uTriOffset = 0;
            float3 v;
            for (size_t uTriOffset = 0; uTriOffset < triangles_size; uTriOffset++)
            {
                const Mesh::Triangle& triangle = pMesh->get_triangle(uTriOffset);
                int iNormIndex = vecSizeVertNorm[triangle.v[0]].iNorm;
                if (iNormIndex >= 0)
                {
                    v = _get_vector(colNormals, iNormIndex, szStrideNormals);
                    if (!is_zero(v))
                        vN[triangle.v[0]] += v;
                    else
                        vN[triangle.v[0]] += fN[uTriOffset];
                }
                else
                    vN[triangle.v[0]] += fN[uTriOffset];

                iNormIndex = vecSizeVertNorm[triangle.v[1]].iNorm;
                if (iNormIndex >= 0)
                {
                    v = _get_vector(colNormals, iNormIndex, szStrideNormals);
                    if (!is_zero(v))
                        vN[triangle.v[1]] += v;
                    else
                        vN[triangle.v[1]] += fN[uTriOffset];

                }
                else
                    vN[triangle.v[1]] += fN[uTriOffset];

                iNormIndex = vecSizeVertNorm[triangle.v[2]].iNorm;
                if (iNormIndex >= 0)
                {
                    v = _get_vector(colNormals, iNormIndex, szStrideNormals);
                    if (!is_zero(v))
                        vN[triangle.v[2]] += v;
                    else
                        vN[triangle.v[2]] += fN[uTriOffset];

                }
                else
                    vN[triangle.v[2]] += fN[uTriOffset];
            }

            for (size_t i = 0; i < vert_size; i++)
            {
                vN[i] = normalize(vN[i]);
            }
        }
//{{ azureheaven : 2019-01-21, Subdivision
		pSubdMesh->skip_transform_apply = true;

		/* static vertex normals */
		unsigned subd_face_size = pSubdMesh->subd_faces.size();
		if (!pSubdMesh->subd_attributes.find(ATTR_STD_VERTEX_NORMAL) && subd_face_size)
		{
			/* get attributes */
			Attribute *attr_vN = pSubdMesh->subd_attributes.add(ATTR_STD_VERTEX_NORMAL);
			float3 *vN = attr_vN->data_float3();

			/* compute vertex normals */
            attr_vN->zero_data();
            float3 v;
			for (size_t uPolyOffset = 0; uPolyOffset < subd_face_size; uPolyOffset++)
			{
				const Mesh::SubdFace& subd_face = pSubdMesh->subd_faces[uPolyOffset];
				float3 normal = subd_face.normal(pSubdMesh);

				int num_corners = subd_face.num_corners;
				for (size_t uCornerOffset = 0; uCornerOffset < num_corners; uCornerOffset++)
				{
					int vert_index = pSubdMesh->subd_face_corners[subd_face.start_corner + uCornerOffset];
					int norm_Index = vecSizeVertNorm[vert_index].iNorm;
                    if (norm_Index >= 0)
                    {
                        v = _get_vector(colNormals, norm_Index, szStrideNormals);
                        if (!is_zero(v))
                            vN[vert_index] += v;
                        else
                            vN[vert_index] += normal;
                    }
					else
						vN[vert_index] += normal;
				}
			}

			for (size_t i = 0; i < vert_size; i++)
			{
				vN[i] = normalize(vN[i]);
			}
		}
//}} azureheaven : 2019-01-21, Subdivision
	}


    if (vecUVcheck.empty() == false )
    {
        unsigned triangles_size = pMesh->num_triangles();
        bool bFirst = true;
        for (size_t szUVSet = 0; szUVSet <vecUVcheck.size(); szUVSet++ )
        {
            if (vecUVcheck[szUVSet] == false)
                continue;
            bool bActiveUVLayer = false;
            if (bFirst == true)
            {
                bActiveUVLayer = true;
                bFirst = false;
            }
            std::string strUVId = colUVs.getName(szUVSet);
            size_t szUVStride = colUVs.getStride(szUVSet);
			if (szUVStride == 0)
				szUVStride = 2;
			size_t szOffset = _get_offset(colUVs, szUVSet);

			std::string strUVName = string_printf("\x1b%d", (int)szUVSet);
			ustring name(strUVName);
			Attribute *attr = nullptr;
			if (bActiveUVLayer)
                attr = pMesh->attributes.add(ATTR_STD_UV, name);
			else
				attr = pMesh->attributes.add(name, TypeDesc::TypePoint, ATTR_ELEMENT_CORNER);
			float3 *fN = attr->data_float3();
            attr->zero_data();
//{{ azureheaven : 2019-01-21, Subdivision
			Attribute *subd_attr = nullptr;
			if (bActiveUVLayer)
                subd_attr = pSubdMesh->subd_attributes.add(ATTR_STD_UV, name);
			else
				subd_attr = pSubdMesh->subd_attributes.add(name, TypeDesc::TypePoint, ATTR_ELEMENT_CORNER);
			float3 *fSubdN = subd_attr->data_float3();
            subd_attr->zero_data();
            subd_attr->flags |= ATTR_SUBDIVIDED;
//}} azureheaven : 2019-01-21, Subdivision
			for (size_t i = 0; i < uNumPrimitives; i++)
			{
				COLLADAFW::MeshPrimitive* mp = mesPrimitives[i];
				size_t uTriCount = 0;
				const COLLADAFW::UIntValuesArray& positionIndices = mp->getPositionIndices();
				size_t positionIndicesCount = positionIndices.getCount();
				COLLADAFW::IndexListArray& index_list_array_uvcoord = mp->getUVCoordIndicesArray();
				size_t uvIndicesNum = index_list_array_uvcoord.getCount();

				for (size_t szUV = 0; szUV < uvIndicesNum; szUV++)
				{
					COLLADAFW::IndexList& index_list = *index_list_array_uvcoord[szUV];
					if (index_list.getName() != strUVId)
						continue;
					const COLLADAFW::UIntValuesArray& uvindices = index_list.getIndices();

					switch (mp->getPrimitiveType())
					{
					case COLLADAFW::MeshPrimitive::TRIANGLES:
					{
						const COLLADAFW::Polygons *mpvc = (COLLADAFW::Polygons *)mp;
						uTriCount = mpvc->getFaceCount();
						if (uTriCount == 0)
							continue;
						if (uTriCount > uvindices.getCount() / 3)
							continue;
						for (size_t t = 0; t < uTriCount; t++)
						{
//{{ azureheaven : 2019-01-21, Subdivision
							//fN[(vecTriOffsets[i] + t) * 3] = _get_vector(colUVs, uvindices[t * 3], szUVStride, 0);
							//if (this->import_settings->dae_clockwise)
							//{
							//	fN[(vecTriOffsets[i] + t) * 3 + 2] = _get_vector(colUVs, uvindices[t * 3 + 1], szUVStride, 0);
							//	fN[(vecTriOffsets[i] + t) * 3 + 1] = _get_vector(colUVs, uvindices[t * 3 + 2], szUVStride, 0);
							//}
							//else
							//{
							//	fN[(vecTriOffsets[i] + t) * 3 + 1] = _get_vector(colUVs, uvindices[t * 3 + 1], szUVStride, 0);
							//	fN[(vecTriOffsets[i] + t) * 3 + 2] = _get_vector(colUVs, uvindices[t * 3 + 2], szUVStride, 0);
							//}
							fN[vecCornerOffsets[i] + t * 3] = _get_vector(colUVs, uvindices[t * 3], szUVStride, 0);
							if (this->import_settings->dae_clockwise)
							{
								fN[vecCornerOffsets[i] + t * 3 + 2] = _get_vector(colUVs, uvindices[t * 3 + 1], szUVStride, 0);
								fN[vecCornerOffsets[i] + t * 3 + 1] = _get_vector(colUVs, uvindices[t * 3 + 2], szUVStride, 0);
							}
							else
							{
								fN[vecCornerOffsets[i] + t * 3 + 1] = _get_vector(colUVs, uvindices[t * 3 + 1], szUVStride, 0);
								fN[vecCornerOffsets[i] + t * 3 + 2] = _get_vector(colUVs, uvindices[t * 3 + 2], szUVStride, 0);
							}
							fSubdN[vecCornerOffsets[i] + t * 3] = _get_vector(colUVs, uvindices[t * 3], szUVStride, 0);
							if (this->import_settings->dae_clockwise)
							{
								fSubdN[vecCornerOffsets[i] + t * 3 + 2] = _get_vector(colUVs, uvindices[t * 3 + 1], szUVStride, 0);
								fSubdN[vecCornerOffsets[i] + t * 3 + 1] = _get_vector(colUVs, uvindices[t * 3 + 2], szUVStride, 0);
							}
							else
							{
								fSubdN[vecCornerOffsets[i] + t * 3 + 1] = _get_vector(colUVs, uvindices[t * 3 + 1], szUVStride, 0);
								fSubdN[vecCornerOffsets[i] + t * 3 + 2] = _get_vector(colUVs, uvindices[t * 3 + 2], szUVStride, 0);
							}
//}} azureheaven : 2019-01-21, Subdivision
						}
					}
					break;

					case COLLADAFW::MeshPrimitive::TRIANGLE_FANS:
					{
						const COLLADAFW::Trifans *trifans = (const COLLADAFW::Trifans *)mp;
						const COLLADAFW::UIntValuesArray& faceVertexCountArray = trifans->getGroupedVerticesVertexCountArray();
						size_t szCount = faceVertexCountArray.getCount();
						size_t nextTrifansStartIndex = 0;
						size_t t = 0;
						for (size_t k = 0; k < szCount; k++)
						{
							unsigned int faceVertexCount = faceVertexCountArray[k];
							if (faceVertexCount >= 3 && positionIndicesCount >= nextTrifansStartIndex + faceVertexCount)
							{
								uTriCount = faceVertexCount - 2;
								if (uvindices.getCount() >= nextTrifansStartIndex + faceVertexCount)
								{
									unsigned uv0 = uvindices[nextTrifansStartIndex];
									for (size_t j = nextTrifansStartIndex + 2; j < nextTrifansStartIndex + faceVertexCount; ++j)
									{
										unsigned uv1 = uvindices[j - 1];
										unsigned uv2 = uvindices[j];
//{{ azureheaven : 2019-01-21, Subdivision
										//fN[(vecTriOffsets[i] + t) * 3] = _get_vector(colUVs, uv0, szUVStride, 0);
										//if (this->import_settings->dae_clockwise)
										//{
										//	fN[(vecTriOffsets[i] + t) * 3 + 2] = _get_vector(colUVs, uv1, szUVStride, 0);
										//	fN[(vecTriOffsets[i] + t) * 3 + 1] = _get_vector(colUVs, uv2, szUVStride, 0);
										//}
										//else
										//{
										//	fN[(vecTriOffsets[i] + t) * 3 + 1] = _get_vector(colUVs, uv1, szUVStride, 0);
										//	fN[(vecTriOffsets[i] + t) * 3 + 2] = _get_vector(colUVs, uv2, szUVStride, 0);
										//}
										fN[vecCornerOffsets[i] + t * 3] = _get_vector(colUVs, uv0, szUVStride, 0);
										if (this->import_settings->dae_clockwise)
										{
											fN[vecCornerOffsets[i] + t * 3 + 2] = _get_vector(colUVs, uv1, szUVStride, 0);
											fN[vecCornerOffsets[i] + t * 3 + 1] = _get_vector(colUVs, uv2, szUVStride, 0);
										}
										else
										{
											fN[vecCornerOffsets[i] + t * 3 + 1] = _get_vector(colUVs, uv1, szUVStride, 0);
											fN[vecCornerOffsets[i] + t * 3 + 2] = _get_vector(colUVs, uv2, szUVStride, 0);
										}
                                        fSubdN[vecCornerOffsets[i] + t * 3] = _get_vector(colUVs, uv0, szUVStride, 0);
                                        if (this->import_settings->dae_clockwise)
                                        {
                                            fSubdN[vecCornerOffsets[i] + t * 3 + 2] = _get_vector(colUVs, uv1, szUVStride, 0);
                                            fSubdN[vecCornerOffsets[i] + t * 3 + 1] = _get_vector(colUVs, uv2, szUVStride, 0);
                                        }
                                        else
                                        {
                                            fSubdN[vecCornerOffsets[i] + t * 3 + 1] = _get_vector(colUVs, uv2, szUVStride, 0);
                                            fSubdN[vecCornerOffsets[i] + t * 3 + 2] = _get_vector(colUVs, uv1, szUVStride, 0);
                                        }

//}} azureheaven : 2019-01-21, Subdivision
										t++;
									}
								}
								else
								{
									t += uTriCount;
								}
							}
							nextTrifansStartIndex += faceVertexCount;
						}
					}
					break;

					case COLLADAFW::MeshPrimitive::TRIANGLE_STRIPS:
					{
						const COLLADAFW::Tristrips *tristrips = (const COLLADAFW::Tristrips *)mp;
						const COLLADAFW::UIntValuesArray& faceVertexCountArray = tristrips->getGroupedVerticesVertexCountArray();
						size_t szCount = faceVertexCountArray.getCount();
						size_t nextTrifansStartIndex = 0;
						size_t t = 0;
						for (size_t k = 0; k < szCount; k++)
						{
							unsigned int faceVertexCount = faceVertexCountArray[k];
							if (faceVertexCount >= 3 && positionIndicesCount >= nextTrifansStartIndex + faceVertexCount)
							{
								uTriCount = faceVertexCount - 2;
								bool bToggle = false;
								if (uvindices.getCount() >= nextTrifansStartIndex + faceVertexCount)
								{
									unsigned uv0 = uvindices[nextTrifansStartIndex];
									for (size_t j = nextTrifansStartIndex + 2; j < nextTrifansStartIndex + faceVertexCount; ++j)
									{
										unsigned uv0 = uvindices[j - 2];
										unsigned uv1 = (bToggle == this->import_settings->dae_clockwise) ? uvindices[j - 1] : uvindices[j];
										unsigned uv2 = (bToggle == this->import_settings->dae_clockwise) ? uvindices[j] : uvindices[j - 1];
//{{ azureheaven : 2019-01-21, Subdivision
										//fN[(vecTriOffsets[i] + t) * 3] = _get_vector(colUVs, uv0, szUVStride, 0);
										//fN[(vecTriOffsets[i] + t) * 3 + 1] = _get_vector(colUVs, uv1, szUVStride, 0);
										//fN[(vecTriOffsets[i] + t) * 3 + 2] = _get_vector(colUVs, uv2, szUVStride, 0);
										fN[vecCornerOffsets[i] + t * 3] = _get_vector(colUVs, uv0, szUVStride, 0);
										fN[vecCornerOffsets[i] + t * 3 + 1] = _get_vector(colUVs, uv1, szUVStride, 0);
										fN[vecCornerOffsets[i] + t * 3 + 2] = _get_vector(colUVs, uv2, szUVStride, 0);

                                        fSubdN[vecCornerOffsets[i] + t * 3] = _get_vector(colUVs, uv0, szUVStride, 0);
                                        fSubdN[vecCornerOffsets[i] + t * 3 + 1] = _get_vector(colUVs, uv1, szUVStride, 0);
                                        fSubdN[vecCornerOffsets[i] + t * 3 + 2] = _get_vector(colUVs, uv2, szUVStride, 0);

//}} azureheaven : 2019-01-21, Subdivision
										t++;
										bToggle = !bToggle;
									}
								}
								else
								{
									t += uTriCount;
								}
							}
							nextTrifansStartIndex += faceVertexCount;
						}
					}
					break;

//{{ azureheaven : 2019-01-21, Subdivision
					case COLLADAFW::MeshPrimitive::POLYGONS:
					case COLLADAFW::MeshPrimitive::POLYLIST:
					{
						const COLLADAFW::Polygons *mpvc = (COLLADAFW::Polygons *)mp;
						size_t uFaceCount = mpvc->getFaceCount();
						size_t uVertCount = 0;
						for (size_t t = 0; t < uFaceCount; t++)
						{
							int iVertCount = _get_vert_count(mpvc, t);
							if (uVertCount + iVertCount > uvindices.getCount())
								break;

							if (this->import_settings->dae_clockwise)
							{
								for (int v = iVertCount - 1; v >= 0; v--)
								{
									fSubdN[vecCornerOffsets[i] + uVertCount + v] = _get_vector(colUVs, uvindices[uVertCount + v], szUVStride, 0);
								}
							}
							else
							{
								for (int v = 0; v < iVertCount; v++)
								{
									fSubdN[vecCornerOffsets[i] + uVertCount + v] = _get_vector(colUVs, uvindices[uVertCount + v], szUVStride, 0);
								}
							}

							uVertCount += iVertCount;
						}
					}
					break;
//}} azureheaven : 2019-01-21, Subdivision

					default:
						break;
					}
				}
			}
		}
	}
	
//{{ azureheaven : 2019-01-21, Subdivision
    //return pMesh;
	return true;
//}} azureheaven : 2019-01-21, Subdivision
}

//{{ azureheaven : 2019-01-21, Subdivision
int ColladaDocumentImporter::_get_vert_count(const COLLADAFW::Polygons *mp, int iIndex)
{
	switch (mp->getPrimitiveType()) {
	case COLLADAFW::MeshPrimitive::TRIANGLES:
	case COLLADAFW::MeshPrimitive::TRIANGLE_FANS:
		return 3;
	case COLLADAFW::MeshPrimitive::POLYLIST:
	case COLLADAFW::MeshPrimitive::POLYGONS:
		if (iIndex >= 0)
			return mp->getGroupedVerticesVertexCount(iIndex);
	default:
		break;
	}
	return -1;
}
//}} azureheaven : 2019-01-21, Subdivision

static bool _mesh_minmax(const Mesh *pMesh, float3& r_min, float3& r_max)
{
    size_t numVerts = pMesh->verts.size();
    for (size_t v = 0; v != numVerts; v++)
    {
        const float3& co = pMesh->verts[v];
        r_min = min(r_min, co);
        r_max = max(r_max, co);
    }
    return numVerts != 0;
}


static void _mesh_boundbox_calc(Mesh *me, float3& r_loc, float3& r_size)
{
    float3 min, max;

    INIT_MINMAX(min, max);
    if (!_mesh_minmax(me, min, max)) 
    {
        min[0] = min[1] = min[2] = -1.0f;
        max[0] = max[1] = max[2] = 1.0f;
    }

    r_loc = 0.5f * (min + max);
    r_size = 0.5f * (max - min);
}


static void _mesh_texture_space(Mesh* pMesh, float3& loc_, float3& size_)
{
    float3 loc, size;
    _mesh_boundbox_calc(pMesh, loc, size);
    {
        for (int a = 0; a < 3; a++) 
        {
            if (size[a] == 0.0f) size[a] = 1.0f;
            else if (size[a] > 0.0f && size[a] < 0.00001f) size[a] = 0.00001f;
            else if (size[a] < 0.0f && size[a] > -0.00001f) size[a] = -0.00001f;
        }
    }
    size_.x = (size.x != 0.0f) ? 0.5f / size.x : 0.f;
    size_.y = (size.y != 0.0f) ? 0.5f / size.y : 0.f;
    size_.z = (size.z != 0.0f) ? 0.5f / size.z : 0.f;

    loc_ = loc*size_ - make_float3(0.5f, 0.5f, 0.5f);
}


class VertexAverageComparator {
public:
    VertexAverageComparator(const array<float3>& verts)
        : verts_(verts) {
    }

    bool operator()(const int& vert_idx_a, const int& vert_idx_b)
    {
        const float3 &vert_a = verts_[vert_idx_a];
        const float3 &vert_b = verts_[vert_idx_b];
        if (vert_a == vert_b) {
            /* Special case for doubles, so we ensure ordering. */
            return vert_idx_a > vert_idx_b;
        }
        const float x1 = vert_a.x + vert_a.y + vert_a.z;
        const float x2 = vert_b.x + vert_b.y + vert_b.z;
        return x1 < x2;
    }

protected:
    const array<float3>& verts_;
};

class EdgeMap {
public:
    EdgeMap() {
    }

    void clear() {
        edges_.clear();
    }

    void insert(int v0, int v1) {
        get_sorted_verts(v0, v1);
        edges_.insert(std::pair<int, int>(v0, v1));
    }

    bool exists(int v0, int v1) {
        get_sorted_verts(v0, v1);
        return edges_.find(std::pair<int, int>(v0, v1)) != edges_.end();
    }

protected:
    void get_sorted_verts(int& v0, int& v1) {
        if (v0 > v1) {
            swap(v0, v1);
        }
    }

    set< std::pair<int, int> > edges_;
};

struct SSubGroup
{
    int iNrFaces;
    std::vector<int> pTriMembers;
};

struct SGroup
{
    int iNrFaces;
    int * pFaceIndices;
    int iVertexRepresentitive;
    bool bOrientPreservering;
};

struct STriInfo
{
    int FaceNeighbors[3];
    SGroup * AssignedGroup[3];

    // normalized first order face derivatives
    float3 vOs, vOt;
    float fMagS, fMagT;	// original magnitudes

    // determines if the current and the next triangle are a quad.
    int iOrgFaceNumber;
    int iFlag, iTSpacesOffs;
    unsigned char vert_num[4];
};

struct STSpace
{
    float3 vOs;
    float fMagS;
    float3 vOt;
    float fMagT;
    int iCounter;	// this is to average back into quads.
    bool bOrient;
};

#define MARK_DEGENERATE				1
#define QUAD_ONE_DEGEN_TRI			2
#define GROUP_WITH_ANY				4
#define ORIENT_PRESERVING			8

struct SMikkTSpaceInterface;
struct SMikkTSpaceContext
{
    SMikkTSpaceInterface * m_pInterface;	// initialized with callback functions
    void * m_pUserData;						// pointer to client side mesh data etc. (passed as the first parameter with every interface call)
};




struct SMikkTSpaceInterface
{
    // Returns the number of faces (triangles/quads) on the mesh to be processed.
    int(*m_getNumFaces)(const SMikkTSpaceContext * pContext);

    // Returns the number of vertices on face number iFace
    // iFace is a number in the range {0, 1, ..., getNumFaces()-1}
    int(*m_getNumVerticesOfFace)(const SMikkTSpaceContext * pContext, const int iFace);

    // returns the position/normal/texcoord of the referenced face of vertex number iVert.
    // iVert is in the range {0,1,2} for triangles and {0,1,2,3} for quads.
    float3 (*m_getPosition)(const SMikkTSpaceContext * pContext, const int iFace, const int iVert);
    float3 (*m_getNormal)(const SMikkTSpaceContext * pContext, const int iFace, const int iVert);
    float3 (*m_getTexCoord)(const SMikkTSpaceContext * pContext, const int iFace, const int iVert);

    // either (or both) of the two setTSpace callbacks can be set.
    // The call-back m_setTSpaceBasic() is sufficient for basic normal mapping.

    // This function is used to return the tangent and fSign to the application.
    // fvTangent is a unit length vector.
    // For normal maps it is sufficient to use the following simplified version of the bitangent which is generated at pixel/vertex level.
    // bitangent = fSign * cross(vN, tangent);
    // Note that the results are returned unindexed. It is possible to generate a new index list
    // But averaging/overwriting tangent spaces by using an already existing index list WILL produce INCRORRECT results.
    // DO NOT! use an already existing index list.
    void(*m_setTSpaceBasic)(const SMikkTSpaceContext * pContext, const float fvTangent[], const float fSign, const int iFace, const int iVert);

    // This function is used to return tangent space results to the application.
    // fvTangent and fvBiTangent are unit length vectors and fMagS and fMagT are their
    // true magnitudes which can be used for relief mapping effects.
    // fvBiTangent is the "real" bitangent and thus may not be perpendicular to fvTangent.
    // However, both are perpendicular to the vertex normal.
    // For normal maps it is sufficient to use the following simplified version of the bitangent which is generated at pixel/vertex level.
    // fSign = bIsOrientationPreserving ? 1.0f : (-1.0f);
    // bitangent = fSign * cross(vN, tangent);
    // Note that the results are returned unindexed. It is possible to generate a new index list
    // But averaging/overwriting tangent spaces by using an already existing index list WILL produce INCRORRECT results.
    // DO NOT! use an already existing index list.
    void(*m_setTSpace)(const SMikkTSpaceContext * pContext, const float fvTangent[], const float fvBiTangent[], const float fMagS, const float fMagT,
        const bool bIsOrientationPreserving, const int iFace, const int iVert);
};

static inline bool _NotZero(const float fX)
{
    // could possibly use FLT_EPSILON instead
    return fabsf(fX) > FLT_MIN;
}

static inline bool _VNotZero(const float3& v)
{
    // might change this to an epsilon based test
    return _NotZero(v.x) || _NotZero(v.y) || _NotZero(v.z);
}

static int _MakeIndex(const int iFace, const int iVert)
{
    assert(iVert >= 0 && iVert<4 && iFace >= 0);
    return (iFace << 2) | (iVert & 0x3);
}

static void _IndexToData(int * piFace, int * piVert, const int iIndexIn)
{
    piVert[0] = iIndexIn & 0x3;
    piFace[0] = iIndexIn >> 2;
}

static STSpace _AvgTSpace(const STSpace * pTS0, const STSpace * pTS1)
{
    STSpace ts_res;

    // this if is important. Due to floating point precision
    // averaging when ts0==ts1 will cause a slight difference
    // which results in tangent space splits later on
    if (pTS0->fMagS == pTS1->fMagS && pTS0->fMagT == pTS1->fMagT &&
        pTS0->vOs == pTS1->vOs && pTS0->vOt == pTS1->vOt )
    {
        ts_res.fMagS = pTS0->fMagS;
        ts_res.fMagT = pTS0->fMagT;
        ts_res.vOs = pTS0->vOs;
        ts_res.vOt = pTS0->vOt;
    }
    else
    {
        ts_res.fMagS = 0.5f*(pTS0->fMagS + pTS1->fMagS);
        ts_res.fMagT = 0.5f*(pTS0->fMagT + pTS1->fMagT);
        ts_res.vOs = pTS0->vOs + pTS1->vOs;
        ts_res.vOt = pTS0->vOt + pTS1->vOt;
        ts_res.vOs = safe_normalize(ts_res.vOs);
        ts_res.vOt = safe_normalize(ts_res.vOt);
    }

    return ts_res;
}

static inline float3 _GetPosition(const SMikkTSpaceContext * pContext, const int index)
{
    int iF, iI;
    _IndexToData(&iF, &iI, index);
    return pContext->m_pInterface->m_getPosition(pContext, iF, iI);
}

static inline float3 _GetNormal(const SMikkTSpaceContext * pContext, const int index)
{
    int iF, iI;
    _IndexToData(&iF, &iI, index);
    return pContext->m_pInterface->m_getNormal(pContext, iF, iI);
}

static inline float3 _GetTexCoord(const SMikkTSpaceContext * pContext, const int index)
{
    int iF, iI;
    _IndexToData(&iF, &iI, index);
    return pContext->m_pInterface->m_getTexCoord(pContext, iF, iI);
}

// degen triangles
static void _DegenPrologue(STriInfo pTriInfos[], int piTriList_out[], const int iNrTrianglesIn, const int iTotTris)
{
    int iNextGoodTriangleSearchIndex = -1;
    bool bStillFindingGoodOnes;

    // locate quads with only one good triangle
    int t = 0;
    while (t<(iTotTris - 1))
    {
        const int iFO_a = pTriInfos[t].iOrgFaceNumber;
        const int iFO_b = pTriInfos[t + 1].iOrgFaceNumber;
        if (iFO_a == iFO_b)	// this is a quad
        {
            const bool bIsDeg_a = (pTriInfos[t].iFlag&MARK_DEGENERATE) != 0 ? true : false;
            const bool bIsDeg_b = (pTriInfos[t + 1].iFlag&MARK_DEGENERATE) != 0 ? true : false;
            if ( !bIsDeg_a != !bIsDeg_b )
            {
                pTriInfos[t].iFlag |= QUAD_ONE_DEGEN_TRI;
                pTriInfos[t + 1].iFlag |= QUAD_ONE_DEGEN_TRI;
            }
            t += 2;
        }
        else
            ++t;
    }

    // reorder list so all degen triangles are moved to the back
    // without reordering the good triangles
    iNextGoodTriangleSearchIndex = 1;
    t = 0;
    bStillFindingGoodOnes = true;
    while (t<iNrTrianglesIn && bStillFindingGoodOnes)
    {
        const bool bIsGood = (pTriInfos[t].iFlag&MARK_DEGENERATE) == 0 ? true : false;
        if (bIsGood)
        {
            if (iNextGoodTriangleSearchIndex < (t + 2))
                iNextGoodTriangleSearchIndex = t + 2;
        }
        else
        {
            int t0, t1;
            // search for the first good triangle.
            bool bJustADegenerate = true;
            while (bJustADegenerate && iNextGoodTriangleSearchIndex<iTotTris)
            {
                const bool bIsGood = (pTriInfos[iNextGoodTriangleSearchIndex].iFlag&MARK_DEGENERATE) == 0 ? true : false;
                if (bIsGood) bJustADegenerate = false;
                else ++iNextGoodTriangleSearchIndex;
            }

            t0 = t;
            t1 = iNextGoodTriangleSearchIndex;
            ++iNextGoodTriangleSearchIndex;
            assert(iNextGoodTriangleSearchIndex >(t + 1));

            // swap triangle t0 and t1
            if (!bJustADegenerate)
            {
                int i = 0;
                for (i = 0; i<3; i++)
                {
                    const int index = piTriList_out[t0 * 3 + i];
                    piTriList_out[t0 * 3 + i] = piTriList_out[t1 * 3 + i];
                    piTriList_out[t1 * 3 + i] = index;
                }
                {
                    const STriInfo tri_info = pTriInfos[t0];
                    pTriInfos[t0] = pTriInfos[t1];
                    pTriInfos[t1] = tri_info;
                }
            }
            else
                bStillFindingGoodOnes = false;	// this is not supposed to happen
        }

        if (bStillFindingGoodOnes) ++t;
    }

    assert(bStillFindingGoodOnes);	// code will still work.
    assert(iNrTrianglesIn == t);
}

struct VertReverseLookupContext 
{
    bool bIsInitialized;
    std::vector<int> pLookup;

    VertReverseLookupContext()
        : bIsInitialized(false)
    {
    }
};

static void _GenerateReverseLookup(
    const int piTriListIn[],
    const int iNrTrianglesIn,
    VertReverseLookupContext *pLookupCtx)
{
    int t;
    // Figure out what size of lookup array we need.
    int iMaxVertIndex = -1;
    for (t = 0; t<3 * iNrTrianglesIn; t++)
    {
        int iVertIndex = piTriListIn[t];
        if (iVertIndex > iMaxVertIndex) {
            iMaxVertIndex = iVertIndex;
        }
    }
    // Allocate memory.
    if (iMaxVertIndex < 1)
    {
        // Nothing to allocate, all triangles are degenerate.
        return;
    }
    pLookupCtx->pLookup.resize(iMaxVertIndex + 1, -1);
    // Fill in lookup.

    for (t = 0; t<3 * iNrTrianglesIn; t++)
    {
        int iVertIndex = piTriListIn[t];
        if (pLookupCtx->pLookup[iVertIndex] != -1)
        {
            continue;
        }
        pLookupCtx->pLookup[iVertIndex] = t;
    }
}

static int _LookupVertexIndexFromGoodTriangle(
    VertReverseLookupContext *pLookupCtx,
    int piTriListIn[],
    const int iNrTrianglesIn,
    const int iVertexIndex)
{
    // Allocate lookup on demand.
    if (!pLookupCtx->bIsInitialized)
    {
        _GenerateReverseLookup(piTriListIn,
            iNrTrianglesIn,
            pLookupCtx);
        pLookupCtx->bIsInitialized = true;
    }
    // Make sure vertex index is in the mapping.
    if (pLookupCtx->pLookup.empty() == true)
    {
        return -1;
    }
    if (iVertexIndex + 1 > pLookupCtx->pLookup.size() )
    {
        return -1;
    }

    // Perform actual lookup.
    return pLookupCtx->pLookup[iVertexIndex];
}

static void _DegenEpilogue(STSpace psTspace[], STriInfo pTriInfos[], int piTriListIn[], const SMikkTSpaceContext * pContext, const int iNrTrianglesIn, const int iTotTris)
{
    int t = 0, i = 0;
    {
        VertReverseLookupContext lookupCtx;
        // deal with degenerate triangles
        // punishment for degenerate triangles is O(iNrTrianglesIn) extra memory.
        for (t = iNrTrianglesIn; t < iTotTris; t++)
        {
            // degenerate triangles on a quad with one good triangle are skipped
            // here but processed in the next loop
            const bool bSkip = (pTriInfos[t].iFlag&QUAD_ONE_DEGEN_TRI) != 0 ? true : false;
            if (bSkip) {
                continue;
            }

            for (i = 0; i < 3; i++)
            {
                const int index1 = piTriListIn[t * 3 + i];
                int j = _LookupVertexIndexFromGoodTriangle(&lookupCtx,
                    piTriListIn,
                    iNrTrianglesIn,
                    index1);
                if (j < 0)
                {
                    // Matching vertex from good triangle is not found.
                    continue;
                }

                const int iTri = j / 3;
                const int iVert = j % 3;
                const int iSrcVert = pTriInfos[iTri].vert_num[iVert];
                const int iSrcOffs = pTriInfos[iTri].iTSpacesOffs;
                const int iDstVert = pTriInfos[t].vert_num[i];
                const int iDstOffs = pTriInfos[t].iTSpacesOffs;
                // copy tspace
                psTspace[iDstOffs + iDstVert] = psTspace[iSrcOffs + iSrcVert];
            }
        }
    }

    // deal with degenerate quads with one good triangle
    for (t = 0; t<iNrTrianglesIn; t++)
    {
        // this triangle belongs to a quad where the
        // other triangle is degenerate
        if ((pTriInfos[t].iFlag&QUAD_ONE_DEGEN_TRI) != 0)
        {
            float3 vDstP;
            int iOrgF = -1, i = 0;
            bool bNotFound;
            unsigned char * pV = pTriInfos[t].vert_num;
            int iFlag = (1 << pV[0]) | (1 << pV[1]) | (1 << pV[2]);
            int iMissingIndex = 0;
            if ((iFlag & 2) == 0) iMissingIndex = 1;
            else if ((iFlag & 4) == 0) iMissingIndex = 2;
            else if ((iFlag & 8) == 0) iMissingIndex = 3;

            iOrgF = pTriInfos[t].iOrgFaceNumber;
            vDstP = _GetPosition(pContext, _MakeIndex(iOrgF, iMissingIndex));
            bNotFound = true;
            i = 0;
            while (bNotFound && i<3)
            {
                const int iVert = pV[i];
                const float3 vSrcP = _GetPosition(pContext, _MakeIndex(iOrgF, iVert));
                if ( vSrcP == vDstP )
                {
                    const int iOffs = pTriInfos[t].iTSpacesOffs;
                    psTspace[iOffs + iMissingIndex] = psTspace[iOffs + iVert];
                    bNotFound = false;
                }
                else
                    ++i;
            }
            assert(!bNotFound);
        }
    }
}

static int _GenerateInitialVerticesIndexList(STriInfo pTriInfos[], int piTriList_out[], const SMikkTSpaceContext * pContext, const int iNrTrianglesIn)
{
    int iTSpacesOffs = 0, f = 0, t = 0;
    int iDstTriIndex = 0;
    for (f = 0; f<pContext->m_pInterface->m_getNumFaces(pContext); f++)
    {
        const int verts = pContext->m_pInterface->m_getNumVerticesOfFace(pContext, f);
        if (verts != 3 && verts != 4) continue;

        pTriInfos[iDstTriIndex].iOrgFaceNumber = f;
        pTriInfos[iDstTriIndex].iTSpacesOffs = iTSpacesOffs;

        if (verts == 3)
        {
            unsigned char * pVerts = pTriInfos[iDstTriIndex].vert_num;
            pVerts[0] = 0; pVerts[1] = 1; pVerts[2] = 2;
            piTriList_out[iDstTriIndex * 3 + 0] = _MakeIndex(f, 0);
            piTriList_out[iDstTriIndex * 3 + 1] = _MakeIndex(f, 1);
            piTriList_out[iDstTriIndex * 3 + 2] = _MakeIndex(f, 2);
            ++iDstTriIndex;	// next
        }
        else
        {
            {
                pTriInfos[iDstTriIndex + 1].iOrgFaceNumber = f;
                pTriInfos[iDstTriIndex + 1].iTSpacesOffs = iTSpacesOffs;
            }

            {
                // need an order independent way to evaluate
                // tspace on quads. This is done by splitting
                // along the shortest diagonal.
                const int i0 = _MakeIndex(f, 0);
                const int i1 = _MakeIndex(f, 1);
                const int i2 = _MakeIndex(f, 2);
                const int i3 = _MakeIndex(f, 3);
                const float3 T0 = _GetTexCoord(pContext, i0);
                const float3 T1 = _GetTexCoord(pContext, i1);
                const float3 T2 = _GetTexCoord(pContext, i2);
                const float3 T3 = _GetTexCoord(pContext, i3);
                const float distSQ_02 = len_squared(T2 - T0);
                const float distSQ_13 = len_squared(T3 - T1);
                bool bQuadDiagIs_02;
                if (distSQ_02 < distSQ_13)
                    bQuadDiagIs_02 = true;
                else if (distSQ_13 < distSQ_02)
                    bQuadDiagIs_02 = false;
                else
                {
                    const float3 P0 = _GetPosition(pContext, i0);
                    const float3 P1 = _GetPosition(pContext, i1);
                    const float3 P2 = _GetPosition(pContext, i2);
                    const float3 P3 = _GetPosition(pContext, i3);
                    const float distSQ_02 = len_squared(P2 - P0);
                    const float distSQ_13 = len_squared(P3 - P1);

                    bQuadDiagIs_02 = distSQ_13 < distSQ_02 ? false : true;
                }

                if (bQuadDiagIs_02)
                {
                    {
                        unsigned char * pVerts_A = pTriInfos[iDstTriIndex].vert_num;
                        pVerts_A[0] = 0; pVerts_A[1] = 1; pVerts_A[2] = 2;
                    }
                    piTriList_out[iDstTriIndex * 3 + 0] = i0;
                    piTriList_out[iDstTriIndex * 3 + 1] = i1;
                    piTriList_out[iDstTriIndex * 3 + 2] = i2;
                    ++iDstTriIndex;	// next
                    {
                        unsigned char * pVerts_B = pTriInfos[iDstTriIndex].vert_num;
                        pVerts_B[0] = 0; pVerts_B[1] = 2; pVerts_B[2] = 3;
                    }
                    piTriList_out[iDstTriIndex * 3 + 0] = i0;
                    piTriList_out[iDstTriIndex * 3 + 1] = i2;
                    piTriList_out[iDstTriIndex * 3 + 2] = i3;
                    ++iDstTriIndex;	// next
                }
                else
                {
                    {
                        unsigned char * pVerts_A = pTriInfos[iDstTriIndex].vert_num;
                        pVerts_A[0] = 0; pVerts_A[1] = 1; pVerts_A[2] = 3;
                    }
                    piTriList_out[iDstTriIndex * 3 + 0] = i0;
                    piTriList_out[iDstTriIndex * 3 + 1] = i1;
                    piTriList_out[iDstTriIndex * 3 + 2] = i3;
                    ++iDstTriIndex;	// next
                    {
                        unsigned char * pVerts_B = pTriInfos[iDstTriIndex].vert_num;
                        pVerts_B[0] = 1; pVerts_B[1] = 2; pVerts_B[2] = 3;
                    }
                    piTriList_out[iDstTriIndex * 3 + 0] = i1;
                    piTriList_out[iDstTriIndex * 3 + 1] = i2;
                    piTriList_out[iDstTriIndex * 3 + 2] = i3;
                    ++iDstTriIndex;	// next
                }
            }
        }

        iTSpacesOffs += verts;
        assert(iDstTriIndex <= iNrTrianglesIn);
    }

    for (t = 0; t<iNrTrianglesIn; t++)
        pTriInfos[t].iFlag = 0;

    // return total amount of tspaces
    return iTSpacesOffs;
}

struct  STmpVert
{
    float3 vert;
    int index;
};

static const int g_iCells = 2048;

#ifdef _MSC_VER
#  define NOINLINE __declspec(noinline)
#else
#  define NOINLINE __attribute__ ((noinline))
#endif

// it is IMPORTANT that this function is called to evaluate the hash since
// inlining could potentially reorder instructions and generate different
// results for the same effective input value fVal.
static NOINLINE int _FindGridCell(const float fMin, const float fMax, const float fVal)
{
    const float fIndex = g_iCells * ((fVal - fMin) / (fMax - fMin));
    const int iIndex = (int)fIndex;
    return iIndex < g_iCells ? (iIndex >= 0 ? iIndex : 0) : (g_iCells - 1);
}

static void _MergeVertsFast(int piTriList_in_and_out[], std::vector<STmpVert>& pTmpVert, const SMikkTSpaceContext * pContext, const int iL_in, const int iR_in)
{
    // make bbox
    int c = 0, l = 0, channel = 0;
    float fvMin[3], fvMax[3];
    float dx = 0, dy = 0, dz = 0, fSep = 0;
    for (c = 0; c<3; c++)
    {
        fvMin[c] = pTmpVert[iL_in].vert[c]; fvMax[c] = fvMin[c];
    }
    for (l = (iL_in + 1); l <= iR_in; l++) {
        for (c = 0; c<3; c++) {
            if (fvMin[c]>pTmpVert[l].vert[c]) fvMin[c] = pTmpVert[l].vert[c];
            if (fvMax[c]<pTmpVert[l].vert[c]) fvMax[c] = pTmpVert[l].vert[c];
        }
    }

    dx = fvMax[0] - fvMin[0];
    dy = fvMax[1] - fvMin[1];
    dz = fvMax[2] - fvMin[2];

    channel = 0;
    if (dy>dx && dy>dz) channel = 1;
    else if (dz>dx) channel = 2;

    fSep = 0.5f*(fvMax[channel] + fvMin[channel]);

    // stop if all vertices are NaNs
    if (!isfinite_safe(fSep))
        return;

    // terminate recursion when the separation/average value
    // is no longer strictly between fMin and fMax values.
    if (fSep >= fvMax[channel] || fSep <= fvMin[channel])
    {
        // complete the weld
        for (l = iL_in; l <= iR_in; l++)
        {
            int i = pTmpVert[l].index;
            const int index = piTriList_in_and_out[i];
            const float3 vP = _GetPosition(pContext, index);
            const float3 vN = _GetNormal(pContext, index);
            const float3 vT = _GetTexCoord(pContext, index);

            bool bNotFound = true;
            int l2 = iL_in, i2rec = -1;
            while (l2<l && bNotFound)
            {
                const int i2 = pTmpVert[l2].index;
                const int index2 = piTriList_in_and_out[i2];
                const float3 vP2 = _GetPosition(pContext, index2);
                const float3 vN2 = _GetNormal(pContext, index2);
                const float3 vT2 = _GetTexCoord(pContext, index2);
                i2rec = i2;

                //if (vP==vP2 && vN==vN2 && vT==vT2)
                if (vP == vP2 && vN == vN2 && vT == vT2)
                    bNotFound = false;
                else
                    ++l2;
            }

            // merge if previously found
            if (!bNotFound)
                piTriList_in_and_out[i] = piTriList_in_and_out[i2rec];
        }
    }
    else
    {
        int iL = iL_in, iR = iR_in;
        assert((iR_in - iL_in)>0);	// at least 2 entries

        // separate (by fSep) all points between iL_in and iR_in in pTmpVert[]
        while (iL < iR)
        {
            bool bReadyLeftSwap = false, bReadyRightSwap = false;
            while ((!bReadyLeftSwap) && iL<iR)
            {
                assert(iL >= iL_in && iL <= iR_in);
                bReadyLeftSwap = !(pTmpVert[iL].vert[channel]<fSep);
                if (!bReadyLeftSwap) ++iL;
            }
            while ((!bReadyRightSwap) && iL<iR)
            {
                assert(iR >= iL_in && iR <= iR_in);
                bReadyRightSwap = pTmpVert[iR].vert[channel]<fSep;
                if (!bReadyRightSwap) --iR;
            }
            assert((iL<iR) || !(bReadyLeftSwap && bReadyRightSwap));

            if (bReadyLeftSwap && bReadyRightSwap)
            {
                const STmpVert sTmp = pTmpVert[iL];
                assert(iL<iR);
                pTmpVert[iL] = pTmpVert[iR];
                pTmpVert[iR] = sTmp;
                ++iL; --iR;
            }
        }

        assert(iL == (iR + 1) || (iL == iR));
        if (iL == iR)
        {
            const bool bReadyRightSwap = pTmpVert[iR].vert[channel]<fSep;
            if (bReadyRightSwap) ++iL;
            else --iR;
        }

        // only need to weld when there is more than 1 instance of the (x,y,z)
        if (iL_in < iR)
            _MergeVertsFast(piTriList_in_and_out, pTmpVert, pContext, iL_in, iR);	// weld all left of fSep
        if (iL < iR_in)
            _MergeVertsFast(piTriList_in_and_out, pTmpVert, pContext, iL, iR_in);	// weld all right of (or equal to) fSep
    }
}


static void _GenerateSharedVerticesIndexList(int piTriList_in_and_out[], const SMikkTSpaceContext * pContext, const int iNrTrianglesIn)
{
    // Generate bounding box


    int i = 0, iChannel = 0, k = 0, e = 0;
    int iMaxCount = 0;
    float3 vMin = _GetPosition(pContext, 0), vMax = vMin, vDim;
    float fMin, fMax;
    for (i = 1; i<(iNrTrianglesIn * 3); i++)
    {
        const int index = piTriList_in_and_out[i];

        const float3 vP = _GetPosition(pContext, index);
        if (vMin.x > vP.x) vMin.x = vP.x;
        else if (vMax.x < vP.x) vMax.x = vP.x;
        if (vMin.y > vP.y) vMin.y = vP.y;
        else if (vMax.y < vP.y) vMax.y = vP.y;
        if (vMin.z > vP.z) vMin.z = vP.z;
        else if (vMax.z < vP.z) vMax.z = vP.z;
    }

    vDim = vMax - vMin;
    iChannel = 0;
    fMin = vMin.x; fMax = vMax.x;
    if (vDim.y>vDim.x && vDim.y>vDim.z)
    {
        iChannel = 1;
        fMin = vMin.y;
        fMax = vMax.y;
    }
    else if (vDim.z>vDim.x)
    {
        iChannel = 2;
        fMin = vMin.z;
        fMax = vMax.z;
    }

    // make allocations
    std::vector<int> piHashTable;  piHashTable.resize(iNrTrianglesIn * 3, 0);
    std::vector<int> piHashCount;  piHashCount.resize(g_iCells, 0);
    std::vector<int> piHashOffsets; piHashOffsets.resize(g_iCells, 0);
    std::vector<int> piHashCount2; piHashCount2.resize(g_iCells, 0);

    // count amount of elements in each cell unit
    for (i = 0; i<(iNrTrianglesIn * 3); i++)
    {
        const int index = piTriList_in_and_out[i];
        const float3 vP = _GetPosition(pContext, index);
        const float fVal = iChannel == 0 ? vP.x : (iChannel == 1 ? vP.y : vP.z);
        const int iCell = _FindGridCell(fMin, fMax, fVal);
        ++piHashCount[iCell];
    }

    // evaluate start index of each cell.
    piHashOffsets[0] = 0;
    for (k = 1; k<g_iCells; k++)
        piHashOffsets[k] = piHashOffsets[k - 1] + piHashCount[k - 1];

    // insert vertices
    for (i = 0; i<(iNrTrianglesIn * 3); i++)
    {
        const int index = piTriList_in_and_out[i];
        const float3 vP = _GetPosition(pContext, index);
        const float fVal = iChannel == 0 ? vP.x : (iChannel == 1 ? vP.y : vP.z);
        const int iCell = _FindGridCell(fMin, fMax, fVal);
        int * pTable = NULL;

        assert(piHashCount2[iCell]<piHashCount[iCell]);
        pTable = &piHashTable[piHashOffsets[iCell]];
        pTable[piHashCount2[iCell]] = i;	// vertex i has been inserted.
        ++piHashCount2[iCell];
    }
    for (k = 0; k<g_iCells; k++)
        assert(piHashCount2[k] == piHashCount[k]);	// verify the count
    piHashCount2.clear();

    // find maximum amount of entries in any hash entry
    iMaxCount = piHashCount[0];
    for (k = 1; k<g_iCells; k++)
        if (iMaxCount<piHashCount[k])
            iMaxCount = piHashCount[k];

    std::vector<STmpVert> pTmpVert; pTmpVert.resize(iMaxCount);
    // complete the merge
    for (k = 0; k<g_iCells; k++)
    {
        // extract table of cell k and amount of entries in it
        int * pTable = &piHashTable[piHashOffsets[k]];
        const int iEntries = piHashCount[k];
        if (iEntries < 2) continue;

        //if (pTmpVert != NULL)
        {
            for (e = 0; e<iEntries; e++)
            {
                int i = pTable[e];
                const float3 vP = _GetPosition(pContext, piTriList_in_and_out[i]);
                pTmpVert[e].vert = vP;
                pTmpVert[e].index = i;
            }
            _MergeVertsFast(piTriList_in_and_out, pTmpVert, pContext, 0, iEntries - 1);
        }
        //else
        //    MergeVertsSlow(piTriList_in_and_out, pContext, pTable, iEntries);
    }
}

union SEdge{
    struct
    {
        int i0, i1, f;
    };
    int array[3];
};

// returns the texture area times 2
static float _CalcTexArea(const SMikkTSpaceContext * pContext, const int indices[])
{
    const float3 t1 = _GetTexCoord(pContext, indices[0]);
    const float3 t2 = _GetTexCoord(pContext, indices[1]);
    const float3 t3 = _GetTexCoord(pContext, indices[2]);

    const float t21x = t2.x - t1.x;
    const float t21y = t2.y - t1.y;
    const float t31x = t3.x - t1.x;
    const float t31y = t3.y - t1.y;

    const float fSignedAreaSTx2 = t21x*t31y - t21y*t31x;

    return fSignedAreaSTx2<0 ? (-fSignedAreaSTx2) : fSignedAreaSTx2;
}

static void _QuickSortEdges(SEdge * pSortBuffer, int iLeft, int iRight, const int channel, unsigned int uSeed)
{
    unsigned int t;
    int iL, iR, n, index, iMid;

    // early out
    SEdge sTmp;
    const int iElems = iRight - iLeft + 1;
    if (iElems<2) return;
    else if (iElems == 2)
    {
        if (pSortBuffer[iLeft].array[channel] > pSortBuffer[iRight].array[channel])
        {
            sTmp = pSortBuffer[iLeft];
            pSortBuffer[iLeft] = pSortBuffer[iRight];
            pSortBuffer[iRight] = sTmp;
        }
        return;
    }

    // Random
    t = uSeed & 31;
    t = (uSeed << t) | (uSeed >> (32 - t));
    uSeed = uSeed + t + 3;
    // Random end

    iL = iLeft;
    iR = iRight;
    n = (iR - iL) + 1;
    assert(n >= 0);
    index = (int)(uSeed%n);

    iMid = pSortBuffer[index + iL].array[channel];

    do
    {
        while (pSortBuffer[iL].array[channel] < iMid)
            ++iL;
        while (pSortBuffer[iR].array[channel] > iMid)
            --iR;

        if (iL <= iR)
        {
            sTmp = pSortBuffer[iL];
            pSortBuffer[iL] = pSortBuffer[iR];
            pSortBuffer[iR] = sTmp;
            ++iL; --iR;
        }
    } while (iL <= iR);

    if (iLeft < iR)
        _QuickSortEdges(pSortBuffer, iLeft, iR, channel, uSeed);
    if (iL < iRight)
        _QuickSortEdges(pSortBuffer, iL, iRight, channel, uSeed);
}

// resolve ordering and edge number
static void _GetEdge(int * i0_out, int * i1_out, int * edgenum_out, const int indices[], const int i0_in, const int i1_in)
{
    *edgenum_out = -1;

    // test if first index is on the edge
    if (indices[0] == i0_in || indices[0] == i1_in)
    {
        // test if second index is on the edge
        if (indices[1] == i0_in || indices[1] == i1_in)
        {
            edgenum_out[0] = 0;	// first edge
            i0_out[0] = indices[0];
            i1_out[0] = indices[1];
        }
        else
        {
            edgenum_out[0] = 2;	// third edge
            i0_out[0] = indices[2];
            i1_out[0] = indices[0];
        }
    }
    else
    {
        // only second and third index is on the edge
        edgenum_out[0] = 1;	// second edge
        i0_out[0] = indices[1];
        i1_out[0] = indices[2];
    }
}

#define INTERNAL_RND_SORT_SEED		39871946

static void _BuildNeighborsFast(STriInfo pTriInfos[], std::vector<SEdge>& pEdges, const int piTriListIn[], const int iNrTrianglesIn)
{
    // build array of edges
    unsigned int uSeed = INTERNAL_RND_SORT_SEED;				// could replace with a random seed?
    int iEntries = 0, iCurStartIndex = -1, f = 0, i = 0;
    for (f = 0; f<iNrTrianglesIn; f++)
        for (i = 0; i<3; i++)
        {
            const int i0 = piTriListIn[f * 3 + i];
            const int i1 = piTriListIn[f * 3 + (i<2 ? (i + 1) : 0)];
            pEdges[f * 3 + i].i0 = i0 < i1 ? i0 : i1;			// put minimum index in i0
            pEdges[f * 3 + i].i1 = !(i0 < i1) ? i0 : i1;		// put maximum index in i1
            pEdges[f * 3 + i].f = f;							// record face number
        }

    // sort over all edges by i0, this is the pricy one.
    _QuickSortEdges(pEdges.data(), 0, iNrTrianglesIn * 3 - 1, 0, uSeed);	// sort channel 0 which is i0

    // sub sort over i1, should be fast.
    // could replace this with a 64 bit int sort over (i0,i1)
    // with i0 as msb in the quicksort call above.
    iEntries = iNrTrianglesIn * 3;
    iCurStartIndex = 0;
    for (i = 1; i<iEntries; i++)
    {
        if (pEdges[iCurStartIndex].i0 != pEdges[i].i0)
        {
            const int iL = iCurStartIndex;
            const int iR = i - 1;
            //const int iElems = i-iL;
            iCurStartIndex = i;
            _QuickSortEdges(pEdges.data(), iL, iR, 1, uSeed);	// sort channel 1 which is i1
        }
    }

    // sub sort over f, which should be fast.
    // this step is to remain compliant with BuildNeighborsSlow() when
    // more than 2 triangles use the same edge (such as a butterfly topology).
    iCurStartIndex = 0;
    for (i = 1; i<iEntries; i++)
    {
        if (pEdges[iCurStartIndex].i0 != pEdges[i].i0 || pEdges[iCurStartIndex].i1 != pEdges[i].i1)
        {
            const int iL = iCurStartIndex;
            const int iR = i - 1;
            //const int iElems = i-iL;
            iCurStartIndex = i;
            _QuickSortEdges(pEdges.data(), iL, iR, 2, uSeed);	// sort channel 2 which is f
        }
    }

    // pair up, adjacent triangles
    for (i = 0; i<iEntries; i++)
    {
        const int i0 = pEdges[i].i0;
        const int i1 = pEdges[i].i1;
        const int f = pEdges[i].f;
        bool bUnassigned_A;

        int i0_A, i1_A;
        int edgenum_A, edgenum_B = 0;	// 0,1 or 2
        _GetEdge(&i0_A, &i1_A, &edgenum_A, &piTriListIn[f * 3], i0, i1);	// resolve index ordering and edge_num
        bUnassigned_A = pTriInfos[f].FaceNeighbors[edgenum_A] == -1 ? true : false;

        if (bUnassigned_A)
        {
            // get true index ordering
            int j = i + 1, t;
            bool bNotFound = true;
            while (j<iEntries && i0 == pEdges[j].i0 && i1 == pEdges[j].i1 && bNotFound)
            {
                bool bUnassigned_B;
                int i0_B, i1_B;
                t = pEdges[j].f;
                // flip i0_B and i1_B
                _GetEdge(&i1_B, &i0_B, &edgenum_B, &piTriListIn[t * 3], pEdges[j].i0, pEdges[j].i1);	// resolve index ordering and edge_num
                //assert(!(i0_A==i1_B && i1_A==i0_B));
                bUnassigned_B = pTriInfos[t].FaceNeighbors[edgenum_B] == -1 ? true : false;
                if (i0_A == i0_B && i1_A == i1_B && bUnassigned_B)
                    bNotFound = false;
                else
                    ++j;
            }

            if (!bNotFound)
            {
                int t = pEdges[j].f;
                pTriInfos[f].FaceNeighbors[edgenum_A] = t;
                //assert(pTriInfos[t].FaceNeighbors[edgenum_B]==-1);
                pTriInfos[t].FaceNeighbors[edgenum_B] = f;
            }
        }
    }
}

static void _InitTriInfo(STriInfo pTriInfos[], const int piTriListIn[], const SMikkTSpaceContext * pContext, const int iNrTrianglesIn)
{
    int f = 0, i = 0, t = 0;
    // pTriInfos[f].iFlag is cleared in GenerateInitialVerticesIndexList() which is called before this function.

    // generate neighbor info list
    for (f = 0; f<iNrTrianglesIn; f++)
        for (i = 0; i<3; i++)
        {
            pTriInfos[f].FaceNeighbors[i] = -1;
            pTriInfos[f].AssignedGroup[i] = NULL;

            pTriInfos[f].vOs.x = 0.0f; pTriInfos[f].vOs.y = 0.0f; pTriInfos[f].vOs.z = 0.0f;
            pTriInfos[f].vOt.x = 0.0f; pTriInfos[f].vOt.y = 0.0f; pTriInfos[f].vOt.z = 0.0f;
            pTriInfos[f].fMagS = 0;
            pTriInfos[f].fMagT = 0;

            // assumed bad
            pTriInfos[f].iFlag |= GROUP_WITH_ANY;
        }

    // evaluate first order derivatives
    for (f = 0; f<iNrTrianglesIn; f++)
    {
        // initial values
        const float3 v1 = _GetPosition(pContext, piTriListIn[f * 3 + 0]);
        const float3 v2 = _GetPosition(pContext, piTriListIn[f * 3 + 1]);
        const float3 v3 = _GetPosition(pContext, piTriListIn[f * 3 + 2]);
        const float3 t1 = _GetTexCoord(pContext, piTriListIn[f * 3 + 0]);
        const float3 t2 = _GetTexCoord(pContext, piTriListIn[f * 3 + 1]);
        const float3 t3 = _GetTexCoord(pContext, piTriListIn[f * 3 + 2]);

        const float t21x = t2.x - t1.x;
        const float t21y = t2.y - t1.y;
        const float t31x = t3.x - t1.x;
        const float t31y = t3.y - t1.y;
        const float3 d1 = v2 - v1;
        const float3 d2 = v3 - v1;

        const float fSignedAreaSTx2 = t21x*t31y - t21y*t31x;
        //assert(fSignedAreaSTx2!=0);
        float3 vOs = t31y * d1 - t21y * d2;	// eq 18
        float3 vOt = (-t31x) * d1 + t21x * d2; // eq 19

        pTriInfos[f].iFlag |= (fSignedAreaSTx2>0 ? ORIENT_PRESERVING : 0);

        if (_NotZero(fSignedAreaSTx2))
        {
            const float fAbsArea = fabsf(fSignedAreaSTx2);
            const float fLenOs = len(vOs);
            const float fLenOt = len(vOt);
            const float fS = (pTriInfos[f].iFlag&ORIENT_PRESERVING) == 0 ? (-1.0f) : 1.0f;
            if (_NotZero(fLenOs)) pTriInfos[f].vOs = (fS / fLenOs) * vOs;
            if (_NotZero(fLenOt)) pTriInfos[f].vOt = (fS / fLenOt) * vOt;

            // evaluate magnitudes prior to normalization of vOs and vOt
            pTriInfos[f].fMagS = fLenOs / fAbsArea;
            pTriInfos[f].fMagT = fLenOt / fAbsArea;

            // if this is a good triangle
            if (_NotZero(pTriInfos[f].fMagS) && _NotZero(pTriInfos[f].fMagT))
                pTriInfos[f].iFlag &= (~GROUP_WITH_ANY);
        }
    }

    // force otherwise healthy quads to a fixed orientation
    while (t<(iNrTrianglesIn - 1))
    {
        const int iFO_a = pTriInfos[t].iOrgFaceNumber;
        const int iFO_b = pTriInfos[t + 1].iOrgFaceNumber;
        if (iFO_a == iFO_b)	// this is a quad
        {
            const bool bIsDeg_a = (pTriInfos[t].iFlag&MARK_DEGENERATE) != 0 ? true : false;
            const bool bIsDeg_b = (pTriInfos[t + 1].iFlag&MARK_DEGENERATE) != 0 ? true : false;

            // bad triangles should already have been removed by
            // DegenPrologue(), but just in case check bIsDeg_a and bIsDeg_a are false
            if ((bIsDeg_a || bIsDeg_b) == false )
            {
                const bool bOrientA = (pTriInfos[t].iFlag&ORIENT_PRESERVING) != 0 ? true : false;
                const bool bOrientB = (pTriInfos[t + 1].iFlag&ORIENT_PRESERVING) != 0 ? true : false;
                // if this happens the quad has extremely bad mapping!!
                if (bOrientA != bOrientB)
                {
                    //printf("found quad with bad mapping\n");
                    bool bChooseOrientFirstTri = false;
                    if ((pTriInfos[t + 1].iFlag&GROUP_WITH_ANY) != 0) bChooseOrientFirstTri = true;
                    else if (_CalcTexArea(pContext, &piTriListIn[t * 3 + 0]) >= _CalcTexArea(pContext, &piTriListIn[(t + 1) * 3 + 0]))
                        bChooseOrientFirstTri = true;

                    // force match
                    {
                        const int t0 = bChooseOrientFirstTri ? t : (t + 1);
                        const int t1 = bChooseOrientFirstTri ? (t + 1) : t;
                        pTriInfos[t1].iFlag &= (~ORIENT_PRESERVING);	// clear first
                        pTriInfos[t1].iFlag |= (pTriInfos[t0].iFlag&ORIENT_PRESERVING);	// copy bit
                    }
                }
            }
            t += 2;
        }
        else
            ++t;
    }

    // match up edge pairs
    {
        std::vector<SEdge> pEdges; pEdges.resize(iNrTrianglesIn * 3);
        _BuildNeighborsFast(pTriInfos, pEdges, piTriListIn, iNrTrianglesIn);
    }
}

static void _AddTriToGroup(SGroup * pGroup, const int iTriIndex)
{
    pGroup->pFaceIndices[pGroup->iNrFaces] = iTriIndex;
    ++pGroup->iNrFaces;
}

static bool _AssignRecur(const int piTriListIn[], STriInfo psTriInfos[],
    const int iMyTriIndex, SGroup * pGroup)
{
    STriInfo * pMyTriInfo = &psTriInfos[iMyTriIndex];

    // track down vertex
    const int iVertRep = pGroup->iVertexRepresentitive;
    const int * pVerts = &piTriListIn[3 * iMyTriIndex + 0];
    int i = -1;
    if (pVerts[0] == iVertRep) i = 0;
    else if (pVerts[1] == iVertRep) i = 1;
    else if (pVerts[2] == iVertRep) i = 2;
    assert(i >= 0 && i<3);

    // early out
    if (pMyTriInfo->AssignedGroup[i] == pGroup) return true;
    else if (pMyTriInfo->AssignedGroup[i] != NULL) return false;
    if ((pMyTriInfo->iFlag&GROUP_WITH_ANY) != 0)
    {
        // first to group with a group-with-anything triangle
        // determines it's orientation.
        // This is the only existing order dependency in the code!!
        if (pMyTriInfo->AssignedGroup[0] == NULL &&
            pMyTriInfo->AssignedGroup[1] == NULL &&
            pMyTriInfo->AssignedGroup[2] == NULL)
        {
            pMyTriInfo->iFlag &= (~ORIENT_PRESERVING);
            pMyTriInfo->iFlag |= (pGroup->bOrientPreservering ? ORIENT_PRESERVING : 0);
        }
    }
    {
        const bool bOrient = (pMyTriInfo->iFlag&ORIENT_PRESERVING) != 0 ? true : false;
        if (bOrient != pGroup->bOrientPreservering) return false;
    }

    _AddTriToGroup(pGroup, iMyTriIndex);
    pMyTriInfo->AssignedGroup[i] = pGroup;

    {
        const int neigh_indexL = pMyTriInfo->FaceNeighbors[i];
        const int neigh_indexR = pMyTriInfo->FaceNeighbors[i>0 ? (i - 1) : 2];
        if (neigh_indexL >= 0)
            _AssignRecur(piTriListIn, psTriInfos, neigh_indexL, pGroup);
        if (neigh_indexR >= 0)
            _AssignRecur(piTriListIn, psTriInfos, neigh_indexR, pGroup);
    }

    return true;
}


static int _Build4RuleGroups(STriInfo pTriInfos[], SGroup pGroups[], int piGroupTrianglesBuffer[], const int piTriListIn[], const int iNrTrianglesIn)
{
    const int iNrMaxGroups = iNrTrianglesIn * 3;
    int iNrActiveGroups = 0;
    int iOffset = 0, f = 0, i = 0;
    (void)iNrMaxGroups;  /* quiet warnings in non debug mode */
    for (f = 0; f<iNrTrianglesIn; f++)
    {
        for (i = 0; i<3; i++)
        {
            // if not assigned to a group
            if ((pTriInfos[f].iFlag&GROUP_WITH_ANY) == 0 && pTriInfos[f].AssignedGroup[i] == NULL)
            {
                bool bOrPre;
                int neigh_indexL, neigh_indexR;
                const int vert_index = piTriListIn[f * 3 + i];
                assert(iNrActiveGroups<iNrMaxGroups);
                pTriInfos[f].AssignedGroup[i] = &pGroups[iNrActiveGroups];
                pTriInfos[f].AssignedGroup[i]->iVertexRepresentitive = vert_index;
                pTriInfos[f].AssignedGroup[i]->bOrientPreservering = (pTriInfos[f].iFlag&ORIENT_PRESERVING) != 0;
                pTriInfos[f].AssignedGroup[i]->iNrFaces = 0;
                pTriInfos[f].AssignedGroup[i]->pFaceIndices = &piGroupTrianglesBuffer[iOffset];
                ++iNrActiveGroups;

                _AddTriToGroup(pTriInfos[f].AssignedGroup[i], f);
                bOrPre = (pTriInfos[f].iFlag&ORIENT_PRESERVING) != 0 ? true : false;
                neigh_indexL = pTriInfos[f].FaceNeighbors[i];
                neigh_indexR = pTriInfos[f].FaceNeighbors[i>0 ? (i - 1) : 2];
                if (neigh_indexL >= 0) // neighbor
                {
                    const bool bAnswer =
                        _AssignRecur(piTriListIn, pTriInfos, neigh_indexL,
                        pTriInfos[f].AssignedGroup[i]);

                    const bool bOrPre2 = (pTriInfos[neigh_indexL].iFlag&ORIENT_PRESERVING) != 0 ? true : false;
                    const bool bDiff = bOrPre != bOrPre2 ? true : false;
                    assert(bAnswer || bDiff);
                    (void)bAnswer, (void)bDiff;  /* quiet warnings in non debug mode */
                }
                if (neigh_indexR >= 0) // neighbor
                {
                    const bool bAnswer =
                        _AssignRecur(piTriListIn, pTriInfos, neigh_indexR,
                        pTriInfos[f].AssignedGroup[i]);

                    const bool bOrPre2 = (pTriInfos[neigh_indexR].iFlag&ORIENT_PRESERVING) != 0 ? true : false;
                    const bool bDiff = bOrPre != bOrPre2 ? true : false;
                    assert(bAnswer || bDiff);
                    (void)bAnswer, (void)bDiff;  /* quiet warnings in non debug mode */
                }

                // update offset
                iOffset += pTriInfos[f].AssignedGroup[i]->iNrFaces;
                // since the groups are disjoint a triangle can never
                // belong to more than 3 groups. Subsequently something
                // is completely screwed if this assertion ever hits.
                assert(iOffset <= iNrMaxGroups);
            }
        }
    }

    return iNrActiveGroups;
}

static bool _CompareSubGroups(const SSubGroup * pg1, const SSubGroup * pg2)
{
    bool bStillSame = true;
    int i = 0;
    if (pg1->iNrFaces != pg2->iNrFaces) return false;
    while (i<pg1->iNrFaces && bStillSame)
    {
        bStillSame = pg1->pTriMembers[i] == pg2->pTriMembers[i] ? true : false;
        if (bStillSame) ++i;
    }
    return bStillSame;
}
static void _QuickSort(int* pSortBuffer, int iLeft, int iRight, unsigned int uSeed)
{
    int iL, iR, n, index, iMid, iTmp;

    // Random
    unsigned int t = uSeed & 31;
    t = (uSeed << t) | (uSeed >> (32 - t));
    uSeed = uSeed + t + 3;
    // Random end

    iL = iLeft; iR = iRight;
    n = (iR - iL) + 1;
    assert(n >= 0);
    index = (int)(uSeed%n);

    iMid = pSortBuffer[index + iL];


    do
    {
        while (pSortBuffer[iL] < iMid)
            ++iL;
        while (pSortBuffer[iR] > iMid)
            --iR;

        if (iL <= iR)
        {
            iTmp = pSortBuffer[iL];
            pSortBuffer[iL] = pSortBuffer[iR];
            pSortBuffer[iR] = iTmp;
            ++iL; --iR;
        }
    } while (iL <= iR);

    if (iLeft < iR)
        _QuickSort(pSortBuffer, iLeft, iR, uSeed);
    if (iL < iRight)
        _QuickSort(pSortBuffer, iL, iRight, uSeed);
}

static STSpace _EvalTspace(int face_indices[], const int iFaces, const int piTriListIn[], const STriInfo pTriInfos[], const SMikkTSpaceContext * pContext, const int iVertexRepresentitive)
{
    STSpace res;
    float fAngleSum = 0;
    int face = 0;
    res.vOs.x = 0.0f; res.vOs.y = 0.0f; res.vOs.z = 0.0f;
    res.vOt.x = 0.0f; res.vOt.y = 0.0f; res.vOt.z = 0.0f;
    res.fMagS = 0; res.fMagT = 0;

    for (face = 0; face<iFaces; face++)
    {
        const int f = face_indices[face];

        // only valid triangles get to add their contribution
        if ((pTriInfos[f].iFlag&GROUP_WITH_ANY) == 0)
        {
            float3 n, vOs, vOt, p0, p1, p2, v1, v2;
            float fCos, fAngle, fMagS, fMagT;
            int i = -1, index = -1, i0 = -1, i1 = -1, i2 = -1;
            if (piTriListIn[3 * f + 0] == iVertexRepresentitive) i = 0;
            else if (piTriListIn[3 * f + 1] == iVertexRepresentitive) i = 1;
            else if (piTriListIn[3 * f + 2] == iVertexRepresentitive) i = 2;
            assert(i >= 0 && i<3);

            // project
            index = piTriListIn[3 * f + i];
            n = _GetNormal(pContext, index);
            vOs = pTriInfos[f].vOs - (dot(n, pTriInfos[f].vOs) * n);
            vOt = pTriInfos[f].vOt - (dot(n, pTriInfos[f].vOt) * n);
            vOs = safe_normalize(vOs);
            vOt = safe_normalize(vOt);

            i2 = piTriListIn[3 * f + (i<2 ? (i + 1) : 0)];
            i1 = piTriListIn[3 * f + i];
            i0 = piTriListIn[3 * f + (i>0 ? (i - 1) : 2)];

            p0 = _GetPosition(pContext, i0);
            p1 = _GetPosition(pContext, i1);
            p2 = _GetPosition(pContext, i2);
            v1 = p0 - p1;
            v2 = p2 - p1;

            // project
            v1 = v1 - (dot(n, v1) * n); v1 = safe_normalize(v1);
            v2 = v2 - (dot(n, v2) * n); v2 = safe_normalize(v2);

            // weight contribution by the angle
            // between the two edge vectors
            fCos = dot(v1, v2); fCos = fCos>1 ? 1 : (fCos<(-1) ? (-1) : fCos);
            fAngle = (float)acosf(fCos);
            fMagS = pTriInfos[f].fMagS;
            fMagT = pTriInfos[f].fMagT;

            res.vOs = res.vOs + (fAngle * vOs);
            res.vOt = res.vOt + (fAngle * vOt);
            res.fMagS += (fAngle*fMagS);
            res.fMagT += (fAngle*fMagT);
            fAngleSum += fAngle;
        }
    }

    // normalize
    res.vOs = safe_normalize(res.vOs);
    res.vOt = safe_normalize(res.vOt);
    if (fAngleSum>0)
    {
        res.fMagS /= fAngleSum;
        res.fMagT /= fAngleSum;
    }

    return res;
}



static bool _GenerateTSpaces(STSpace psTspace[], const STriInfo pTriInfos[], const SGroup pGroups[],
    const int iNrActiveGroups, const int piTriListIn[], const float fThresCos,
    const SMikkTSpaceContext * pContext)
{


    int iMaxNrFaces = 0, iUniqueTspaces = 0, g = 0, i = 0;
    for (g = 0; g<iNrActiveGroups; g++)
        if (iMaxNrFaces < pGroups[g].iNrFaces)
            iMaxNrFaces = pGroups[g].iNrFaces;

    if (iMaxNrFaces == 0) return true;

    // make initial allocations

    std::vector<STSpace> pSubGroupTspace; pSubGroupTspace.resize(iMaxNrFaces);
    std::vector<SSubGroup> pUniSubGroups; pUniSubGroups.resize(iMaxNrFaces);
    std::vector<int> pTmpMembers; pTmpMembers.resize(iMaxNrFaces);

    iUniqueTspaces = 0;
    for (g = 0; g<iNrActiveGroups; g++)
    {
        const SGroup * pGroup = &pGroups[g];
        int iUniqueSubGroups = 0, s = 0;

        for (i = 0; i<pGroup->iNrFaces; i++)	// triangles
        {
            const int f = pGroup->pFaceIndices[i];	// triangle number
            int index = -1, iVertIndex = -1, iOF_1 = -1, iMembers = 0, j = 0, l = 0;
            SSubGroup tmp_group;
            bool bFound;
            float3 n, vOs, vOt;
            if (pTriInfos[f].AssignedGroup[0] == pGroup) index = 0;
            else if (pTriInfos[f].AssignedGroup[1] == pGroup) index = 1;
            else if (pTriInfos[f].AssignedGroup[2] == pGroup) index = 2;
            assert(index >= 0 && index<3);

            iVertIndex = piTriListIn[f * 3 + index];
            assert(iVertIndex == pGroup->iVertexRepresentitive);

            // is normalized already
            n = _GetNormal(pContext, iVertIndex);

            // project
            vOs = pTriInfos[f].vOs - (dot(n, pTriInfos[f].vOs) * n);
            vOt = pTriInfos[f].vOt - (dot(n, pTriInfos[f].vOt) * n);
            vOs = safe_normalize(vOs);
            vOt = safe_normalize(vOt);

            // original face number
            iOF_1 = pTriInfos[f].iOrgFaceNumber;

            iMembers = 0;
            for (j = 0; j<pGroup->iNrFaces; j++)
            {
                const int t = pGroup->pFaceIndices[j];	// triangle number
                const int iOF_2 = pTriInfos[t].iOrgFaceNumber;

                // project
                float3 vOs2 = (pTriInfos[t].vOs - (dot(n, pTriInfos[t].vOs) * n));
                float3 vOt2 = (pTriInfos[t].vOt - (dot(n, pTriInfos[t].vOt) * n));
                vOs2 = safe_normalize(vOs2);
                vOt2 = safe_normalize(vOt2);

                {
                    const bool bAny = ((pTriInfos[f].iFlag | pTriInfos[t].iFlag) & GROUP_WITH_ANY) != 0 ? true : false;
                    // make sure triangles which belong to the same quad are joined.
                    const bool bSameOrgFace = iOF_1 == iOF_2 ? true : false;

                    const float fCosS = dot(vOs, vOs2);
                    const float fCosT = dot(vOt, vOt2);

                    assert(f != t || bSameOrgFace);	// sanity check
                    if (bAny || bSameOrgFace || (fCosS>fThresCos && fCosT>fThresCos))
                        pTmpMembers[iMembers++] = t;
                }
            }

            // sort pTmpMembers

            if (iMembers>1)
            {
                unsigned int uSeed = INTERNAL_RND_SORT_SEED;	// could replace with a random seed?
                _QuickSort(pTmpMembers.data(), 0, iMembers - 1, uSeed);
            }
            tmp_group.iNrFaces = iMembers;
            tmp_group.pTriMembers = pTmpMembers;

            // look for an existing match
            bFound = false;
            l = 0;
            while (l<iUniqueSubGroups && !bFound)
            {
                bFound = _CompareSubGroups(&tmp_group, &pUniSubGroups[l]);
                if (!bFound) ++l;
            }

            // assign tangent space index
            assert(bFound || l == iUniqueSubGroups);
            //piTempTangIndices[f*3+index] = iUniqueTspaces+l;

            // if no match was found we allocate a new subgroup
            if (!bFound)
            {
                // insert new subgroup
                //int * pIndices = (int *)malloc(sizeof(int)*iMembers);
                //if (pIndices == NULL)
                //{
                //    // clean up and return false
                //    //int s = 0;
                //    //for (s = 0; s<iUniqueSubGroups; s++)
                //    //    free(pUniSubGroups[s].pTriMembers);
                //    //free(pUniSubGroups);
                //    //free(pTmpMembers);
                //    //free(pSubGroupTspace);
                //    return TFALSE;
                //}
                pUniSubGroups[iUniqueSubGroups].iNrFaces = iMembers;
                pUniSubGroups[iUniqueSubGroups].pTriMembers.resize(iMembers);
                memcpy(pUniSubGroups[iUniqueSubGroups].pTriMembers.data(), tmp_group.pTriMembers.data(), iMembers*sizeof(int));
                pSubGroupTspace[iUniqueSubGroups] =
                    _EvalTspace(tmp_group.pTriMembers.data(), iMembers, piTriListIn, pTriInfos, pContext, pGroup->iVertexRepresentitive);
                ++iUniqueSubGroups;
            }

            // output tspace
            {
                const int iOffs = pTriInfos[f].iTSpacesOffs;
                const int iVert = pTriInfos[f].vert_num[index];
                STSpace * pTS_out = &psTspace[iOffs + iVert];
                assert(pTS_out->iCounter<2);
                assert(((pTriInfos[f].iFlag&ORIENT_PRESERVING) != 0) == pGroup->bOrientPreservering);
                if (pTS_out->iCounter == 1)
                {
                    *pTS_out = _AvgTSpace(pTS_out, &pSubGroupTspace[l]);
                    pTS_out->iCounter = 2;	// update counter
                    pTS_out->bOrient = pGroup->bOrientPreservering;
                }
                else
                {
                    assert(pTS_out->iCounter == 0);
                    *pTS_out = pSubGroupTspace[l];
                    pTS_out->iCounter = 1;	// update counter
                    pTS_out->bOrient = pGroup->bOrientPreservering;
                }
            }
        }

        // clean up and offset iUniqueTspaces
        for (s = 0; s < iUniqueSubGroups; s++)
        {
            pUniSubGroups[s].pTriMembers.clear();
        }
        iUniqueTspaces += iUniqueSubGroups;
    }

    // clean up
    //free(pUniSubGroups);
    //free(pTmpMembers);
    //free(pSubGroupTspace);

    return true;
}



static bool _genTangSpace(const SMikkTSpaceContext * pContext, const float fAngularThreshold)
{
    // count nr_triangles


    int iNrTrianglesIn = 0, f = 0, t = 0, i = 0;
    int iNrTSPaces = 0, iTotTris = 0, iDegenTriangles = 0, iNrMaxGroups = 0;
    int iNrActiveGroups = 0, index = 0;
    const int iNrFaces = pContext->m_pInterface->m_getNumFaces(pContext);
    bool bRes = false;
    const float fThresCos = (float)cosf((fAngularThreshold*M_PI_F) / 180.0f);

    // verify all call-backs have been set
    if (pContext->m_pInterface->m_getNumFaces == NULL ||
        pContext->m_pInterface->m_getNumVerticesOfFace == NULL ||
        pContext->m_pInterface->m_getPosition == NULL ||
        pContext->m_pInterface->m_getNormal == NULL ||
        pContext->m_pInterface->m_getTexCoord == NULL)
        return false;

    // count triangles on supported faces
    for (f = 0; f<iNrFaces; f++)
    {
        const int verts = pContext->m_pInterface->m_getNumVerticesOfFace(pContext, f);
        if (verts == 3) ++iNrTrianglesIn;
        else if (verts == 4) iNrTrianglesIn += 2;
    }
    if (iNrTrianglesIn <= 0) return false;

    // allocate memory for an index list
    std::vector<int> piTriListIn; piTriListIn.resize(3 * iNrTrianglesIn, 0);
    std::vector<STriInfo> pTriInfos; pTriInfos.resize(iNrTrianglesIn);
    memset(pTriInfos.data(), 0, sizeof(STriInfo) * iNrTrianglesIn);

    // make an initial triangle --> face index list
    iNrTSPaces = _GenerateInitialVerticesIndexList(pTriInfos.data(), piTriListIn.data(), pContext, iNrTrianglesIn);

    // make a welded index list of identical positions and attributes (pos, norm, texc)
    //printf("gen welded index list begin\n");
    _GenerateSharedVerticesIndexList(piTriListIn.data(), pContext, iNrTrianglesIn);
    //printf("gen welded index list end\n");

    // Mark all degenerate triangles
    iTotTris = iNrTrianglesIn;
    iDegenTriangles = 0;
    for (t = 0; t<iTotTris; t++)
    {
        const int i0 = piTriListIn[t * 3 + 0];
        const int i1 = piTriListIn[t * 3 + 1];
        const int i2 = piTriListIn[t * 3 + 2];
        const float3 p0 = _GetPosition(pContext, i0);
        const float3 p1 = _GetPosition(pContext, i1);
        const float3 p2 = _GetPosition(pContext, i2);
        if (p0 == p1 || p0 == p2 || p1 == p2 )	// degenerate
        {
            pTriInfos[t].iFlag |= MARK_DEGENERATE;
            ++iDegenTriangles;
        }
    }
    iNrTrianglesIn = iTotTris - iDegenTriangles;

    // mark all triangle pairs that belong to a quad with only one
    // good triangle. These need special treatment in DegenEpilogue().
    // Additionally, move all good triangles to the start of
    // pTriInfos[] and piTriListIn[] without changing order and
    // put the degenerate triangles last.
    _DegenPrologue(pTriInfos.data(), piTriListIn.data(), iNrTrianglesIn, iTotTris);


    // evaluate triangle level attributes and neighbor list
    //printf("gen neighbors list begin\n");
    _InitTriInfo(pTriInfos.data(), piTriListIn.data(), pContext, iNrTrianglesIn);
    //printf("gen neighbors list end\n");


    // based on the 4 rules, identify groups based on connectivity
    iNrMaxGroups = iNrTrianglesIn * 3;

    std::vector<SGroup> pGroups; pGroups.resize(iNrMaxGroups);
    memset(pGroups.data(), 0, sizeof(SGroup) * iNrMaxGroups);
    std::vector<int> piGroupTrianglesBuffer; piGroupTrianglesBuffer.resize(iNrTrianglesIn * 3, 0);

    //printf("gen 4rule groups begin\n");
    iNrActiveGroups =
        _Build4RuleGroups(pTriInfos.data(), pGroups.data(), piGroupTrianglesBuffer.data(), piTriListIn.data(), iNrTrianglesIn);
    //printf("gen 4rule groups end\n");

    std::vector<STSpace> psTspace; psTspace.resize(iNrTSPaces);
    memset(psTspace.data(), 0, sizeof(STSpace) * iNrTSPaces);
    for (t = 0; t<iNrTSPaces; t++)
    {
        psTspace[t].vOs.x = 1.0f; psTspace[t].vOs.y = 0.0f; psTspace[t].vOs.z = 0.0f; psTspace[t].fMagS = 1.0f;
        psTspace[t].vOt.x = 0.0f; psTspace[t].vOt.y = 1.0f; psTspace[t].vOt.z = 0.0f; psTspace[t].fMagT = 1.0f;
    }

    // make tspaces, each group is split up into subgroups if necessary
    // based on fAngularThreshold. Finally a tangent space is made for
    // every resulting subgroup
    //printf("gen tspaces begin\n");
    bRes = _GenerateTSpaces(psTspace.data(), pTriInfos.data(), pGroups.data(), iNrActiveGroups, piTriListIn.data(), fThresCos, pContext);
    //printf("gen tspaces end\n");

    if (!bRes)	// if an allocation in GenerateTSpaces() failed
    {
        return false;
    }

    // degenerate quads with one good triangle will be fixed by copying a space from
    // the good triangle to the coinciding vertex.
    // all other degenerate triangles will just copy a space from any good triangle
    // with the same welded index in piTriListIn[].
    _DegenEpilogue(psTspace.data(), pTriInfos.data(), piTriListIn.data(), pContext, iNrTrianglesIn, iTotTris);

    index = 0;
    for (f = 0; f<iNrFaces; f++)
    {
        const int verts = pContext->m_pInterface->m_getNumVerticesOfFace(pContext, f);
        if (verts != 3 && verts != 4) continue;


        // I've decided to let degenerate triangles and group-with-anythings
        // vary between left/right hand coordinate systems at the vertices.
        // All healthy triangles on the other hand are built to always be either or.

        /*// force the coordinate system orientation to be uniform for every face.
        // (this is already the case for good triangles but not for
        // degenerate ones and those with bGroupWithAnything==true)
        bool bOrient = psTspace[index].bOrient;
        if (psTspace[index].iCounter == 0)	// tspace was not derived from a group
        {
        // look for a space created in GenerateTSpaces() by iCounter>0
        bool bNotFound = true;
        int i=1;
        while (i<verts && bNotFound)
        {
        if (psTspace[index+i].iCounter > 0) bNotFound=false;
        else ++i;
        }
        if (!bNotFound) bOrient = psTspace[index+i].bOrient;
        }*/

        // set data
        for (i = 0; i<verts; i++)
        {
            const STSpace * pTSpace = &psTspace[index];
            float tang[] = { pTSpace->vOs.x, pTSpace->vOs.y, pTSpace->vOs.z };
            float bitang[] = { pTSpace->vOt.x, pTSpace->vOt.y, pTSpace->vOt.z };
            if (pContext->m_pInterface->m_setTSpace != NULL)
                pContext->m_pInterface->m_setTSpace(pContext, tang, bitang, pTSpace->fMagS, pTSpace->fMagT, pTSpace->bOrient, f, i);
            if (pContext->m_pInterface->m_setTSpaceBasic != NULL)
                pContext->m_pInterface->m_setTSpaceBasic(pContext, tang, pTSpace->bOrient == true ? 1.0f : (-1.0f), f, i);

            ++index;
        }
    }

    return true;
}

static bool _genTangSpaceDefault(const SMikkTSpaceContext * pContext)
{
    return _genTangSpace(pContext, 180.0f);
}

struct MikkUserData 
{
    MikkUserData(bool subdivision_,
        const Mesh *mesh_,
        const AttributeSet& attributes,
        const std::string& layer_name,
        float3 *tangent_,
        float *tangent_sign_,
        float3 loc,
        float3 size
        )
        : subdivision(subdivision_)
        , mesh(mesh_),
        texface(NULL),
        orco(NULL),
        orco_loc(loc),
        orco_size(size),
        tangent(tangent_),
        tangent_sign(tangent_sign_)
    {
        Attribute *attr_vN = attributes.find(ATTR_STD_VERTEX_NORMAL);
        assert(attr_vN != nullptr);
        vertex_normal = attr_vN->data_float3();

        if (layer_name.empty() == true )
        {
            Attribute *attr_orco = attributes.find(ATTR_STD_GENERATED);
            if (attr_orco) 
                orco = attr_orco->data_float3();
        }
        else 
        {
            Attribute *attr_uv = attributes.find(ustring(layer_name));
            if (attr_uv)
                texface = attr_uv->data_float3();
        }
    }
    bool subdivision;
    const Mesh *mesh;
    int num_faces;

    float3 *vertex_normal;
    float3 *texface;
    float3 *orco;
    float3 orco_loc;
    float3 orco_size;

    float3 *tangent;
    float *tangent_sign;
};


static int _mikk_get_num_faces(const SMikkTSpaceContext *context)
{
    const MikkUserData *userdata = (const MikkUserData *)context->m_pUserData;
    if (userdata->subdivision) 
    {
        return userdata->mesh->subd_faces.size();
    }
    else 
    {
        return userdata->mesh->num_triangles();
    }
}

static int _mikk_get_num_verts_of_face(const SMikkTSpaceContext *context,
    const int face_num)
{
    const MikkUserData *userdata = (const MikkUserData *)context->m_pUserData;
    if (userdata->subdivision)
    {
        return userdata->mesh->subd_faces[face_num].num_corners;
    }
    else
    {
        return 3;
    }
}

static int _mikk_vertex_index(const SMikkTSpaceContext *context, const int face_num, const int vert_num)
{
    const MikkUserData *userdata = (const MikkUserData *)context->m_pUserData;
    if (userdata->subdivision)
    {
        const Mesh::SubdFace& face = userdata->mesh->subd_faces[face_num];
        return userdata->mesh->subd_face_corners[face.start_corner + vert_num];
    }
    else {
        return userdata->mesh->triangles[face_num * 3 + vert_num];
    }
}

static int _mikk_corner_index(const SMikkTSpaceContext *context, const int face_num, const int vert_num)
{
    const MikkUserData *userdata = (const MikkUserData *)context->m_pUserData;
    if (userdata->subdivision)
    {
        const Mesh::SubdFace& face = userdata->mesh->subd_faces[face_num];
        return face.start_corner + vert_num;
    }
    else {
        return face_num * 3 + vert_num;
    }
}

static float3 _mikk_get_position(const SMikkTSpaceContext *context,
    const int face_num, const int vert_num)
{
    const MikkUserData *userdata = (const MikkUserData *)context->m_pUserData;
    const Mesh *mesh = userdata->mesh;
    const int vertex_index = _mikk_vertex_index(context, face_num, vert_num);
    return mesh->verts[vertex_index];
}

static float3 _mikk_get_texture_coordinate(const SMikkTSpaceContext *context,
    const int face_num, const int vert_num)
{
    const MikkUserData *userdata = (const MikkUserData *)context->m_pUserData;
    const Mesh *mesh = userdata->mesh;
    if (userdata->texface != nullptr ) 
    {
        const int corner_index = _mikk_corner_index(context, face_num, vert_num);
        return userdata->texface[corner_index];
    }
    else if (userdata->orco != NULL) 
    {
        const int vertex_index = _mikk_vertex_index(context, face_num, vert_num);
        const float3 orco_loc = userdata->orco_loc;
        const float3 orco_size = userdata->orco_size;
        const float3 orco = (userdata->orco[vertex_index] + orco_loc) / orco_size;

        const float2 tmp = map_to_sphere(orco);
        return make_float3(tmp.x, tmp.y, 1.f);
    }
    else
    {
        return make_float3(0, 0, 1.f);
    }
}

static float3 _mikk_get_normal(const SMikkTSpaceContext *context, 
    const int face_num, const int vert_num)
{
    const MikkUserData *userdata = (const MikkUserData *)context->m_pUserData;
    const Mesh *mesh = userdata->mesh;
    if (userdata->subdivision)
    {
        const Mesh::SubdFace& face = mesh->subd_faces[face_num];
        if (face.smooth)
        {
            const int vertex_index = _mikk_vertex_index(context, face_num, vert_num);
            return userdata->vertex_normal[vertex_index];
        }
        else {
            return face.normal(mesh);
        }
    }
    else 
    {
        if (mesh->smooth[face_num]) 
        {
            const int vertex_index = _mikk_vertex_index(context, face_num, vert_num);
            return userdata->vertex_normal[vertex_index];
        }
        else 
        {
            const Mesh::Triangle tri = mesh->get_triangle(face_num);
            return tri.compute_normal(&mesh->verts[0]);
        }
    }
}

static void _mikk_set_tangent_space(const SMikkTSpaceContext *context,
    const float T[],
    const float sign,
    const int face_num, const int vert_num)
{
    MikkUserData *userdata = (MikkUserData *)context->m_pUserData;
    const Mesh *mesh = userdata->mesh;
    const int corner_index = _mikk_corner_index(context, face_num, vert_num);
    userdata->tangent[corner_index] = make_float3(T[0], T[1], T[2]);
    if (userdata->tangent_sign != NULL) {
        userdata->tangent_sign[corner_index] = sign;
    }
}



static void _compute_tangents(bool bSubdivision, Scene* scene, Mesh *mesh, AttributeSet& attributes, const std::string& strSemantic, bool bActive
    , const float3& loc, const float3& size )
{
    /* Create tangent attributes. */
    ustring tangent_name = ustring((strSemantic.empty() == false) ? strSemantic + ".tangent" : "\x1b.tangent");
    Attribute *uv_attr = nullptr;
    if (bActive == true)
    {
        if (mesh->need_attribute(scene, ATTR_STD_UV_TANGENT) == false
            && mesh->need_attribute(scene, tangent_name) == false )
            return;
        uv_attr = attributes.add(ATTR_STD_UV_TANGENT, tangent_name);
    }
    else
    {
        if (mesh->need_attribute(scene, tangent_name) == false)
            return;
        uv_attr = attributes.add(tangent_name, TypeDesc::TypeVector, ATTR_ELEMENT_CORNER);
    }
    assert(uv_attr != nullptr);
    if (uv_attr == nullptr)
        return;

    float3 *tangent = uv_attr->data_float3();
    assert(tangent != nullptr);
    bool bNeedSign = false;
    ustring tangent_sign_name = ustring((strSemantic.empty() == false) ? strSemantic + ".tangent_sign"
        : "\x1b.tangent_sign");
    Attribute *attr_sign = nullptr;
    float* tangent_sign = nullptr;
    if (bActive == true)
    {
        if (mesh->need_attribute(scene, ATTR_STD_UV_TANGENT_SIGN) == true
            || mesh->need_attribute(scene, tangent_sign_name) == true )
        {
            attr_sign = attributes.add(ATTR_STD_UV_TANGENT_SIGN, tangent_sign_name);
        }
    }
    else
    {
        if (mesh->need_attribute(scene, tangent_sign_name) == true)
        {
            attr_sign = attributes.add(tangent_sign_name, TypeDesc::TypeFloat, ATTR_ELEMENT_CORNER);
        }
    }
    if (attr_sign)
        tangent_sign = attr_sign->data_float();

    /* Setup userdata. */
    MikkUserData userdata(bSubdivision, mesh, attributes, strSemantic,  tangent, tangent_sign, loc, size );
    /* Setup interface. */
    SMikkTSpaceInterface sm_interface;
    memset(&sm_interface, 0, sizeof(sm_interface));
    sm_interface.m_getNumFaces = _mikk_get_num_faces;
    sm_interface.m_getNumVerticesOfFace = _mikk_get_num_verts_of_face;
    sm_interface.m_getPosition = _mikk_get_position;
    sm_interface.m_getTexCoord = _mikk_get_texture_coordinate;
    sm_interface.m_getNormal = _mikk_get_normal;
    sm_interface.m_setTSpaceBasic = _mikk_set_tangent_space;
    /* Setup context. */
    SMikkTSpaceContext context;
    memset(&context, 0, sizeof(context));
    context.m_pUserData = &userdata;
    context.m_pInterface = &sm_interface;
    /* Compute tangents. */
    _genTangSpaceDefault(&context);
}

ColladaDocumentImporter::MaterialBinding*    ColladaDocumentImporter::_prepare_mesh_material_binding(const COLLADAFW::InstanceGeometry* imesh, const COLLADAFW::Node* node
//{{ azureheaven : 2019-01-21, Subdivision
																									, bool bSubdivision
//}} azureheaven : 2019-01-21, Subdivision
)
{
    if (imesh == nullptr || node == nullptr)
        return nullptr;

    auto iterMesh = m_map_Uid_Mesh.find(imesh->getInstanciatedObjectId());
    if (m_map_Uid_Mesh.size() == 1)
        iterMesh = m_map_Uid_Mesh.begin();
    if (iterMesh == m_map_Uid_Mesh.end())
    {
        _report_unknown_reference(imesh->getInstanciatedObjectId(), imesh, imesh->getName());
        return nullptr;
    }
    MeshInfo& meshInfo = iterMesh->second;
    MaterialBinding matBinding;
    const COLLADAFW::MaterialBindingArray& mat_array = imesh->getMaterialBindings();
    std::vector<int> vecBindIndex;
    size_t szNumMaterials = 0;
    size_t szMatArrayCount = 0;
    {
        szNumMaterials = meshInfo.m_mapMaterialIdIndex.size();
        szMatArrayCount = mat_array.getCount();
        if (szMatArrayCount < szNumMaterials)
        {
            mContext->report_collada_error(string_printf("Mesh '%s(%s)' has mismatched material binding", bc_get_dae_name(node).c_str()
                , imesh->getInstanciatedObjectId().toAscii().c_str()));
            return nullptr;
        }
        matBinding.m_vecBinding.resize(szNumMaterials, COLLADAFW::UniqueId::INVALID);
        vecBindIndex.resize(szNumMaterials, -1);
        std::set<COLLADAFW::MaterialId> setMatId;
        if (szNumMaterials == 1 && szMatArrayCount == 1)
        {
            matBinding.m_vecBinding[0] = mat_array[0].getReferencedMaterial();
            vecBindIndex[0] = 0;
        }
        else
        {
            int iBoundCount = 0;
            for (size_t i = 0; i < szMatArrayCount; i++)
            {
                COLLADAFW::MaterialId idMat = mat_array[i].getMaterialId();
                auto iter = meshInfo.m_mapMaterialIdIndex.find(idMat);
                if (iter == meshInfo.m_mapMaterialIdIndex.end())
                    continue;
                if (vecBindIndex[iter->second] >= 0)
                {
                    mContext->report_collada_error(string_printf("Mesh '%s(%s)' has mismatched material binding", bc_get_dae_name(node).c_str()
                        , imesh->getInstanciatedObjectId().toAscii().c_str()));
                    return nullptr;
                }
                const COLLADAFW::UniqueId& uid = mat_array[i].getReferencedMaterial();
                matBinding.m_vecBinding[iter->second] = uid;
                vecBindIndex[iter->second] = i;
                iBoundCount++;
            }
            if (iBoundCount != szNumMaterials)
            {
                mContext->report_collada_error(string_printf("Mesh '%s(%s)' has mismatched material binding", bc_get_dae_name(node).c_str()
                    , imesh->getInstanciatedObjectId().toAscii().c_str()));
                return nullptr;
            }
        }
    }

    Mesh* pMesh = nullptr;
    if (!bSubdivision && meshInfo.m_listMaterialBinding.empty() != true)
    {
        // loop through geom's materials
        foreach( MaterialBinding& matCompare, meshInfo.m_listMaterialBinding)
        {
//{{ azureheaven : 2019-01-21, Subdivision
			// Subdivision 요소도 고려
			assert(matCompare.m_pCyclesMesh != nullptr);
			bool bSubdivision_ = matCompare.m_pCyclesMesh->subdivision_type != Mesh::SUBDIVISION_NONE;
			//if (bSubdivision != bSubdivision_)
			//	continue;
            if (bSubdivision_)
                continue;
//}} azureheaven : 2019-01-21, Subdivision
            if (matCompare == matBinding)
                return &matCompare;
        }
    }
//{{ azureheaven : 2019-01-21, Subdivision
 //   //if (meshInfo.m_pCyclesMesh != nullptr)
 //   //{
 //   //    pMesh = meshInfo.m_pCyclesMesh;
 //   //    meshInfo.m_pCyclesMesh = nullptr;
 //   //}
 //   //else
 //   //{
 //   //    if (meshInfo.m_listMaterialBinding.empty() == true)
 //   //    {
 //   //        fprintf(stderr, "COLLADA: Mesh '%s(%s)' has mismatched material binding", bc_get_dae_name(node).c_str()
 //   //            , imesh->getIpAttributenstanciatedObjectId().toAscii().c_str());
 //   //        mContext->bError = true;
 //   //        return nullptr;
 //   //    }
 //   pMesh = meshInfo.m_pCyclesMesh->clone();
 //   //}
	//AttributeSet& attributes = pMesh->attributes;
	pMesh = bSubdivision ? meshInfo.m_pCyclesSubdMesh->clone() : meshInfo.m_pCyclesMesh->clone();
	AttributeSet& attributes = bSubdivision ? pMesh->subd_attributes : pMesh->attributes;
//}} azureheaven : 2019-01-21, Subdivision

    ccl::vector<Shader*> used_shader;
    used_shader.reserve(szNumMaterials);

    struct UVLayerInfo
    {
        std::string     strSemantic;
        bool            bActive;
    };
    std::map<size_t, UVLayerInfo>   mapUVLayerInfo;

    for (size_t szIndex = 0; szIndex < szNumMaterials; szIndex++)
    {
        const COLLADAFW::UniqueId& uid = matBinding.m_vecBinding[szIndex];
        Shader* pShader = nullptr;
        auto iterMat = m_map_Uid_Material.find(uid);
        if (m_map_Uid_Material.size() == 1)
            iterMat = m_map_Uid_Material.begin();
        assert(iterMat != m_map_Uid_Material.end());
        if (iterMat != m_map_Uid_Material.end())
        {
            MaterialInfo& minfo = iterMat->second;
            if (minfo.m_pCyclesShader != nullptr)
            {
                pShader = minfo.m_pCyclesShader;
            }
            else
            {
                pShader = mContext->find_material(minfo.m_strMateriaName.c_str());
                if (pShader != nullptr)
                {
                    const COLLADAFW::Effect* effect = nullptr;
                    auto iterEffect = m_map_Uid_Effect.find(minfo.m_uidEffect);
                    if (m_map_Uid_Effect.size() == 1)
                        iterEffect = m_map_Uid_Effect.begin();
                    assert(iterEffect != m_map_Uid_Effect.end());
                    if (iterEffect != m_map_Uid_Effect.end())
                        effect = iterEffect->second;
                    TexInfoMap map = (effect != nullptr) ? _extract_koglego_shader_info(effect) : TexInfoMap();
                    const ExtraTags* et = findExtraTags(uid);
                    minfo.m_pCyclesShader = _modify_material_shader(map, et, pShader);
                    if (minfo.m_pCyclesShader == nullptr)
                        minfo.m_pCyclesShader = pShader;
                    else
                        pShader = minfo.m_pCyclesShader;
                    mContext->mark_used_shader(pShader);
                    if ( mContext->animation == true && et && et->empty() == false)
                    {
                        vector<AniProperty> vecAni;
                        ShaderGraph* pGraph = pShader->graph;
                        ustring strNodeName;
                        ustring strValName;
                        foreach(const auto& value, et->getTags())
                        {
                            ustring strKey = value.first;
                            ShaderNode *pNode = pGraph->find_node(strKey);
                            if (pNode != nullptr && pNode->inputs.size() == 0 && pNode->type->inputs.size() == 1)
                            {
                                _bind_extra_property_animation(vecAni, strKey, 1.f, minfo.m_strMateriaName, uid, value.second);
                            }
                            if (pNode != nullptr && pNode->inputs.size() == 1 && pNode->inputs[0]->link == nullptr )
                            {
                                _bind_extra_property_animation(vecAni, strKey, 1.f, minfo.m_strMateriaName, uid, value.second);
                            }
                            else
                            {
                                auto token = strKey.find(':');
                                if (token != std::string::npos)
                                {
                                    strNodeName = strKey.substr(0, token);
                                    strValName = strKey.substr(token + 1, strKey.length());

                                    pNode = pGraph->find_node(strNodeName);
                                    if (pNode != nullptr)
                                    {
                                        ShaderInput* pInput = pNode->input(strValName);
                                        if (pInput != nullptr && pInput->link == nullptr )
                                        {
                                            _bind_extra_property_animation(vecAni, strKey, 1.f, minfo.m_strMateriaName, uid, value.second); 
                                        }
                                        else if (const SocketType* pSocketType = pNode->type->find_input(strValName))
                                        {
                                            _bind_extra_property_animation(vecAni, strKey, 1.f, minfo.m_strMateriaName, uid, value.second);
                                        }
                                    }
                                }
                            }
                        }
                        if (vecAni.empty() == false)
                        {
                            AniEntity* pAniEntity = new AniEntity(pShader, std::move(vecAni));
                            mContext->scene->anientities.push_back(pAniEntity);
                        }
                    }
                }
                else
                {
                    mContext->report_collada_warning(string_printf("Material '%s' is not predefined. A fallback shader is used instead."
                        , minfo.m_strMateriaName.c_str()));
                    auto iterEffect = m_map_Uid_Effect.find(minfo.m_uidEffect);
                    if (m_map_Uid_Effect.size() == 1)
                        iterEffect = m_map_Uid_Effect.begin();
                    assert(iterEffect != m_map_Uid_Effect.end());
                    if (iterEffect == m_map_Uid_Effect.end() || iterEffect->second == nullptr)
                    {
                        pShader = minfo.m_pCyclesShader = mContext->scene->default_surface;
                    }
                    else
                    {
                        pShader = mContext->find_material("SOLID-WHITE");
                        if (pShader == nullptr)
                        {
                            pShader = _create_material_shader(iterEffect->second);
                            if (pShader != nullptr)
                            {
//{{ robobeg: 2019-10-19
                                pShader->name = minfo.m_strMateriaName;
//}} robobeg: 2019-10-19
                                minfo.m_pCyclesShader = pShader;
                                mContext->mark_used_shader(pShader);
                            }
                            else
                            {
                                minfo.m_pCyclesShader = pShader = mContext->scene->default_surface;
                            }
                        }
                        else
                        {
                            float3 vColor = _extract_koglego_shader_color(iterEffect->second);
                            minfo.m_pCyclesShader = _modify_material_shader(vColor, pShader);
                            if (minfo.m_pCyclesShader == nullptr)
                                minfo.m_pCyclesShader = pShader;
                            else
                                pShader = minfo.m_pCyclesShader;
                            mContext->mark_used_shader(pShader);
                        }
                    }
                }
            }
        }
        else
        {
            _report_unknown_reference(uid, node, bc_get_dae_name(node));
        }
        if (pShader == nullptr)
            pShader = mContext->scene->default_surface;
        used_shader.push_back(pShader);
        int iBindIndex = vecBindIndex[szIndex];
        if (iBindIndex >= 0)
        {
            const COLLADAFW::TextureCoordinateBindingArray& tex_array = mat_array[iBindIndex].getTextureCoordinateBindingArray();
            for (size_t szTex = 0; szTex < tex_array.getCount(); szTex++)
            {
                const COLLADAFW::TextureCoordinateBinding& binding = tex_array[szTex];
                string strSemantic = binding.getSemantic();
                if (strSemantic.empty() == true)
                    strSemantic = "UVMap";
                size_t szSet = binding.getSetIndex();
                auto iter = mapUVLayerInfo.find(szSet);
                if (iter != mapUVLayerInfo.end())
                    continue;

                std::string strUVName = string_printf("\x1b%d", (int)szSet);
                ustring ustrUVName(strUVName);
                if (Attribute* pAttribute = attributes.find(ustrUVName))
                {
                    UVLayerInfo info;
                    info.strSemantic = strSemantic;
                    info.bActive = (pAttribute->std == ATTR_STD_UV) ? true : false;
                    mapUVLayerInfo.emplace(szSet, info);

                    pAttribute->name = strSemantic;
                }
                else
                {
                    mContext->report_collada_error(string_printf("Mesh '%s(%s)' has uv layer(%d) binding error", bc_get_dae_name(node).c_str()
                        , imesh->getInstanciatedObjectId().toAscii().c_str(), (int)szSet));
                }
            }
        }
    }
    pMesh->used_shaders = used_shader;
    matBinding.m_pCyclesMesh = pMesh;
    mContext->scene->meshes.push_back(pMesh);
    meshInfo.m_listMaterialBinding.push_back(std::move(matBinding));

    bool bNeedStdGenerated = pMesh->need_attribute(mContext->scene, ATTR_STD_GENERATED)
        || mapUVLayerInfo.empty() == true && pMesh->need_attribute(mContext->scene, ATTR_STD_UV_TANGENT);
    bool bNeedStdGeneratedTransform = pMesh->need_attribute(mContext->scene, ATTR_STD_GENERATED_TRANSFORM);
    bool bNeedPointiness = pMesh->need_attribute(mContext->scene, ATTR_STD_POINTINESS);

    float3 loc = make_float3(0, 0, 0);
    float3 size = make_float3(0, 0, 0);
    //if (bNeedStdGenerated || bNeedStdGeneratedTransform)
        _mesh_texture_space( pMesh, loc, size);

    if (bNeedStdGenerated)
    {
        Attribute *attr = attributes.add(ATTR_STD_GENERATED);
        attr->flags |= ATTR_SUBDIVIDED;

        float3 *generated = attr->data_float3();
        size_t i = 0;

        size_t numVerts = pMesh->verts.size();
        for (size_t v = 0; v != numVerts; v++ )
            generated[i++] = pMesh->verts[v]*size - loc;
    }
    if (bNeedStdGeneratedTransform)
    {
        Attribute *attr = attributes.add(ATTR_STD_GENERATED_TRANSFORM);
        Transform *tfm = attr->data_transform();
        *tfm = transform_translate(-loc)*transform_scale(size);
    }
    if (bNeedPointiness )
    {
        const int num_verts = pMesh->verts.size();
        //if (num_verts <= 0)
        //    goto out;
        /* STEP 1: Find out duplicated vertices and point duplicates to a single
        *         original vertex.
        */
        unsigned triangles_size = pMesh->num_triangles();
//{{ azureheaven : 2019-01-21, Subdivision
		unsigned subd_face_size = pMesh->subd_faces.size();
//}} azureheaven : 2019-01-21, Subdivision
        Attribute *attr_vN = attributes.find(ATTR_STD_VERTEX_NORMAL);

        assert(attr_vN != nullptr);
        if (attr_vN == nullptr)
            goto out;
        float3 *vN = attr_vN->data_float3();
        assert(vN != nullptr);
        if (vN == nullptr)
            goto out;

        vector<int> sorted_vert_indeices(num_verts);
        for (int vert_index = 0; vert_index < num_verts; ++vert_index) {
            sorted_vert_indeices[vert_index] = vert_index;
        }
        VertexAverageComparator compare(pMesh->verts);
        sort(sorted_vert_indeices.begin(), sorted_vert_indeices.end(), compare);
        /* This array stores index of the original vertex for the given vertex
        * index.
        */
        vector<int> vert_orig_index(num_verts);
        for (int sorted_vert_index = 0;
            sorted_vert_index < num_verts;
            ++sorted_vert_index)
        {
            const int vert_index = sorted_vert_indeices[sorted_vert_index];
            const float3 &vert_co = pMesh->verts[vert_index];
            bool found = false;
            for (int other_sorted_vert_index = sorted_vert_index + 1;
                other_sorted_vert_index < num_verts;
                ++other_sorted_vert_index)
            {
                const int other_vert_index =
                    sorted_vert_indeices[other_sorted_vert_index];
                const float3 &other_vert_co = pMesh->verts[other_vert_index];
                /* We are too far away now, we wouldn't have duplicate. */
                if ((other_vert_co.x + other_vert_co.y + other_vert_co.z) -
                    (vert_co.x + vert_co.y + vert_co.z) > 3 * FLT_EPSILON)
                {
                    break;
                }
                /* Found duplicate. */
                if (len_squared(other_vert_co - vert_co) < FLT_EPSILON) {
                    found = true;
                    vert_orig_index[vert_index] = other_vert_index;
                    break;
                }
            }
            if (!found) {
                vert_orig_index[vert_index] = vert_index;
            }
        }
        /* Make sure we always points to the very first orig vertex. */
        for (int vert_index = 0; vert_index < num_verts; ++vert_index) 
        {
            int orig_index = vert_orig_index[vert_index];
            while (orig_index != vert_orig_index[orig_index]) {
                orig_index = vert_orig_index[orig_index];
            }
            vert_orig_index[vert_index] = orig_index;
        }
        sorted_vert_indeices.free_memory();
        /* STEP 2: Calculate vertex normals taking into account their possible
        *         duplicates which gets "welded" together.
        */
        vector<float3> vert_normal(num_verts, make_float3(0.0f, 0.0f, 0.0f));
        /* First we accumulate all vertex normals in the original index. */
        for (int vert_index = 0; vert_index < num_verts; ++vert_index) 
        {
            const float3& normal = vN[vert_index];
            const int orig_index = vert_orig_index[vert_index];
            vert_normal[orig_index] += normal;
        }
        /* Then we normalize the accumulated result and flush it to all duplicates
        * as well.
        */
        for (int vert_index = 0; vert_index < num_verts; ++vert_index) 
        {
            const int orig_index = vert_orig_index[vert_index];
            vert_normal[vert_index] = normalize(vert_normal[orig_index]);
        }
        /* STEP 3: Calculate pointiness using single ring neighborhood. */
        vector<int> counter(num_verts, 0);
        vector<float> raw_data(num_verts, 0.0f);
        vector<float3> edge_accum(num_verts, make_float3(0.0f, 0.0f, 0.0f));
        //BL::Mesh::edges_iterator e;
        EdgeMap visited_edges;
        memset(&counter[0], 0, sizeof(int) * counter.size());
//{{ azureheaven : 2019-01-21, Subdivision
		if (!bSubdivision)
//}} azureheaven : 2019-01-21, Subdivision
		{
            for (size_t uTriOffset = 0; uTriOffset < triangles_size; uTriOffset++)
            {
                const Mesh::Triangle& triangle = pMesh->get_triangle(uTriOffset);
                for (int i = 0; i < 3; i++)
                {
                    int j = (i + 1) % 3;
                    int v0 = vert_orig_index[triangle.v[i]];
                    int v1 = vert_orig_index[triangle.v[j]];
                    if (!visited_edges.exists(v0, v1))
                    {
                        visited_edges.insert(v0, v1);
                        const float3& co0 = pMesh->verts[triangle.v[i]];
                        const float3& co1 = pMesh->verts[triangle.v[j]];
                        float3 edge = normalize(co1 - co0);
                        edge_accum[v0] += edge;
                        edge_accum[v1] += -edge;
                        ++counter[v0];
                        ++counter[v1];
                    }
                }
            }
		}
//{{ azureheaven : 2019-01-21, Subdivision
		else
		{
			for (size_t uFaceOffset = 0; uFaceOffset < subd_face_size; uFaceOffset++)
			{
				const Mesh::SubdFace& subd_face = pMesh->subd_faces[uFaceOffset];

				int num_corners = subd_face.num_corners;
				for (size_t i = 0; i < num_corners; i++)
				{
					int j = (i + 1) % num_corners;
					int v0 = vert_orig_index[pMesh->subd_face_corners[subd_face.start_corner + i]];
					int v1 = vert_orig_index[pMesh->subd_face_corners[subd_face.start_corner + j]];
					if (!visited_edges.exists(v0, v1))
					{
						visited_edges.insert(v0, v1);
						const float3& co0 = pMesh->verts[pMesh->subd_face_corners[subd_face.start_corner + i]];
						const float3& co1 = pMesh->verts[pMesh->subd_face_corners[subd_face.start_corner + j]];
						float3 edge = normalize(co1 - co0);
						edge_accum[v0] += edge;
						edge_accum[v1] += -edge;
						++counter[v0];
						++counter[v1];
					}
				}
			}
		}
//}} azureheaven : 2019-01-21, Subdivision
        for (int vert_index = 0; vert_index < num_verts; ++vert_index) 
        {
            const int orig_index = vert_orig_index[vert_index];
            if (orig_index != vert_index) {
                /* Skip duplicates, they'll be overwritten later on. */
                continue;
            }
            if (counter[vert_index] > 0) {
                const float3& normal = vert_normal[vert_index];
                const float angle =
                    safe_acosf(dot(normal,
                    edge_accum[vert_index] / counter[vert_index]));
                raw_data[vert_index] = angle * M_1_PI_F;
            }
            else {
                raw_data[vert_index] = 0.0f;
            }
        }
        /* STEP 3: Blur vertices to approximate 2 ring neighborhood. */
        //AttributeSet& attributes = (subdivision) ? pMesh->subd_attributes : pMesh->attributes;
        Attribute *attr = attributes.add(ATTR_STD_POINTINESS);
        float *data = attr->data_float();
        memcpy(data, &raw_data[0], sizeof(float) * raw_data.size());
        memset(&counter[0], 0, sizeof(int) * counter.size());
        visited_edges.clear();
//{{ azureheaven : 2019-01-21, Subdivision
		if (!bSubdivision)
//}} azureheaven : 2019-01-21, Subdivision
		{
            for (size_t uTriOffset = 0; uTriOffset < triangles_size; uTriOffset++)
            {
                const Mesh::Triangle& triangle = pMesh->get_triangle(uTriOffset);
                for (int i = 0; i < 3; i++)
                {
                    int j = (i + 1) % 3;
                    int v0 = vert_orig_index[triangle.v[i]];
                    int v1 = vert_orig_index[triangle.v[j]];
                    if (!visited_edges.exists(v0, v1))
                    {
                        visited_edges.insert(v0, v1);
                        data[v0] += raw_data[v1];
                        data[v1] += raw_data[v0];
                        ++counter[v0];
                        ++counter[v1];
                    }
                }
            }
		}
//{{ azureheaven : 2019-01-21, Subdivision
		else
		{
			for (size_t uFaceOffset = 0; uFaceOffset < subd_face_size; uFaceOffset++)
			{
				const Mesh::SubdFace& subd_face = pMesh->subd_faces[uFaceOffset];

				int num_corners = subd_face.num_corners;
				for (size_t i = 0; i < num_corners; i++)
				{
					int j = (i + 1) % num_corners;
					int v0 = vert_orig_index[pMesh->subd_face_corners[subd_face.start_corner + i]];
					int v1 = vert_orig_index[pMesh->subd_face_corners[subd_face.start_corner + j]];
					if (!visited_edges.exists(v0, v1))
					{
						visited_edges.insert(v0, v1);
						data[v0] += raw_data[v1];
						data[v1] += raw_data[v0];
						++counter[v0];
						++counter[v1];
					}
				}
			}
		}
//}} azureheaven : 2019-01-21, Subdivision
        for (int vert_index = 0; vert_index < num_verts; ++vert_index) 
        {
            data[vert_index] /= counter[vert_index] + 1;
        }
        /* STEP 4: Copy attribute to the duplicated vertices. */
        for (int vert_index = 0; vert_index < num_verts; ++vert_index) 
        {
            const int orig_index = vert_orig_index[vert_index];
            data[vert_index] = data[orig_index];
        }
    }
out:

    if (mapUVLayerInfo.empty() == false)
    {
        foreach(const auto& value, mapUVLayerInfo)
        {
            _compute_tangents(bSubdivision, mContext->scene, pMesh, attributes, value.second.strSemantic, value.second.bActive
                , loc, size);
        }
    }
    else
    {
        _compute_tangents(bSubdivision, mContext->scene, pMesh, attributes, "", true
                , loc, size);
    }
    if (!pMesh->need_attribute(mContext->scene, ATTR_STD_GENERATED))
    {
        attributes.remove(ATTR_STD_GENERATED);
    }

    return &meshInfo.m_listMaterialBinding.back();
}




Object* ColladaDocumentImporter::_create_mesh_object(const COLLADAFW::InstanceGeometry* imesh, const COLLADAFW::Node* node, const std::string& name, const Transform& tfmCurrent)
{
//{{ azureheaven : 2019-01-21, Subdivision
	float dicing_rate = 1.0f;
	Mesh::SubdivisionType eSubdivisionType = Mesh::SubdivisionType::SUBDIVISION_NONE;
    if (const ExtraTags *et = findExtraTags(node->getUniqueId()))
    {
		et->setData(Object::s_dicing_rate, &dicing_rate);

        std::string strSubdivisionType;
		if (et->setData(Mesh::s_subdivision_type, &strSubdivisionType))
		{
			if (strSubdivisionType == "none")
				eSubdivisionType = Mesh::SubdivisionType::SUBDIVISION_NONE;
			else if (strSubdivisionType == "linear")
				eSubdivisionType = Mesh::SubdivisionType::SUBDIVISION_LINEAR;
			else if (strSubdivisionType == "catmull_clark")
				eSubdivisionType = Mesh::SubdivisionType::SUBDIVISION_CATMULL_CLARK;
		}
    }
//}} azureheaven : 2019-01-21, Subdivision

    MaterialBinding* pBinding = _prepare_mesh_material_binding(imesh, node
//{{ azureheaven : 2019-01-21, Subdivision
		, eSubdivisionType != Mesh::SUBDIVISION_NONE
//}} azureheaven : 2019-01-21, Subdivision
	);
    if (pBinding == nullptr || pBinding->m_pCyclesMesh == nullptr )
    {
        mContext->report_collada_error(string_printf("Mesh '%s(%s)' has mismatched material binding", bc_get_dae_name(node).c_str()
            , imesh->getInstanciatedObjectId().toAscii().c_str()));
        return nullptr;
    }

    Object* pObject = new Object;
    pObject->name.assign(name.c_str());
    pObject->mesh = pBinding->m_pCyclesMesh;
    mContext->scene->objects.push_back(pObject);

    //pObject->use_motion = false;
    pObject->tfm = tfmCurrent;
    pObject->motion.clear();
    pObject->dupli_generated = make_float3(0.0f, 0.0f, 0.0f);
    pObject->dupli_uv = make_float2(0.0f, 0.0f);
    pObject->random_id = hash_int_2d(hash_string(pObject->name.c_str()), 0);
    float fMaterialScale = import_settings->material_scale;
    float fAOScale = import_settings->ao_scale;
    bool  bOverlapTolerant = import_settings->overlap_tolerant;
    if (const ExtraTags *et = findExtraTags(node->getUniqueId()))
    {
        pObject->visibility = _read_extra_visibility(et, true);
        bool bOnOff = false;
        if (et->setData(Object::s_is_shadow_catcher, &bOnOff))
            pObject->is_shadow_catcher = bOnOff;
//{{ robobeg: 2019-09-19, TERMINATOR PROBLEM REFINEMENT
        if (et->setData(Object::s_refine_terminator, &bOnOff))
            pObject->refine_terminator = bOnOff;
//{{ robobeg: 2019-10-25, MATERIAL SCALE FACTOR
        float fObjectMaterialScale = 1.f;
        et->setData(Object::s_material_scale, &fObjectMaterialScale);
        if (fObjectMaterialScale != 0.f)
            fMaterialScale *= fObjectMaterialScale;
        float fObjectAOScale = 1.f;
        et->setData(Object::s_ao_scale, &fObjectAOScale);
        if (fObjectAOScale != 0.f)
            fAOScale *= fObjectAOScale;
        et->setData(Object::s_overlap_tolerant, &bOverlapTolerant);
//}} robobeg: 2019-10-25, MATERIAL SCALE FACTOR

        int motion_steps = 1;
        if (et->setData(Object::s_motion_steps, &motion_steps))
        {
            motion_steps = max(1, motion_steps);
            pObject->motion_steps = (2 << (motion_steps - 1)) + 1;
        }
    }
//{{ robobeg: 2019-10-25, MATERIAL SCALE FACTOR
    pObject->material_scale = fMaterialScale;
    pObject->ao_scale = fAOScale;
    pObject->overlap_tolerant = bOverlapTolerant;
//}} robobeg: 2019-10-25, MATERIAL SCALE FACTOR

//{{ azureheaven : 2019-01-21, Subdivision
	if (eSubdivisionType != Mesh::SUBDIVISION_NONE)
	{
        Mesh* pMesh = pBinding->m_pCyclesMesh;

		/* set subd params */
		bool bNewParam = false;
		if (!pMesh->subd_params) {
			pMesh->subd_params = new SubdParams(pMesh);
			bNewParam = true;
		}

		pMesh->subdivision_type = eSubdivisionType;
		SubdParams& sdparams = *pMesh->subd_params;

		if (bNewParam == true)
		{

            sdparams.dicing_rate = max(0.1f, dicing_rate * mContext->session_params.dicing_rate);
//{{ robobeg: 2019-05-13
            sdparams.offscreen_dicing_scale = mContext->session_params.offscreen_dicing_scale;
//}} robobeg: 2019-05-13
			sdparams.max_level = mContext->session_params.max_subdivisions;
            sdparams.objecttoworld = tfmCurrent;
#ifdef WITH_CYCLES_STANDALONE
            sdparams.camera = mContext->scene->camera;
#else  WITH_CYCLES_STANDALONE
            sdparams.camera = mContext->scene->dicing_camera;
#endif WITH_CYCLES_STANDALONE
		}
		else
		{
			sdparams.dicing_rate = min(sdparams.dicing_rate, max(0.1f, dicing_rate * mContext->session_params.dicing_rate));
		}
	}
//}} azureheaven : 2019-01-21, Subdivision

    return pObject;
}


//Object *ColladaDocumentImporter::create_camera_object(COLLADAFW::InstanceCamera *camera, Scene *sce)
//{
//	const COLLADAFW::UniqueId& cam_uid = camera->getInstanciatedObjectId();
//	if (uid_camera_map.find(cam_uid) == uid_camera_map.end()) {
//		// fprintf(stderr, "Couldn't find camera by UID.");
//		return NULL;
//	}
//
//	Object *ob = bc_add_object(sce, OB_CAMERA, NULL);
//	Camera *cam = uid_camera_map[cam_uid];
//	Camera *old_cam = (Camera *)ob->data;
//	ob->data = cam;
//	BKE_libblock_free_us(G.main, old_cam);
//	return ob;
//}
//
//Object *ColladaDocumentImporter::create_lamp_object(COLLADAFW::InstanceLight *lamp, Scene *sce)
//{
//	const COLLADAFW::UniqueId& lamp_uid = lamp->getInstanciatedObjectId();
//	if (uid_lamp_map.find(lamp_uid) == uid_lamp_map.end()) {
//		fprintf(stderr, "Couldn't find lamp by UID.");
//		return NULL;
//	}
//
//	Object *ob = bc_add_object(sce, OB_LAMP, NULL);
//	Lamp *la = uid_lamp_map[lamp_uid];
//	Lamp *old_lamp = (Lamp *)ob->data;
//	ob->data = la;
//	BKE_libblock_free_us(G.main, old_lamp);
//	return ob;
//}

//Object *ColladaDocumentImporter::create_instance_node(Object *source_ob, COLLADAFW::Node *source_node, COLLADAFW::Node *instance_node, Scene *sce, bool is_library_node)
//{
//	fprintf(stderr, "create <instance_node> under node id=%s from node id=%s", instance_node ? instance_node->getOriginalId().c_str() : NULL, source_node ? source_node->getOriginalId().c_str() : NULL);
//
//	Object *obn = BKE_object_copy(G.main, source_ob);
//	DAG_id_tag_update(&obn->id, OB_RECALC_OB | OB_RECALC_DATA | OB_RECALC_TIME);
//	BKE_scene_base_add(sce, obn);
//
//	if (instance_node) 
//    {
////{{ robobeg : 2017-11-07
//		//anim_importer.read_node_transform(instance_node, obn);
//        read_node_transform(instance_node, obn);
////}} robobeg : 2017-11-07
//		// if we also have a source_node (always ;), take its
//		// transformation matrix and apply it to the newly instantiated
//		// object to account for node hierarchy transforms in
//		// .dae
//		if (source_node) {
//			COLLADABU::Math::Matrix4 mat4 = source_node->getTransformationMatrix();
//			COLLADABU::Math::Matrix4 bmat4 = mat4.transpose(); // transpose to get blender row-major order
//			float mat[4][4];
//			for (int i = 0; i < 4; i++) {
//				for (int j = 0; j < 4; j++) {
//					mat[i][j] = bmat4[i][j];
//				}
//			}
//			// calc new matrix and apply
//			mul_m4_m4m4(obn->obmat, obn->obmat, mat);
//			BKE_object_apply_mat4(obn, obn->obmat, 0, 0);
//		}
//	}
//	else
//    {
////{{ robobeg : 2017-11-07
//		//anim_importer.read_node_transform(source_node, obn);
//        read_node_transform(source_node, obn);
////}} robobeg : 2017-11-07
//	}
//
//	/*DAG_relations_tag_update(CTX_data_main(mContext));*/
//
//	COLLADAFW::NodePointerArray &children = source_node->getChildNodes();
//	if (children.getCount()) {
//		for (unsigned int i = 0; i < children.getCount(); i++) {
//			COLLADAFW::Node *child_node = children[i];
//			const COLLADAFW::UniqueId& child_id = child_node->getUniqueId();
//			if (object_map.find(child_id) == object_map.end())
//				continue;
//			COLLADAFW::InstanceNodePointerArray &inodes = child_node->getInstanceNodes();
//			Object *new_child = NULL;
//			if (inodes.getCount())
//            { // \todo loop through instance nodes
//				const COLLADAFW::UniqueId& id = inodes[0]->getInstanciatedObjectId();
//				fprintf(stderr, "Doing %d child nodes", (int)m_map_Uid_Node.count(id));
//				new_child = create_instance_node(object_map.find(id)->second, m_map_Uid_Node[id], child_node, sce, is_library_node);
//			}
//			else {
//				new_child = create_instance_node(object_map.find(child_id)->second, child_node, NULL, sce, is_library_node);
//			}
//			bc_set_parent(new_child, obn, mContext, true);
//
//			if (is_library_node)
//				libnode_ob.push_back(new_child);
//		}
//	}
//
//	return obn;
//}

// to create constraints off node <extra> tags. Assumes only constraint data in
// current <extra> with blender profile.
//void ColladaDocumentImporter::create_constraints(ExtraTags *et, Object *ob)
//{
//	//if (et && et->isProfile("blender")) {
//	//	std::string name;
//	//	short* type = 0;
//	//	et->setData("type", type);
//	//	BKE_constraint_add_for_object(ob, "Test_con", *type);
//	//	
//	//}
//}


//{{ robobeg : 2017-11-08
//std::vector<Object *> *ColladaDocumentImporter::_create_scene_from_node(COLLADAFW::Node *node, COLLADAFW::Node *parent_node, Scene *sce, Object *par, bool is_library_node)

Joint*  ColladaDocumentImporter::_process_node_transforms(const COLLADAFW::Node *node, Transform& trCurrent, Joint* pParentJoint, Transform& trAccum)
{
    Joint* pJoint = nullptr;
    const float fAngularFactor = m_unitConverter.getAngularFactor();

    if (node->getTransformations().getCount() > 0)
    {
        //Transform trCurrent = m_transformReader.get_node_transform(node, &trParent);
        const COLLADAFW::Matrix* pColMatrix = nullptr;
        for (size_t i = 0; i < node->getTransformations().getCount(); i++)
        {
            const COLLADAFW::Transformation *pColTransform = node->getTransformations()[i];
            COLLADAFW::Transformation::TransformationType type = pColTransform->getTransformationType();
            if (type == COLLADAFW::Transformation::MATRIX)
            {
                pColMatrix = static_cast<const COLLADAFW::Matrix *>(pColTransform);
                break;
            }
        }
        if (pColMatrix != nullptr)
        {
            Transform tfm = m_unitConverter.convertMatrix4(pColMatrix->getMatrix());
            trCurrent = trCurrent * tfm;
            bool bAccumFlush = false;
            if (mContext->animation && pColMatrix->getAnimationList().isValid())
            {
                auto iterAnimList = m_map_Uid_AnimationList.find(pColMatrix->getAnimationList());
                if (m_map_Uid_AnimationList.size() == 1)
                    iterAnimList = m_map_Uid_AnimationList.begin();
                if (iterAnimList != m_map_Uid_AnimationList.end()
                    && iterAnimList->second
                    && iterAnimList->second->getAnimationBindings().getCount() > 0)
                {
                    const COLLADAFW::AnimationList* pColAnimList = iterAnimList->second;
                    const COLLADAFW::AnimationList::AnimationBindings& bindings = pColAnimList->getAnimationBindings();
                    size_t szNumBindings = bindings.getCount();
                    AniTransform aniTransform((pJoint != nullptr) ? trAccum : transform_identity(), tfm);
                    for (size_t i = 0; i < szNumBindings; i++)
                    {
                        auto iterAnim = m_map_Uid_Animation.find(bindings[i].animation);
                        if (m_map_Uid_Animation.size() == 1)
                            iterAnim = m_map_Uid_Animation.begin();
                        if (iterAnim == m_map_Uid_Animation.end() || iterAnim->second == nullptr)
                        {
                            mContext->report_collada_error("binded animation is not found");
                            continue;
                        }
                        if (false == (bindings[i].animationClass == COLLADAFW::AnimationList::MATRIX4X4
                            || bindings[i].animationClass == COLLADAFW::AnimationList::UNKNOWN_CLASS
                            && (iterAnim->second->get_dimension() == 12 || iterAnim->second->get_dimension() == 16)))

                        {
                            assert(0);
                            mContext->report_collada_error("binded animation is not supported by Matrix transformation");
                            continue;
                        }
                        if (iterAnim->second->is_hermite())
                        {
                            mContext->report_collada_error("HERMITE interpolation is not supported by Matrix transformation");
                            continue;
                        }
                        if (iterAnim->second->is_bspline())
                        {
                            mContext->report_collada_error("BSPLINE interpolation is not supported by Matrix transformation");
                            continue;
                        }
                        aniTransform.m_vecAniBindings.push_back(AniTransform::AniBinding(AniTransform::ANIMATION_MATRIX4X3, iterAnim->second, 1.f));
                    }
                    if (pJoint == nullptr)
                    {
                        pJoint = new Joint;
                        if (pParentJoint == nullptr)
                            mContext->scene->joints.push_back(std::make_pair(trAccum, pJoint));
                        else
                            pParentJoint->m_vecChildNodes.push_back(std::make_pair(trAccum, pJoint));
                    }
                    pJoint->m_vecAniTransform.push_back(std::move(aniTransform));
                    trAccum = transform_identity();
                    bAccumFlush = true;
                }
            }
            if (bAccumFlush == false)
            {
                trAccum = trAccum * tfm;
            }
        }
        else
        {
            Transform tfm;
            for (size_t i = 0; i < node->getTransformations().getCount(); i++)
            {
                const COLLADAFW::Transformation *pColTransform = node->getTransformations()[i];
                COLLADAFW::Transformation::TransformationType type = pColTransform->getTransformationType();
                switch (type)
                {
                case COLLADAFW::Transformation::MATRIX:
                    assert(0);
                    continue;
                case COLLADAFW::Transformation::TRANSLATE:
                {
                    const COLLADAFW::Translate* pColTranslate = static_cast<const COLLADAFW::Translate *>(pColTransform);
                    tfm = transform_translate(m_unitConverter.convertVector3(pColTranslate->getTranslation()));
                    trCurrent = trCurrent * tfm;
                    bool bAccumFlush = false;
                    if (mContext->animation && pColTranslate->getAnimationList().isValid())
                    {
                        auto iterAnimList = m_map_Uid_AnimationList.find(pColTranslate->getAnimationList());
                        if (m_map_Uid_AnimationList.size() == 1)
                            iterAnimList = m_map_Uid_AnimationList.begin();
                        if (iterAnimList != m_map_Uid_AnimationList.end()
                            && iterAnimList->second
                            && iterAnimList->second->getAnimationBindings().getCount() > 0)
                        {

                            const COLLADAFW::AnimationList* pColAnimList = iterAnimList->second;
                            const COLLADAFW::AnimationList::AnimationBindings& bindings = pColAnimList->getAnimationBindings();
                            size_t szNumBindings = bindings.getCount();
                            AniTransform aniTransform((pJoint != nullptr) ? trAccum : transform_identity(), tfm);
                            for (size_t i = 0; i < szNumBindings; i++)
                            {
                                auto iterAnim = m_map_Uid_Animation.find(bindings[i].animation);
                                if (m_map_Uid_Animation.size() == 1)
                                    iterAnim = m_map_Uid_Animation.begin();
                                if (iterAnim == m_map_Uid_Animation.end() || iterAnim->second == nullptr)
                                {
                                    mContext->report_collada_error("binded animation is not found");
                                    continue;
                                }
                                switch (bindings[i].animationClass)
                                {
                                case COLLADAFW::AnimationList::POSITION_X:
                                    if (iterAnim->second->get_dimension() != 1 )
                                    {
                                        assert(0);
                                        mContext->report_collada_error("binded animation is not supported by Translate transformation");
                                        continue;
                                    }
                                    aniTransform.m_vecAniBindings.push_back(AniTransform::AniBinding(AniTransform::ANIMATION_TRANSLATE_X, iterAnim->second, 1.f));
                                    break;
                                case COLLADAFW::AnimationList::POSITION_Y:
                                    if (iterAnim->second->get_dimension() != 1)
                                    {
                                        assert(0);
                                        mContext->report_collada_error("binded animation is not supported by Translate transformation");
                                        continue;
                                    }
                                    aniTransform.m_vecAniBindings.push_back(AniTransform::AniBinding(AniTransform::ANIMATION_TRANSLATE_Y, iterAnim->second, 1.f));
                                    break;
                                case COLLADAFW::AnimationList::POSITION_Z:
                                    if (iterAnim->second->get_dimension() != 1)
                                    {
                                        assert(0);
                                        mContext->report_collada_error("binded animation is not supported by Translate transformation");
                                        continue;
                                    }
                                    aniTransform.m_vecAniBindings.push_back(AniTransform::AniBinding(AniTransform::ANIMATION_TRANSLATE_Z, iterAnim->second, 1.f));
                                    break;
                                case COLLADAFW::AnimationList::POSITION_XYZ:
                                    if (iterAnim->second->get_dimension() != 3)
                                    {
                                        assert(0);
                                        mContext->report_collada_error("binded animation is not supported by Translate transformation");
                                        continue;
                                    }
                                    aniTransform.m_vecAniBindings.push_back(AniTransform::AniBinding(AniTransform::ANIMATION_TRANSLATE_XYZ, iterAnim->second, 1.f));
                                    break;
                                default:
                                    mContext->report_collada_error("binded animation is not supported type by Translate transformation");
                                    continue;
                                }
                            }
                            if (pJoint == nullptr)
                            {
                                pJoint = new Joint;
                                if (pParentJoint == nullptr)
                                    mContext->scene->joints.push_back(std::make_pair(trAccum, pJoint));
                                else
                                    pParentJoint->m_vecChildNodes.push_back(std::make_pair(trAccum, pJoint));
                            }
                            pJoint->m_vecAniTransform.push_back(std::move(aniTransform));
                            trAccum = transform_identity();
                            bAccumFlush = true;
                        }
                    }
                    if (bAccumFlush == false)
                    {
                        trAccum = trAccum * tfm;
                    }
                }
                break;
                case COLLADAFW::Transformation::ROTATE:
                {
                    const COLLADAFW::Rotate* pColRotate = static_cast<const COLLADAFW::Rotate *>(pColTransform);
                    float3 vAxis = m_unitConverter.convertVector3(pColRotate->getRotationAxis());
                    tfm = transform_rotate(pColRotate->getRotationAngle() * fAngularFactor, vAxis);
                    trCurrent = trCurrent * tfm;
                    bool bAccumFlush = false;
                    if (mContext->animation && pColRotate->getAnimationList().isValid())
                    {
                        auto iterAnimList = m_map_Uid_AnimationList.find(pColRotate->getAnimationList());
                        if (m_map_Uid_AnimationList.size() == 1)
                            iterAnimList = m_map_Uid_AnimationList.begin();
                        if (iterAnimList != m_map_Uid_AnimationList.end()
                            && iterAnimList->second
                            && iterAnimList->second->getAnimationBindings().getCount() > 0)
                        {
                            const COLLADAFW::AnimationList* pColAnimList = iterAnimList->second;
                            const COLLADAFW::AnimationList::AnimationBindings& bindings = pColAnimList->getAnimationBindings();
                            size_t szNumBindings = bindings.getCount();
                            AniTransform aniTransform((pJoint != nullptr) ? trAccum : transform_identity(), tfm, vAxis);
                            for (size_t i = 0; i < szNumBindings; i++)
                            {
                                auto iterAnim = m_map_Uid_Animation.find(bindings[i].animation);
                                if (m_map_Uid_Animation.size() == 1)
                                    iterAnim = m_map_Uid_Animation.begin();
                                if (iterAnim == m_map_Uid_Animation.end() || iterAnim->second == nullptr)
                                {
                                    mContext->report_collada_error("binded animation is not found");
                                    continue;
                                }
                                switch (bindings[i].animationClass)
                                {
                                case COLLADAFW::AnimationList::ANGLE:
                                    if (iterAnim->second->get_dimension() != 1)
                                    {
                                        assert(0);
                                        mContext->report_collada_error("binded animation is not supported by Rotation transformation");
                                        continue;
                                    }
                                    aniTransform.m_vecAniBindings.push_back(AniTransform::AniBinding(AniTransform::ANIMATION_ANGLE, iterAnim->second, fAngularFactor));
                                    break;
                                case COLLADAFW::AnimationList::AXISANGLE:
                                    if (iterAnim->second->get_dimension() != 4)
                                    {
                                        assert(0);
                                        mContext->report_collada_error("binded animation is not supported by Rotation transformation");
                                        continue;
                                    }
                                    if (iterAnim->second->is_hermite())
                                    {
                                        mContext->report_collada_error("HERMITE interpolation is not supported by AngleAxis Rotation transformation");
                                        continue;
                                    }
                                    if (iterAnim->second->is_bspline())
                                    {
                                        mContext->report_collada_error("BSPLINE interpolation is not supported by AngleAxis Rotation transformation");
                                        continue;
                                    }
                                    aniTransform.m_vecAniBindings.push_back(AniTransform::AniBinding(AniTransform::ANIMATION_AXISANGLE, iterAnim->second, fAngularFactor));
                                    break;
                                default:
                                    mContext->report_collada_error("binded animation is not supported type by Rotation transformation");
                                    continue;
                                }
                            }
                            if (pJoint == nullptr)
                            {
                                pJoint = new Joint;
                                if (pParentJoint == nullptr)
                                    mContext->scene->joints.push_back(std::make_pair(trAccum, pJoint));
                                else
                                    pParentJoint->m_vecChildNodes.push_back(std::make_pair(trAccum, pJoint));
                            }
                            pJoint->m_vecAniTransform.push_back(std::move(aniTransform));
                            trAccum = transform_identity();
                            bAccumFlush = true;
                        }
                    }
                    if (bAccumFlush == false)
                    {
                        trAccum = trAccum * tfm;
                    }
                }
                break;
                case COLLADAFW::Transformation::SCALE:
                {
                    const COLLADAFW::Scale* pColScale = static_cast<const COLLADAFW::Scale *>(pColTransform);
                    tfm = transform_scale(m_unitConverter.convertVector3(pColScale->getScale()));
                    trCurrent = trCurrent * tfm;
                    bool bAccumFlush = false;
                    if (mContext->animation && pColScale->getAnimationList().isValid())
                    {
                        auto iterAnimList = m_map_Uid_AnimationList.find(pColScale->getAnimationList());
                        if (m_map_Uid_AnimationList.size() == 1)
                            iterAnimList = m_map_Uid_AnimationList.begin();
                        if (iterAnimList != m_map_Uid_AnimationList.end()
                            && iterAnimList->second
                            && iterAnimList->second->getAnimationBindings().getCount() > 0)
                        {

                            const COLLADAFW::AnimationList* pColAnimList = iterAnimList->second;
                            const COLLADAFW::AnimationList::AnimationBindings& bindings = pColAnimList->getAnimationBindings();
                            size_t szNumBindings = bindings.getCount();
                            AniTransform aniTransform((pJoint != nullptr) ? trAccum : transform_identity(), tfm);
                            for (size_t i = 0; i < szNumBindings; i++)
                            {
                                auto iterAnim = m_map_Uid_Animation.find(bindings[i].animation);
                                if (m_map_Uid_Animation.size() == 1)
                                    iterAnim = m_map_Uid_Animation.begin();
                                if (iterAnim == m_map_Uid_Animation.end() || iterAnim->second == nullptr)
                                {
                                    mContext->report_collada_error("binded animation is not found");
                                    continue;
                                }
                                switch (bindings[i].animationClass)
                                {
                                case COLLADAFW::AnimationList::POSITION_X:
                                    if (iterAnim->second->get_dimension() != 1)
                                    {
                                        assert(0);
                                        mContext->report_collada_error("binded animation is not supported by Scale transformation");
                                        continue;
                                    }
                                    aniTransform.m_vecAniBindings.push_back(AniTransform::AniBinding(AniTransform::ANIMATION_SCALE_X, iterAnim->second, 1.f));
                                    break;
                                case COLLADAFW::AnimationList::POSITION_Y:
                                    if (iterAnim->second->get_dimension() != 1)
                                    {
                                        assert(0);
                                        mContext->report_collada_error("binded animation is not supported by Scale transformation");
                                        continue;
                                    }
                                    aniTransform.m_vecAniBindings.push_back(AniTransform::AniBinding(AniTransform::ANIMATION_SCALE_Y, iterAnim->second, 1.f));
                                    break;
                                case COLLADAFW::AnimationList::POSITION_Z:
                                    if (iterAnim->second->get_dimension() != 1)
                                    {
                                        assert(0);
                                        mContext->report_collada_error("binded animation is not supported by Scale transformation");
                                        continue;
                                    }
                                    aniTransform.m_vecAniBindings.push_back(AniTransform::AniBinding(AniTransform::ANIMATION_SCALE_Z, iterAnim->second, 1.f));
                                    break;
                                case COLLADAFW::AnimationList::POSITION_XYZ:
                                    if (iterAnim->second->get_dimension() != 3)
                                    {
                                        assert(0);
                                        mContext->report_collada_error("binded animation is not supported by Scale transformation");
                                        continue;
                                    }
                                    aniTransform.m_vecAniBindings.push_back(AniTransform::AniBinding(AniTransform::ANIMATION_SCALE_XYZ, iterAnim->second, 1.f));
                                    break;
                                default:
                                    mContext->report_collada_error("binded animation is not supported type by Scale transformation");
                                    continue;
                                }
                            }
                            if (pJoint == nullptr)
                            {
                                pJoint = new Joint;
                                if (pParentJoint == nullptr)
                                    mContext->scene->joints.push_back(std::make_pair(trAccum, pJoint));
                                else
                                    pParentJoint->m_vecChildNodes.push_back(std::make_pair(trAccum, pJoint));
                            }
                            pJoint->m_vecAniTransform.push_back(std::move(aniTransform));
                            trAccum = transform_identity();
                            bAccumFlush = true;
                        }
                    }
                    if (bAccumFlush == false)
                    {
                        trAccum = trAccum * tfm;
                    }
                }
                break;
                case COLLADAFW::Transformation::LOOKAT:
                {
                    const COLLADAFW::Lookat* pColLookat = static_cast<const COLLADAFW::Lookat *>(pColTransform);
                    tfm = transform_lookat(m_unitConverter.convertVector3(pColLookat->getEyePosition()),
                        m_unitConverter.convertVector3(pColLookat->getInterestPointPosition()),
                        m_unitConverter.convertVector3(pColLookat->getUpAxisDirection()));
                    trCurrent = trCurrent * tfm;
                    bool bAccumFlush = false;
                    if (mContext->animation && pColLookat->getAnimationList().isValid())
                    {
                        auto iterAnimList = m_map_Uid_AnimationList.find(pColLookat->getAnimationList());
                        if (m_map_Uid_AnimationList.size() == 1)
                            iterAnimList = m_map_Uid_AnimationList.begin();
                        if (iterAnimList != m_map_Uid_AnimationList.end()
                            && iterAnimList->second
                            && iterAnimList->second->getAnimationBindings().getCount() > 0)
                        {

                            const COLLADAFW::AnimationList* pColAnimList = iterAnimList->second;
                            const COLLADAFW::AnimationList::AnimationBindings& bindings = pColAnimList->getAnimationBindings();
                            size_t szNumBindings = bindings.getCount();
                            AniTransform aniTransform((pJoint != nullptr) ? trAccum : transform_identity(), tfm);
                            for (size_t i = 0; i < szNumBindings; i++)
                            {
                                auto iterAnim = m_map_Uid_Animation.find(bindings[i].animation);
                                if (m_map_Uid_Animation.size() == 1)
                                    iterAnim = m_map_Uid_Animation.begin();
                                if (iterAnim == m_map_Uid_Animation.end() || iterAnim->second == nullptr)
                                {
                                    mContext->report_collada_error("binded animation is not found");
                                    continue;
                                }
                                if (bindings[i].animationClass != COLLADAFW::AnimationList::UNKNOWN_CLASS
                                    || iterAnim->second->get_dimension() != 9)
                                {
                                    mContext->report_collada_error("binded animation is not supported type by LookAt transformation");
                                    continue;
                                }
                                aniTransform.m_vecAniBindings.push_back(AniTransform::AniBinding(AniTransform::ANIMATION_LOOKAT, iterAnim->second, 1.f));
                            }
                            if (pJoint == nullptr)
                            {
                                pJoint = new Joint;
                                if (pParentJoint == nullptr)
                                    mContext->scene->joints.push_back(std::make_pair(trAccum, pJoint));
                                else
                                    pParentJoint->m_vecChildNodes.push_back(std::make_pair(trAccum, pJoint));
                            }
                            pJoint->m_vecAniTransform.push_back(std::move(aniTransform));
                            trAccum = transform_identity();
                            bAccumFlush = true;
                        }
                    }
                    if (bAccumFlush == false)
                    {
                        trAccum = trAccum * tfm;
                    }
                }
                break;
                default:
                    //case COLLADAFW::Transformation::SKEW:
                    mContext->report_collada_error("LOOKAT and SKEW transformations are not supported yet.\n");
                    continue;
                }
            }
        }
    }

    return pJoint;
}


void    ColladaDocumentImporter::_create_scene_from_node(const COLLADAFW::Node *node, const Transform& trParent, Joint* pParentJoint, Transform trAccum)
//}} robobeg : 2017-11-08
{
    assert(node != nullptr);
    if (node == nullptr)
        return;

    bool is_joint = node->getType() == COLLADAFW::Node::JOINT;
    Joint* pJoint = nullptr;

    m_map_Uid_Node.emplace(node->getUniqueId(), node);

    Transform trCurrent = trParent;
    pJoint = _process_node_transforms(node, trCurrent, pParentJoint, trAccum);

    if (const ExtraTags *et = findExtraTags(node->getUniqueId()))
    {
        bool bData = false;
        if (const ExtraTags::ExtraTag* pTag = et->setData(Joint::s_visible, &bData))
        {
            if (pJoint != nullptr)
            {
                pJoint->visible = bData;
            }
            else
            {
                pJoint = new Joint;
                pJoint->visible = bData;
                if (pParentJoint == nullptr)
                    mContext->scene->joints.push_back(std::make_pair(trAccum, pJoint));
                else
                    pParentJoint->m_vecChildNodes.push_back(std::make_pair(trAccum, pJoint));
                trAccum = transform_identity();
            }

            if (mContext->animation == true)
            {
                vector<AniProperty> vecAni;
                _bind_extra_property_animation(vecAni, Joint::s_visible, 1.f, bc_get_dae_name(node), node->getUniqueId(), *pTag);
                if (vecAni.empty() == false)
                {
                    AniEntity* pAniEntity = new AniEntity(pJoint, std::move(vecAni));
                    mContext->scene->anientities.push_back(pAniEntity);
                }
            }
        }
    }

//{{ azureheaven: 20190228, spot control
	std::string id = node->getOriginalId();
	std::string name = _restore_escaped_string(node->getName());

    if (mContext->strNodeIdToHide.empty() == false && mContext->strNodeIdToHide == id)
	{
		if (pJoint != nullptr)
		{
			pJoint->visible = false;
		}
		else
		{
			pJoint = new Joint;
			pJoint->visible = false;
			if (pParentJoint == nullptr)
				mContext->scene->joints.push_back(std::make_pair(trAccum, pJoint));
			else
				pParentJoint->m_vecChildNodes.push_back(std::make_pair(trAccum, pJoint));
			trAccum = transform_identity();
		}
	}
//}} azureheaven: 20190228, spot control

    if (pJoint == nullptr)
        pJoint = pParentJoint;
	
//{{ azureheaven: 20190228, spot control
    //std::string id = node->getOriginalId();
    //std::string name = _restore_escaped_string(node->getName());
//}} azureheaven: 20190228, spot control

    // if node has child nodes write them
    const COLLADAFW::NodePointerArray &child_nodes = node->getChildNodes();

    {
        const COLLADAFW::InstanceGeometryPointerArray &geom = node->getInstanceGeometries();
        const COLLADAFW::InstanceCameraPointerArray &camera = node->getInstanceCameras();
        const COLLADAFW::InstanceLightPointerArray &lamp = node->getInstanceLights();
        //COLLADAFW::InstanceControllerPointerArray &controller = node->getInstanceControllers();
        const COLLADAFW::InstanceNodePointerArray &inst_node = node->getInstanceNodes();
        size_t geom_done = 0;
        size_t camera_done = 0;
        size_t lamp_done = 0;
        //size_t controller_done = 0;
        size_t inst_done = 0;

        // XXX linking object with the first <instance_geometry>, though a node may have more of them...
        // maybe join multiple <instance_...> meshes into 1, and link object with it? not sure...
        // <instance_geometry>
		
        if ( ( mContext->uResourceImportFlags & RESOURCE_IMPORT_COLLADA_CAMERA ) != 0 )
        {
            while (camera_done < camera.getCount())
            {
                std::string strRestoredCameraName = _restore_escaped_string(camera[camera_done]->getName());

                if (mContext->strActiveCamera.empty() == true
                    || mContext->strActiveCamera == strRestoredCameraName
                    || mContext->strActiveCamera == name)
                {
                    Camera* pCamera = _create_camera(camera[camera_done], node, trCurrent);
                    if (pCamera != nullptr && pJoint != nullptr)
                        pJoint->m_vecChildNodes.push_back(std::make_pair(trAccum, pCamera));
                }

                ++camera_done;
            }
        }
        if ( ( mContext->uResourceImportFlags & RESOURCE_IMPORT_COLLADA_OBJECT ) != 0 )
        {
            while (geom_done < geom.getCount())
            {
                Object* pObject = _create_mesh_object(geom[geom_done], node, name, trCurrent);
                if (pObject != nullptr && pJoint != nullptr)
                    pJoint->m_vecChildNodes.push_back(std::make_pair(trAccum, pObject));
                /*m_meshImporter._create_mesh_object(node, geom[geom_done], uid_material_map, material_texture_mapping_map);*/
                ++geom_done;
            }
        }
        if ( ( mContext->uResourceImportFlags >= RESOURCE_IMPORT_COLLADA_LIGHT) != 0 )
        {
            while (lamp_done < lamp.getCount())
            {
                Light* pLight = _create_light(lamp[lamp_done], node, trCurrent);
//{{ robobeg: 2018-08-12
                if ( pLight != nullptr )
                {
                    if (pLight->dummy != nullptr )
                    {
                        if (pJoint == nullptr)
                        {
                            pJoint = new Joint;
                            if (pParentJoint == nullptr)
                                mContext->scene->joints.push_back(std::make_pair(trAccum, pJoint));
                            else
                                pParentJoint->m_vecChildNodes.push_back(std::make_pair(trAccum, pJoint));
                        }
                        trAccum = transform_identity();
                    }
                    if ( pJoint != nullptr )
                        pJoint->m_vecChildNodes.push_back(std::make_pair(trAccum, pLight));
                }
//}} robobeg: 2018-08-12
                ++lamp_done;
            }
        }
        //while (controller_done < controller.getCount()) 
        //      {
        //COLLADAFW::InstanceGeometry *geom = (COLLADAFW::InstanceGeometry *)controller[controller_done];
        //ob = m_meshImporter.create_mesh_object(node, geom, true, uid_material_map, material_texture_mapping_map);
        //if (ob == NULL) {
        //	_report_unknown_reference(*node, "instance_controller");
        //}
        //else {
        //	objects_done->push_back(ob);
        //	if (parent_node == NULL) {
        //		root_objects->push_back(ob);
        //	}
        //}
        //	++controller_done;
        //}
        //controller_done = controller.getCount();
        // XXX instance_node is not supported yet
        while (inst_done < inst_node.getCount())
        {
            const COLLADAFW::UniqueId& node_id = inst_node[inst_done]->getInstanciatedObjectId();
            auto iter = m_map_Uid_Node.find(node_id);
            if (m_map_Uid_Node.size() == 1)
                iter = m_map_Uid_Node.begin();
            //if (object_map.find(node_id) == object_map.end()) 
            if (iter == m_map_Uid_Node.end())
            {
                mContext->report_collada_error(string_printf("Cannot find object for node referenced by <instance_node name=\"%s\">.", inst_node[inst_done]->getName().c_str()));
            }
            else
            {
                _create_scene_from_node(iter->second, trCurrent, pJoint, trAccum);
            }
            ++inst_done;

            //read_transform = false;
        }


    }


    for (unsigned int i = 0; i < child_nodes.getCount(); i++)
    {
        _create_scene_from_node(child_nodes[i], trCurrent, pJoint, trAccum);
    }
}




// this function is called only for animations that pass COLLADAFW::validate
bool ColladaDocumentImporter::writeAnimation(const COLLADAFW::Animation *anim)
{
    //if (mImportStage != General)
    //	return true;
    //return anim_importer.write_animation(anim);
    if (!mContext->animation)
        return true;


    assert(anim != nullptr);
    if (anim == nullptr)
        return true;
    {
        auto iter = m_map_Uid_Animation.find(anim->getUniqueId());
        if (iter != m_map_Uid_Animation.end())
        {
            _report_duplicated_reference(anim, bc_get_dae_name(anim));
            return true;
        }
    }

    if (anim->getAnimationType() != COLLADAFW::Animation::ANIMATION_CURVE)
    {
        mContext->report_collada_error("FORMULA animation type is not supported yet");
        return true;
    }

    const COLLADAFW::AnimationCurve *curve = (const COLLADAFW::AnimationCurve *)anim;
    if (curve->getInPhysicalDimension() != COLLADAFW::PHYSICAL_DIMENSION_TIME)
    {
        mContext->report_collada_error("Inputs physical dimension is not time.");
        return true;
    }

    bool bTangents = false;
    COLLADAFW::AnimationCurve::InterpolationType interp = curve->getInterpolationType();
    switch (interp)
    {
    case COLLADAFW::AnimationCurve::INTERPOLATION_LINEAR:
    case COLLADAFW::AnimationCurve::INTERPOLATION_STEP:
    case COLLADAFW::AnimationCurve::INTERPOLATION_BSPLINE:
        break;
    case COLLADAFW::AnimationCurve::INTERPOLATION_BEZIER:
    case COLLADAFW::AnimationCurve::INTERPOLATION_HERMITE:
        bTangents = true;
        break;
    case COLLADAFW::AnimationCurve::INTERPOLATION_MIXED:
        break;
    default:
        mContext->report_collada_error("The anim interpolation type is not supported yet");
        return true;

    }
    size_t szDimension = curve->getOutDimension();
    if (szDimension == 0)
    {
        mContext->report_collada_error("Zero out dimension");
        return true;
    }
    size_t szNumKeys = curve->getKeyCount();
    if (szNumKeys == 0)
    {
        mContext->report_collada_error("Zero key count");
        return true;
    }

    const COLLADAFW::AnimationCurve::InterpolationTypeArray& interpType = curve->getInterpolationTypes();
    if (interp == COLLADAFW::AnimationCurve::INTERPOLATION_MIXED)
    {
        size_t szMinSize = min(szNumKeys, interpType.getCount());
        for (size_t i = 0; i < szMinSize; i++)
        {
            switch (interpType[i])
            {
            case  COLLADAFW::AnimationCurve::INTERPOLATION_LINEAR:
            case COLLADAFW::AnimationCurve::INTERPOLATION_STEP:
            case COLLADAFW::AnimationCurve::INTERPOLATION_BSPLINE:
                break;
            case COLLADAFW::AnimationCurve::INTERPOLATION_BEZIER:
            case COLLADAFW::AnimationCurve::INTERPOLATION_HERMITE:
                bTangents = true;
                break;
            default:
                mContext->report_collada_error("The anim interpolation type is not supported yet");
                return true;
            }
        }
    }

    const COLLADAFW::FloatOrDoubleArray& input = curve->getInputValues();
    const COLLADAFW::FloatOrDoubleArray& output = curve->getOutputValues();
    const COLLADAFW::FloatOrDoubleArray& intan = curve->getInTangentValues();
    const COLLADAFW::FloatOrDoubleArray& outtan = curve->getOutTangentValues();

    Animation* pAnimation = new Animation;
    pAnimation->m_szDimension = szDimension;
    pAnimation->m_vecfInput.resize(szNumKeys);
    pAnimation->m_vecfOutputs.resize(szNumKeys*szDimension);
    bool bDegenerate = false;
    if (bTangents)
    {
        pAnimation->m_vecfInTangents.resize(szNumKeys*szDimension);
        pAnimation->m_vecfOutTangents.resize(szNumKeys*szDimension);
        if (intan.getValuesCount() < szNumKeys*szDimension * 2
            || outtan.getValuesCount() < szNumKeys*szDimension * 2)
            bDegenerate = true;
    }
    switch (interp)
    {
    case COLLADAFW::AnimationCurve::INTERPOLATION_LINEAR:
        pAnimation->m_eInterpolationType = Animation::INTERPOLATION_LINEAR;
        break;
    case COLLADAFW::AnimationCurve::INTERPOLATION_STEP:
        pAnimation->m_eInterpolationType = Animation::INTERPOLATION_STEP;
        break;
    case COLLADAFW::AnimationCurve::INTERPOLATION_BSPLINE:
        pAnimation->m_eInterpolationType = Animation::INTERPOLATION_BSPLINE;
        break;
    case COLLADAFW::AnimationCurve::INTERPOLATION_BEZIER:
    case COLLADAFW::AnimationCurve::INTERPOLATION_HERMITE:
        pAnimation->m_eInterpolationType = (interp == COLLADAFW::AnimationCurve::INTERPOLATION_BEZIER)
            ? Animation::INTERPOLATION_BEZIER
            : Animation::INTERPOLATION_HERMITE;
        break;
    case COLLADAFW::AnimationCurve::INTERPOLATION_MIXED:
        {
            pAnimation->m_eInterpolationType = Animation::INTERPOLATION_MIXED;
            pAnimation->m_veceInterpolationType.resize(szNumKeys, Animation::INTERPOLATION_LINEAR);
            size_t szMinSize = min(szNumKeys, interpType.getCount());
            size_t i = 0;
            for (; i < szMinSize; i++)
            {
                switch (interpType[i])
                {
                case  COLLADAFW::AnimationCurve::INTERPOLATION_LINEAR:
                    pAnimation->m_veceInterpolationType[i] = Animation::INTERPOLATION_LINEAR;
                    break;
                case COLLADAFW::AnimationCurve::INTERPOLATION_STEP:
                    pAnimation->m_veceInterpolationType[i] = Animation::INTERPOLATION_STEP;
                    break;
                case COLLADAFW::AnimationCurve::INTERPOLATION_BEZIER:
                    pAnimation->m_veceInterpolationType[i] = Animation::INTERPOLATION_BEZIER;
                    break;
                case COLLADAFW::AnimationCurve::INTERPOLATION_HERMITE:
                    pAnimation->m_veceInterpolationType[i] = Animation::INTERPOLATION_HERMITE;
                    break;
                case COLLADAFW::AnimationCurve::INTERPOLATION_BSPLINE:
                    pAnimation->m_veceInterpolationType[i] = Animation::INTERPOLATION_BSPLINE;
                    break;
                default:
                    assert(0);
                    break;
                }
            }
            for (; i < szNumKeys; i++)
            {
                pAnimation->m_veceInterpolationType[i] = pAnimation->m_veceInterpolationType.back();
            }
        }
        break;
    default:
        assert(0);
        pAnimation->m_eInterpolationType = Animation::INTERPOLATION_LINEAR;
        break;
    }
    for (size_t i = 0; i < szNumKeys; i++)
    {
        pAnimation->m_vecfInput[i] = _get_float(input, i);
        for (size_t j = 0; j < szDimension; j++)
        {
            pAnimation->m_vecfOutputs[szDimension*i + j] = _get_float(output, szDimension*i + j);
            if (bTangents == true )
            {
                if (bDegenerate == true)
                {
                    pAnimation->m_vecfInTangents[szDimension*i + j] = _get_float(intan, szDimension*i + j);
                    pAnimation->m_vecfOutTangents[szDimension*i + j] = _get_float(outtan, szDimension*i + j);
                }
                else
                {
                    pAnimation->m_vecfInTangents[szDimension*i + j] = _get_float(intan, (szDimension*i + j) * 2 + 1);
                    pAnimation->m_vecfOutTangents[szDimension*i + j] = _get_float(outtan, (szDimension*i + j) * 2 + 1);
                }
            }
        }
    }

    mContext->scene->animations.push_back(pAnimation);
    m_map_Uid_Animation.emplace(anim->getUniqueId(), pAnimation);
    return true;
}

//
//// called on post-process stage after writeVisualScenes
bool ColladaDocumentImporter::writeAnimationList(const COLLADAFW::AnimationList *animationList)
{
    //if (mImportStage != General)
    //	return true;

    if (!mContext->animation)
        return true;

    if (animationList == nullptr)
        return true;

    m_map_Uid_AnimationList.emplace(animationList->getUniqueId(), animationList);
    return true;
}

/** When this method is called, the writer must write the skin controller data.
* \return The writer should return true, if writing succeeded, false otherwise.*/
bool ColladaDocumentImporter::writeSkinControllerData(const COLLADAFW::SkinControllerData *skin)
{
    //return armature_importer.write_skin_controller_data(skin);
    return true;
}

// this is called on postprocess, before writeVisualScenes
bool ColladaDocumentImporter::writeController(const COLLADAFW::Controller *controller)
{
    //if (mImportStage != General)
    //	return true;

    //return armature_importer.write_controller(controller);
    return true;
}

bool ColladaDocumentImporter::writeFormulas(const COLLADAFW::Formulas *formulas)
{
    return true;
}

bool ColladaDocumentImporter::writeKinematicsScene(const COLLADAFW::KinematicsScene *kinematicsScene)
{
    return true;
}

const ExtraTags*     ColladaDocumentImporter::findExtraTags(const COLLADAFW::UniqueId &uid)
{
    auto iter = m_map_Uid_ExtraTags.find(uid);
    if (iter != m_map_Uid_ExtraTags.end())
        return &iter->second;
    return nullptr;
}

ExtraTags *ColladaDocumentImporter::getExtraTags(const COLLADAFW::UniqueId &uid)
{
    //   if (m_map_Uid_ExtraTags.find(uid.toAscii()) == uid_tags_map.end()) {
    //	return NULL;
    //}
    //return uid_tags_map[uid.toAscii()];
    auto iter = m_map_Uid_ExtraTags.find(uid);
    if (iter != m_map_Uid_ExtraTags.end())
        return &iter->second;

    auto pii = m_map_Uid_ExtraTags.emplace(uid, ExtraTags());
    return &pii.first->second;
}


/** When this method is called, the writer must write the image.
* \return The writer should return true, if writing succeeded, false otherwise.*/
bool ColladaDocumentImporter::writeImage(const COLLADAFW::Image *image)
{
    //if (mImportStage != General)
    //	return true;

    if (image == nullptr)
        return false;

    const COLLADABU::URI& uri = image->getImageURI();
    std::string strOrgPath = uri.toNativePath();
    if (uri.getFragment().empty() == false)
    {
        strOrgPath += "#";
        strOrgPath += uri.getFragment();
    }
    std::string strImagePath = path_standardized_join(this->import_settings->pathbase, strOrgPath);
    if (strImagePath.empty() == true)
    {
        strImagePath = path_standardized_join(this->import_settings->exebase, strOrgPath);
        if (strImagePath.empty() == true )
        {
            mContext->report_collada_warning(string_printf("The Image file '%s' is not found."
                , strOrgPath.c_str()));
            strImagePath = "$undefined$";
        }
    }

    auto pii = m_map_Uid_Image.emplace(image->getUniqueId(), strImagePath);
    if (pii.second == false)
    {
        mContext->report_collada_error(string_printf("image '%s(%s)' is duplicated."
            , strOrgPath.c_str()
            , image->getUniqueId().toAscii().c_str()));
        return true;
    }
    auto pii2 = m_map_id_image.emplace(image->getOriginalId(), image->getUniqueId());
    assert(pii2.second == true);
    //this->uid_image_map[image->getUniqueId()] = workpath;

    return true;
}

/** When this method is called, the writer must write the effect.
* \return The writer should return true, if writing succeeded, false otherwise.*/
bool ColladaDocumentImporter::writeEffect(const COLLADAFW::Effect *effect)
{
    if (effect == nullptr)
        return true;

    auto pii = m_map_Uid_Effect.emplace(effect->getUniqueId(), effect);
    if (pii.second == false)
    {
        _report_duplicated_reference(effect, bc_get_dae_name(effect));
        return true;
    }

    return true;
}



/** When this method is called, the writer must write the material.
* \return The writer should return true, if writing succeeded, false otherwise.*/
bool ColladaDocumentImporter::writeMaterial(const COLLADAFW::Material *cmat)
{
    if (cmat == nullptr)
        return true;


    MaterialInfo info;
    info.m_strMateriaName = _restore_escaped_string(bc_get_dae_name(cmat));
    info.m_uidEffect = cmat->getInstantiatedEffect();

    m_map_Uid_Material.emplace(cmat->getUniqueId(), std::move(info));

    return true;

    ////if (mImportStage != General)
    ////	return true;

    //const std::string& str_mat_id = cmat->getName().size() ? cmat->getName() : cmat->getOriginalId();
    ////Material *ma = BKE_material_add(G.main, (char *)str_mat_id.c_str());
    //Shader* shader = new Shader;
    //shader->name = str_mat_id.c_str();

    //this->uid_effect_map[cmat->getInstantiatedEffect()] = shader;
    //this->uid_material_map[cmat->getUniqueId()] = shader;

    //return true;
}


bool            ColladaDocumentImporter::MaterialBinding::operator == (const MaterialBinding& rhs_) const
{
    size_t size1 = m_vecBinding.size();
    size_t size2 = rhs_.m_vecBinding.size();
    if (size1 != size2)
        return false;

    for (size_t i = 0; i < size1; i++)
    {
        const COLLADAFW::UniqueId& id1 = m_vecBinding[i];
        const COLLADAFW::UniqueId& id2 = rhs_.m_vecBinding[i];
        if (id1 != id2)
            return false;
    }
    return true;
}

bool            ColladaDocumentImporter::MaterialBinding::operator < (const MaterialBinding& rhs_) const
{
    size_t size1 = m_vecBinding.size();
    size_t size2 = rhs_.m_vecBinding.size();
    if (size1 < size2)
        return true;
    if (size1 == size2)
    {
        for (size_t i = 0; i < size1; i++)
        {
            const COLLADAFW::UniqueId& id1 = m_vecBinding[i];
            const COLLADAFW::UniqueId& id2 = rhs_.m_vecBinding[i];
            if (id1 < id2)
                return true;
            else if (id1 > id2)
                return false;
        }
    }
    return false;
}


/** When this method is called, the writer must write the geometry.
* \return The writer should return true, if writing succeeded, false otherwise.*/
bool ColladaDocumentImporter::writeGeometry(const COLLADAFW::Geometry *geom)
{
    //if (mImportStage != General)
    //	return true;
    if (geom == nullptr)
        return true;

    if (geom->getType() != COLLADAFW::Geometry::GEO_TYPE_MESH)
    {
        // TODO: report warning
        mContext->report_collada_error(string_printf("Mesh type %s is not supported", bc_geomTypeToStr(geom->getType())));
        return true;
    }

    COLLADAFW::Mesh *mesh = (COLLADAFW::Mesh *)geom;
    MeshInfo info;
//{{ azureheaven : 2019-01-21, Subdivision
    //info.m_pCyclesMesh = _register_mesh(mesh, info.m_mapMaterialIdIndex);
    //if (!info.m_pCyclesMesh)
    //{
    //    mContext->report_collada_error(string_printf("invalid mesh '%s'", bc_get_dae_name(mesh).c_str()));
    //    return true;
    //}
	bool bRet = _register_mesh(info, mesh);
    if (!bRet)
    {
        mContext->report_collada_error(string_printf("invalid mesh '%s'", bc_get_dae_name(mesh).c_str()));
        return true;
    }
//}} azureheaven : 2019-01-21, Subdivision

    auto pii = m_map_Uid_Mesh.emplace(mesh->getUniqueId(), std::move(info));
    if (pii.second == false)
    {
        _report_duplicated_reference(mesh, bc_get_dae_name(mesh));
        return true;
    }

    //return m_meshImporter.write_geometry(geom);
    return true;
}


/** When this method is called, the writer must write the camera.
* \return The writer should return true, if writing succeeded, false otherwise.*/

bool ColladaDocumentImporter::writeCamera(const COLLADAFW::Camera *camera)
{
    if (mContext->bCameraSetted)
        return true;

    if (camera == nullptr)
        return true;

    CameraInfo info;
    bool bRet = _register_camera(info, camera);
    if (bRet == false )
    {
        mContext->report_collada_error(string_printf("invalid camera '%s'", bc_get_dae_name(camera).c_str()));
        return true;
    }

    auto pii = m_map_Uid_Camera.emplace(camera->getUniqueId(), std::move(info));
    if (pii.second == false)
    {
        _report_duplicated_reference(camera, bc_get_dae_name(camera));
        return true;
    }

    return true;
}


/** When this method is called, the writer must write the light.
* \return The writer should return true, if writing succeeded, false otherwise.*/

bool ColladaDocumentImporter::writeLight(const COLLADAFW::Light *light)
{
    if (light == nullptr)
        return true;

    LightInfo info;
    bool bRet = _register_light(info, light);
    if (bRet == false )
    {
        mContext->report_collada_error(string_printf("invalid light '%s'", bc_get_dae_name(light).c_str()));
        return true;
    }

    auto pii = m_map_Uid_Light.emplace(light->getUniqueId(), std::move(info));
    if (pii.second == false)
    {
        _report_duplicated_reference(light, bc_get_dae_name(light));
        return true;
    }

    return true;
}


void ColladaDocumentImporter::_write_node_library(const COLLADAFW::Node* node)
{
    bool is_joint = node->getType() == COLLADAFW::Node::JOINT;
    assert(is_joint == false);
    if (is_joint == true)
        return;

    //std::string id = node->getOriginalId();
    //std::string name = node->getName();

    auto pii = m_map_Uid_Node.emplace(node->getUniqueId(), node);
    if (pii.second == false)
    {
        _report_duplicated_reference(node, bc_get_dae_name(node));
        return;
    }

    //const COLLADAFW::InstanceGeometryPointerArray &geom = node->getInstanceGeometries();
    //size_t geom_done = 0;
    //while (geom_done < geom.getCount())
    //{
    //    _prepare_mesh_material_binding(geom[geom_done], node);
    //    ++geom_done;
    //}


    // if node has child nodes write them
    const COLLADAFW::NodePointerArray &child_nodes = node->getChildNodes();
    for (unsigned int i = 0; i < child_nodes.getCount(); i++)
    {
        _write_node_library( child_nodes[i]);
    }
}


/** When this method is called, the writer must handle all nodes contained in the
* library nodes.
* \return The writer should return true, if writing succeeded, false otherwise.*/
bool ColladaDocumentImporter::writeLibraryNodes(const COLLADAFW::LibraryNodes *libraryNodes)
{
    //if (mImportStage != General)
    //	return true;

    //Scene *sce = CTX_data_scene(mContext);

    const COLLADAFW::NodePointerArray& nodes = libraryNodes->getNodes();

    for (unsigned int i = 0; i < nodes.getCount(); i++)
    {
        //std::vector<Object *> *child_objects;
        ////child_objects = _create_scene_from_node(nodes[i], NULL, sce, NULL, true);
        //      child_objects = _create_scene_from_node(nodes[i], NULL, NULL, true);
        //      if (child_objects != nullptr )
        //    delete child_objects;
        _write_node_library(nodes[i]);
    }

    return true;
}


/** When this method is called, the writer must write the entire visual scene.
 *  Return The writer should return true, if writing succeeded, false otherwise. */
bool ColladaDocumentImporter::writeVisualScene(const COLLADAFW::VisualScene *visualScene)
{
	//if (mImportStage != General)
	//	return true;

	// this method called on post process after writeGeometry, writeMaterial, etc.

	// for each <node> in <visual_scene>:
	// create an Object
	// if Mesh (previously created in writeGeometry) to which <node> corresponds exists, link Object with that mesh

	// update: since we cannot link a Mesh with Object in
	// writeGeometry because <geometry> does not reference <node>,
	// we link Objects with Meshes here

	//vscenes.push_back(visualScene);

    auto pii = m_map_Uid_VisualScene.emplace(visualScene->getUniqueId(), visualScene);
    if (pii.second == false)
    {
        _report_duplicated_reference(visualScene, visualScene->getName());
        return true;
    }

    m_map_Uid_VisualScene[visualScene->getUniqueId()] = visualScene;
	
	return true;
}


/** When this method is called, the writer must write the scene.
* \return The writer should return true, if writing succeeded, false otherwise.*/
bool ColladaDocumentImporter::writeScene(const COLLADAFW::Scene *scene)
{
    if (scene == nullptr)
        return true;

    // XXX could store the scene id, but do nothing for now
    if (scene->getInstanceVisualScene() == nullptr)
    {
        mContext->report_collada_error(string_printf("scene \"%s\": InstanceVisualScene is not defined"
            , scene->getUniqueId().toAscii().c_str()));
        return true;
    }
    else
    {
        if (m_uidColVisualScene.isValid() == true )
        {
            _report_duplicated_reference(scene->getInstanceVisualScene()
                , scene->getInstanceVisualScene()->getName() );
            return true;
        }
        m_uidColVisualScene = scene->getInstanceVisualScene()->getInstanciatedObjectId();
        if (m_uidColVisualScene.isValid() == false )
        {
            _report_unknown_reference(scene->getInstanceVisualScene(), scene->getInstanceVisualScene()->getName());
            return true;
        }
    }

    return true;
}



// create mtex, create texture, set texture image
//MTex *ColladaDocumentImporter::create_texture(COLLADAFW::EffectCommon *ef, COLLADAFW::Texture &ctex, Material *ma,
//                                       int i, TexIndexTextureArrayMap &texindex_texarray_map)
//{
//	COLLADAFW::SamplerPointerArray& samp_array = ef->getSamplerPointerArray();
//	COLLADAFW::Sampler *sampler = samp_array[ctex.getSamplerId()];
//		
//	const COLLADAFW::UniqueId& ima_uid = sampler->getSourceImage();
//	
//	if (uid_image_map.find(ima_uid) == uid_image_map.end()) 
//    {
//		fprintf(stderr, "Couldn't find an image by UID.");
//        mContext->bError = true;
//		return NULL;
//	}
//	
//	ma->mtex[i] = BKE_texture_mtex_add();
//	ma->mtex[i]->texco = TEXCO_UV;
//    ma->mtex[i]->tex = BKE_texture_add(G.main, "Texture");
//	ma->mtex[i]->tex->type = TEX_IMAGE;
//	ma->mtex[i]->tex->ima = uid_image_map[ima_uid];
//	
//	texindex_texarray_map[ctex.getTextureMapId()].push_back(ma->mtex[i]);
//	
//	return ma->mtex[i];
//}

//void ColladaDocumentImporter::write_profile_COMMON(COLLADAFW::EffectCommon *ef, Material *ma)
//{
//	COLLADAFW::EffectCommon::ShaderType shader = ef->getShaderType();
//	
//	// blinn
//	if (shader == COLLADAFW::EffectCommon::SHADER_BLINN)
//    {
//		ma->spec_shader = MA_SPEC_BLINN;
//		ma->spec = ef->getShininess().getFloatValue();
//	}
//	// phong
//	else if (shader == COLLADAFW::EffectCommon::SHADER_PHONG)
//    {
//		ma->spec_shader = MA_SPEC_PHONG;
//		ma->har = ef->getShininess().getFloatValue();
//	}
//	// lambert
//	else if (shader == COLLADAFW::EffectCommon::SHADER_LAMBERT)
//    {
//		ma->diff_shader = MA_DIFF_LAMBERT;
//	}
//	// default - lambert
//	else
//    {
//		ma->diff_shader = MA_DIFF_LAMBERT;
//		fprintf(stderr, "Current shader type is not supported, default to lambert.");
//	}
//	// reflectivity
//	ma->ray_mirror = ef->getReflectivity().getFloatValue();
//	// index of refraction
//	ma->ang = ef->getIndexOfRefraction().getFloatValue();
//	
//	int i = 0;
//	COLLADAFW::Color col;
//	MTex *mtex = NULL;
//	TexIndexTextureArrayMap texindex_texarray_map;
//	
//	// DIFFUSE
//	// color
//	if (ef->getDiffuse().isColor()) {
//		/* too high intensity can create artefacts (fireflies)
//		   So here we take care that intensity is set to 0.8 wherever possible
//		*/
//		col = ef->getDiffuse().getColor();
//		ma->ref = max_ffff(col.getRed(), col.getGreen(), col.getBlue(), 0.8);
//		ma->r = col.getRed()   / ma->ref;
//		ma->g = col.getGreen() / ma->ref;
//		ma->b = col.getBlue()  / ma->ref;
//	}
//	// texture
//	else if (ef->getDiffuse().isTexture()) {
//		COLLADAFW::Texture ctex = ef->getDiffuse().getTexture(); 
//		mtex = create_texture(ef, ctex, ma, i, texindex_texarray_map);
//		if (mtex != NULL) {
//			mtex->mapto = MAP_COL;
//			ma->texact = (int)i;
//			i++;
//		}
//	}
//	// AMBIENT
//	// color
//	if (ef->getAmbient().isColor()) {
//		col = ef->getAmbient().getColor();
//		ma->ambr = col.getRed();
//		ma->ambg = col.getGreen();
//		ma->ambb = col.getBlue();
//	}
//	// texture
//	else if (ef->getAmbient().isTexture()) {
//		COLLADAFW::Texture ctex = ef->getAmbient().getTexture(); 
//		mtex = create_texture(ef, ctex, ma, i, texindex_texarray_map);
//		if (mtex != NULL) {
//			mtex->mapto = MAP_AMB; 
//			i++;
//		}
//	}
//	// SPECULAR
//	// color
//	if (ef->getSpecular().isColor()) {
//		col = ef->getSpecular().getColor();
//		ma->specr = col.getRed();
//		ma->specg = col.getGreen();
//		ma->specb = col.getBlue();
//	}
//	// texture
//	else if (ef->getSpecular().isTexture()) {
//		COLLADAFW::Texture ctex = ef->getSpecular().getTexture(); 
//		mtex = create_texture(ef, ctex, ma, i, texindex_texarray_map);
//		if (mtex != NULL) {
//			mtex->mapto = MAP_SPEC; 
//			i++;
//		}
//	}
//	// REFLECTIVE
//	// color
//	if (ef->getReflective().isColor()) {
//		col = ef->getReflective().getColor();
//		ma->mirr = col.getRed();
//		ma->mirg = col.getGreen();
//		ma->mirb = col.getBlue();
//	}
//	// texture
//	else if (ef->getReflective().isTexture()) {
//		COLLADAFW::Texture ctex = ef->getReflective().getTexture(); 
//		mtex = create_texture(ef, ctex, ma, i, texindex_texarray_map);
//		if (mtex != NULL) {
//			mtex->mapto = MAP_REF; 
//			i++;
//		}
//	}
//
//	// EMISSION
//	// color
//	if (ef->getEmission().isColor()) {
//		// XXX there is no emission color in blender
//		// but I am not sure
//	}
//	// texture
//	else if (ef->getEmission().isTexture()) {
//		COLLADAFW::Texture ctex = ef->getEmission().getTexture(); 
//		mtex = create_texture(ef, ctex, ma, i, texindex_texarray_map);
//		if (mtex != NULL) {
//			mtex->mapto = MAP_EMIT; 
//			i++;
//		}
//	}
//
//	// TRANSPARENT
//	// color
//	if (ef->getOpacity().isColor()) {
//		col = ef->getTransparent().getColor();
//		float alpha = ef->getTransparency().getFloatValue();
//		if (col.isValid()) {
//			alpha *= col.getAlpha(); // Assuming A_ONE opaque mode
//		}
//		if (col.isValid() || alpha < 1.0) {
//			ma->alpha = alpha;
//			ma->mode |= MA_ZTRANSP | MA_TRANSP;
//		}
//	}
//	// texture
//	else if (ef->getOpacity().isTexture()) {
//		COLLADAFW::Texture ctex = ef->getOpacity().getTexture();
//		mtex = create_texture(ef, ctex, ma, i, texindex_texarray_map);
//		if (mtex != NULL) {
//			mtex->mapto = MAP_ALPHA;
//			i++;
//			ma->spectra = ma->alpha = 0;
//			ma->mode |= MA_ZTRANSP | MA_TRANSP;
//		}
//	}
//
//	material_texture_mapping_map[ma] = texindex_texarray_map;
//}






//bool ColladaDocumentImporter::writeEffect(const COLLADAFW::Effect *effect)
//{
//	//if (mImportStage != General)
//	//	return true;
//	
//	const COLLADAFW::UniqueId& uid = effect->getUniqueId();
//	
//	if (uid_effect_map.find(uid) == uid_effect_map.end()) 
//    {
//        mContext->bError = true;
//		fprintf(stderr, "Couldn't find a material by UID.");
//		return true;
//	}
//	
//	Shader *shader = uid_effect_map[uid];
//	std::map<COLLADAFW::UniqueId, Shader *>::iterator iter;
//	for (iter = uid_material_map.begin(); iter != uid_material_map.end(); iter++) 
//    {
//        if (iter->second == shader) 
//        {
//			this->FW_object_map[iter->first] = effect;
//			break;
//		}
//	}
//	COLLADAFW::CommonEffectPointerArray common_efs = effect->getCommonEffects();
//	if (common_efs.getCount() < 1) 
//    {
//        mContext->bError = true;
//		fprintf(stderr, "Couldn't find <profile_COMMON>.");
//		return true;
//	}
//	// XXX TODO: Take all <profile_common>s
//	// Currently only first <profile_common> is supported
//	COLLADAFW::EffectCommon *ef = common_efs[0];
//    write_profile_COMMON(ef, shader);
//	this->FW_object_map[effect->getUniqueId()] = effect;
//		
//	return true;
//}



//bool ColladaDocumentImporter::writeCamera(const COLLADAFW::Camera *camera)
//{
//	//if (mImportStage != General)
//	//	return true;
//		
//	Camera *cam = NULL;
//	std::string cam_id, cam_name;
//	
//	ExtraTags *et=getExtraTags(camera->getUniqueId());
//	cam_id = camera->getOriginalId();
//	cam_name = camera->getName();
//	if (cam_name.size()) cam = (Camera *)BKE_camera_add(G.main, (char *)cam_name.c_str());
//	else cam = (Camera *)BKE_camera_add(G.main, (char *)cam_id.c_str());
//	
//	if (!cam) {
//		fprintf(stderr, "Cannot create camera.");
//		return true;
//	}
//
//	//if (et && et->isProfile("blender")) 
// //   {
//	//	et->setData("shiftx",&(cam->shiftx));
//	//	et->setData("shifty",&(cam->shifty));
//	//	et->setData("YF_dofdist",&(cam->YF_dofdist));
//	//}
//    if (et)
//    {
//    }
//
//	cam->clipsta = camera->getNearClippingPlane().getValue();
//	cam->clipend = camera->getFarClippingPlane().getValue();
//	
//	COLLADAFW::Camera::CameraType type = camera->getCameraType();
//	switch (type) {
//		case COLLADAFW::Camera::ORTHOGRAPHIC:
//		{
//			cam->type = CAM_ORTHO;
//		}
//		break;
//		case COLLADAFW::Camera::PERSPECTIVE:
//		{
//			cam->type = CAM_PERSP;
//		}
//		break;
//		case COLLADAFW::Camera::UNDEFINED_CAMERATYPE:
//		{
//			fprintf(stderr, "Current camera type is not supported.");
//			cam->type = CAM_PERSP;
//		}
//		break;
//	}
//	
//	switch (camera->getDescriptionType()) {
//		case COLLADAFW::Camera::ASPECTRATIO_AND_Y:
//		{
//			switch (cam->type) {
//				case CAM_ORTHO:
//				{
//					double ymag = 2 * camera->getYMag().getValue();
//					double aspect = camera->getAspectRatio().getValue();
//					double xmag = aspect * ymag;
//					cam->ortho_scale = (float)xmag;
//				}
//				break;
//				case CAM_PERSP:
//				default:
//				{
//					double yfov = camera->getYFov().getValue();
//					double aspect = camera->getAspectRatio().getValue();
//
//					// NOTE: Needs more testing (As we curretnly have no official test data for this)
//
//					double xfov = 2.0f * atanf(aspect * tanf(DEG2RADF(yfov) * 0.5f));
//					cam->lens = fov_to_focallength(xfov, cam->sensor_x);
//				}
//				break;
//			}
//		}
//		break;
//		/* XXX correct way to do following four is probably to get also render
//		 * size and determine proper settings from that somehow */
//		case COLLADAFW::Camera::ASPECTRATIO_AND_X:
//		case COLLADAFW::Camera::SINGLE_X:
//		case COLLADAFW::Camera::X_AND_Y:
//		{
//			switch (cam->type) {
//				case CAM_ORTHO:
//					cam->ortho_scale = (float)camera->getXMag().getValue() * 2;
//					break;
//				case CAM_PERSP:
//				default:
//				{
//					double x = camera->getXFov().getValue();
//					// x is in degrees, cam->lens is in millimiters
//					cam->lens = fov_to_focallength(DEG2RADF(x), cam->sensor_x);
//				}
//				break;
//			}
//		}
//		break;
//		case COLLADAFW::Camera::SINGLE_Y:
//		{
//			switch (cam->type) {
//				case CAM_ORTHO:
//					cam->ortho_scale = (float)camera->getYMag().getValue();
//					break;
//				case CAM_PERSP:
//				default:
//				{
//					double yfov = camera->getYFov().getValue();
//					// yfov is in degrees, cam->lens is in millimiters
//					cam->lens = fov_to_focallength(DEG2RADF(yfov), cam->sensor_x);
//				}
//				break;
//			}
//		}
//		break;
//		case COLLADAFW::Camera::UNDEFINED:
//			// read nothing, use blender defaults.
//			break;
//	}
//	
//	this->uid_camera_map[camera->getUniqueId()] = cam;
//	this->FW_object_map[camera->getUniqueId()] = camera;
//	// XXX import camera options
//	return true;
//}


//bool ColladaDocumentImporter::writeLight(const COLLADAFW::Light *light)
//{
//	//if (mImportStage != General)
//	//	return true;
//
//	Lamp *lamp = NULL;
//	std::string la_id, la_name;
//
//	ExtraTags *et = getExtraTags(light->getUniqueId());
//	/*TagsMap::iterator etit;
//	ExtraTags *et = 0;
//	etit = uid_tags_map.find(light->getUniqueId().toAscii());
//	if (etit != uid_tags_map.end())
//		et = etit->second;*/
//
//	la_id = light->getOriginalId();
//	la_name = light->getName();
//	if (la_name.size()) lamp = (Lamp *)BKE_lamp_add(G.main, (char *)la_name.c_str());
//	else lamp = (Lamp *)BKE_lamp_add(G.main, (char *)la_id.c_str());
//
//	if (!lamp) {
//		fprintf(stderr, "Cannot create lamp.");
//		return true;
//	}
//
//	// if we find an ExtraTags for this, use that instead.
////{{ robobeg : 2017-11-08
//	//if (et && et->isProfile("blender")) 
//    if (et)
////}} robobeg : 2017-11-08
//    {
//		//et->setData("type", &(lamp->type));
//		//et->setData("flag", &(lamp->flag));
//		//et->setData("mode", &(lamp->mode));
//		//et->setData("gamma", &(lamp->k));
//		//et->setData("red", &(lamp->r));
//		//et->setData("green", &(lamp->g));
//		//et->setData("blue", &(lamp->b));
//		//et->setData("shadow_r", &(lamp->shdwr));
//		//et->setData("shadow_g", &(lamp->shdwg));
//		//et->setData("shadow_b", &(lamp->shdwb));
//		//et->setData("energy", &(lamp->energy));
//		//et->setData("dist", &(lamp->dist));
//		//et->setData("spotsize", &(lamp->spotsize));
//		//lamp->spotsize = DEG2RADF(lamp->spotsize);
//		//et->setData("spotblend", &(lamp->spotblend));
//		//et->setData("halo_intensity", &(lamp->haint));
//		//et->setData("att1", &(lamp->att1));
//		//et->setData("att2", &(lamp->att2));
//		//et->setData("falloff_type", &(lamp->falloff_type));
//		//et->setData("clipsta", &(lamp->clipsta));
//		//et->setData("clipend", &(lamp->clipend));
//		//et->setData("bias", &(lamp->bias));
//		//et->setData("soft", &(lamp->soft));
//		//et->setData("compressthresh", &(lamp->compressthresh));
//		//et->setData("bufsize", &(lamp->bufsize));
//		//et->setData("samp", &(lamp->samp));
//		//et->setData("buffers", &(lamp->buffers));
//		//et->setData("filtertype", &(lamp->filtertype));
//		//et->setData("bufflag", &(lamp->bufflag));
//		//et->setData("buftype", &(lamp->buftype));
//		//et->setData("ray_samp", &(lamp->ray_samp));
//		//et->setData("ray_sampy", &(lamp->ray_sampy));
//		//et->setData("ray_sampz", &(lamp->ray_sampz));
//		//et->setData("ray_samp_type", &(lamp->ray_samp_type));
//		//et->setData("area_shape", &(lamp->area_shape));
//		//et->setData("area_size", &(lamp->area_size));
//		//et->setData("area_sizey", &(lamp->area_sizey));
//		//et->setData("area_sizez", &(lamp->area_sizez));
//		//et->setData("adapt_thresh", &(lamp->adapt_thresh));
//		//et->setData("ray_samp_method", &(lamp->ray_samp_method));
//		//et->setData("shadhalostep", &(lamp->shadhalostep));
//		//et->setData("sun_effect_type", &(lamp->shadhalostep));
//		//et->setData("skyblendtype", &(lamp->skyblendtype));
//		//et->setData("horizon_brightness", &(lamp->horizon_brightness));
//		//et->setData("spread", &(lamp->spread));
//		//et->setData("sun_brightness", &(lamp->sun_brightness));
//		//et->setData("sun_size", &(lamp->sun_size));
//		//et->setData("backscattered_light", &(lamp->backscattered_light));
//		//et->setData("sun_intensity", &(lamp->sun_intensity));
//		//et->setData("atm_turbidity", &(lamp->atm_turbidity));
//		//et->setData("atm_extinction_factor", &(lamp->atm_extinction_factor));
//		//et->setData("atm_distance_factor", &(lamp->atm_distance_factor));
//		//et->setData("skyblendfac", &(lamp->skyblendfac));
//		//et->setData("sky_exposure", &(lamp->sky_exposure));
//		//et->setData("sky_colorspace", &(lamp->sky_colorspace));
//	}
//	else {
//		float constatt = light->getConstantAttenuation().getValue();
//		float linatt = light->getLinearAttenuation().getValue();
//		float quadatt = light->getQuadraticAttenuation().getValue();
//		float d = 25.0f;
//		float att1 = 0.0f;
//		float att2 = 0.0f;
//		float e = 1.0f;
//
//		if (light->getColor().isValid()) {
//			COLLADAFW::Color col = light->getColor();
//			lamp->r = col.getRed();
//			lamp->g = col.getGreen();
//			lamp->b = col.getBlue();
//		}
//
//		if (IS_EQ(linatt, 0.0f) && quadatt > 0.0f) {
//			att2 = quadatt;
//			d = sqrt(1.0f / quadatt);
//		}
//		// linear light
//		else if (IS_EQ(quadatt, 0.0f) && linatt > 0.0f) {
//			att1 = linatt;
//			d = (1.0f / linatt);
//		}
//		else if (IS_EQ(constatt, 1.0f)) {
//			att1 = 1.0f;
//		}
//		else {
//			// assuming point light (const att = 1.0);
//			att1 = 1.0f;
//		}
//		
//		d *= (1.0f / m_unitConverter.getLinearMeter());
//
//		lamp->energy = e;
//		lamp->dist = d;
//
//		COLLADAFW::Light::LightType type = light->getLightType();
//		switch (type) {
//			case COLLADAFW::Light::AMBIENT_LIGHT:
//			{
//				lamp->type = LA_HEMI;
//			}
//			break;
//			case COLLADAFW::Light::SPOT_LIGHT:
//			{
//				lamp->type = LA_SPOT;
//				lamp->att1 = att1;
//				lamp->att2 = att2;
//				if (IS_EQ(att1, 0.0f) && att2 > 0)
//					lamp->falloff_type = LA_FALLOFF_INVSQUARE;
//				if (IS_EQ(att2, 0.0f) && att1 > 0)
//					lamp->falloff_type = LA_FALLOFF_INVLINEAR;
//				lamp->spotsize = DEG2RADF(light->getFallOffAngle().getValue());
//				lamp->spotblend = light->getFallOffExponent().getValue();
//			}
//			break;
//			case COLLADAFW::Light::DIRECTIONAL_LIGHT:
//			{
//				/* our sun is very strong, so pick a smaller energy level */
//				lamp->type = LA_SUN;
//				lamp->mode |= LA_NO_SPEC;
//			}
//			break;
//			case COLLADAFW::Light::POINT_LIGHT:
//			{
//				lamp->type = LA_LOCAL;
//				lamp->att1 = att1;
//				lamp->att2 = att2;
//				if (IS_EQ(att1, 0.0f) && att2 > 0)
//					lamp->falloff_type = LA_FALLOFF_INVSQUARE;
//				if (IS_EQ(att2, 0.0f) && att1 > 0)
//					lamp->falloff_type = LA_FALLOFF_INVLINEAR;
//			}
//			break;
//			case COLLADAFW::Light::UNDEFINED:
//			{
//				fprintf(stderr, "Current lamp type is not supported.");
//				lamp->type = LA_LOCAL;
//			}
//			break;
//		}
//	}
//
//	this->uid_lamp_map[light->getUniqueId()] = lamp;
//	this->FW_object_map[light->getUniqueId()] = light;
//	return true;
//}



//bool ColladaDocumentImporter::addExtraTags(const COLLADAFW::UniqueId &uid, ExtraTags *extra_tags)
//{
//	uid_tags_map[uid.toAscii()] = extra_tags;
//	return true;
//}

//bool ColladaDocumentImporter::is_armature(COLLADAFW::Node *node)
//{
//	COLLADAFW::NodePointerArray &child_nodes = node->getChildNodes();
//	for (unsigned int i = 0; i < child_nodes.getCount(); i++) {
//		if (child_nodes[i]->getType() == COLLADAFW::Node::JOINT) {
//			return true;
//		}
//		else {
//			continue;
//		}
//	}
//
//	//no child is JOINT
//	return false;
//}

//{{ robobeg : 2017-11-07
//void ColladaDocumentImporter::read_node_transform(COLLADAFW::Node *node, Object *ob)
//{
//    float mat[4][4];
//    //ColladaTransformReader::get_node_mat(mat, node, ob);
//    m_transformReader.get_node_mat(mat, node);
//    if (ob) 
//    {
//        copy_m4_m4(ob->obmat, mat);
//        BKE_object_apply_mat4(ob, ob->obmat, 0, 0);
//    }
//}

//}} robobeg : 2017-11-07

CCL_NAMESPACE_END
