/*
 * Copyright 2011-2013 Blender Foundation
 *
 * Licensed under the Apache License, Version 2.0 (the "License");
 * you may not use this file except in compliance with the License.
 * You may obtain a copy of the License at
 *
 * http://www.apache.org/licenses/LICENSE-2.0
 *
 * Unless required by applicable law or agreed to in writing, software
 * distributed under the License is distributed on an "AS IS" BASIS,
 * WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
 * See the License for the specific language governing permissions and
 * limitations under the License.
 */

#include "app/eyesight_version.h"
#include "app/eyesight_xml.h"
#include "app/eyesight_standalone.h"

#include <stdio.h>
#include <map>
#include <sstream>
#include <algorithm>
#include <iterator>

#include <boost/lexical_cast.hpp>
#include <boost/algorithm/string.hpp>




#include "render/background.h"
#include "render/camera.h"
#include "render/film.h"
#include "render/graph.h"
#include "render/integrator.h"
#include "render/joint.h"
#include "render/light.h"
#include "render/mesh.h"
#include "render/nodes.h"
#include "render/object.h"
#include "render/osl.h"
#include "render/shader.h"
#include "render/scene.h"
#include "render/session.h"
#include "render/buffers.h"
//{{ robobeg : 2017-10-25
#include "render/curves.h"
//}} robobeg : 2017-10-25

#include "subd/subd_patch.h"
#include "subd/subd_split.h"

#include "util/util_defines.h"
#include "util/util_foreach.h"
#include "util/util_path.h"

#include "util/util_string.h"
#include "util/util_transform.h"
#include "util/util_logging.h"
#include "util/util_boundbox.h"
#include "util/util_math.h"
#include "util/util_hash.h"
#include "util/util_xml.h"


#include "postprocess/postprocess_defines.h"
#include "postprocess/postprocess_node.h"
#include "postprocess/postprocess_nodegraph.h"
#include "postprocess/postprocess_postprocess.h"
#include "postprocess/postprocess_socketproxynode.h"
#include "postprocess/postprocess_imagenode.h"


//
//#include "DAE2OgrePrerequisites.h"
//#include "DAE2OgreOgreWriter.h"
//#include "COLLADAFWGeometry.h"
//#include "COLLADAFWMesh.h"
//#include "COLLADAFWTriangles.h"
//#include "COLLADAFWTrifans.h"
//#include "COLLADAFWTristrips.h"

//{{ robobeg : DEBUGGING

#include "collada/collada_DocumentImporter.h"

//#include "DAE2OgrePrerequisites.h"
//#include "DAE2OgreOgreWriter.h"
//#include "COLLADAFWGeometry.h"
//#include "COLLADAFWMesh.h"
//#include "COLLADAFWTriangles.h"
//#include "COLLADAFWTrifans.h"
//#include "COLLADAFWTristrips.h"

//}} robobeg : DEBUGGING

CCL_NAMESPACE_BEGIN

/* XML reading state */


EnvironmentMapInfo::EnvironmentMapInfo()
: m_strFilepath()
, m_f3Color(make_float3(0, 0, 0))
, m_eProjection(NODE_ENVIRONMENT_EQUIRECTANGULAR)
, m_tfm( transform_identity() )
, m_max_bounces(1024)
, m_samples(1)
{
}

bool    EnvironmentMapInfo::is_mergeable(const EnvironmentMapInfo& rhs_) const
{
    if (m_f3Color != rhs_.m_f3Color
        && m_fLightingEffect != rhs_.m_fLightingEffect)
        return false;

    if (m_strFilepath.empty() == true)
    {
        return rhs_.m_strFilepath.empty() == true;
    }
    else
    {
        if (m_strFilepath == rhs_.m_strFilepath
            && m_eProjection == rhs_.m_eProjection
            && m_tfm == rhs_.m_tfm)
            return true;
        return false;
    }
}

bool    EnvironmentMapInfo::merge(const EnvironmentMapInfo& rhs_)
{
    if (is_mergeable(rhs_) == false)
        return false;
    if (m_f3Color == rhs_.m_f3Color)
    {
        m_f3Color += rhs_.m_f3Color;
        m_fLightingEffect = 0.5f * (m_fLightingEffect + rhs_.m_fLightingEffect);
    }
    else // m_fLightingEffect == rhs_.m_fLightingEffect
    {
        m_f3Color += rhs_.m_f3Color;
    }
    m_samples = max(m_samples, rhs_.m_samples);
    m_max_bounces = max(m_max_bounces, rhs_.m_max_bounces);
    return true;
}


XMLReadState::XMLReadState(SessionParams& s_, BufferParams& b_)
	: scene(NULL)
    , postprocess(nullptr)
    , postprocessGraph(nullptr)
    , tfm(transform_identity())
	//, smooth(false)
	//, dicing_rate(1.0f)
    , animation(false)
    , vecEnvMapInfo()
    , pUnitSphere(nullptr)
    , pUnitCircle(nullptr)
    , pUnitSquare(nullptr)
    , session_params(s_)
    , buffer_params(b_)
    , coption_samples(0)
    , resolution_x(1024)
    , resolution_y(768)
    , buffer_x(0)
    , buffer_y(0)
    , mesh_light_sampling_weight(1)
    , strActivePreset()
    , bPresetProcessed(false)
	, bError(false)
    , vPresetEuler(make_float3(0,0,0))
    , strActivePostprocess()
    , strActiveCamera()
    , bShowLight(false)
    , bUseAnimatedSeed(false)
    , uResourceImportFlags(RESOURCE_IMPORT_COLLADA_OBJECT | RESOURCE_IMPORT_COLLADA_CAMERA | RESOURCE_IMPORT_COLLADA_LIGHT)
    //, bColladaClockwiseWinding(false)
    , bCameraSetted(false)
    , include_level(0)
    , mapXmlGroup()
//private
    , vecMovieFormat()
	, mapMaterials()
    , m_setShadersCreated()
    , m_setShadersUsed()
    //, vecEnvMapInfo()
	//, mapMeshes()

    , background_shader_graph( nullptr )
    , background_sample_map_resolution(512)
    , fLightIntensity(1.f)
    , vLightColor(make_float3(1,1,1))
//{{ azureheaven: 20190228, spot control
	, strNodeIdToHide()
//}} azureheaven: 20190228, spot control
{
}

/*virtual*/ XMLReadState::~XMLReadState()
{
    if (pUnitSphere != nullptr)
    {
        delete pUnitSphere;
        pUnitSphere = nullptr;
    }
    if (pUnitCircle != nullptr)
    {
        delete pUnitCircle;
        pUnitCircle = nullptr;
    }
    if (pUnitSquare != nullptr)
    {
        delete pUnitSquare;
        pUnitSquare = nullptr;
    }

    foreach(Shader* shader, m_setShadersCreated)
    {
        if (shader != nullptr)
        {
            if (m_setShadersUsed.find(shader) == m_setShadersUsed.end())
            {
                delete shader;
            }
        }
    }

    m_setShadersCreated.clear();
    m_setShadersUsed.clear();
    mapMaterials.clear();
}


Shader* XMLReadState::create_shader()
{
    Shader* pShader = new Shader;
    assert(pShader != nullptr);
    if (pShader != nullptr)
    {
        m_setShadersCreated.insert(pShader);
    }
    return pShader;
}

Shader* XMLReadState::clone_shader(const Shader& refShader)
{
    Shader* pShader = new Shader(refShader);
    assert(pShader != nullptr);
    if (pShader != nullptr)
    {
        m_setShadersCreated.insert(pShader);
    }
    return pShader;
}


bool    XMLReadState::register_material_shader(ustring ustrMaterialName, Shader* pShader, bool bReplace )
{
    if (pShader == nullptr)
    {
        return false;
    }
    if (ustrMaterialName.empty() == true )
    {
        m_setShadersCreated.erase(pShader);
        delete pShader;
        return false;
    }
    auto iter = mapMaterials.find(ustrMaterialName);
    if (iter != mapMaterials.end())
    {
        if (bReplace == false)
        {
            m_setShadersCreated.erase(pShader);
            delete pShader;
            return false;
        }
        Shader* pExisting = iter->second;
        if (pExisting == pShader)
            return true;
        if (check_used_shader(pExisting) == true)
        {
            m_setShadersCreated.erase(pShader);
            delete pShader;
            return false;
        }
        pShader->name = ustrMaterialName;
        iter->second = pShader;
        m_setShadersCreated.erase(pExisting);
        delete pExisting;
        return true;
    }
    pShader->name = ustrMaterialName;
    mapMaterials.emplace(ustrMaterialName, pShader);
    return true;
}


Shader* XMLReadState::find_material(const char* pszMaterialName)
{
    if (pszMaterialName == nullptr || pszMaterialName[0] == 0)
        return nullptr;
    ustring name(pszMaterialName);
    return find_material(name);
}

Shader* XMLReadState::find_material(ustring name)
{
    if (name.empty() == true)
        return nullptr;

    auto iter = mapMaterials.find(name);
    if (iter != mapMaterials.end())
        return iter->second;
    return nullptr;
}


void    XMLReadState::mark_used_shader(Shader* pShader)
{
    if (pShader == nullptr)
        return;

    auto pii = m_setShadersUsed.insert(pShader);
    if ( pii.second == true )
    {
        if (m_setShadersCreated.find(pShader) != m_setShadersCreated.end())
        {
            scene->shaders.push_back(pShader);
        }
        pShader->tag_update(scene);
    }
}


bool    XMLReadState::check_used_shader(Shader* pShader)
{
    if (pShader == nullptr)
        return false;

    auto iter = m_setShadersUsed.find(pShader);
    if (iter != m_setShadersUsed.end() )
        return true;

    return false;
}


void    XMLReadState::add_environment_map(const EnvironmentMapInfo& info)
{
    if (info.is_valid() == false )
        return;

    bool bMerged = false;
    foreach(EnvironmentMapInfo& item, vecEnvMapInfo)
    {
        if (item.merge(info) == true)
        {
            bMerged = true;
            break;
        }
    }
    if (bMerged == false)
    {
        vecEnvMapInfo.push_back(info);
    }
}


void    XMLReadState::report_error(EErrorType eErrorType, const std::string& strError)
{
    static struct {
        EErrorType eError;
        const char* pszError;
    } s_aErrors[] =
    {
        { ERROR_UNKNOWN, "UNKNOWN" },
        { ERROR_XML_PARSER, "XML PARSER" },
        { ERROR_COLLADA_PARSER, "COLLADA PARSER" },
        { ERROR_RENDER_DEVICE, "RENDER DEVICE" },
    };
    BOOST_STATIC_ASSERT(_countof(s_aErrors) == ERROR_NUMS);
    
    if (false == (eErrorType >= EErrorType(0) && eErrorType < ERROR_NUMS))
        eErrorType = ERROR_UNKNOWN;
    LOG(ERROR) << s_aErrors[eErrorType].pszError << " : " << strError.c_str();
    bError = true;

}

void    XMLReadState::report_warning(EErrorType eErrorType, const std::string& strError)
{
    static struct {
        EErrorType eError;
        const char* pszError;
    } s_aErrors[] =
    {
        { ERROR_UNKNOWN, "UNKNOWN" },
        { ERROR_XML_PARSER, "XML PARSER" },
        { ERROR_COLLADA_PARSER, "COLLADA PARSER" },
        { ERROR_RENDER_DEVICE, "RENDER DEVICE" },
    };
    BOOST_STATIC_ASSERT(_countof(s_aErrors) == ERROR_NUMS);

    if (false == (eErrorType >= EErrorType(0) && eErrorType < ERROR_NUMS))
        eErrorType = ERROR_UNKNOWN;
    LOG(WARNING) << s_aErrors[eErrorType].pszError << " : " << strError.c_str();

}


void    XMLReadState::report_xml_error(const std::string& strError)
{
    report_error(ERROR_XML_PARSER, strError);
}

void    XMLReadState::report_xml_warning(const std::string& strError)
{
    report_warning(ERROR_XML_PARSER, strError);
}

void    XMLReadState::report_collada_error(const std::string& strError)
{
    report_error(ERROR_COLLADA_PARSER, strError);
}

void    XMLReadState::report_collada_warning(const std::string& strError)
{
    report_warning(ERROR_COLLADA_PARSER, strError);
}




static Shader* find_shader(XMLReadState& state, const char* pszShaderName, Shader* default2)
{
	if (pszShaderName != nullptr && *pszShaderName != 0)
	{
		foreach(Shader *shader, state.scene->shaders)
		{
			if (shader->name == pszShaderName)
			{
				return shader;
			}
		}
	}
    state.report_xml_error(string_printf("shader '%s': not registered.", (pszShaderName != nullptr) ? pszShaderName : ""));
	return default2;
}

/* Attribute Reading */

static bool xml_read_bool(bool *value, pugi::xml_node node, const char *name)
{
	pugi::xml_attribute attr = node.attribute(name);

	if (attr) {
//{{ robobeg: 2018-05-10
		//*value = (string_iequals(attr.value(), "true")) || (atoi(attr.value()) != 0);
        *value = (string_iequals(attr.value(), "true")) || (float) (atof(attr.value()) >= 0.5f );
//}} robobeg: 2018-05-10
		return true;
	}

	return false;
}


static bool xml_read_int(int *value, pugi::xml_node node, const char *name)
{
	pugi::xml_attribute attr = node.attribute(name);

	if(attr) {
		*value = atoi(attr.value());
		return true;
	}

	return false;
}

static bool xml_read_int_array(vector<int>& value, pugi::xml_node node, const char *name)
{
	pugi::xml_attribute attr = node.attribute(name);

	if(attr) {
		vector<string> tokens;
		string_split(tokens, attr.value());

		foreach(const string& token, tokens)
			value.push_back(atoi(token.c_str()));

		return true;
	}

	return false;
}

static bool xml_read_float(float *value, pugi::xml_node node, const char *name)
{
	pugi::xml_attribute attr = node.attribute(name);

	if(attr) {
		*value = (float)atof(attr.value());
		return true;
	}

	return false;
}

static bool xml_read_float_array(vector<float>& value, pugi::xml_node node, const char *name)
{
	pugi::xml_attribute attr = node.attribute(name);

	if(attr) {
		vector<string> tokens;
		string_split(tokens, attr.value());

		foreach(const string& token, tokens)
			value.push_back((float)atof(token.c_str()));

		return true;
	}

	return false;
}

static bool xml_read_float3(float3 *value, pugi::xml_node node, const char *name)
{
	vector<float> array;

	if(xml_read_float_array(array, node, name) && array.size() == 3) {
		*value = make_float3(array[0], array[1], array[2]);
		return true;
	}

	return false;
}

static bool xml_read_float3_array(vector<float3>& value, pugi::xml_node node, const char *name)
{
	vector<float> array;

	if(xml_read_float_array(array, node, name)) {
		for(size_t i = 0; i < array.size(); i += 3)
			value.push_back(make_float3(array[i+0], array[i+1], array[i+2]));

		return true;
	}

	return false;
}

static bool xml_read_float4(float4 *value, pugi::xml_node node, const char *name)
{
	vector<float> array;

	if(xml_read_float_array(array, node, name) && array.size() == 4) {
		*value = make_float4(array[0], array[1], array[2], array[3]);
		return true;
	}

	return false;
}

static bool xml_read_float4_array(vector<float4>& value, pugi::xml_node node, const char *name)
{
    vector<float> array;

    if (xml_read_float_array(array, node, name)) 
    {
        for (size_t i = 0; i < array.size(); i += 4)
            value.push_back(make_float4(array[i + 0], array[i + 1], array[i + 2], array[i+3]));

        return true;
    }

    return false;
}


static bool xml_read_string(string *str, pugi::xml_node node, const char *name)
{
	pugi::xml_attribute attr = node.attribute(name);

	if(attr) {
		*str = attr.value();
		return true;
	}

	return false;
}

//{{ robobeg : 2017-10-10
static bool xml_read_ustring(ustring *str, pugi::xml_node node, const char *name)
{
	pugi::xml_attribute attr = node.attribute(name);

	if (attr) {
		*str = attr.value();
		return true;
	}

	return false;
}
//}} robobeg : 2017-10-10

//{{ robobeg: 2018-08-16
static bool xml_read_enum(int* iEnum, NodeEnum& enm, pugi::xml_node node, const char *name)
{
    pugi::xml_attribute attr = node.attribute(name);

    if (attr)
    {
        ustring ustr(attr.value());

        if (enm.exists(ustr))
        {
            *iEnum = enm[ustr];
            return true;
        }
        else
        {
            fprintf(stderr, "Unknown value \"%s\" for attribute \"%s\".\n", ustr.c_str(), name);
        }
    }
    return false;
}
//}} robobeg: 2018-08-16



static bool xml_equal_string(pugi::xml_node node, const char *name, const char *value)
{
	pugi::xml_attribute attr = node.attribute(name);

	if(attr)
		return string_iequals(attr.value(), value);
	
	return false;
}





/* Camera */

struct BlenderCamera
{
	float ortho_scale;		//

	float2 shift;			//
	float2 offset;			//
	float  lens;			//
	float zoom;

	float2 pixelaspect;		//

	bool use_spherical_stereo;

	enum { HORIZONTAL = 1, VERTICAL = 2 } sensor_fit;	//
	float sensor_size;		//

	int full_width;			//
	int full_height;		//

	BoundBox2D pano_viewplane;
	BoundBox2D viewport_camera_border;

};

static void _camera_init(XMLReadState& state, pugi::xml_node node, Camera *cam, BlenderCamera *bcam)
{
	memset(bcam, 0, sizeof(BlenderCamera));

	bcam->zoom = 1.0f;
	bcam->pixelaspect = make_float2(1.0f, 1.0f);
	bcam->sensor_size = 32.0f;
//{{ robobeg : 2017-11-29
	//bcam->sensor_fit = BlenderCamera::AUTO;
    bcam->sensor_fit = BlenderCamera::HORIZONTAL;
//}} robobeg : 2017-11-29
	bcam->pano_viewplane.right = 1.0f;
	bcam->pano_viewplane.top = 1.0f;
	bcam->viewport_camera_border.right = 1.0f;
	bcam->viewport_camera_border.top = 1.0f;

    float resolution_percentage = 100.f;
    xml_read_float(&resolution_percentage, node, "resolution_percentage");
    float resolution_ratio = clamp(resolution_percentage / 100.f, 0.f, 1.f);

	int resolution_x = 1;
	int resolution_y = 1;
    if (xml_read_int(&resolution_x, node, "resolution_x") && resolution_x > 0)
        state.resolution_x = resolution_x;
    if (xml_read_int(&resolution_y, node, "resolution_y") && resolution_y > 0)
        state.resolution_y = resolution_y;

    if (state.buffer_x <= 0)
        state.buffer_x = max((int)(state.resolution_x * resolution_ratio + 0.5f), 1);
    if (state.buffer_y <= 0 )
        state.buffer_y = max((int)(state.resolution_y * resolution_ratio + 0.5f), 1);

    bcam->full_width = state.buffer_x;
    bcam->full_height = state.buffer_y;

	xml_read_float(&bcam->pixelaspect.x, node, "eyesight.pixelaspect.x");
	xml_read_float(&bcam->pixelaspect.y, node, "eyesight.pixelaspect.y");

	xml_read_float(&bcam->sensor_size, node, "sensor_size_mm");
	xml_read_float(&bcam->shift.x, node, "eyesight.shift.x");
	xml_read_float(&bcam->shift.y, node, "eyesight.shift.y");
	xml_read_float(&bcam->offset.x, node, "eyesight.offset.x");
	xml_read_float(&bcam->offset.y, node, "eyesight.offset.y");

	{
		std::string strSensorFit;
		xml_read_string(&strSensorFit, node, "sensor_fit");

//{{ robobeg : 2017-11-29
		//if (strSensorFit == "auto")
		//	bcam->sensor_fit = BlenderCamera::AUTO;
  //      else  if (strSensorFit == "horizontal")
		//	bcam->sensor_fit = BlenderCamera::HORIZONTAL;
		//else if (strSensorFit == "vertical")
		//	bcam->sensor_fit = BlenderCamera::VERTICAL;
		//else
		//	bcam->sensor_fit = BlenderCamera::AUTO;
        if (strSensorFit == "vertical")
            bcam->sensor_fit = BlenderCamera::VERTICAL;
        else
            bcam->sensor_fit = BlenderCamera::HORIZONTAL;
//}} robobeg : 2017-11-29
	}

	xml_read_float(&bcam->ortho_scale, node, "eyesight.ortho_scale");
	xml_read_float(&bcam->lens, node, "eyesight.lens_mm");
	/* allow f/stop number to change aperture_size but still
	* give manual control over aperture radius */
	{
		std::string strApertureType;
		xml_read_string(&strApertureType, node, "eyesight.aperture_type");

		if (strApertureType == "fstop")
		{
			float fstop = 0.f;
			xml_read_float(&fstop, node, "eyesight.aperture_fstop");
			fstop = max(fstop, 1e-5f);
			if (cam->type == CAMERA_ORTHOGRAPHIC)
				cam->aperturesize = 1.0f / (2.0f*fstop);
			else
				cam->aperturesize = (bcam->lens*1e-3f) / (2.0f*fstop);
		}
		else
		{
			//xml_read_float(&cam->aperturesize, node, "aperturesize");
		}
	}
    {
        float faperturerot = 0.f;
        if (xml_read_float(&faperturerot, node, "bladesrotation_deg"))
        {
            cam->bladesrotation = faperturerot * (M_PI_F / 180.f);
        }
    }

    if (cam->type == CAMERA_PANORAMA)
    {
        float fdeg;
        if (xml_read_float(&fdeg, node, "fisheye_fov_deg"))
            cam->fisheye_fov = fdeg * (M_PI_F / 180.f);
        if (xml_read_float(&fdeg, node, "latitude_min_deg"))
            cam->latitude_min = fdeg * (M_PI_F / 180.f);
        if (xml_read_float(&fdeg, node, "latitude_max_deg"))
            cam->latitude_max = fdeg * (M_PI_F / 180.f);
        if (xml_read_float(&fdeg, node, "longitude_min_deg"))
            cam->longitude_min = fdeg * (M_PI_F / 180.f);
        if (xml_read_float(&fdeg, node, "longitude_max_deg"))
            cam->longitude_max = fdeg * (M_PI_F / 180.f);
        // "fisneye_lens"
    }

    if (cam->use_pole_merge)
    {
        float fdeg;
        if (xml_read_float(&fdeg, node, "pole_merge_angle_from_deg"))
            cam->pole_merge_angle_from = fdeg * (M_PI_F / 180.f);
        if (xml_read_float(&fdeg, node, "pole_merge_angle_to_deg"))
            cam->pole_merge_angle_to = fdeg * (M_PI_F / 180.f);
    }

}

static void _camera_viewplane(BlenderCamera *bcam,
	int width, int height, CameraType type,
	BoundBox2D *viewplane,
	float *aspectratio)
{
	/* dimensions */
	float xratio = (float)width*bcam->pixelaspect.x;
	float yratio = (float)height*bcam->pixelaspect.y;

	/* compute x/y aspect and ratio */
	float xaspect, yaspect;
	//bool horizontal_fit;

	/* sensor fitting */
//{{ robobeg : 2017-11-29
	//if (bcam->sensor_fit == BlenderCamera::AUTO) 
 //   {
	//	horizontal_fit = (xratio > yratio);
	//	if (sensor_size != NULL) 
 //       {
 //           *sensor_size = (horizontal_fit == true) ? bcam->sensor_width : bcam->sensor_height;
	//	}
	//}
	//else if (bcam->sensor_fit == BlenderCamera::HORIZONTAL) 
//    if (bcam->sensor_fit != BlenderCamera::VERTICAL)
////}} robobeg : 2017-11-29
//    {
//		horizontal_fit = true;
//		if (sensor_size != NULL) {
//			*sensor_size = bcam->sensor_width;
//		}
//	}
//	else {
//		horizontal_fit = false;
//		if (sensor_size != NULL) {
//			*sensor_size = bcam->sensor_height;
//		}
//	}


    if (type != CAMERA_ORTHOGRAPHIC)
    {
        if (bcam->sensor_fit != BlenderCamera::VERTICAL)
        {
            *aspectratio = xratio / yratio;
            xaspect = *aspectratio;
            yaspect = 1.0f;
        }
        else {
            *aspectratio = yratio / xratio;
            xaspect = 1.0f;
            yaspect = *aspectratio;
        }
    }
    else
    {
        *aspectratio = bcam->ortho_scale / 2.0f;
        if (bcam->sensor_fit != BlenderCamera::VERTICAL)
        {
            xaspect = *aspectratio;
            yaspect = *aspectratio / (xratio / yratio);
        }
        else
        {
            yaspect = *aspectratio;
            xaspect = *aspectratio / (yratio / xratio);
        }
    }

	if (type == CAMERA_PANORAMA) {
		/* set viewplane */
		if (viewplane != NULL) {
			*viewplane = bcam->pano_viewplane;
		}
	}
	else {
		/* set viewplane */
		if (viewplane != NULL) {
			viewplane->left = -xaspect;
			viewplane->right = xaspect;
			viewplane->bottom = -yaspect;
			viewplane->top = yaspect;

			/* zoom for 3d camera view */
			*viewplane = (*viewplane) * bcam->zoom;

			/* modify viewplane with camera shift and 3d camera view offset */
			float dx = 2.0f*(*aspectratio*bcam->shift.x + bcam->offset.x*xaspect*2.0f);
			float dy = 2.0f*(*aspectratio*bcam->shift.y + bcam->offset.y*yaspect*2.0f);

			viewplane->left += dx;
			viewplane->right += dx;
			viewplane->bottom += dy;
			viewplane->top += dy;
		}
	}
}


static Transform blender_camera_matrix(const Transform& tfm,
	const CameraType type,
	const PanoramaType panorama_type)
{
	Transform result;

	if (type == CAMERA_PANORAMA) {
		if (panorama_type == PANORAMA_MIRRORBALL) {
			/* Mirror ball camera is looking into the negative Y direction
			* which matches texture mirror ball mapping.
			*/
			result = tfm *
				make_transform(1.0f, 0.0f, 0.0f, 0.0f,
				0.0f, 0.0f, 1.0f, 0.0f,
				0.0f, 1.0f, 0.0f, 0.0f);
		}
		else {
			/* Make it so environment camera needs to be pointed in the direction
			* of the positive x-axis to match an environment texture, this way
			* it is looking at the center of the texture
			*/
			result = tfm *
				make_transform(0.0f, -1.0f, 0.0f, 0.0f,
				0.0f, 0.0f, 1.0f, 0.0f,
				-1.0f, 0.0f, 0.0f, 0.0f);
		}
	}
	else {
		/* note the blender camera points along the negative z-axis */
		result = tfm * transform_scale(1.0f, 1.0f, -1.0f);
	}

	return transform_clear_scale(result);
}


static void xml_read_camera(XMLReadState& state, pugi::xml_node node)
{
    if (state.strActiveCamera.empty() == true)
    {
        if (state.bCameraSetted == true)
            return;
    }
    else
    {
        pugi::xml_attribute name_attr = node.attribute("name");
        std::string strNameAttr;
        if (name_attr && name_attr.value())
            strNameAttr = name_attr.value();

        if (strNameAttr != state.strActiveCamera)
            return;
        if (state.bCameraSetted == true)
        {
            state.report_xml_error(string_printf("Camera node '%s' is already defined.", strNameAttr.c_str()));
            return;
        }
    }

	Camera *cam = state.scene->camera;

	BlenderCamera bcam;
	bool bOk = xml_read_node(cam, node);
	if (bOk == false)
	{
        state.report_xml_error(string_printf("read error while readnig a camera node '%s'.", cam->name.c_str()));
		return;
	}

    float aspectratio = 1.f;
	_camera_init(state, node, cam, &bcam);
	_camera_viewplane(&bcam, bcam.full_width, bcam.full_height, cam->type,
		&cam->viewplane, &aspectratio);

	cam->width = bcam.full_width;
	cam->height = bcam.full_height;

	cam->full_width = bcam.full_width;
	cam->full_height = bcam.full_height;

//{{ robobeg: 2018-05-03
	//cam->matrix = blender_camera_matrix(state.tfm, cam->type, cam->panorama_type);
    cam->tfm = state.tfm;
    cam->update_matrix();
    cam->motion.resize(3);
    cam->motion[0] = cam->motion[1] = cam->motion[2] = cam->matrix;
//}} robobeg: 2018-05-03
	//cam->use_perspective_motion = false;

	cam->fov = 2.0f * atanf((0.5f * bcam.sensor_size) / bcam.lens / aspectratio);

	cam->fov_pre = cam->fov;
	cam->fov_post = cam->fov;

//	if (cam->type == CAMERA_PANORAMA && cam->panorama_type == PANORAMA_FISHEYE_EQUISOLID)
//	{
//		float fit_xratio = (float)bcam.full_width*bcam.pixelaspect.x;
//		float fit_yratio = (float)bcam.full_height*bcam.pixelaspect.y;
//		//bool horizontal_fit;
//		//float sensor_size;
//
////{{ robobeg : 2017-11-29
//		//if (bcam.sensor_fit == BlenderCamera::AUTO) 
//  //      {
//		//	horizontal_fit = (fit_xratio > fit_yratio);
//  //          sensor_size = (horizontal_fit) ? bcam.sensor_width : bcam.sensor_height;
//		//}
//		//else if (bcam.sensor_fit == BlenderCamera::HORIZONTAL) 
////        if (bcam.sensor_fit != BlenderCamera::VERTICAL)
//////}} robobeg : 2017-11-29
////        {
////			horizontal_fit = true;
////			sensor_size = bcam.sensor_width;
////		}
////		else { /* vertical */
////			horizontal_fit = false;
////			sensor_size = bcam.sensor_height;
////		}
//
//        if (bcam.sensor_fit != BlenderCamera::VERTICAL)
//        {
//            cam->sensorwidth = bcam.sensor_size;
//            cam->sensorheight = bcam.sensor_size * fit_yratio / fit_xratio;
//		}
//		else 
//        {
//            cam->sensorwidth = bcam.sensor_size * fit_xratio / fit_yratio;
//            cam->sensorheight = bcam.sensor_size;
//		}
//	}
//	else
//	{
//        float fit_xratio = (float)bcam.full_width*bcam.pixelaspect.x;
//        float fit_yratio = (float)bcam.full_height*bcam.pixelaspect.y;
//
//		cam->sensorwidth = bcam.sensor_width;
//		cam->sensorheight = bcam.sensor_height;
//	}

    float fit_xratio = (float)bcam.full_width*bcam.pixelaspect.x;
    float fit_yratio = (float)bcam.full_height*bcam.pixelaspect.y;
    if (bcam.sensor_fit != BlenderCamera::VERTICAL)
    {
        cam->sensorwidth = bcam.sensor_size;
        cam->sensorheight = bcam.sensor_size * fit_yratio / fit_xratio;
    }
    else
    {
        cam->sensorwidth = bcam.sensor_size * fit_xratio / fit_yratio;
        cam->sensorheight = bcam.sensor_size;
    }
    cam->sensordepth = bcam.lens;
	cam->tag_update();

    state.bCameraSetted = true;
}

/* Shader */

typedef std::vector<ConvertNode*>				ProxyVec;
typedef std::map<ustring, vector<std::pair<ustring,ShaderInput*>>> NodeInputMap;
typedef std::map<ustring, vector<std::pair<ustring,ShaderOutput*>>> NodeOutputMap;


static void xml_read_group(XMLReadState& state, pugi::xml_node node )
{
    ustring ustrGroupName;
    xml_read_ustring(&ustrGroupName, node, "name");

    if (state.mapXmlGroup.find(ustrGroupName) != state.mapXmlGroup.end())
    {
        state.report_xml_error(string_printf("group '%s' is duplicated", ustrGroupName.c_str()));
        return;
    }
    if (pugi::xml_node shadernode = xml_find_first_child(node, "shader"))
    {
        state.mapXmlGroup[ustrGroupName] = shadernode;
    }
    else
    {
        state.report_xml_error(string_printf("group '%s' has no shader definition", ustrGroupName.c_str()));
    }
}



static void xml_read_shader_graph_inner(XMLReadState& state, ShaderGraph* graph, pugi::xml_node graph_node
	, ustring ustrGroup, const ProxyVec& vecProxyIn = ProxyVec(), const ProxyVec& vecProxyOut = ProxyVec() )
{
//{{ robobeg: 2018-07-27
	//XMLReader graph_reader;
    map<ustring, ShaderNode*> node_map;
//}} robobeg: 2018-07-27
	NodeInputMap mapNodeInput;
	NodeOutputMap mapNodeOutput;

    bool bGroup = ustrGroup.empty() == false;

    if (bGroup == false )
	{
		node_map[ustring("Output")] = graph->output();
		vector<std::pair<ustring,ShaderInput*>>& vecInput = mapNodeInput[ustring("Output")];
		foreach(ShaderInput *input, graph->output()->inputs)
		{
			vecInput.push_back(std::pair<ustring, ShaderInput*>(ustring(), input));
		}
	}

	for (pugi::xml_node node = graph_node.first_child(); node; node = node.next_sibling())
	{
		ustring node_name(node.name());

		if (node_name == "connect")
			continue;

		ShaderNode *snode = NULL;


		if (node_name == "osl_shader")
		{

			ShaderManager *manager = state.scene->shader_manager;
#ifdef WITH_OSL
			if (manager->use_osl())
			{
				std::string filepath;

				if (xml_read_string(&filepath, node, "src")) 
                {
                    filepath = path_standardized_join(state.base, filepath);
					//if (path_is_relative(filepath)) {
					//	filepath = path_join(state.base, filepath);
					//}

					snode = ((OSLShaderManager*)manager)->osl_node(filepath);

					if (!snode) {
                        state.report_xml_error(string_printf("Failed to create OSL node from \"%s\".", filepath.c_str()));
						continue;
					}
				}
				else {
                    state.report_xml_error(string_printf("OSL node missing \"src\" attribute."));
					continue;
				}
			}
			else 
#endif
			{
                state.report_xml_error(string_printf("OSL node without using --shadingsys osl."));
				continue;
			}
		}

		/* exception for name collision */
		//if(node_name == "background")
		//	node_name = "background_shader";

		const NodeType *node_type = NodeType::find(node_name);
		if (!node_type)
		{
            state.report_xml_error(string_printf("Unknown shader node \"%s\".", node.name()));
			continue;
		}
		else if (node_type->type != NodeType::SHADER)
		{
            state.report_xml_error(string_printf("Node type \"%s\" is not a shader node.", node_type->name.c_str()));
			continue;
		}

		snode = (ShaderNode*)node_type->create(node_type);
		if (snode == nullptr)
		{
            state.report_xml_error(string_printf("Cannot create a shader node of type '%s'.", node_type->name.c_str()));
			continue;
		}
		bool bOK = xml_read_node(snode, node);
        if (bOK == false || snode->name.empty() == true )
		{
            state.report_xml_error(string_printf("Cannot create a shader node of type '%s'.", snode->name.c_str()));
			delete snode;
			continue;
		}
        if (node_map.emplace(snode->name, snode).second == false)
        {
            state.report_xml_error(string_printf("Shader node '%s' is already defined.", snode->name.c_str()));
            delete snode;
            continue;
        }

		vector<std::pair<ustring, ShaderInput*>>& vecInput = mapNodeInput[snode->name];
		vector<std::pair<ustring, ShaderOutput*>>& vecOutput = mapNodeOutput[snode->name];
		if (node_type == GroupInputNode::node_type)
		{
			if (bGroup == true)
			{
				foreach(ConvertNode* proxy, vecProxyIn)
				{
					vecOutput.push_back(std::pair<ustring, ShaderOutput*>(proxy->name, proxy->outputs[0]));
				}
			}
			else
			{
                state.report_xml_error(string_printf("Node '%s' is of a group_input type, which cannot be used outside a group node.", snode->name.c_str()));
			}
			continue;
		}
		else if (node_type == GroupOutputNode::node_type)
		{
			if (bGroup == true)
			{
				foreach(ConvertNode* proxy, vecProxyOut)
				{
					vecInput.push_back(std::pair<ustring, ShaderInput*>(proxy->name, proxy->inputs[0]));
				}
			}
			else
			{
                state.report_xml_error(string_printf("Node '%s' is of a group_output type, which cannot be used outside a group node.", snode->name.c_str()));
			}
			continue;
		}
		else if (node_type == GroupNode::node_type)
		{
			ProxyVec vecGroupProxyInput;
			ProxyVec vecGroupProxyOutput;
			for (pugi::xml_node subnode = node.first_child(); subnode; subnode = subnode.next_sibling())
			{
				ustring subnode_name(subnode.name());
				if (subnode_name == "input" || subnode_name == "output")
				{
					SocketType::Type type = SocketType::UNDEFINED;
					ustring ustrType;
					ustring ustrName;
					xml_read_ustring(&ustrName, subnode, "name");
					xml_read_ustring(&ustrType, subnode, "type");
					type = SocketType::type_enum(ustrType);
					if (ustrName.empty() == false && type != SocketType::UNDEFINED)
					{
						ConvertNode *proxy = new ConvertNode(type, type, true);
						if (subnode_name == "input")
						{
                            proxy->name = string_printf("%s:%s", snode->name.c_str(), ustrName.c_str());
                            graph->add(proxy);
							vecGroupProxyInput.push_back(proxy);
							vecInput.push_back(std::pair<ustring, ShaderInput*>(ustrName, proxy->inputs[0]));
                            if (pugi::xml_attribute attr = subnode.attribute("value"))
                            {
                                proxy->set_general(proxy->inputs[0]->socket_type, attr.value());
                            }
						}
						else
						{
                            proxy->name = string_printf("%s\x1b%s", snode->name.c_str(), ustrName.c_str());
                            graph->add(proxy);
							vecGroupProxyOutput.push_back(proxy);
							vecOutput.push_back(std::pair<ustring, ShaderOutput*>(ustrName, proxy->outputs[0]));
						}
					}
					else
					{
                        state.report_xml_error(string_printf("Group node '%s' has invalid input/output name '%s' or type '%s'."
                            , snode->name.c_str(), ustrName.c_str(), ustrType.c_str()));
					}
				}
			}
			if (pugi::xml_node shadernode = xml_find_first_child(node, "shader"))
			{

				xml_read_shader_graph_inner(state, graph, shadernode
                    , snode->name, vecGroupProxyInput, vecGroupProxyOutput);
			}
            else
			{
                ustring ustrGroupName;
                xml_read_ustring(&ustrGroupName, node, "group_name");
                if (ustrGroupName.empty() == true )
                    state.report_xml_error(string_printf("Group node '%s' has no shader info.", snode->name.c_str()));
                else
                {
                    auto iter = state.mapXmlGroup.find(ustrGroupName);
                    if (iter == state.mapXmlGroup.end())
                    {
                        state.report_xml_error(string_printf("Group node '%s' refers an undefined group '%s'.", snode->name.c_str(), ustrGroupName.c_str()));
                    }
                    else
                    {

                        xml_read_shader_graph_inner(state, graph, iter->second
                            , snode->name, vecGroupProxyInput, vecGroupProxyOutput);
                    }
                }

			}
			continue;
		}
        else if (node_type == ImageTextureNode::node_type)
        //if (node_name == "image_texture")
        {
            ImageTextureNode *img = (ImageTextureNode*)snode;
            if (img->filename.empty() == false )
            {
                std::string strPath;
                strPath = path_standardized_join(state.base, img->filename.string());
                if (strPath.empty() == true)
                {
                    state.report_xml_warning(string_printf("The image file '%s' is not found."
                        , img->filename.c_str()));
                    img->filename = "$undefined$";
                }
                else if (path_exists(strPath) == false)
                {

                }
                else
                {
                    img->filename = strPath;
                }
            }
        }
        //else if (node_name == "environment_texture")
        else if (node_type == EnvironmentTextureNode::node_type)
        {
            EnvironmentTextureNode *env = (EnvironmentTextureNode*)snode;
            if (env->filename.empty() == false )
            {
                std::string strPath;
                strPath = path_standardized_join(state.base, env->filename.string());
                if (strPath.empty() == true)
                {
                    state.report_xml_warning(string_printf("The image file '%s' is not found."
                        , env->filename.c_str()));
                    env->filename = "$undefined$";
                }
                else
                {
                    env->filename = strPath;
                }
            }
        }

		foreach(ShaderInput *input, snode->inputs)
		{
			vecInput.push_back(std::pair<ustring, ShaderInput*>(ustring(),input));
		}
		foreach(ShaderOutput *output, snode->outputs)
		{
			vecOutput.push_back(std::pair<ustring, ShaderOutput*>(ustring(),output));
		}


		//if (snode)
		{
			/* add to graph */
			graph->add(snode);
		}
	}

    for (pugi::xml_node node = xml_find_first_child(graph_node, "connect"); node; node = xml_find_next_sibling(node, "connect"))
	{
		/* connect nodes */

		ustring from_node_name(node.attribute("from_node").value());
		ustring to_node_name(node.attribute("to_node").value());
		ustring from_socket_name(node.attribute("from_socket").value());
		//int		from_socket_count = 0;
		ustring to_socket_name(node.attribute("to_socket").value());
		//int     to_socket_count = 0;
		//vector<std::string> vecFromSocket;
		//vector<std::string> vecToSocket;
		//string_split(vecFromSocket, node.attribute("from_socket").value(), "\t", true);
		//string_split(vecToSocket, node.attribute("to_socket").value(), "\t", true);

		//if (vecFromSocket.empty() == false)
		//{
		//	from_socket_name = vecFromSocket.front();
		//	if (vecFromSocket.size() >= 2)
		//	{
		//		try
		//		{
		//			from_socket_count = boost::lexical_cast<int>(vecFromSocket[1]);
		//		}
		//		catch (...)
		//		{
		//			fprintf(stderr, "invalid socket naming '%s'.", from_socket_name.c_str());
		//			state.bError = true;
		//		}
		//	}
		//}
		//if (vecToSocket.empty() == false)
		//{
		//	to_socket_name = vecToSocket.front();
		//	if (vecToSocket.size() >= 2)
		//	{
		//		try
		//		{
		//			to_socket_count = boost::lexical_cast<int>(vecToSocket[1]);
		//		}
		//		catch (...)
		//		{
		//			fprintf(stderr, "invalid socket naming '%s'.", to_socket_name.c_str());
		//			state.bError = true;
		//		}
		//	}
		//}

		if (from_node_name.empty() == false && from_socket_name.empty() == false
			&& to_node_name.empty() == false && to_socket_name.empty() == false)
		{
			/* find nodes and sockets */
			ShaderOutput *output = NULL;
			ShaderInput *input = NULL;

            map<ustring, ShaderNode*>::const_iterator citer;
            citer = node_map.find(from_node_name);
            if (citer != node_map.end())
			{
                ShaderNode *fromnode = citer->second;

				//{{ 20180130, azureheaven, GROUP NODE
				std::string name_string = from_socket_name.string();
				if (fromnode->get_type() == GroupInputNode::node_type)// || fromnode->get_type() == GroupOutputNode::node_type)
				{
					//for (pugi::xml_node node_group = node.parent(); node_group; node_group = node_group.parent())
					//{name_stringname_string
					//	if (string_iequals(node_group.name(), "group"))
					//	{
					//		name_string = string_printf("%s\x1b%s", node_group.attribute("name").value(), from_socket_name.string().c_str());
					//		break;
					//	}
					//}
                    if (ustrGroup.empty() == false )
                        //name_string = string_printf("%s\x1b%s", node_group.attribute("name").value(), from_socket_name.string().c_str());
                        name_string = string_printf("%s:%s", ustrGroup.c_str(), from_socket_name.string().c_str());
				}
				//}} 20180130, azureheaven, GROUP NODE

				//int fromcount = (from_socket_count > 0) ? 1 : 0;
				const vector<std::pair<ustring, ShaderOutput*>>& vecOutput = mapNodeOutput[from_node_name];
				foreach(const auto& out, vecOutput)
				{
					if ((out.first.empty() == false && string_iequals(out.first.string(), 
						//{{ 20180130, azureheaven, GROUP NODE
						//from_socket_name.string()
						name_string
						//}} 20180130, azureheaven, GROUP NODE
						))
						|| (out.first.empty() == true && ( string_iequals(out.second->socket_type.name.string(), 
							//{{ 20180130, azureheaven, GROUP NODE
							//from_socket_name.string()
							name_string
							//}} 20180130, azureheaven, GROUP NODE
						)
								|| string_iequals(out.second->socket_type.ui_name.string(), 
									//{{ 20180130, azureheaven, GROUP NODE
									//from_socket_name.string()
									name_string
									//}} 20180130, azureheaven, GROUP NODE
								) ) ) )
					{
						//if (fromcount == from_socket_count)
						//{
							output = out.second;
							break;
						//}
						//fromcount++;
					}
				}

				if (!output)
				{
                    state.report_xml_error(string_printf("Unknown output socket name \"%s\" on \"%s\".", from_node_name.c_str(), from_socket_name.c_str()));
				}
			}
			else
			{
                state.report_xml_error(string_printf("Unknown shader node name \"%s\".", from_node_name.c_str()));
			}

            citer = node_map.find(to_node_name);
            if (citer != node_map.end())
			{
                ShaderNode *tonode = citer->second;

				//{{ 20180130, azureheaven, GROUP NODE
				std::string name_string = to_socket_name.string();
                if (tonode->get_type() == GroupOutputNode::node_type) //|| tonode->get_type() == GroupInputNode::node_type )
				{
					//for (pugi::xml_node node_group = node.parent(); node_group; node_group = node_group.parent())
					//{
					//	if (string_iequals(node_group.name(), "group"))
					//	{
					//		name_string = string_printf("%s\x1b%s", node_group.attribute("name").value(), to_socket_name.string().c_str());
					//		break;
					//	}
					//}
                    if (ustrGroup.empty() == false)
                        //name_string = string_printf("%s\x1b%s", node_group.attribute("name").value(), from_socket_name.string().c_str());
                        name_string = string_printf("%s\x1b%s", ustrGroup.c_str(), to_socket_name.string().c_str());
				}
				//}} 20180130, azureheaven, GROUP NODE

				//int tocount = (to_socket_count > 0) ? 1 : 0;
				const vector<std::pair<ustring, ShaderInput*>>& vecInput = mapNodeInput[to_node_name];
				foreach(const auto& in, vecInput)
				{
					if ((in.first.empty() == false && string_iequals(in.first.string(),
						//{{ 20180130, azureheaven, GROUP NODE
						//to_socket_name.string()
						name_string
						//}} 20180130, azureheaven, GROUP NODE
						))
						|| (in.first.empty() == true && (string_iequals(in.second->socket_type.name.string(),
							//{{ 20180130, azureheaven, GROUP NODE
							//to_socket_name.string()
							name_string
							//}} 20180130, azureheaven, GROUP NODE
						)
						|| string_iequals(in.second->socket_type.ui_name.string(),
							//{{ 20180130, azureheaven, GROUP NODE
							//to_socket_name.string()
							name_string
							//}} 20180130, azureheaven, GROUP NODE
						))))
					{
						//if (tocount == to_socket_count)
						//{
							input = in.second;
							break;
						//}
						//tocount++;
					}
				}
				if (!input)
				{
                    state.report_xml_error(string_printf("Unknown input socket name \"%s\" on \"%s\".", to_socket_name.c_str(), to_node_name.c_str()));
				}
			}
			else
			{
                state.report_xml_error(string_printf("Unknown shader node name \"%s\".", to_node_name.c_str()));
			}

			/* connect */
			if (output && input)
				graph->connect(output, input);
		}
		else
		{
            state.report_xml_error(string_printf("Invalid from or to value for connect node."));
		}
	}

	foreach(auto& value, node_map)
	{
		if (value.second == nullptr )
			continue;
		ShaderNode* snode = value.second;
		const NodeType* node_type = snode->type;

		if (node_type == GroupNode::node_type || node_type == GroupInputNode::node_type || node_type == GroupOutputNode::node_type)
		{
			delete snode;
			value.second = nullptr;
		}
	}
}


static void xml_read_shader_graph(XMLReadState& state, Shader *shader, pugi::xml_node graph_node)
{
	ShaderGraph *graph = new ShaderGraph();

	//bool bOk = xml_read_node(state, shader, graph_node);
	//if (bOk == false)
	//{
	//	fprintf(stderr, "read error while readnig a shader node '%s'.", shader->name.c_str());
	//	state.bError = true;
	//}
	//else
	//{

		xml_read_shader_graph_inner(state, graph, graph_node, ustring());
	//}

	shader->set_graph(graph);
}



//static void xml_read_shader(XMLReadState& state, pugi::xml_node node)
//{
//	Shader *shader = new Shader();
//	xml_read_shader_graph(state, shader, node);
//	state.scene->shaders.push_back(shader);
//}

/*postprocess graph*/

typedef std::vector<PostprocessNode*>				SocketProxyVec;
typedef std::map<ustring, vector<std::pair<ustring, PostprocessInput*>>> PostprocessInputMap;
typedef std::map<ustring, vector<std::pair<ustring, PostprocessOutput*>>> PostprocessOutputMap;

static bool xml_read_postprocess_graph_inner(XMLReadState& state, PostprocessGraph* graph, pugi::xml_node graph_node
    , bool bGroup, const SocketProxyVec& vecProxyIn = SocketProxyVec(), const SocketProxyVec& vecProxyOut = SocketProxyVec())
{
//{{ robobeg: 2018-07-27
    //XMLReader graph_reader;
    map<ustring, PostprocessNode*> node_map;
//}} robobeg: 2018-07-27
    PostprocessInputMap mapNodeInput;
    PostprocessOutputMap mapNodeOutput;

    Postprocess *postprocess = state.postprocess;
    bool bError = false;

    //if (bGroup == false)
    //{
    //    graph_reader.node_map[ustring("Output")] = graph->output();
    //    vector<std::pair<ustring, PostprocessInput*>>& vecInput = mapNodeInput[ustring("Output")];
    //    foreach(PostprocessInput *input, graph->output()->inputs)
    //    {
    //        vecInput.push_back(std::pair<ustring, PostprocessInput*>(ustring(), input));
    //    }
    //}

    for (pugi::xml_node node = graph_node.first_child(); node; node = node.next_sibling())
    {
        ustring node_name(node.name());

        if (node_name == "connect")
            continue;

        PostprocessNode *snode = NULL;


        /* exception for name collision */
        //if(node_name == "background")
        //	node_name = "background_postprocess";

        const NodeType *node_type = NodeType::find(node_name);
        if (!node_type)
        {
            state.report_xml_error(string_printf("Unknown postprocess node \"%s\".", node.name()));
            bError = true;
            continue;
        }
        else if (node_type->type != NodeType::POSTPROCESS)
        {
            state.report_xml_error(string_printf("Node type \"%s\" is not a postprocess node.", node_type->name.c_str()));
            bError = true;
            continue;
        }

        snode = (PostprocessNode*)node_type->create(node_type);
        if (snode == nullptr)
        {
            state.report_xml_error(string_printf("Cannot create a postprocess node of type '%s'.", node_type->name.c_str()));
            bError = true;
            continue;
        }
        bool bOK = xml_read_node(snode, node);
        if (bOK == false)
        {
            state.report_xml_error(string_printf("Cannot create a postprocess node of type '%s'.", snode->name.c_str()));
            bError = true;
            delete snode;
            continue;
        }
        if (node_map.emplace(snode->name, snode).second == false)
        {
            state.report_xml_error(string_printf("Postprocess node '%s' is already defined.", snode->name.c_str()));
            delete snode;
            continue;
        }

        vector<std::pair<ustring, PostprocessInput*>>& vecInput = mapNodeInput[snode->name];
        vector<std::pair<ustring, PostprocessOutput*>>& vecOutput = mapNodeOutput[snode->name];
        if (node_type == PostprocessGroupInputNode::node_type)
        {
            if (bGroup == true)
            {
                foreach(PostprocessNode* proxy, vecProxyIn)
                {
                    vecOutput.push_back(std::pair<ustring, PostprocessOutput*>(proxy->name, proxy->getOutputSocket()));
                }
            }
            else
            {
                state.report_xml_error(string_printf("Node '%s' is of a group_input type, which cannot be used outside a group node.", snode->name.c_str()));
                bError = true;
            }
            continue;
        }
        else if (node_type == PostprocessGroupOutputNode::node_type)
        {
            if (bGroup == true)
            {
                foreach(PostprocessNode* proxy, vecProxyOut)
                {
                    vecInput.push_back(std::pair<ustring, PostprocessInput*>(proxy->name, proxy->getInputSocket(0)));
                }
            }
            else
            {
                state.report_xml_error(string_printf("Node '%s' is of a group_output type, which cannot be used outside a group node.", snode->name.c_str()));
                bError = true;
            }
            continue;
        }
        else if (node_type == PostprocessGroupNode::node_type)
        {
            SocketProxyVec vecGroupProxyInput;
            SocketProxyVec vecGroupProxyOutput;
            for (pugi::xml_node subnode = node.first_child(); subnode; subnode = subnode.next_sibling())
            {
                ustring subnode_name(subnode.name());
                if (subnode_name == "input" || subnode_name == "output")
                {

                    SocketType::Type type = SocketType::UNDEFINED;
                    ustring ustrType;
                    ustring ustrName;
                    xml_read_ustring(&ustrName, subnode, "name");
                    xml_read_ustring(&ustrType, subnode, "type");
                    type = SocketType::type_enum(ustrType);
                    if (ustrName.empty() == false && type != SocketType::UNDEFINED)
                    {
                        if (subnode_name == "input")
                        {
                            SocketProxyNode *proxy = new SocketProxyNode(type, type);
                            proxy->name = string_printf("%s\x1b%s", snode->name.c_str(), ustrName.c_str());
                            graph->add_node(proxy);
                            vecGroupProxyInput.push_back(proxy);
                            vecInput.push_back(std::pair<ustring, PostprocessInput*>(ustrName, proxy->getInputSocket(0)));
                            if (pugi::xml_attribute attr = subnode.attribute("value"))
                            {
                                proxy->set_general(proxy->getInputSocket(0)->getSocketType(), attr.value());
                            }
                        }
                        else
                        {
                            //SocketProxyNode *proxy = new SocketProxyNode(type, type, true);
                            SocketBufferNode *proxy = new SocketBufferNode(type, type);
                            proxy->name = ustrName;
                            graph->add_node(proxy);
                            vecGroupProxyOutput.push_back(proxy);
                            vecOutput.push_back(std::pair<ustring, PostprocessOutput*>(ustrName, proxy->getOutputSocket()));
                        }
                    }
                    else
                    {
                        state.report_xml_error(string_printf("Group node '%s' has invalid input/output name '%s' or type '%s'."
                            , snode->name.c_str(), ustrName.c_str(), ustrType.c_str()));
                        bError = true;
                    }
                }
            }
            if (pugi::xml_node postprocessnode = xml_find_first_child(node, "postprocess"))
            {
                bool bError2 = xml_read_postprocess_graph_inner(state, graph, postprocessnode, true, vecGroupProxyInput, vecGroupProxyOutput);
                bError = bError || bError2;
            }
            else
            {
                state.report_xml_error(string_printf("Group node \"%s\" has no postprocess info.", snode->name.c_str()));
                bError = true;
            }
            continue;
        }
        else if (node_type == PostprocessImageNode::node_type)
            //if (node_name == "image_texture")
        {
            PostprocessImageNode *img = (PostprocessImageNode*)snode;
            if (img->get_filename().empty() == false )
            {
                std::string str = path_standardized_join(state.base, img->get_filename().string());
                if (str.empty() == false )
                {
                    img->set_filename(ustring(str));
                }
                else
                {
                    state.report_xml_warning(string_printf("The image file '%s' is not found."
                        , img->get_filename().c_str()));
                    img->set_filename(ustring("$undefined$"));
                }
            }
        }


        size_t szNum = snode->getNumberOfInputSockets();
        for (int i = 0; i < szNum; i++ )
        {
            PostprocessInput *input = snode->getInputSocket(i);
            vecInput.push_back(std::pair<ustring, PostprocessInput*>(ustring(), input));
        }
        szNum = snode->getNumberOfOutputSockets();
        for (int i = 0; i < szNum; i++)
        {
            PostprocessOutput *output = snode->getOutputSocket(i);
            vecOutput.push_back(std::pair<ustring, PostprocessOutput*>(ustring(), output));
        }

        ////if (node_name == "image_texture")
        //if (node_type == ImageTextureNode::node_type)
        //{
        //    ImageTextureNode *img = (ImageTextureNode*)snode;
        //    img->filename = path_join(state.base, img->filename.string());
        //}
        ////else if (node_name == "environment_texture")
        //else if (node_type == EnvironmentTextureNode::node_type)
        //{
        //    EnvironmentTextureNode *env = (EnvironmentTextureNode*)snode;
        //    env->filename = path_join(state.base, env->filename.string());
        //}

        //if (snode)
        {
            /* add to graph */
            graph->add_node(snode);
        }
    }

    for (pugi::xml_node node = xml_find_first_child(graph_node, "connect"); node; node = xml_find_next_sibling(node, "connect"))
    {
        /* connect nodes */

        ustring from_node_name(node.attribute("from_node").value());
        ustring to_node_name(node.attribute("to_node").value());
        ustring from_socket_name(node.attribute("from_socket").value());
        //int		from_socket_count = 0;
        ustring to_socket_name(node.attribute("to_socket").value());
        //int     to_socket_count = 0;
        //vector<std::string> vecFromSocket;
        //vector<std::string> vecToSocket;
        //string_split(vecFromSocket, node.attribute("from_socket").value(), "\t", true);
        //string_split(vecToSocket, node.attribute("to_socket").value(), "\t", true);

        //if (vecFromSocket.empty() == false)
        //{
        //	from_socket_name = vecFromSocket.front();
        //	if (vecFromSocket.size() >= 2)
        //	{
        //		try
        //		{
        //			from_socket_count = boost::lexical_cast<int>(vecFromSocket[1]);
        //		}
        //		catch (...)
        //		{
        //			fprintf(stderr, "invalid socket naming '%s'.", from_socket_name.c_str());
        //			state.bError = true;
        //		}
        //	}
        //}
        //if (vecToSocket.empty() == false)
        //{
        //	to_socket_name = vecToSocket.front();
        //	if (vecToSocket.size() >= 2)
        //	{
        //		try
        //		{
        //			to_socket_count = boost::lexical_cast<int>(vecToSocket[1]);
        //		}
        //		catch (...)
        //		{
        //			fprintf(stderr, "invalid socket naming '%s'.", to_socket_name.c_str());
        //			state.bError = true;
        //		}
        //	}
        //}

        if (from_node_name.empty() == false && from_socket_name.empty() == false
            && to_node_name.empty() == false && to_socket_name.empty() == false)
        {
            /* find nodes and sockets */
            PostprocessOutput *output = NULL;
            PostprocessInput *input = NULL;

            map<ustring, PostprocessNode*>::const_iterator citer;
            citer = node_map.find(from_node_name);
            if (citer != node_map.end())
            {
                PostprocessNode *fromnode = citer->second;

                //int fromcount = (from_socket_count > 0) ? 1 : 0;
                const vector<std::pair<ustring, PostprocessOutput*>>& vecOutput = mapNodeOutput[from_node_name];
                foreach(const auto& out, vecOutput)
                {
                    if ((out.first.empty() == false && string_iequals(out.first.string(), from_socket_name.string()))
                        || (out.first.empty() == true && (string_iequals(out.second->getSocketType().name.string(), from_socket_name.string())
                        || string_iequals(out.second->getSocketType().ui_name.string(), from_socket_name.string()))))
                    {
                        //if (fromcount == from_socket_count)
                        //{
                        output = out.second;
                        break;
                        //}
                        //fromcount++;
                    }
                }

                if (!output)
                {
                    state.report_xml_error(string_printf("Unknown output socket name \"%s\" on \"%s\".", from_node_name.c_str(), from_socket_name.c_str()));
                    bError = true;
                }
            }
            else
            {
                state.report_xml_error(string_printf("Unknown postprocess node name \"%s\".", from_node_name.c_str()));
                bError = true;
            }
            citer = node_map.find(to_node_name);
            if (citer != node_map.end())
            {
                PostprocessNode *tonode = citer->second;

                //int tocount = (to_socket_count > 0) ? 1 : 0;
                const vector<std::pair<ustring, PostprocessInput*>>& vecInput = mapNodeInput[to_node_name];
                foreach(const auto& in, vecInput)
                {
                    if ((in.first.empty() == false && string_iequals(in.first.string(), to_socket_name.string()))
                        || (in.first.empty() == true && (string_iequals(in.second->getSocketType().name.string(), to_socket_name.string())
                        || string_iequals(in.second->getSocketType().ui_name.string(), to_socket_name.string()))))
                    {
                        //if (tocount == to_socket_count)
                        //{
                        input = in.second;
                        break;
                        //}
                        //tocount++;
                    }
                }
                if (!input)
                {
                    state.report_xml_error(string_printf("Unknown input socket name \"%s\" on \"%s\".", to_socket_name.c_str(), to_node_name.c_str()));
                    bError = true;
                }
            }
            else
            {
                state.report_xml_error(string_printf("Unknown postprocess node name \"%s\".", to_node_name.c_str()));
                bError = true;
            }

            /* connect */
            if (output && input)
                graph->add_link(output, input);
        }
        else
        {
            state.report_xml_error(string_printf("Invalid from or to value for connect node."));
            bError = true;
        }
    }

    foreach(auto& value, node_map)
    {
        if (value.second == nullptr)
            continue;
        PostprocessNode* snode = value.second;
        const NodeType* node_type = snode->type;

        if (node_type == PostprocessGroupNode::node_type || node_type == PostprocessGroupInputNode::node_type || node_type == PostprocessGroupOutputNode::node_type)
        {
            delete snode;
            value.second = nullptr;
        }
    }

    return bError;
}


static void xml_read_postprocess(XMLReadState& state, pugi::xml_node graph_node)
{

    //if (state.strActivePostprocess.empty() == true)
    //{
    //    if (state.postprocessGraph != nullptr)
    //        return;
    //}
    //else
    {

        pugi::xml_attribute name_attr = graph_node.attribute("name");
        std::string strNameAttr;
        if (name_attr && name_attr.value())
            strNameAttr = name_attr.value();
        if (strNameAttr != state.strActivePostprocess)
            return;
        //if (state.postprocessGraph != nullptr)
        //{
        //    state.report_xml_error(string_printf("Postprocess node '%s' is already defined.", strNameAttr.c_str()));
        //    return;
        //}
    }

    if (state.postprocessGraph != nullptr)
    {

        delete state.postprocessGraph;
        state.postprocessGraph = nullptr;
    }


    Postprocess *postprocess = state.postprocess;
    PostprocessGraph *graph = new PostprocessGraph();

    bool bOk = xml_read_node(postprocess, graph_node);
    if (bOk == false)
    {
        state.report_xml_error(string_printf("read error while readnig a postprocess node '%s'.", postprocess->name.c_str()));
    }
    else
    {
        bool bError = xml_read_postprocess_graph_inner(state, graph, graph_node, false);
        if (bError == false )
        {
            state.postprocessGraph = graph;
            return;
        }
    }
    delete graph;

  /*  postprocess->set_graph(graph);
    postprocess->tag_update(state.scene);*/
}



/*material*/

static void xml_read_material(XMLReadState& state, pugi::xml_node node)
{
    ustring ustrMaterialName;

    if (pugi::xml_attribute name_attr = node.attribute("name"))
    {
        ustrMaterialName = name_attr.value();
    }
    else
    {
        state.report_xml_error(string_printf("Material has no valid name."));
        return;
    }

    Shader* pShaderRef = state.find_material(ustrMaterialName);
    if (pShaderRef != nullptr)
    {
        if (state.check_used_shader(pShaderRef) == true)
        {
            state.report_xml_error(string_printf("Material '%s' cannot be modified or redefined", ustrMaterialName.c_str()));
            return;
        }

        if (pugi::xml_node nodeShader = xml_find_first_child(node, "shader"))
        {
            Shader* shader = state.clone_shader(*pShaderRef);
            xml_read_node(shader, node);

            xml_read_shader_graph(state, shader, nodeShader);

            bool bRet = state.register_material_shader(ustrMaterialName, shader, true);
            assert(bRet == true);
            if (bRet == false)
            {
                state.report_xml_error(string_printf("Failure in redefining material '%s'", ustrMaterialName.c_str()));
            }
            else
            {
                LOG(INFO) << "Material '" << ustrMaterialName.c_str() << "' is redefined.";
            }

        }
        else
        {
            xml_read_node(pShaderRef, node);
            ShaderGraph *graph = pShaderRef->graph;
            std::string strJoin;
            for (pugi::xml_node subnode = xml_find_first_child(node, "setparam"); subnode; subnode = xml_find_next_sibling(subnode, "setparam"))
            {
                ustring ustrName;
                xml_read_ustring(&ustrName, subnode, "name");

                if (ustrName.empty())
                {
                    state.report_xml_error(string_printf("setparam error in Material '%s'", ustrMaterialName.c_str()));
                    continue;
                }
                ShaderNode* pNode = graph->find_node(ustrName);
                if (pNode != nullptr)
                {
                    xml_read_node(pNode, subnode);
                    for (pugi::xml_node inputnode = xml_find_first_child(subnode, "input"); inputnode; inputnode = xml_find_next_sibling(inputnode, "input"))
                    {
                        pugi::xml_attribute inputname = inputnode.attribute("name");
                        pugi::xml_attribute value = inputnode.attribute("value");
                        if (!inputname || !value)
                            continue;
                        const char* pszValue = value.value();
                        if (*pszValue == '@' && *(pszValue + 1) >= '0' && *(pszValue + 1) <= '9')
                        {
                            int iParamIndex = atoi(pszValue + 1);
                            if (iParamIndex < 0 || iParamIndex >= (int)state.vecStrParam.size()
                                || state.vecStrParam[iParamIndex].empty() == true)
                                continue;
                            pszValue = state.vecStrParam[iParamIndex].c_str();
                        }

                        ShaderInput* pInput = pNode->input(inputname.value());
                        if (pInput != nullptr && pInput->link == nullptr)
                        {

                            pInput->set_general(pszValue);
                        }
                        else
                        {
                            strJoin = string_printf("%s:%s", ustrName.c_str(), inputname.value());
                            ShaderNode* pJointNode = graph->find_node(strJoin.c_str());
                            if (pJointNode != nullptr && pJointNode->inputs.size() == 1 && pJointNode->inputs[0]->link == nullptr)
                            {

                                pJointNode->inputs[0]->set_general(pszValue);
                            }
                            else
                            {
                                state.report_xml_error(string_printf("setparam '%s', input '%s' failed", ustrName.c_str(), inputname.value()));
                            }
                        }
                    }
                }
                else
                {
                    state.report_xml_error(string_printf("Cannot find node '%s' in Material '%s'", ustrName.c_str(), ustrMaterialName.c_str()));
                    continue;
                }
            }
        }
    }
    else
	{
        Shader* shader = state.create_shader();
        xml_read_node(shader, node);
        {
	        if (pugi::xml_node nodeShader = xml_find_first_child(node, "shader"))
	        {
		        xml_read_shader_graph(state, shader, nodeShader);
	        }
	        else
	        {
		        ShaderGraph *graph = new ShaderGraph();
		        DiffuseBsdfNode *diffuse = new DiffuseBsdfNode();
		        xml_read_float3(&diffuse->color, node, "diffuse_color");
		        graph->add(diffuse);
		        ShaderNode *out = graph->output();
		        graph->connect(diffuse->output("BSDF"), out->input("Surface"));
		        shader->set_graph(graph);
	        }
        }
//{{ azureheaven : 2019-01-21, Subdivision
        //shader->displacement_method = DISPLACE_BUMP;
//}} azureheaven : 2019-01-21, Subdivision
        bool bRet = state.register_material_shader(ustrMaterialName, shader);
        assert(bRet == true);
        if (bRet == false)
        {
            state.report_xml_error(string_printf("Failure in registering material '%s'", ustrMaterialName.c_str()));
        }
    }
}

static uint xml_read_ray_visibility(pugi::xml_node node, bool bDefaultShowCamera)
{
    uint flag = ~0;
    bool bRead = false;

    if (bDefaultShowCamera == false )
        flag &= ~PATH_RAY_CAMERA;

    if (xml_read_bool(&bRead, node, "cvisibility.camera"))
    {
        if (bRead == true)
            flag |= PATH_RAY_CAMERA;
        else 
            flag &= ~PATH_RAY_CAMERA;
    }
    if (xml_read_bool(&bRead, node, "cvisibility.diffuse") && bRead == false)
        flag &= ~PATH_RAY_DIFFUSE;
    if (xml_read_bool(&bRead, node, "cvisibility.glossy") && bRead == false)
        flag &= ~PATH_RAY_GLOSSY;
    if (xml_read_bool(&bRead, node, "cvisibility.transmission") && bRead == false)
        flag &= ~PATH_RAY_TRANSMIT;
    if (xml_read_bool(&bRead, node, "cvisibility.shadow") && bRead == false)
        flag &= ~PATH_RAY_SHADOW;
    if (xml_read_bool(&bRead, node, "cvisibility.scatter") && bRead == false)
        flag &= ~PATH_RAY_VOLUME_SCATTER;

    return flag;
}


/* Background */



static std::pair<bool, bool> xml_read_shader_graph_for_background(XMLReadState& state, Shader *shader, ShaderGraph *graph_background )
{

    ShaderGraph *graph = nullptr;
    bool bUseAsLight = false;
    bool bActualLight = false;


    if (graph_background != nullptr )
    {

        graph = graph_background;
        bUseAsLight = true;
        bActualLight = true;
    }
    else
    {
        graph = new ShaderGraph();
    }

    if (ShaderInput* input = graph->output()->input("Surface") )
    {
        ShaderNode* pTop = nullptr;
        ShaderOutput* pTopOutput = nullptr;

        foreach(const EnvironmentMapInfo& info, state.vecEnvMapInfo)
        {
            if (info.is_valid() == false)
                continue;

            state.envMapBackground.m_max_bounces = max(state.envMapBackground.m_max_bounces, info.m_max_bounces);
            state.envMapBackground.m_samples = max(state.envMapBackground.m_samples, info.m_samples);

            BackgroundNode* pBackground = new BackgroundNode;
            graph->add(pBackground);
            ShaderOutput* pBackgroundOutput = pBackground->output("Background");
            pBackground->strength = info.m_fLightingEffect;

            if (info.m_strFilepath.empty() == true)
            {
                pBackground->color = info.m_f3Color;
            }
            else
            {
                if (pBackground->strength > 0.f)
                    bUseAsLight = true;

                EnvironmentTextureNode* pEnvNode = new EnvironmentTextureNode;
                pEnvNode->filename = info.m_strFilepath;
                pEnvNode->builtin_data = nullptr;
                pEnvNode->animated = false;
                pEnvNode->use_alpha = false;
                pEnvNode->color_space = NODE_COLOR_SPACE_COLOR;
                pEnvNode->interpolation = INTERPOLATION_LINEAR;
                pEnvNode->projection = info.m_eProjection;
                pEnvNode->tex_mapping.tfm = info.m_tfm;
                pEnvNode->tex_mapping.transformed = true;
                graph->add(pEnvNode);
                ShaderOutput* pCurOutput = pEnvNode->output("Color");

                if (false == (info.m_f3Color.x == 1.f && info.m_f3Color.y == 1.f && info.m_f3Color.z == 1.f))
                {
                    MixNode* pMixNode = new MixNode;
                    graph->add(pMixNode);
                    pMixNode->fac = 1.f;
                    pMixNode->color1 = info.m_f3Color;
                    pMixNode->type = NODE_MIX_MUL;
                    pMixNode->use_clamp = false;
                    graph->connect(pCurOutput, pMixNode->input("Color2"));
                    pCurOutput = pMixNode->output("Color");
                }
                graph->connect(pCurOutput, pBackground->input("Color"));
            }

            if (pTop == nullptr)
            {
                pTop = pBackground;
                pTopOutput = pBackgroundOutput;
            }
            else
            {
                AddClosureNode* pAdd = new AddClosureNode;
                graph->add(pAdd);
                graph->connect(pTopOutput, pAdd->input("Shader1"));
                graph->connect(pBackgroundOutput, pAdd->input("Shader2"));
                pTop = pAdd;
                pTopOutput = pAdd->output("Shader");
            }
        }

        if (pTopOutput != nullptr )
        {
            bActualLight = true;
            ShaderOutput* pOutput = input->link;
            if (pOutput == nullptr)
            {
                graph->connect(pTopOutput, input);
            }
            else
            {
                ShaderNode* pNode = pOutput->parent;
                assert(pNode != nullptr);
                pOutput->remove_link(input);
                input->link = nullptr;
                AddClosureNode* pAdd = new AddClosureNode;
                graph->add(pAdd);
                graph->connect(pOutput, pAdd->input("Shader1"));
                graph->connect(pTopOutput, pAdd->input("Shader2"));
                graph->connect(pAdd->output("Shader"), input);
            }
        }
    }
    shader->set_graph(graph);
    return std::make_pair(bActualLight, bUseAsLight);
}

static void xml_read_background(XMLReadState& state, pugi::xml_node node)
{
    /* Background Settings */

    Background* background = state.scene->background;

    bool bOk = xml_read_node(background, node);
    if (bOk == false)
    {
        state.report_xml_error(string_printf("read error while readnig a background node '%s'.", background->name.c_str()));
        return;
    }

    if (background->ao_factor > 0.f)
    {
        background->use_ao = true;
    }
    else
    {
        background->use_ao = false;
        background->ao_factor = 0.f;
        background->ao_distance = FLT_MAX;
    }

    /* Background Shader */
    //{{ robobeg : 2017-09-25
    //Shader *shader = state.scene->default_background;
    //xml_read_shader_graph(state, shader, node);
    background->use_shader = true;

    xml_read_node(state.scene->default_world, node);

    xml_read_int(&state.background_sample_map_resolution, node, "sample_map_resolution");
    xml_read_int(&state.envMapBackground.m_max_bounces, node, "max_bounces");
    xml_read_int(&state.envMapBackground.m_samples, node, "samples");

    //{{ robobeg: 2018-05-15
    //background->shader = state.scene->default_background;
    //}} robobeg: 2018-05-15
    pugi::xml_node nodeShader = xml_find_first_child(node, "shader");
    float3 f3Color = make_float3(0, 0, 0);
    bool bHorizColor = xml_read_float3(&f3Color, node, "horizon_color");

    if (!nodeShader && bHorizColor == false)
    {
        if (state.background_shader_graph != nullptr)
        {
            ShaderGraph *graph = state.background_shader_graph;
            std::string strJoin;
            for (pugi::xml_node subnode = xml_find_first_child(node, "setparam"); subnode; subnode = xml_find_next_sibling(subnode, "setparam"))
            {
                ustring ustrName;
                xml_read_ustring(&ustrName, subnode, "name");

                if (ustrName.empty())
                {
                    state.report_xml_error("setparam error in background");
                    continue;
                }
                ShaderNode* pNode = graph->find_node(ustrName);
                if (pNode != nullptr)
                {
                    xml_read_node(pNode, subnode);
                    for (pugi::xml_node inputnode = xml_find_first_child(subnode, "input"); inputnode; inputnode = xml_find_next_sibling(inputnode, "input"))
                    {
                        pugi::xml_attribute inputname = inputnode.attribute("name");
                        pugi::xml_attribute value = inputnode.attribute("value");
                        if (!inputname || !value)
                            continue;
                        const char* pszValue = value.value();
                        if (*pszValue == '@' && *(pszValue + 1) >= '0' && *(pszValue + 1) <= '9')
                        {
                            int iParamIndex = atoi(pszValue + 1);
                            if (iParamIndex < 0 || iParamIndex >= (int)state.vecStrParam.size()
                                || state.vecStrParam[iParamIndex].empty() == true)
                                continue;
                            pszValue = state.vecStrParam[iParamIndex].c_str();
                        }

                        ShaderInput* pInput = pNode->input(inputname.value());
                        if (pInput != nullptr && pInput->link == nullptr)
                        {
                            pInput->set_general(pszValue);
                        }
                        else
                        {
                            strJoin = string_printf("%s:%s", ustrName.c_str(), inputname.value());
                            ShaderNode* pJointNode = graph->find_node(strJoin.c_str());
                            if (pJointNode != nullptr && pJointNode->inputs.size() == 1 && pJointNode->inputs[0]->link == nullptr)
                            {
                                pJointNode->inputs[0]->set_general(pszValue);
                            }
                            else
                            {
                                state.report_xml_error(string_printf("setparam '%s', input '%s' failed", ustrName.c_str(), inputname.value()));
                            }
                        }
                    }
                }
                else
                {
                    state.report_xml_error(string_printf("Cannot find node '%s' in background", ustrName.c_str()));
                    continue;
                }
            }
        }

        return;
    }


    if (state.background_shader_graph != nullptr)
    {
        delete state.background_shader_graph;
        state.background_shader_graph = nullptr;
    }

    if (!nodeShader)
    {
        f3Color = max(f3Color, make_float3(0, 0, 0));
        state.envMapBackground.m_f3Color = f3Color;
        state.envMapBackground.m_fLightingEffect = 1.f;
    }
    else
    {
        state.background_shader_graph = new ShaderGraph;
        xml_read_shader_graph_inner(state, state.background_shader_graph, nodeShader, ustring());
        state.envMapBackground.m_f3Color = make_float3(0, 0, 0);

    }
}

/* Mesh */






//static void xml_read_mesh(XMLReadState& state, pugi::xml_node node)
//{
//	/* create mesh */
//
//	//Mesh *mesh = new Mesh();
//	//state.scene->meshes.push_back(mesh);
//
//	/* create object*/
//	Object *object = new Object();
//	//object->mesh = mesh;
//	object->tfm = state.tfm;
//
//	bool bOk = xml_read_node(object, node);
//	if (bOk == false)
//	{
//        state.report_xml_error(string_printf("read error while readnig a object node '%s'.", object->name.c_str()));
//		delete object;
//		return;
//	}
////{{ robobeg: 2018-05-11
//    object->motion.clear();
////}} robobeg: 2018-05-11
//
//    object->dupli_generated = make_float3(0.0f, 0.0f, 0.0f);
//    object->dupli_uv = make_float2(0.0f, 0.0f);
//    object->random_id = hash_int_2d(hash_string(object->name.c_str()), 0);
//
//	ustring ustrMeshName;
//	xml_read_ustring(&ustrMeshName, node, "mesh_name");
//	if (ustrMeshName.empty())
//	{
//        state.report_xml_error(string_printf("Object '%s' has no 'mesh_name' attribute.", object->name.c_str()));
//		delete object;
//		return;
//	}
//
//	auto range = state.mapMeshes.equal_range(ustrMeshName);
//	if ( range.first == range.second )
//	{
//        state.report_xml_error(string_printf("Object '%s' has a mesh_name '%s', which is not defined in the dae file.", object->name.c_str(), ustrMeshName.c_str()));
//		delete object;
//		return;
//	}
//
//	vector<Shader*> used_shaders;
//	for (pugi::xml_node subnode = node.first_child(); subnode; subnode = subnode.next_sibling())
//	{
//		if (string_iequals(subnode.name(), "material"))
//		{
//			std::string strName;
//            Shader* shader = nullptr;
//			if (xml_read_string(&strName, subnode, "name"))
//			{
//                shader = state.find_material( strName.c_str());
//                if (shader != nullptr)
//                    state.mark_used_shader(shader);
//			}
//            if (shader == nullptr)
//                shader = state.scene->default_surface;
//            used_shaders.push_back(shader);
//		}
//	}
//	if (used_shaders.empty() == true)
//	{
//        state.report_xml_error(string_printf("Object '%s' has no material properties specified.", object->name.c_str()));
//		delete object;
//		return;
//	}
//	Mesh* mesh = nullptr;
//	for (auto iter = range.first; iter != range.second; iter++)
//	{
//		if (iter->second->used_shaders == used_shaders)
//		{
//			mesh = iter->second;
//			break;
//		}
//	}
//	if (mesh == nullptr)
//	{
//		if (range.first->second->used_shaders.empty() == true)
//		{
//			mesh = range.first->second;
//			mesh->used_shaders = used_shaders;
//		}
//		else
//		{
//			Mesh* pBase = range.first->second;
//			mesh = new Mesh(*pBase);
//			mesh->name = ustrMeshName;
//			mesh->used_shaders = used_shaders;
//			state.scene->meshes.push_back(mesh);
//			state.mapMeshes.emplace(ustrMeshName, mesh);
//		}
//	}
//
//	object->mesh = mesh;
//    //object->use_motion = false;
//    object->visibility = xml_read_ray_visibility(node);
//
//	state.scene->objects.push_back(object);
//
//
////	/* read state */
////	int shader = 0;
////	bool smooth = state.smooth;
////
////	/* read vertices and polygons */
////	vector<float3> P;
////	vector<float> UV;
////	vector<int> verts, nverts;
////
////	xml_read_float3_array(P, node, "P");
////	xml_read_int_array(verts, node, "verts");
////	xml_read_int_array(nverts, node, "nverts");
////
////	if(xml_equal_string(node, "subdivision", "catmull-clark")) {
////		mesh->subdivision_type = Mesh::SUBDIVISION_CATMULL_CLARK;
////	}
////	else if(xml_equal_string(node, "subdivision", "linear")) {
////		mesh->subdivision_type = Mesh::SUBDIVISION_LINEAR;
////	}
////
////	if(mesh->subdivision_type == Mesh::SUBDIVISION_NONE) {
////		/* create vertices */
////		mesh->verts = P;
////
////		size_t num_triangles = 0;
////		for(size_t i = 0; i < nverts.size(); i++)
////			num_triangles += nverts[i]-2;
////		mesh->reserve_mesh(mesh->verts.size(), num_triangles);
////
////		/* create triangles */
////		int index_offset = 0;
////
////		for(size_t i = 0; i < nverts.size(); i++) {
////			for(int j = 0; j < nverts[i]-2; j++) {
////				int v0 = verts[index_offset];
////				int v1 = verts[index_offset + j + 1];
////				int v2 = verts[index_offset + j + 2];
////
////				assert(v0 < (int)P.size());
////				assert(v1 < (int)P.size());
////				assert(v2 < (int)P.size());
////
////				mesh->add_triangle(v0, v1, v2, shader, smooth);
////			}
////
////			index_offset += nverts[i];
////		}
////
////		if(xml_read_float_array(UV, node, "UV")) {
////			ustring name = ustring("UVMap");
////			Attribute *attr = mesh->attributes.add(ATTR_STD_UV, name);
////			float3 *fdata = attr->data_float3();
////
////			/* loop over the triangles */
////			index_offset = 0;
////			for(size_t i = 0; i < nverts.size(); i++) {
////				for(int j = 0; j < nverts[i]-2; j++) {
////					int v0 = index_offset;
////					int v1 = index_offset + j + 1;
////					int v2 = index_offset + j + 2;
////
////					assert(v0*2+1 < (int)UV.size());
////					assert(v1*2+1 < (int)UV.size());
////					assert(v2*2+1 < (int)UV.size());
////
////					fdata[0] = make_float3(UV[v0*2], UV[v0*2+1], 0.0);
////					fdata[1] = make_float3(UV[v1*2], UV[v1*2+1], 0.0);
////					fdata[2] = make_float3(UV[v2*2], UV[v2*2+1], 0.0);
////					fdata += 3;
////				}
////
////				index_offset += nverts[i];
////			}
////		}
////	}
////	else {
////		/* create vertices */
////		mesh->verts = P;
////
////		size_t num_ngons = 0;
////		size_t num_corners = 0;
////		for(size_t i = 0; i < nverts.size(); i++) {
////			num_ngons += (nverts[i] == 4) ? 0 : 1;
////			num_corners += nverts[i];
////		}
////		mesh->reserve_subd_faces(nverts.size(), num_ngons, num_corners);
////
////		/* create subd_faces */
////		int index_offset = 0;
////
////		for(size_t i = 0; i < nverts.size(); i++) {
////			mesh->add_subd_face(&verts[index_offset], nverts[i], shader, smooth);
////			index_offset += nverts[i];
////		}
////
////		/* uv map */
////		if(xml_read_float_array(UV, node, "UV")) {
////			ustring name = ustring("UVMap");
////			Attribute *attr = mesh->subd_attributes.add(ATTR_STD_UV, name);
////			float3 *fdata = attr->data_float3();
////
////#if 0
////			if(subdivide_uvs) {
////				attr->flags |= ATTR_SUBDIVIDED;
////			}
////#endif
////
////			index_offset = 0;
////			for(size_t i = 0; i < nverts.size(); i++) {
////				for(int j = 0; j < nverts[i]; j++) {
////					*(fdata++) = make_float3(UV[index_offset++]);
////				}
////			}
////		}
////
////		/* setup subd params */
////		if(!mesh->subd_params) {
////			mesh->subd_params = new SubdParams(mesh);
////		}
////		SubdParams& sdparams = *mesh->subd_params;
////
////		sdparams.dicing_rate = state.dicing_rate;
////		xml_read_float(&sdparams.dicing_rate, node, "dicing_rate");
////		sdparams.dicing_rate = std::max(0.1f, sdparams.dicing_rate);
////
////		state.scene->camera->update();
////		sdparams.camera = state.scene->camera;
////		sdparams.objecttoworld = state.tfm;
////	}
////
////	/* we don't yet support arbitrary attributes, for now add vertex
////	 * coordinates as generated coordinates if requested */
////	if(mesh->need_attribute(state.scene, ATTR_STD_GENERATED)) {
////		Attribute *attr = mesh->attributes.add(ATTR_STD_GENERATED);
////		memcpy(attr->data_float3(), mesh->verts.data(), sizeof(float3)*mesh->verts.size());
////	}
//}

//static void collect_mesh_cb(XMLReadState* pState, const COLLADAFW::Geometry* pColladaGeometry)
//{
//	if (pColladaGeometry->getType() != COLLADAFW::Geometry::GEO_TYPE_MESH)
//		return;
//
//	const COLLADAFW::Mesh* pColladaMesh = static_cast<const COLLADAFW::Mesh*>(pColladaGeometry);
//
//	Mesh *pMesh = new Mesh();
//	pMesh->name = pColladaMesh->getName();
//
//	pState->scene->meshes.push_back(pMesh);
//	pState->mapMeshes.emplace(pMesh->name, pMesh);
//	size_t uNumVertices = 0;
//	size_t uNumTriangles = 0;
//	bool bHasUV = false;
//	bool bHasNormal = false;
//
//	{
//		const COLLADAFW::MeshVertexData& colladaMeshVertices = pColladaMesh->getPositions();
//		if (colladaMeshVertices.getType() == COLLADAFW::MeshVertexData::DATA_TYPE_DOUBLE)
//		{
//			const COLLADAFW::DoubleArray* pArray = colladaMeshVertices.getDoubleValues();
//			uNumVertices = pArray->getCount() / 3;
//		}
//		else
//		{
//			const COLLADAFW::FloatArray* pArray = colladaMeshVertices.getFloatValues();
//			uNumVertices = pArray->getCount() / 3;
//		}
//	}
//
//
//	{
//		const COLLADAFW::MeshPrimitiveArray& mesPrimitives = pColladaMesh->getMeshPrimitives();
//		size_t uNumPrimitives = mesPrimitives.getCount();
//		for (size_t i = 0; i < uNumPrimitives; i++)
//		{
//			COLLADAFW::MeshPrimitive* pMeshPrimitive = mesPrimitives[i];
//			const COLLADAFW::UIntValuesArray& positionIndices = pMeshPrimitive->getPositionIndices();
//			size_t positionIndicesCount = positionIndices.getCount();
//			const COLLADAFW::UIntValuesArray& normalIndices = pMeshPrimitive->getNormalIndices();
//			size_t normalIndicesCount = normalIndices.getCount();
//			size_t uTriCount = 0;
//			if (positionIndicesCount >= 3 )
//			{
//				switch (pMeshPrimitive->getPrimitiveType())
//				{
//				case COLLADAFW::MeshPrimitive::TRIANGLES:
//					{
//						uTriCount = positionIndicesCount / 3;
//						uNumTriangles += uTriCount;
//					}
//					break;
//				case COLLADAFW::MeshPrimitive::TRIANGLE_FANS:
//					{
//						uTriCount = positionIndicesCount - 2;
//						uNumTriangles += uTriCount;
//					}
//					break;
//				case COLLADAFW::MeshPrimitive::TRIANGLE_STRIPS:
//					{
//						uTriCount = positionIndicesCount - 2;
//						uNumTriangles += uTriCount;
//					}
//					break;
//				}
//				if (uTriCount > 0 && positionIndicesCount == normalIndicesCount)
//					bHasNormal = true;
//			}
//		}
//	}
//
//	pMesh->reserve_mesh(uNumVertices, uNumTriangles);
//	{
//		const COLLADAFW::MeshVertexData& colladaMeshVertices = pColladaMesh->getPositions();
//		float3 p;
//		if (colladaMeshVertices.getType() == COLLADAFW::MeshVertexData::DATA_TYPE_DOUBLE)
//		{
//			const COLLADAFW::DoubleArray* pArray = colladaMeshVertices.getDoubleValues();
//			const double* pSrc = pArray->getData();
//			for (size_t v = 0; v < uNumVertices; v++)
//			{
//				p.x = (float)*(pSrc++);
//				p.y = (float)*(pSrc++);
//				p.z = (float)*(pSrc++);
//				pMesh->add_vertex(p);
//			}
//		}
//		else
//		{
//			const COLLADAFW::FloatArray* pArray = colladaMeshVertices.getFloatValues();
//			const float* pSrc = pArray->getData();
//			for (size_t v = 0; v < uNumVertices; v++)
//			{
//				p.x = *(pSrc++);
//				p.y = *(pSrc++);
//				p.z = *(pSrc++);
//				pMesh->add_vertex(p);
//			}
//		}
//	}
//	vector<float3> vecNormals;
//	if ( bHasNormal == true )
//	{
//		const COLLADAFW::MeshVertexData& colladaMeshVertices = pColladaMesh->getNormals();
//
//		if (colladaMeshVertices.getType() == COLLADAFW::MeshVertexData::DATA_TYPE_DOUBLE)
//		{
//			const COLLADAFW::DoubleArray* pArray = colladaMeshVertices.getDoubleValues();
//			size_t uNumNormals = pArray->getCount() / 3;
//			if (uNumNormals == 0)
//			{
//				bHasNormal = false;
//			}
//			else
//			{
//				vecNormals.resize(uNumNormals);
//				const double* pSrc = pArray->getData();
//
//				for (size_t v = 0; v < uNumNormals; v++)
//				{
//					float3& p = vecNormals[v];
//					p.x = (float)*(pSrc++);
//					p.y = (float)*(pSrc++);
//					p.z = (float)*(pSrc++);
//				}
//			}
//		}
//		else
//		{
//			const COLLADAFW::FloatArray* pArray = colladaMeshVertices.getFloatValues();
//			size_t uNumNormals = pArray->getCount() / 3;
//			if (uNumNormals == 0)
//			{
//				bHasNormal = false;
//			}
//			else
//			{
//				vecNormals.resize(uNumNormals);
//				const float* pSrc = pArray->getData();
//				for (size_t v = 0; v < uNumNormals; v++)
//				{
//					float3& p = vecNormals[v];
//					p.x = *(pSrc++);
//					p.y = *(pSrc++);
//					p.z = *(pSrc++);
//				}
//			}
//		}
//	}
//
//	{
//		const COLLADAFW::MeshPrimitiveArray& mesPrimitives = pColladaMesh->getMeshPrimitives();
//		size_t uNumPrimitives = mesPrimitives.getCount();
//		for (size_t i = 0; i < uNumPrimitives; i++)
//		{
//			COLLADAFW::MeshPrimitive* pMeshPrimitive = mesPrimitives[i];
//			const COLLADAFW::UIntValuesArray& positionIndices = pMeshPrimitive->getPositionIndices();
//			size_t positionIndicesCount = positionIndices.getCount();
//			size_t uTriCount = 0;
//			if (positionIndicesCount >= 3 )
//			{
//				switch (pMeshPrimitive->getPrimitiveType())
//				{
//				case COLLADAFW::MeshPrimitive::TRIANGLES:
//					{
//						uTriCount = positionIndicesCount / 3;
//						const unsigned* pSrc = positionIndices.getData();
//						for (unsigned u = 0; u < uTriCount; u++, pSrc += 3)
//						{
//							pMesh->add_triangle(*pSrc, *(pSrc + 1), *(pSrc + 2), i, true);
//						}
//					}
//					break;
//				case COLLADAFW::MeshPrimitive::TRIANGLE_FANS:
//					{
//						uTriCount = positionIndicesCount - 2;
//						const unsigned* pSrc0 = positionIndices.getData();
//						const unsigned* pSrc = pSrc0 + 1;
//						for (unsigned u = 0; u < uTriCount; u++, pSrc++)
//						{
//							pMesh->add_triangle(*pSrc0, *pSrc, *(pSrc + 1), i, true);
//						}
//					}
//					break;
//				case COLLADAFW::MeshPrimitive::TRIANGLE_STRIPS:
//					{
//						uTriCount = positionIndicesCount - 2;
//						const unsigned* pSrc = positionIndices.getData();
//						for (unsigned u = 0; u < uTriCount; u++, pSrc++)
//						{
//							if ((u & 1) == 0)
//								pMesh->add_triangle(*pSrc, *(pSrc + 1), *(pSrc + 2), i, true);
//							else
//								pMesh->add_triangle(*(pSrc + 1), *pSrc, *(pSrc + 2), i, true);
//						}
//					}
//					break;
//				}
//			}
//		}
//	}
//
//	if (bHasNormal == true)
//	{
//		pMesh->skip_transform_apply = true;
//		pMesh->add_face_normals();
//
//		/* static vertex normals */
//		unsigned triangles_size = pMesh->num_triangles();
//		unsigned vert_size = pMesh->verts.size();
//		if (!pMesh->attributes.find(ATTR_STD_VERTEX_NORMAL) && triangles_size)
//		{
//			/* get attributes */
//			Attribute *attr_fN = pMesh->attributes.find(ATTR_STD_FACE_NORMAL);
//			Attribute *attr_vN = pMesh->attributes.add(ATTR_STD_VERTEX_NORMAL);
//
//			float3 *fN = attr_fN->data_float3();
//			float3 *vN = attr_vN->data_float3();
//
//			/* compute vertex normals */
//			memset(vN, 0, vert_size*sizeof(float3));
//
//			{
//				const COLLADAFW::MeshPrimitiveArray& mesPrimitives = pColladaMesh->getMeshPrimitives();
//				size_t uNumPrimitives = mesPrimitives.getCount();
//				size_t uTriOffset = 0;
//				for (size_t i = 0; i < uNumPrimitives; i++)
//				{
//					COLLADAFW::MeshPrimitive* pMeshPrimitive = mesPrimitives[i];
//					const COLLADAFW::UIntValuesArray& positionIndices = pMeshPrimitive->getPositionIndices();
//					size_t positionIndicesCount = positionIndices.getCount();
//					const COLLADAFW::UIntValuesArray& normalIndices = pMeshPrimitive->getNormalIndices();
//					size_t normalIndicesCount = normalIndices.getCount();
//					size_t uTriCount = 0;
//					if (positionIndicesCount >= 3)
//					{
//						switch (pMeshPrimitive->getPrimitiveType())
//						{
//						case COLLADAFW::MeshPrimitive::TRIANGLES:
//						{
//							uTriCount = positionIndicesCount / 3;
//							if (positionIndicesCount == normalIndicesCount)
//							{
//								const unsigned* pSrc = normalIndices.getData();
//								for (unsigned u = 0; u < uTriCount; u++, uTriOffset++)
//								{
//									const Mesh::Triangle& triangle = pMesh->get_triangle(uTriOffset);
//									vN[triangle.v[0]] += vecNormals[*(pSrc++)];
//									vN[triangle.v[1]] += vecNormals[*(pSrc++)];
//									vN[triangle.v[2]] += vecNormals[*(pSrc++)];
//								}
//							}
//							else
//							{
//								for (unsigned u = 0; u < uTriCount; u++, uTriOffset++)
//								{
//									const Mesh::Triangle& triangle = pMesh->get_triangle(uTriOffset);
//									vN[triangle.v[0]] += fN[uTriOffset];
//									vN[triangle.v[1]] += fN[uTriOffset];
//									vN[triangle.v[2]] += fN[uTriOffset];
//								}
//							}
//						}
//						break;
//						case COLLADAFW::MeshPrimitive::TRIANGLE_FANS:
//						{
//							uTriCount = positionIndicesCount - 2;
//							if (positionIndicesCount == normalIndicesCount)
//							{
//								const unsigned* pSrc0 = positionIndices.getData();
//								const unsigned* pSrc = pSrc0 + 1;
//								for (unsigned u = 0; u < uTriCount; u++, pSrc++, uTriOffset++)
//								{
//									const Mesh::Triangle& triangle = pMesh->get_triangle(uTriOffset);
//									vN[triangle.v[0]] += vecNormals[*pSrc0];
//									vN[triangle.v[1]] += vecNormals[*pSrc];
//									vN[triangle.v[2]] += vecNormals[*(pSrc + 1)];
//								}
//							}
//							else
//							{
//								for (unsigned u = 0; u < uTriCount; u++, uTriOffset++)
//								{
//									const Mesh::Triangle& triangle = pMesh->get_triangle(uTriOffset);
//									vN[triangle.v[0]] += fN[uTriOffset];
//									vN[triangle.v[1]] += fN[uTriOffset];
//									vN[triangle.v[2]] += fN[uTriOffset];
//								}
//							}
//						}
//						break;
//						case COLLADAFW::MeshPrimitive::TRIANGLE_STRIPS:
//						{
//							uTriCount = positionIndicesCount - 2;
//							if (positionIndicesCount == normalIndicesCount)
//							{
//								const unsigned* pSrc = positionIndices.getData();
//								for (unsigned u = 0; u < uTriCount; u++, pSrc++, uTriOffset++)
//								{
//									const Mesh::Triangle& triangle = pMesh->get_triangle(uTriOffset);
//									if ((u & 1) == 0)
//									{
//										vN[triangle.v[0]] += vecNormals[*pSrc];
//										vN[triangle.v[1]] += vecNormals[*(pSrc + 1)];
//										vN[triangle.v[2]] += vecNormals[*(pSrc + 2)];
//									}
//									else
//									{
//										vN[triangle.v[0]] += vecNormals[*(pSrc + 1)];
//										vN[triangle.v[1]] += vecNormals[*pSrc];
//										vN[triangle.v[2]] += vecNormals[*(pSrc + 2)];
//									}
//								}
//							}
//							else
//							{
//								for (unsigned u = 0; u < uTriCount; u++, uTriOffset++)
//								{
//									const Mesh::Triangle& triangle = pMesh->get_triangle(uTriOffset);
//									vN[triangle.v[0]] += fN[uTriOffset];
//									vN[triangle.v[1]] += fN[uTriOffset];
//									vN[triangle.v[2]] += fN[uTriOffset];
//								}
//							}
//						}
//						break;
//						}
//					}
//				}
//			}
//
//			for (size_t i = 0; i < vert_size; i++)
//			{
//				vN[i] = normalize(vN[i]);
//			}
//		}
//
//	}
//
//
//	///* we don't yet support arbitrary attributes, for now add vertex
//	//* coordinates as generated coordinates if requested */
//	//if (pMesh->need_attribute(state.scene, ATTR_STD_GENERATED)) {
//	//	Attribute *attr = pMesh->attributes.add(ATTR_STD_GENERATED);
//	//	memcpy(attr->data_float3(), pMesh->verts.data(), sizeof(float3)*pMesh->verts.size());
//	//}
//
//}

/* Light */

static void xml_read_light(XMLReadState& state, pugi::xml_node node)
{
	static int s_iCounter = 0;

	Light *light = new Light();

	const Transform& tfm = state.tfm;

	bool bOk = xml_read_node(light, node);
	if (bOk == false)
	{
        state.report_xml_error(string_printf("reafStrengthd error while readnig a light node '%s'.", light->name.c_str()));
		delete light;
		return;
	}
    light->visual_size = max(0.f, light->visual_size);

    float fStrength = 1.f;
    bool bGarbage = false;

	switch (light->type)
	{
	case LIGHT_POINT:
        fStrength = 100.f;
		break;
	case LIGHT_DISTANT:
		break;
    case LIGHT_AMBIENT:
        //{
        //    float3 f3Color;
        //    if (xml_read_float3(&f3Color, node, "color"))
        //    {
        //        state.f3BackgroundColor += f3Color;
        //    }
        //    delete light;
        //    return;
        //}
		break;
	case LIGHT_AREA:
        fStrength = 100.f;
//{{ robobeg; 2018-08-05
        // 이전과의 호환을 위해
        xml_read_float(&light->size, node, "sizeu");
        xml_read_float(&light->size_y, node, "sizev");
//{{ robobeg : 2017-11-15
		//light->axisu = transform_get_column(&tfm, 0);
		//light->axisv = transform_get_column(&tfm, 1);
//}} robobeg : 2017-11-15
		break;
	case LIGHT_SPOT:
        fStrength = 100.f;
        {
            float fSpotAngleDeg = 0.f;
            if (xml_read_float(&fSpotAngleDeg, node, "spot_angle_deg"))
                light->spot_angle = DEG2RADF(fSpotAngleDeg);
        }
		break;
	default:
        state.report_xml_error(string_printf("light '%s': invalid light type %d", light->name.c_str(), (int)light->type));
		delete light; light = nullptr;
        return;
	}

    // 이전과의 호환을 위해
    if (!xml_read_bool(&bGarbage, node, "use_visual_size"))
    {
        float fVisualSize = 0.f;
        if (xml_read_float(&fVisualSize, node, "visual_size"))
        {
            fVisualSize = max(0.f, fVisualSize);
            light->use_visual_size = true;
            light->visual_size = fVisualSize;
        }
    }

//{{ robobeg : 2017-11-15
	//light->co = transform_get_column(&tfm, 3);
	//light->dir = -transform_get_column(&tfm, 2);
//}} robobeg : 2017-11-15
	light->tfm = tfm;
	light->is_portal = false;

    uint visibility = xml_read_ray_visibility(node, (light->type == LIGHT_AMBIENT ) ? true : state.bShowLight);
    switch (light->type)
    {
    case LIGHT_AMBIENT:
        light->visibility = (visibility & PATH_RAY_CAMERA) | PATH_RAY_LIGHT_VISIBILITY;
        break;
    case LIGHT_POINT:
    case LIGHT_SPOT:
    case LIGHT_AREA:
        light->visibility = visibility & (PATH_RAY_CAMERA | PATH_RAY_LIGHT_VISIBILITY);
        break;
    default:
        light->visibility = visibility & PATH_RAY_LIGHT_VISIBILITY;
        break;
    }

    light->random_id = hash_int_2d(hash_string(light->name.c_str()), 0);

    Shader *shader = nullptr;  
	if (pugi::xml_node nodeShader = xml_find_first_child(node, "shader"))
	{
        shader = state.create_shader();
		xml_read_shader_graph(state, shader, nodeShader);
        if (light->type == LIGHT_AMBIENT)
        {
//{{ robobeg: 2018-05-15
            shader->background = true;
//}} robobeg: 2018-05-15
            ShaderInput* pCurOutput = shader->graph->output()->input("Surface");
            if (pCurOutput != nullptr && pCurOutput->link != nullptr
                && pCurOutput->link->parent != nullptr
                && pCurOutput->link->parent->type == BackgroundNode::node_type)
            {
                BackgroundNode* background = static_cast<BackgroundNode*>(pCurOutput->link->parent);
                ShaderInput* binput = background->input("Color");
                float fLightingEffect = 1.f;
                ShaderInput* sinput = background->input("Strength");
                if (sinput && !sinput->link)
                {
                    fLightingEffect = background->strength;
                }
                if (binput && binput->link && binput->link->parent && binput->link->parent->type == EnvironmentTextureNode::node_type)
                {
                    EnvironmentTextureNode* pEnv = static_cast<EnvironmentTextureNode*>(binput->link->parent);
                    float4 quat = transform_to_quat(light->tfm);  quat.x = -quat.x; quat.y = -quat.y; quat.z = -quat.z;
                    EnvironmentMapInfo info;
                    info.m_tfm = transform_from_quat(quat);
                    info.m_strFilepath = pEnv->filename.c_str();
                    info.m_eProjection = pEnv->projection;
                    info.m_f3Color = state.fLightIntensity * state.vLightColor;
                    info.m_fLightingEffect = fLightingEffect;
                    info.m_max_bounces = light->max_bounces;
                    info.m_samples = light->samples;
                    state.add_environment_map(info);
                }
                else if (binput && binput->link == nullptr)
                {
                    EnvironmentMapInfo info;
                    info.m_tfm = transform_identity();
                    info.m_f3Color = background->color * (state.fLightIntensity * state.vLightColor);
                    info.m_fLightingEffect = fLightingEffect;
                    info.m_max_bounces = light->max_bounces;
                    info.m_samples = light->samples;
                    state.add_environment_map(info);
                }
            }
            shader = nullptr;
        }
        else
        {
            ShaderInput* pCurOutput = shader->graph->output()->input("Surface");
            if (pCurOutput != nullptr && pCurOutput->link != nullptr
                && pCurOutput->link->parent != nullptr
                && pCurOutput->link->parent->type == EmissionNode::node_type)
            {
                EmissionNode* emission = static_cast<EmissionNode*>(pCurOutput->link->parent);
                ShaderInput* cinput = emission->input("Color");
                ShaderInput* sinput = emission->input("Strength");
                if (cinput && sinput)
                {
                    bool clink = cinput->link != nullptr;
                    bool slink = sinput->link != nullptr;
                    if (clink == false && slink == false)
                    {
                        cinput->set(emission->color * state.vLightColor);
                        sinput->set(emission->strength * state.fLightIntensity);
                    }
                    else if (clink == false && slink == true)
                    {
                        cinput->set(emission->color * (state.fLightIntensity * state.vLightColor));
                    }
                    else if (clink == true && slink == false)
                    {
                        sinput->set(emission->strength * state.fLightIntensity);
                    }
                }
            }
        }
	}
    else
    {
        float3 color = make_float3(0, 0, 0);
        xml_read_float3(&color, node, "color");
        color = max(color, make_float3(0, 0, 0));
        if (light->type == LIGHT_AMBIENT)
        {
            EnvironmentMapInfo info;
            info.m_f3Color = color * (state.fLightIntensity * state.vLightColor);
            info.m_fLightingEffect = 1.f;
            info.m_max_bounces = light->max_bounces;
            info.m_samples = light->samples;
            state.add_environment_map(info);
        }
        else
        {
            shader = state.create_shader();
            ShaderGraph *graph = new ShaderGraph();
            EmissionNode *emission = new EmissionNode();
            emission->color = color * state.vLightColor;
            emission->strength = fStrength * state.fLightIntensity;
            graph->add(emission);
            graph->connect(emission->output("Emission"), graph->output()->input("Surface"));
            shader->set_graph(graph);
        }
	}
    if (shader != nullptr )
    {
	    shader->name = string_printf("default_light$%d", s_iCounter);
	    s_iCounter++;
        state.mark_used_shader(shader);
	    light->shader = shader;
	    state.scene->lights.push_back(light);

	    /* tag */
	    light->tag_update(state.scene);


        if (light->visibility & PATH_RAY_CAMERA )
        {
            switch (light->type)
            {
            case LIGHT_POINT:
                if (state.pUnitSphere != nullptr)
                {
                    Object* dummy_object = new Object();
                    float fVisualSize = max(0.f, (light->use_visual_size) ? light->visual_size : light->size);
                    dummy_object->tfm = transform_clear_scale(tfm) * transform_scale(fVisualSize, fVisualSize, fVisualSize);
                    dummy_object->motion.clear();
                    Mesh* mesh = state.pUnitSphere->clone();
                    mesh->used_shaders[0] = shader;
                    dummy_object->mesh = mesh;
                    dummy_object->visibility &= ~(PATH_RAY_SINGULAR | PATH_RAY_REFLECT | PATH_RAY_TRANSMIT | PATH_RAY_DIFFUSE | PATH_RAY_GLOSSY | PATH_RAY_VOLUME_SCATTER | PATH_RAY_SHADOW);
                    state.scene->meshes.push_back(mesh);
                    state.scene->objects.push_back(dummy_object);
                    light->dummy = dummy_object;
                }
                break;
            case LIGHT_SPOT:
                if (state.pUnitCircle != nullptr)
                {
                    Object* dummy_object = new Object();
                    float fVisualSize = max(0.f, (light->use_visual_size) ? light->visual_size : light->size);
                    dummy_object->tfm = transform_clear_scale(tfm) * transform_scale(fVisualSize, fVisualSize, fVisualSize);
                    dummy_object->motion.clear();
                    Mesh* mesh = state.pUnitCircle->clone();
                    mesh->used_shaders[0] = shader;
                    dummy_object->mesh = mesh;
                    dummy_object->visibility &= ~(PATH_RAY_SINGULAR | PATH_RAY_REFLECT | PATH_RAY_TRANSMIT | PATH_RAY_DIFFUSE | PATH_RAY_GLOSSY | PATH_RAY_VOLUME_SCATTER | PATH_RAY_SHADOW);
                    state.scene->meshes.push_back(mesh);
                    state.scene->objects.push_back(dummy_object);
                    light->dummy = dummy_object;
                }
                break;
            case LIGHT_AREA:
                if (state.pUnitSquare != nullptr)
                {
                    Object* dummy_object = new Object();
                    float fVisualSize = max(0.f, (light->use_visual_size) ? light->visual_size : light->size);
                    if ( light->use_size_y )
                    {
                        float fRatio = (light->size > 0.f) ? (light->size_y / light->size) : 1.f;
                        dummy_object->tfm = transform_clear_scale(tfm) * transform_scale(fVisualSize, fVisualSize * fRatio, fVisualSize);
                    }
                    else
                    {
                        dummy_object->tfm = transform_clear_scale(tfm) * transform_scale(fVisualSize, fVisualSize, fVisualSize);
                    }
                    dummy_object->motion.clear();
                    Mesh* mesh = state.pUnitSquare->clone();
                    mesh->used_shaders[0] = shader;
                    dummy_object->mesh = mesh;
                    dummy_object->visibility &= ~(PATH_RAY_SINGULAR | PATH_RAY_REFLECT | PATH_RAY_TRANSMIT | PATH_RAY_DIFFUSE | PATH_RAY_GLOSSY | PATH_RAY_VOLUME_SCATTER | PATH_RAY_SHADOW);
                    state.scene->meshes.push_back(mesh);
                    state.scene->objects.push_back(dummy_object);
                    light->dummy = dummy_object;
                }
                break;
            default:
                break;
            }
        }
    }
    else
    {
        delete light;
    }
}

/* Transform */

static void xml_read_transform(pugi::xml_node node, Transform& tfm)
{
	if(node.attribute("matrix")) {
		vector<float> matrix;

        if (xml_read_float_array(matrix, node, "matrix"))
        {
            if (matrix.size() == 16) {
                ProjectionTransform projection = *(ProjectionTransform*)&matrix[0];
                tfm = tfm * projection_to_transform(projection);
            }
            else if (matrix.size() == 12) {
                tfm = tfm * (*(Transform*)&matrix[0]);
            }
        }
	}

	if(node.attribute("translate")) {
		float3 translate = make_float3(0.0f, 0.0f, 0.0f);
		xml_read_float3(&translate, node, "translate");
		tfm = tfm * transform_translate(translate);
	}

	if(node.attribute("rotate")) {
		float4 rotate = make_float4(0.0f, 0.0f, 0.0f, 0.0f);
		xml_read_float4(&rotate, node, "rotate");
		tfm = tfm * transform_rotate(DEG2RADF(rotate.x), make_float3(rotate.y, rotate.z, rotate.w));
	}

	if(node.attribute("scale")) {
		float3 scale = make_float3(0.0f, 0.0f, 0.0f);
		xml_read_float3(&scale, node, "scale");
		tfm = tfm * transform_scale(scale);
	}
}

/* State */

//static void xml_read_state(XMLReadState& state, pugi::xml_node node)
//{
//	/* read shader */
//	string shadername;
//
//	if(xml_read_string(&shadername, node, "shader")) {
//		bool found = false;
//
//		foreach(Shader *shader, state.scene->shaders) {
//			if(shader->name == shadername) {
//				state.shader = shader;
//				found = true;
//				break;
//			}
//		}
//
//		if(!found)
//			fprintf(stderr, "Unknown shader \"%s\".", shadername.c_str());
//	}
//
//	xml_read_float(&state.dicing_rate, node, "dicing_rate");
//
//	/* read smooth/flat */
//	if(xml_equal_string(node, "interpolation", "smooth"))
//		state.smooth = true;
//	else if(xml_equal_string(node, "interpolation", "flat"))
//		state.smooth = false;
//}
/* Film - Layer */


static void xml_read_film(XMLReadState& state, pugi::xml_node node)
{
    Film* film = state.scene->film;
    bool bOk = xml_read_node(film, node);
    if (bOk == false)
    {
        state.report_xml_error(string_printf("read error while readnig a film node '%s'.", state.scene->film->name.c_str()));
        return;
    }

    if (pugi::xml_node nodeLayer = xml_find_first_child(node, "layer"))
    {
        bool bValue = false;

        static struct {
            enum PassType ePassType;
            const char*   pszPassType;
        } s_aPassTypes[] =
        {
            { PASS_DEPTH, "use_pass_z" },
            { PASS_MIST, "use_pass_mist" },
            { PASS_NORMAL, "use_pass_normal" },
            { PASS_MOTION, "use_pass_vector" },
            { PASS_UV, "use_pass_uv" },
            { PASS_OBJECT_ID, "use_pass_object_index" },
            { PASS_MATERIAL_ID, "use_pass_material_index" },
            { PASS_SHADOW, "use_pass_shadow" },
            { PASS_AO, "use_pass_ambient_occlusion" },
            { PASS_DIFFUSE_DIRECT, "use_pass_diffuse_direct" },
            { PASS_DIFFUSE_INDIRECT, "use_pass_diffuse_indirect" },
            { PASS_DIFFUSE_COLOR, "use_pass_diffuse_color" },
            { PASS_GLOSSY_DIRECT, "use_pass_glossy_direct" },
            { PASS_GLOSSY_INDIRECT, "use_pass_glossy_indirect" },
            { PASS_GLOSSY_COLOR, "use_pass_glossy_color" },
            { PASS_TRANSMISSION_DIRECT, "use_pass_transmission_direct" },
            { PASS_TRANSMISSION_INDIRECT, "use_pass_transmission_indirect" },
            { PASS_TRANSMISSION_COLOR, "use_pass_transmission_color" },
            { PASS_SUBSURFACE_DIRECT, "use_pass_subsurface_direct" },
            { PASS_SUBSURFACE_INDIRECT, "use_pass_subsurface_indirect" },
            { PASS_SUBSURFACE_COLOR, "use_pass_subsurface_color" },
            { PASS_EMISSION, "use_pass_emit" },
            { PASS_BACKGROUND, "use_pass_environment" },
#ifdef __KERNEL_DEBUG__
            { PASS_BVH_TRAVERSED_NODES, "eyesight.pass_debug_bvh_traversed_nodes"},
            { PASS_BVH_TRAVERSED_INSTANCES, "eyesight.pass_debug_bvh_traversed_instances"},
            { PASS_BVH_INTERSECTIONS, "eyesight.pass_debug_bvh_intersections"},
            { PASS_RAY_BOUNCES, "eyesight.pass_debug_ray_bounces"},
#endif //__KERNEL_DEBUG__
        };
        static struct {
            enum DenoiseFlag eDenoiseFlag;
            const char* pszDenoiseFlag;
        } s_aDenoiseFlags[] =
        {
            { DENOISING_DIFFUSE_DIR, "eyesight.denoising_diffuse_direct" },
            { DENOISING_DIFFUSE_IND, "eyesight.denoising_diffuse_indirect" },
            { DENOISING_GLOSSY_DIR, "eyesight.denoising_glossy_direct" },
            { DENOISING_GLOSSY_IND, "eyesight.denoising_glossy_indirect" },
            { DENOISING_TRANSMISSION_DIR, "eyesight.denoising_transmission_direct" },
            { DENOISING_TRANSMISSION_IND, "eyesight.denoising_transmission_indirect" },
            { DENOISING_SUBSURFACE_DIR, "eyesight.denoising_subsurface_direct" },
            { DENOISING_SUBSURFACE_IND, "eyesight.denoising_subsurface_indirect" },
            { DENOISING_SCATTER_DIR, "eyesight.denoising_scatter_direct" },
            { DENOISING_SCATTER_IND, "eyesight.denoising_scatter_indirect" },
            { DENOISING_EMISSION, "eyesight.denoising_emission" },
            { DENOISING_BACKGROUND, "eyesight.denoising_background" },
        };

        array<Pass> passes;
        {
            const array<Pass>& curpasses = film->passes;
            Pass::add(PASS_COMBINED, passes);
            for (int i = 0; i < ARRAY_SIZE(s_aPassTypes); i++ )
            {
                bValue = Pass::contains(curpasses, s_aPassTypes[i].ePassType); 
                xml_read_bool(&bValue, nodeLayer, s_aPassTypes[i].pszPassType);
                if (bValue)
                    Pass::add(s_aPassTypes[i].ePassType, passes);
            }
        }
        //film->tag_passes_update(state.scene, passes);
        film->passes = passes;
        xml_read_float(&film->pass_alpha_threshold, nodeLayer, "pass_alpha_threshold");

        int cur_denoising_flags = film->denoising_flags;
        bValue = state.session_params.use_denoising;
        xml_read_bool(&bValue, nodeLayer, "eyesight.use_denoising");
        if (bValue == true)
        {
            int denoising_flags = 0;
            for (int i = 0; i < ARRAY_SIZE(s_aDenoiseFlags); i++)
            {
                bValue = (cur_denoising_flags & s_aDenoiseFlags[i].eDenoiseFlag ) != 0;
                xml_read_bool(&bValue, nodeLayer, s_aDenoiseFlags[i].pszDenoiseFlag);
                if (bValue == true)
                    denoising_flags |= s_aDenoiseFlags[i].eDenoiseFlag;
            }

            if (denoising_flags != 0 )
            {
                bValue = (cur_denoising_flags & DENOISING_AO) != 0;
                xml_read_bool(&bValue, nodeLayer, "eyesight.denoising_ao");
                if ( bValue == true )
                    denoising_flags |= DENOISING_AO;
                {
                    string strColorWeighting;
                    if (xml_read_string(&strColorWeighting, nodeLayer, "eyesight.denoising_color_weighting"))
                    {
                        if (strColorWeighting == "luminance")
                            state.session_params.denoising_color_weighting = COLOR_WEIGHTING_LUMINANCE;
                        else if (strColorWeighting == "max_channel")
                            state.session_params.denoising_color_weighting = COLOR_WEIGHTING_MAX_CHANNEL;
                        else if (strColorWeighting == "average")
                            state.session_params.denoising_color_weighting = COLOR_WEIGHTING_AVERAGE;
                        else
                        {
                            state.report_xml_error(string_printf("Undefined 'eyesight.denoising_color_weighting' type '%s'", strColorWeighting.c_str()));
                        }
                    }
                }
                xml_read_float(&state.session_params.denoising_clamp_difference, nodeLayer, "eyesight.denoising_clamp_difference");
                xml_read_float(&state.session_params.denoising_clean_clamp_difference, nodeLayer, "eyesight.denoising_clean_clamp_difference");
                xml_read_float(&state.session_params.denoising_ao_clamp_difference, nodeLayer, "eyesight.denoising_ao_clamp_difference");
                xml_read_int(&state.session_params.denoising_radius, nodeLayer, "eyesight.denoising_radius");
                state.session_params.denoising_radius = max(state.session_params.denoising_radius, 0);
//{{ robobeg: 2018-05-28
                xml_read_int(&state.session_params.denoising_final_radius, nodeLayer, "eyesight.denoising_final_radius");
                state.session_params.denoising_final_radius = clamp(state.session_params.denoising_radius, 0, state.session_params.denoising_radius);
                xml_read_int(&state.session_params.denoising_temporal_radius, nodeLayer, "eyesight.denoising_temporal_radius");
                state.session_params.denoising_temporal_radius = max(state.session_params.denoising_temporal_radius, 0);
                xml_read_int(&state.session_params.denoising_final_temporal_radius, nodeLayer, "eyesight.denoising_final_temporal_radius");
                state.session_params.denoising_final_temporal_radius = clamp(state.session_params.denoising_final_temporal_radius, 0, state.session_params.denoising_temporal_radius);
                xml_read_float(&state.session_params.denoising_temporal_factor, nodeLayer, "eyesight.denoising_temporal_factor");
//}} robobeg: 2018-05-28
                xml_read_float(&state.session_params.denoising_strength, nodeLayer, "eyesight.denoising_strength");
//{{ robobeg: 2018-01-18
                xml_read_float(&state.session_params.denoising_clean_strength, nodeLayer, "eyesight.denoising_clean_strength");
                xml_read_float(&state.session_params.denoising_ao_strength, nodeLayer, "eyesight.denoising_ao_strength");
//}} robobeg: 2018-01-18

                xml_read_float(&state.session_params.denoising_feature_strength, nodeLayer, "eyesight.denoising_feature_strength");
                //xml_read_float(&state.session_params.denoising_shadow_strength, nodeLayer, "eyesight.denoising_shadow_strength");
                xml_read_float(&state.session_params.denoising_etc_strength, nodeLayer, "eyesight.denoising_etc_strength");
#ifdef __DENOISING_ENHANCE_DOF__
                xml_read_float(&state.session_params.denoising_dof_radius, nodeLayer, "eyesight.denoising_dof_radius");
                xml_read_float(&state.session_params.denoising_clean_dof_radius, nodeLayer, "eyesight.denoising_clean_dof_radius");
                xml_read_float(&state.session_params.denoising_ao_dof_radius, nodeLayer, "eyesight.denoising_ao_dof_radius");
                xml_read_float(&state.session_params.denoising_etc_dof_radius, nodeLayer, "eyesight.denoising_etc_dof_radius");
#endif __DENOISING_ENHANCE_DOF__

                xml_read_float(&state.session_params.denoising_feature_clamp_difference, nodeLayer, "eyesight.denoising_feature_clamp_difference");
                xml_read_bool(&state.session_params.denoising_relative_pca, nodeLayer, "eyesight.denoising_relative_pca");
                xml_read_float(&state.session_params.denoising_roughness_threshold, nodeLayer, "eyesight.denoising_roughness_threshold");
                {
                    bool bValue = (cur_denoising_flags & DENOISING_STORE_PASSES) != 0;
                    xml_read_bool(&bValue, nodeLayer, "eyesight.denoising_store_passes");
                    if (bValue)
                        denoising_flags |= DENOISING_STORE_PASSES;
                }
//{{ robobeg: 2018-08-19, TRUE_TEMPORAL_DENOISING
                if (state.animation == true && state.session_params.denoising_final_temporal_radius > 0)
                {
                    denoising_flags |= DENOISING_TEMPORAL_RESULT;
                }
//}} robobeg: 2018-08-19, TRUE_TEMPORAL_DENOISING
                film->denoising_flags = denoising_flags;
                film->denoising_roughness_threshold = state.session_params.denoising_roughness_threshold;
                state.session_params.use_denoising = true;
            }
            else
            {
                film->denoising_flags = 0;
                film->denoising_roughness_threshold = 0.f;
                state.session_params.use_denoising = false;
            }
        }
        else
        {
            film->denoising_flags = 0;
            film->denoising_roughness_threshold = 0.f;
            state.session_params.use_denoising = false;
        }
    }
}

static void xml_read_integrator(XMLReadState& state, pugi::xml_node node)
{
    bool bOk = xml_read_node( state.scene->integrator, node);
    if (bOk == false)
    {
        state.report_xml_error(string_printf("read error while readnig a integrator node '%s'.", state.scene->integrator->name.c_str()));
        return;
    }
    xml_read_bool(&state.session_params.progressive_refine, node, "eyesight.use_progressive_refine");
    {
        std::string strTileOrder;
        if (xml_read_string(&strTileOrder, node, "eyesight.tile_order"))
        {
            if (strTileOrder == "center")
                state.session_params.tile_order = TILE_CENTER;
            else if (strTileOrder == "right_to_left")
                state.session_params.tile_order = TILE_RIGHT_TO_LEFT;
            else if (strTileOrder == "left_to_right")
                state.session_params.tile_order = TILE_LEFT_TO_RIGHT;
            else if (strTileOrder == "top_to_bottom")
                state.session_params.tile_order = TILE_TOP_TO_BOTTOM;
            else if (strTileOrder == "bottom_to_top")
                state.session_params.tile_order = TILE_BOTTOM_TO_TOP;
            else if (strTileOrder == "hilbert_spiral")
                state.session_params.tile_order = TILE_HILBERT_SPIRAL;
            else
            {
                state.report_xml_error(string_printf("undefined 'eyesight.tile_order' type '%s'", strTileOrder.c_str()));
            }
        }
    }

    xml_read_bool(&state.bUseAnimatedSeed, node, "eyesight.use_animated_seed");

//{{ robobeg: 2018-03-14, MESH_LIGHT_SAMPLING_WEIGHT
    xml_read_int(&state.mesh_light_sampling_weight, node, "eyesight.mesh_light_sampling_weight");
//}} robobeg: 2018-03-14, MESH_LIGHT_SAMPLING_WEIGHT

    if (state.coption_samples == 0)
    {
        xml_read_int(&state.session_params.samples, node, "eyesight.samples");
    }
    xml_read_int(&state.session_params.tile_size.x, node, "eyesight.tile_x");
    xml_read_int(&state.session_params.tile_size.y, node, "eyesight.tile_y");
    //if (state.strActiveCamera.empty() == true && (state.uResourceImportFlags & RESOURCE_IMPORT_COLLADA_CAMERA) == 0 )
    //{
    //    xml_read_string(&state.strActiveCamera, node, "camera");
    //}

    xml_read_bool(&state.scene->params.use_bvh_spatial_split, node, "eyesight.use_bvh_spatial_split");
    xml_read_bool(&state.scene->params.use_bvh_unaligned_nodes, node, "eyesight.use_bvh_unaligned_nodes");
    xml_read_int(&state.scene->params.num_bvh_time_steps, node, "eyesight.num_bvh_time_steps");
	
//{{ azureheaven : 2019-01-21, Subdivision
	xml_read_float(&state.session_params.dicing_rate, node, "eyesight.dicing_rate");
    xml_read_float(&state.session_params.offscreen_dicing_scale, node, "eyesight.offscreen_dicing_scale");
	xml_read_int(&state.session_params.max_subdivisions, node, "eyesight.max_subdivisions");
//}} azureheaven : 2019-01-21, Subdivision
	
//{{ azureheaven, 2019-01-23, Adaptive Image Resolution
	xml_read_bool(&state.scene->params.use_mip, node, "eyesight.use_mip");
	xml_read_bool(&state.scene->params.show_mip_lvl, node, "eyesight.show_mip_lvl");
	xml_read_float(&state.scene->params.texel_per_pixel, node, "eyesight.texel_per_pixel");
	xml_read_int(&state.scene->params.max_mip_lvl, node, "eyesight.max_mip_lvl");
//}} azureheaven, 2019-01-23, Adaptive Image Resolution
}


static void xml_read_curves(XMLReadState& state, pugi::xml_node node)
{
    CurveSystemManager *curve_system_manager = state.scene->curve_system_manager;

    bool bOk = xml_read_node(curve_system_manager, node);
    if (bOk == false)
    {
        state.report_xml_error(string_printf("read error while readnig a curves node '%s'.", curve_system_manager->name.c_str()));
        return;
    }

    curve_system_manager->use_tangent_normal_geometry = false;
    curve_system_manager->use_encasing = true;
    curve_system_manager->line_method = CURVE_CORRECTED;
    curve_system_manager->triangle_method = CURVE_CAMERA_TRIANGLES;

    if (curve_system_manager->use_curves )
    {
        /* Triangles */
        switch (curve_system_manager->primitive)
        {
        case CURVE_TRIANGLES:
            /* camera facing planes */
            if (curve_system_manager->curve_shape == CURVE_RIBBON)
            {
                curve_system_manager->triangle_method = CURVE_CAMERA_TRIANGLES;
                curve_system_manager->resolution = 1;
            }
            else if (curve_system_manager->curve_shape == CURVE_THICK)
            {
                curve_system_manager->triangle_method = CURVE_TESSELATED_TRIANGLES;
            }
            break;
        case CURVE_LINE_SEGMENTS:
  
            if (curve_system_manager->curve_shape == CURVE_RIBBON)
            {
                /* tangent shading */
                curve_system_manager->line_method = CURVE_UNCORRECTED;
                curve_system_manager->use_backfacing = false;
                curve_system_manager->use_tangent_normal_geometry = true;
            }
            else if (curve_system_manager->curve_shape == CURVE_THICK)
            {
                curve_system_manager->line_method = CURVE_ACCURATE;
                curve_system_manager->use_encasing = false;
            }
            break;
        case CURVE_SEGMENTS:
            if (curve_system_manager->curve_shape == CURVE_RIBBON)
            {
                curve_system_manager->primitive = CURVE_RIBBONS;
                curve_system_manager->use_backfacing = false;
            }
            break;
        case CURVE_RIBBONS:
            break;
        default:
            state.report_xml_error(string_printf("curves node 'primitive' type has an undefined value"));
            break;
        }
    }
}

/* Format */

static void xml_read_movie_format(XMLReadState& state, pugi::xml_node node)
{
    MovieFormat format;

    bool bOk = xml_read_node(&format, node);
    if (bOk == false)
    {
        state.report_xml_error(string_printf("read error while readnig a movie_format node"));
        return;
    }

    for (pugi::xml_attribute_iterator ait = node.attributes_begin(); ait != node.attributes_end(); ++ait )
    {
        if (ait->name() == nullptr || strcmp(ait->name(), "ext") != 0
            || ait->value() == nullptr || *ait->value() == 0 )
            continue;
        std::string strExt = boost::algorithm::to_lower_copy(std::string(ait->value()));
        if (strExt.front() != '.')
            strExt = "." + strExt;
        if (format.ext.empty() == true)
            format.ext = strExt;
        else
            format.exts.push_back(strExt);
    }//for

    if (format.container.empty() == true || format.encoder.empty() == true)
    {
        state.report_xml_error(string_printf("Either container or encoder is not specified."));
        return;
    }

    if (format.name.empty() == false)
    {
        for (auto it = state.vecMovieFormat.begin(); it != state.vecMovieFormat.end(); it++ )
        {
            if (it->name == format.name)
            {
                state.report_xml_error(string_printf("MovieFormat '%s' is redefined.", it->name.c_str()));
                return;
            }
        }
    }

    if (movie_check_format_supported(format.container) == false)
    {
        state.report_xml_error(string_printf("Container '%s' is not supported.", format.container.c_str()));
        return;
    }
    if (movie_check_format_codec_compatible(format.container, format.encoder) == false)
    {
        state.report_xml_error(string_printf("Container '%s' and Encoder '%s' is not compatible.", format.container.c_str(), format.encoder.c_str()));
        return;
    }
    if (movie_check_codec_pixelformat_compatible(format.encoder, format.pixelformat) == false)
    {
        state.report_xml_error(string_printf("Container '%s' and Encoder '%s' is not compatible.", format.container.c_str(), format.encoder.c_str()));
        return;
    }

    if ( pugi::xml_node node_avoptions = node.child("avoptions") )
    {
        for (pugi::xml_node subnode = node_avoptions.first_child(); subnode; subnode = subnode.next_sibling())
        {
            const char* name = subnode.name();
            if (name == nullptr || strcmp(name, "avoption") != 0)
                continue;
            ustring uName;
            if (xml_read_ustring(&uName, subnode, "name") && uName.empty() == false)
            {
                std::string value;
                xml_read_string(&value, subnode, "value");
                format.avoptions.push_back(std::make_pair(uName, value));
            }
        }
    }

    state.vecMovieFormat.push_back(std::move(format));
}


static void xml_read_image_format(XMLReadState& state, pugi::xml_node node)
{
    ImageFormat format;

    bool bOk = xml_read_node(&format, node);
    if (bOk == false)
    {
        state.report_xml_error(string_printf("read error while readnig a image_format node"));
        return;
    }

    ustring uformat;
    xml_read_ustring(&uformat, node, "format");
    if (uformat.empty() == true)
    {
        state.report_xml_error(string_printf("'format' is not specified in a image_format node"));
        return;
    }
    unsigned uSubFormat = 0;
    EImageFormat eFormat = util_image_format_from_ext(uformat.c_str(), uSubFormat);
    if (eFormat == IMAGE_FORMAT_UNDEFINED)
    {
        state.report_xml_error(string_printf("format '%s' is not supported.", uformat.c_str()));
        return;
    }

    format.format = eFormat;
    if (format.name.empty() == false)
    {
        for (auto it = state.vecImageFormat.begin(); it != state.vecImageFormat.end(); it++)
        {
            if (it->name == format.name)
            {
                state.report_xml_error(string_printf("ImageFormat '%s' is redefined.", it->name.c_str()));
                return;
            }
        }
    }

    if (false == (format.nchannels == 1 || format.nchannels == 3 || format.nchannels == 4))
    {
        state.report_xml_error(string_printf("nchannels '%d' is not supported.", format.nchannels));
        return;
    }

    if (pugi::xml_node node_avoptions = node.child("attributes"))
    {
        for (pugi::xml_node subnode = node_avoptions.first_child(); subnode; subnode = subnode.next_sibling())
        {
            const char* name = subnode.name();
            if (name == nullptr || strcmp(name, "attribute") != 0)
                continue;
            ustring uName;
            string strValue;

            xml_read_ustring(&uName, subnode, "name");
            xml_read_string(&strValue, subnode, "value");

            if (uName.empty() == true)
            {
                state.report_xml_error(string_printf("attribute 'name' is not specified."));
                return;
            }

            int iEnumType = 0;
            bool bRet = xml_read_enum(&iEnumType, ImageAttribute::type_enum, subnode, "type");
            if (bRet == false)
            {
                state.report_xml_error(string_printf("attribute 'type' is invalid."));
                return;
            }

            ImageAttribute attribute;
            attribute.name = uName;
            attribute.type = TypeDesc::BASETYPE(iEnumType);
            attribute.value = strValue;

            format.attributes.push_back(std::move(attribute));
        }
    }

    state.vecImageFormat.push_back(std::move(format));
}


/* Scene */

static void xml_read_include(XMLReadState& state, pugi::xml_document& doc, const string& src, bool bCheckVersion);

static void xml_read_scene(XMLReadState& state, pugi::xml_node scene_node)
{
    for (pugi::xml_node node = scene_node.first_child(); node; node = node.next_sibling()) 
    {
        if (string_iequals(node.name(), "group"))
        {
            xml_read_group(state, node);
        }
        else if (string_iequals(node.name(), "film"))
        {
            xml_read_film(state, node);
        }
        else if (string_iequals(node.name(), "integrator"))
        {
            xml_read_integrator(state, node);
        }
        else if (string_iequals(node.name(), "postprocess"))
        {
            xml_read_postprocess(state, node);
        }
        else if (string_iequals(node.name(), "curves"))
        {
            xml_read_curves(state, node);
        }
		else if(string_iequals(node.name(), "camera")) 
        {
            if ( (state.uResourceImportFlags & RESOURCE_IMPORT_COLLADA_CAMERA) == 0 )
			    xml_read_camera(state, node);
		}
		else if(string_iequals(node.name(), "material")) 
        {
			xml_read_material(state, node);
		}
        else if (string_iequals(node.name(), "background"))
        {
            if (state.include_level == 1)
                xml_read_background(state, node);
            else
            {
                state.report_xml_error(string_printf("<background> node should be under the top node"));
            }
		}
		//else if(string_iequals(node.name(), "mesh")) 
  //      {
  //          if ( (state.uResourceImportFlags & RESOURCE_IMPORT_COLLADA_OBJECT) == 0 )
		//	    xml_read_mesh(state, node);
		//}
		else if(string_iequals(node.name(), "light")) 
        {
            if ( ( state.uResourceImportFlags & RESOURCE_IMPORT_COLLADA_LIGHT ) == 0
                || (state.uResourceImportFlags & RESOURCE_IMPORT_XML_LIGHT) != 0 )
			    xml_read_light(state, node);
		}
		else if(string_iequals(node.name(), "transform"))
		{
			Transform oldTransform = state.tfm;
			//XMLReadState substate = state;

			//xml_read_transform(node, substate.tfm);
			//xml_read_scene(substate, node);
			xml_read_transform(node, state.tfm);
			xml_read_scene(state, node);
			state.tfm = oldTransform;
		}
		else if(string_iequals(node.name(), "preset")) 
        {
            pugi::xml_attribute name_attr = node.attribute("name");
            std::string strNameAttr;
            if (name_attr && name_attr.value() )
                strNameAttr = name_attr.value();

            if (state.strActivePreset.empty() == true || state.strActivePreset == strNameAttr )
            {
                if (state.bPresetProcessed == false)
                {
                    state.bPresetProcessed = true;
                    Transform oldTransform = state.tfm;
                    state.tfm = state.tfm * transform_euler(state.vPresetEuler);
                    xml_read_scene(state, node);
                    state.tfm = oldTransform;
                }
                else if (state.strActivePreset.empty() == false )
                {
                    state.report_xml_error(string_printf("<preset name='%s'> is already defined", strNameAttr.c_str()));
                }
            }
		}
        else if (string_iequals(node.name(), "movie_format"))
        {
            xml_read_movie_format(state, node);
        }
        else if (string_iequals(node.name(), "image_format"))
        {
            xml_read_image_format(state, node);
        }
		else if(string_iequals(node.name(), "include"))
        {
			string src;
			if(xml_read_string(&src, node, "src"))
            {
                pugi::xml_document* pDoc = new pugi::xml_document;
                state.vecXmlDoc.push_back(pDoc);
                xml_read_include(state, *pDoc, src, false);
            }
		}
		else
        {
            state.report_xml_error(string_printf("Unknown node \"%s\".", node.name()));
        }
	}
}

/* Include */

static void xml_read_include(XMLReadState& state, pugi::xml_document& doc, const string& src, bool bCheckVersion)
{
	/* open XML document */


	pugi::xml_parse_result parse_result;
    parse_result.offset = 0;

    string path = path_standardized_join(state.base, src);
    parse_result.status = read_xml_doc_from_file(doc, path.c_str());
    if (!parse_result)
    {
        parse_result = doc.load_file(path.c_str());
    }

	if(parse_result)
	{
		//XMLReadState substate = state;
		//std::string strOldBase = state.base;
        std::string strVersion;
		//state.base = path_dirname(path);

        pugi::xml_node kog_lego = doc.child(EYESIGHT_XML_TAG);
        std::string strCurVersion = string_printf("%d.%d", EYESIGHT_VERSION_MAJOR, EYESIGHT_VERSION_MINOR);
        if (kog_lego && (bCheckVersion == false || xml_read_string(&strVersion, kog_lego, "version") && strVersion == strCurVersion) )
        {
            state.include_level++;
            xml_read_scene(state, kog_lego);
            state.include_level--;
		    //state.base = strOldBase;
        }
        else
        {
            state.report_xml_error(string_printf("%s format error: the file format or version is incompatible.", src.c_str()));
        }
	}
	else 
	{
        state.report_xml_error(string_printf("%s read error: %s", src.c_str(), parse_result.description()));
	}
}

//static void _EnlargeGround(float3& vmin, float3& vmax, float3 p1, float3 p2)
//{
//    float fGroundHeight = vmin.z;
//    if (p1.z > fGroundHeight && p2.z < fGroundHeight)
//    {
//    }
//    else if (p2.z > fGroundHeight && p1.z < fGroundHeight)
//    {
//        float3 tmp = p1;
//        p1 = p2;
//        p2 = tmp;
//    }
//    else
//        return;
//
//    float fRatio = (p1.z - fGroundHeight ) / (p1.z - p2.z);
//
//    float3 vP = lerp(p1, p2, fRatio);
//    vP.z = fGroundHeight;
//    vmin = min(vmin, vP);
//    vmax = max(vmax, vP);
//
//}

CCL_NAMESPACE_END

/* File */
bool ccl::xml_read_file(XmlReadFileParam& param)
{
    if (param.scene == nullptr)
		return false;

    ccl::XMLReadState state(param.session_params, param.buffer_params);

    state.coption_samples = param.session_params.samples;

    state.add_environment_map(param.envMap);

    state.scene = param.scene;
    state.postprocess = param.postprocess;
    state.postprocessGraph = nullptr;
	state.tfm = transform_identity();
	//state.dicing_rate = 1.0f;
    state.animation = param.bAnimation;
    state.vecMovieFormat = param.vecMovieFormat;
    state.vecImageFormat = param.vecImageFormat;
    state.base = g_upCyclesStandalone->GetExecutingpath();
    state.uResourceImportFlags = param.uResourceImportFlags;
    //state.bColladaClockwiseWinding = param.bColladaClockwise;
    state.strActivePreset = param.strPreset;

    state.vPresetEuler = param.vPresetEuler;
    state.strActivePostprocess = param.strPostprocess;
    state.strActiveCamera = param.strCamera;
    state.bShowLight = param.bShowLight;
    state.bUseAnimatedSeed = param.bUseAnimatedSeed;
    state.fLightIntensity = param.fLightIntensity;
    state.vLightColor = param.vLightColor;
//{{ azureheaven: 20190228, spot control
	state.strNodeIdToHide = param.strNodeIdToHide;
//}} azureheaven: 20190228, spot control
    state.vecStrParam = param.vecStrParam;
    state.buffer_x = param.buffer_params.width;
    state.buffer_y = param.buffer_params.height;
    if (state.buffer_x > 0)
        param.scene->camera->width = param.scene->camera->full_width = state.resolution_x = state.buffer_x;
    if (state.buffer_y > 0)
        param.scene->camera->height = param.scene->camera->full_height = state.resolution_y = state.buffer_y;

    state.mark_used_shader(param.scene->default_surface);
    state.mark_used_shader(param.scene->default_light);
//{{ robobeg: 20-18-05-15
    state.mark_used_shader(param.scene->default_background_light);
    state.mark_used_shader(param.scene->default_world);
//}} robobeg: 20-18-05-15
    state.mark_used_shader(param.scene->default_background);
    state.mark_used_shader(param.scene->default_empty);

    //if (param.bShowLight == true)
    {
        extern double g_adSphereVertices[486];
        extern double g_adSphereNormals[486];
        extern int   g_aiSphereIndices[1920];

        state.pUnitSphere = new Mesh;
        vector<float3> P;
        P.resize(162);
        for (int i = 0; i < 162; i++)
        {
            P[i].x = (float)g_adSphereVertices[i * 3];
            P[i].y = (float)g_adSphereVertices[i * 3+1];
            P[i].z = (float)g_adSphereVertices[i * 3+2];
        }
        state.pUnitSphere->verts = P;
        state.pUnitSphere->used_shaders.push_back(param.scene->default_light);
        state.pUnitSphere->name = "$$DUMMY_SPHERE$$";
        state.pUnitSphere->reserve_mesh(162, 320);
        for (int i = 0; i < 320; i++)
        {
            state.pUnitSphere->add_triangle(g_aiSphereIndices[i * 6 + 0], g_aiSphereIndices[i * 6 + 2], g_aiSphereIndices[i * 6 + 4], 0, true);
        }
        state.pUnitSphere->skip_transform_apply = true;
        state.pUnitSphere->add_face_normals();
        Attribute* attr_vN = state.pUnitSphere->attributes.add(ATTR_STD_VERTEX_NORMAL);
        float3 *vN = attr_vN->data_float3();
        for(int i = 0; i < 320; i++)
        {
            const Mesh::Triangle& triangle = state.pUnitSphere->get_triangle(i);
            vN[triangle.v[0]] = make_float3((float)g_adSphereNormals[g_aiSphereIndices[i * 6 + 1] * 3],
                (float)g_adSphereNormals[g_aiSphereIndices[i * 6 + 1] * 3 + 1],
                (float)g_adSphereNormals[g_aiSphereIndices[i * 6 + 1] * 3 + 2]);
            vN[triangle.v[1]] = make_float3((float)g_adSphereNormals[g_aiSphereIndices[i * 6 + 3] * 3],
                (float)g_adSphereNormals[g_aiSphereIndices[i * 6 + 3] * 3 + 1],
                (float)g_adSphereNormals[g_aiSphereIndices[i * 6 + 3] * 3 + 2]);
            vN[triangle.v[2]] = make_float3((float)g_adSphereNormals[g_aiSphereIndices[i * 6 + 5] * 3],
                (float)g_adSphereNormals[g_aiSphereIndices[i * 6 + 5] * 3 + 1],
                (float)g_adSphereNormals[g_aiSphereIndices[i * 6 + 5] * 3 + 2]);
        }
    }
    //if (param.bShowLight == true)
    {
        extern double g_adCircleVertices[96];
        //extern double g_adCircleNormals[3];
        extern int g_aiCircleIndices[180];

        state.pUnitCircle = new Mesh;
        vector<float3> P;
        P.resize(32);
        for (int i = 0; i < 32; i++)
        {
            P[i].x = (float)g_adCircleVertices[i * 3];
            P[i].y = (float)g_adCircleVertices[i * 3 + 1];
            P[i].z = (float)g_adCircleVertices[i * 3 + 2];
        }
        state.pUnitCircle->verts = P;
        state.pUnitCircle->used_shaders.push_back(param.scene->default_light);
        state.pUnitCircle->name = "$$DUMMY_CIRCLE$$";
        state.pUnitCircle->reserve_mesh(32, 30);
        for (int i = 0; i < 30; i++)
        {
            state.pUnitCircle->add_triangle(g_aiCircleIndices[i * 6 + 0], g_aiCircleIndices[i * 6 + 2], g_aiCircleIndices[i * 6 + 4], 0, false);
        }
        state.pUnitCircle->skip_transform_apply = true;
        state.pUnitCircle->add_face_normals();
    }
    //if (param.bShowLight == true)
    {
        extern double g_adSquareVertices[12];
        extern int g_aiSquareIndices[12];

        state.pUnitSquare = new Mesh;
        vector<float3> P;
        P.resize(4);
        for (int i = 0; i < 4; i++)
        {
            P[i].x = (float)g_adSquareVertices[i * 3];
            P[i].y = (float)g_adSquareVertices[i * 3 + 1];
            P[i].z = (float)g_adSquareVertices[i * 3 + 2];
        }
        state.pUnitSquare->verts = P;
        state.pUnitSquare->used_shaders.push_back(param.scene->default_light);
        state.pUnitSquare->name = "$$DUMMY_SQUARE$$";
        state.pUnitSquare->reserve_mesh(4, 2);
        for (int i = 0; i < 2; i++)
        {
            state.pUnitSquare->add_triangle(g_aiSquareIndices[i * 6 + 0], g_aiSquareIndices[i * 6 + 2], g_aiSquareIndices[i * 6 + 4], 0, false);
        }
        state.pUnitSquare->skip_transform_apply = true;
        state.pUnitSquare->add_face_normals();
    }

    {
        {
            bool bParseError = false;
            {
                pugi::xml_document* pDoc = new pugi::xml_document;
                state.vecXmlDoc.push_back(pDoc);

                state.base = path_dirname(param.strFilepath);
                ccl::xml_read_include(state, *pDoc, path_filename(param.strFilepath), false);
                if (state.has_error_reported() == true)
                {
                    bParseError = true;
                }
            }

            if (bParseError == false && param.vecExtraPath.empty() == false)
            {
                foreach(const std::string& strPath, param.vecExtraPath)
                {
                    if (strPath.empty() == true)
                        continue;
                    pugi::xml_document* pDoc = new pugi::xml_document;
                    state.vecXmlDoc.push_back(pDoc);
                    state.base = path_dirname(strPath);
                    ccl::xml_read_include(state, *pDoc, path_filename(strPath), false);
                    if (state.has_error_reported() == true)
                    {
                        bParseError = true;
                        break;
                    }
                }
            }



if (bParseError == true)
{
    state.mapXmlGroup.clear();
    foreach(pugi::xml_document* pDoc, state.vecXmlDoc)
    {
        delete pDoc;
    }
    state.vecXmlDoc.clear();
    g_upCyclesStandalone->Exit(EXIT_FAILURE);
    return false;
}
        }

        state.base = g_upCyclesStandalone->GetExecutingpath();

        state.add_environment_map(state.envMapBackground);

        foreach(const auto& info, param.vecDaeFilepath)
        {
            ccl::ColladaImportSettings settings;

            settings.pathbase = path_dirname(info.m_strFilepath);
            settings.exebase = param.strExeBase;
            settings.filename = path_filename(info.m_strFilepath);
            settings.dae_clockwise = info.m_bClockwise;
            settings.dae_translation = info.m_f3Translation;
            settings.dae_rotation = info.m_f3Rotation;
            settings.dae_scale = info.m_fScale;
            settings.material_scale = info.m_fMaterialScale;
            settings.ao_scale = info.m_fAOScale;
            settings.overlap_tolerant = info.m_bOverlapTolerant;

            ccl::ColladaDocumentImporter writer(&state, &settings);
            writer.import();

            if (state.has_error_reported() == true)
            {
                g_upCyclesStandalone->Exit(EXIT_FAILURE);
            }
        }

        for (auto iter = state.scene->lights.begin(); iter != state.scene->lights.end();)
        {
            Light* light = *iter;
            if (light == nullptr)
            {
                state.scene->lights.erase(iter);
                continue;
            }
            if (light->type == LIGHT_AMBIENT && light->shader == state.scene->default_world)
            {
                delete light;
                state.scene->lights.erase(iter);
                continue;
            }
            iter++;
        }


        std::pair<bool, bool> pairLightSample = xml_read_shader_graph_for_background(state, state.scene->default_world, state.background_shader_graph);
        state.background_shader_graph = nullptr;
        if (pairLightSample.first == true)
        {
            Light* light = new Light();
            light->type = LIGHT_AMBIENT;
            light->shader = state.scene->default_world;
            light->use_mis = pairLightSample.second;
            //if (node)
            //{
            //    xml_read_int(&light->map_resolution, node, "sample_map_resolution");
            //    xml_read_int(&light->max_bounces, node, "max_bounces");
            //    xml_read_int(&light->samples, node, "samples");
            //}

            light->map_resolution = state.background_sample_map_resolution;
            light->max_bounces = state.envMapBackground.m_max_bounces;
            light->samples = state.envMapBackground.m_samples;
            state.scene->lights.push_back(light);
            light->random_id = hash_int_2d(hash_string("$$WORLD_LIGHT$$"), 0);
            light->tag_update(state.scene);

        }

        state.mapXmlGroup.clear();
        foreach(pugi::xml_document* pDoc, state.vecXmlDoc)
        {
            delete pDoc;
        }
        state.vecXmlDoc.clear();

        if (state.bCameraSetted == false)
            state.report_error(XMLReadState::ERROR_RENDER_DEVICE, "No camera information is found.");

        if (state.has_error_reported() == true)
        {
            g_upCyclesStandalone->Exit(EXIT_FAILURE);
        }
    }

    //if (eGroundType != GROUND_NONE || eCameraModType != CAMERA_MOD_NONE)
    {
        ccl::BoundBox bbox = BoundBox::empty;
        bbox = BoundBox::empty;
        foreach(Mesh* mesh, param.scene->meshes)
        {
            mesh->compute_bounds();
        }
        foreach(Object* object, param.scene->objects)
        {
            object->compute_bounds(false);
            bbox.grow_safe(object->bounds);
        }

        float3 vBoxCenter = bbox.center();
        ccl::float3 vBoxSize = bbox.size();
        float fBoxRadius = ccl::len(vBoxSize) * 0.5f;

        if (param.eGroundType != GROUND_NONE)
        {
            float3 bmin = bbox.min;
            float3 bsize = vBoxCenter - bmin;
            bsize.x = max(bsize.x * 4, 1000000.f);
            bsize.y = max(bsize.y * 4, 1000000.f);
            //bsize.x = bsize.x * 4;
            //bsize.y = bsize.y * 4;

            vector<float3> P;
            P.resize(4);

            float fGroundHeight = 0.f;
            if (param.bAbsGroundHeight)
                fGroundHeight = param.fGroundHeight - 0.0001f;
            else
                fGroundHeight = bmin.z - param.fGroundHeight - 0.0001f;

            P[0] = make_float3(vBoxCenter.x - bsize.x, vBoxCenter.y - bsize.y, fGroundHeight);
            P[1] = make_float3(vBoxCenter.x + bsize.x, vBoxCenter.y - bsize.y, fGroundHeight);
            P[2] = make_float3(vBoxCenter.x + bsize.x, vBoxCenter.y + bsize.y, fGroundHeight);
            P[3] = make_float3(vBoxCenter.x - bsize.x, vBoxCenter.y + bsize.y, fGroundHeight);
            Mesh* pGround = new Mesh;
            pGround->verts = P;
            Shader* shader = nullptr;
            if (param.strGroundMaterial.empty() == false)
            {
                shader = state.find_material(param.strGroundMaterial.c_str());
            }
            if (shader == nullptr)
            {
                shader = state.create_shader();
                ShaderGraph *graph = new ShaderGraph();
                DiffuseBsdfNode* diffuse = new DiffuseBsdfNode();
                diffuse->color = param.vGroundColor;
                graph->add(diffuse);
                graph->connect(diffuse->output("BSDF"), graph->output()->input("Surface"));
                shader->set_graph(graph);
            }
            state.mark_used_shader(shader);
            pGround->used_shaders.push_back(shader);

            pGround->name = "$$GROUND_MESH$$";
            pGround->reserve_mesh(4, 2);
            pGround->add_triangle(0, 1, 2, 0, false);
            pGround->add_triangle(0, 2, 3, 0, false);
            param.scene->meshes.push_back(pGround);
            Object* pObject = new Object;
            pObject->motion_steps = 0;
            pObject->motion.clear();
            pObject->name = "$$GROUND_OBJECT$$";
            pObject->mesh = pGround;
            pObject->dupli_generated = make_float3(0.0f, 0.0f, 0.0f);
            pObject->dupli_uv = make_float2(0.0f, 0.0f);
            pObject->random_id = hash_int_2d(hash_string(pObject->name.c_str()), 0);
            pObject->overlap_tolerant = true;
            switch (param.eGroundType)
            {
            case GROUND_VISIBLE:
                pObject->is_shadow_catcher = false;
                break;
            case GROUND_SHADOW_CATCHER:
                pObject->is_shadow_catcher = true;
                pObject->visibility &= ~(PATH_RAY_REFLECT | PATH_RAY_TRANSMIT | PATH_RAY_DIFFUSE | PATH_RAY_GLOSSY | PATH_RAY_VOLUME_SCATTER | PATH_RAY_SHADOW);
                break;
            default:
                break;
            }
            param.scene->objects.push_back(pObject);
        }


        ccl::float3 vCameraCenter = make_float3(param.scene->camera->tfm.x.w, param.scene->camera->tfm.y.w, param.scene->camera->tfm.z.w);
        switch (param.eCameraModType)
        {
        default:
        case CAMERA_MOD_NONE:
            break;
        case CAMERA_MOD_NEARFAR:
            {
                ccl::float3 vCameraDir = ccl::normalize(ccl::make_float3(param.scene->camera->matrix.x.z, param.scene->camera->matrix.y.z, param.scene->camera->matrix.z.z));
                {
                    float fCameraToBoxCenter = ccl::len(vCameraCenter - vBoxCenter);
                    param.scene->camera->farclip = (fBoxRadius + fCameraToBoxCenter) * 4.f + 1.f;
                    float fNear = param.scene->camera->farclip - param.scene->camera->farclip * (1.f - FLT_EPSILON * 2.f);
                    param.scene->camera->nearclip = max(0.0001f, fNear);
                }
            }
            break;
        case CAMERA_MOD_VIEWALL:
            switch (param.scene->camera->type)
            {
            case CAMERA_PERSPECTIVE:
                {
                    ccl::float3 vCameraDir = ccl::normalize(ccl::make_float3(param.scene->camera->matrix.x.z, param.scene->camera->matrix.y.z, param.scene->camera->matrix.z.z));
                    {
                        float fDiagX = ccl::safe_sqrtf(param.scene->camera->sensordepth*param.scene->camera->sensordepth
                            + param.scene->camera->sensorwidth*param.scene->camera->sensorwidth*0.25f);
                        float fSinX = param.scene->camera->sensorwidth * 0.5f / fDiagX;
                        float fDiagY = ccl::safe_sqrtf(param.scene->camera->sensordepth*param.scene->camera->sensordepth
                            + param.scene->camera->sensorheight*param.scene->camera->sensorheight*0.25f);
                        float fSinY = param.scene->camera->sensorheight * 0.5f / fDiagY;
                        float fDistNew = fBoxRadius / ccl::min(fSinX, fSinY);
                        vCameraCenter = vBoxCenter - fDistNew * vCameraDir;
                        param.scene->camera->tfm.x.w = vCameraCenter.x;
                        param.scene->camera->tfm.y.w = vCameraCenter.y;
                        param.scene->camera->tfm.y.z = vCameraCenter.z;
                        param.scene->camera->update_matrix();
                        param.scene->camera->motion.resize(3);
                        param.scene->camera->motion[0] = param.scene->camera->motion[1] = param.scene->camera->motion[2] = param.scene->camera->matrix;

                        param.scene->camera->farclip = (fDistNew + fBoxRadius) * 4.f + 1.f;
                        float fNear = param.scene->camera->farclip - param.scene->camera->farclip * (1.f - FLT_EPSILON * 2.f);
                        param.scene->camera->nearclip = max(0.0001f, fNear);
                    }
                }
                break;
            case CAMERA_ORTHOGRAPHIC:
            case CAMERA_PANORAMA:
            default:
                {
                    ccl::float3 vCameraDir = ccl::normalize(ccl::make_float3(param.scene->camera->matrix.x.z, param.scene->camera->matrix.y.z, param.scene->camera->matrix.z.z));
                    {

                        float fCameraToBoxCenter = ccl::len(vCameraCenter - vBoxCenter);
                        param.scene->camera->farclip = (fBoxRadius + fCameraToBoxCenter) * 4.f + 1.f;
                        float fNear = param.scene->camera->farclip - param.scene->camera->farclip * (1.f - FLT_EPSILON * 2.f);
                        param.scene->camera->nearclip = max(0.0001f, fNear);
                    }
                }
                break;
            }
        }

//        param.scene->camera->update_matrices();

        float fMaxRayDepth = ccl::len(vCameraCenter - vBoxCenter) + fBoxRadius * 3.f;
        param.scene->integrator->clamp_ray_length = fMaxRayDepth;

/*

        float3 bmin = bbox.min;
        float fGroundHeight = 0.f;
        if (param.bAbsGroundHeight)
            fGroundHeight = param.fGroundHeight - 0.0001f;
        else
            fGroundHeight = bmin.z - param.fGroundHeight - 0.0001f;

        if (param.eGroundType != GROUND_NONE && vCameraCenter.z > fGroundHeight )
        {

            float3 bsize = vBoxCenter - bmin;
            bsize.x = bsize.x * 4;
            bsize.y = bsize.y * 4;

            float3 pmin = vBoxCenter - bsize * 4;
            float3 pmax = vBoxCenter + bsize * 4;

            float3 pminL = vBoxCenter - bsize * 400;
            float3 pmaxL = vBoxCenter + bsize * 400;


            pmin.z = fGroundHeight;
            pmax.z = fGroundHeight;

            {
                float3 vNearLB = transform_perspective(&param.scene->camera->ndctoworld, make_float3(-1, -1, 0));
                float3 vFarLB = transform_perspective(&param.scene->camera->ndctoworld, make_float3(-1, -1, 1));

                float3 vNearRB = transform_perspective(&param.scene->camera->ndctoworld, make_float3(1, -1, 0));
                float3 vFarRB = transform_perspective(&param.scene->camera->ndctoworld, make_float3(1, -1, 1));

                float3 vNearLT = transform_perspective(&param.scene->camera->ndctoworld, make_float3(-1, 1, 0));
                float3 vFarLT = transform_perspective(&param.scene->camera->ndctoworld, make_float3(-1, 1, 1));

                float3 vNearRT = transform_perspective(&param.scene->camera->ndctoworld, make_float3(1, 1, 0));
                float3 vFarRT = transform_perspective(&param.scene->camera->ndctoworld, make_float3(1, 1, 1));

                _EnlargeGround(pmin, pmax, vNearLB, vFarLB);
                _EnlargeGround(pmin, pmax, vNearRB, vFarRB);
                _EnlargeGround(pmin, pmax, vNearLT, vFarLT);
                _EnlargeGround(pmin, pmax, vNearRT, vFarRT);
                _EnlargeGround(pmin, pmax, vNearLB, vNearLT);
                _EnlargeGround(pmin, pmax, vNearLT, vNearRT);
                _EnlargeGround(pmin, pmax, vNearRT, vNearRB);
                _EnlargeGround(pmin, pmax, vNearRB, vNearLB);
                _EnlargeGround(pmin, pmax, vFarLB, vFarLT);
                _EnlargeGround(pmin, pmax, vFarLT, vFarRT);
                _EnlargeGround(pmin, pmax, vFarRT, vFarRB);
                _EnlargeGround(pmin, pmax, vFarRB, vFarLB);

                pmin = max(pmin, pminL);
                pmax = min(pmax, pmaxL);
            }

            float3 vCameraDirOnPlane = transform_direction(&param.scene->camera->tfm, make_float3(0, 0, -1));
            float3 vCameraOrthoPlane;
            vCameraDirOnPlane.z = 0.f;
            float fLen = len(vCameraDirOnPlane); 
            if (fLen < 0.0001f)
            {
                vCameraDirOnPlane = make_float3(1, 0, 0);
                vCameraOrthoPlane = make_float3(0, 1, 0);
            }
            else
            {
                vCameraDirOnPlane = normalize(vCameraDirOnPlane);
                vCameraOrthoPlane = make_float3(-vCameraDirOnPlane.y, vCameraDirOnPlane.x, 0.f);
            }
            pmin -= vCameraCenter;
            pmax -= vCameraCenter;

            float fCX1 = pmin.x * vCameraDirOnPlane.x + pmin.y * vCameraDirOnPlane.y;
            float fCX2 = pmin.x * vCameraDirOnPlane.x + pmax.y * vCameraDirOnPlane.y;
            float fCX3 = pmax.x * vCameraDirOnPlane.x + pmin.y * vCameraDirOnPlane.y;
            float fCX4 = pmax.x * vCameraDirOnPlane.x + pmax.y * vCameraDirOnPlane.y;
            float fCY1 = pmin.x * vCameraOrthoPlane.x + pmin.y * vCameraOrthoPlane.y;
            float fCY2 = pmin.x * vCameraOrthoPlane.x + pmax.y * vCameraOrthoPlane.y;
            float fCY3 = pmax.x * vCameraOrthoPlane.x + pmin.y * vCameraOrthoPlane.y;
            float fCY4 = pmax.x * vCameraOrthoPlane.x + pmax.y * vCameraOrthoPlane.y;

            float fCXMin = min(min(fCX1, fCX2), min(fCX3, fCX4));
            float fCXMax = max(max(fCX1, fCX2), max(fCX3, fCX4));
            float fCYMin = min(min(fCY1, fCY2), min(fCY3, fCY4));
            float fCYMax = max(max(fCY1, fCY2), max(fCY3, fCY4));


            vector<float3> P;
            P.resize(4);

            P[0] = fCXMin * vCameraDirOnPlane + fCYMin * vCameraOrthoPlane + vCameraCenter;
            P[0].z = fGroundHeight;
            P[1] = fCXMax * vCameraDirOnPlane + fCYMin * vCameraOrthoPlane + vCameraCenter;
            P[1].z = fGroundHeight;
            P[2] = fCXMax * vCameraDirOnPlane + fCYMax * vCameraOrthoPlane + vCameraCenter;
            P[2].z = fGroundHeight;
            P[3] = fCXMin * vCameraDirOnPlane + fCYMax * vCameraOrthoPlane + vCameraCenter;
            P[3].z = fGroundHeight;


            Mesh* pGround = new Mesh;
            pGround->verts = P;
            Shader* shader = nullptr;
            if (param.strGroundMaterial.empty() == false )
            {
                shader = state.find_material(param.strGroundMaterial.c_str());
            }
            if (shader == nullptr)
            {
                shader = state.create_shader();
                ShaderGraph *graph = new ShaderGraph();
                DiffuseBsdfNode* diffuse = new DiffuseBsdfNode();
                diffuse->color = param.vGroundColor;
                graph->add(diffuse);
                graph->connect(diffuse->output("BSDF"), graph->output()->input("Surface"));
                shader->set_graph(graph);
            }
            state.mark_used_shader(shader);
            pGround->used_shaders.push_back(shader);

            pGround->name = "$$GROUND_MESH$$";
            pGround->reserve_mesh(4, 2);
            pGround->add_triangle(0, 1, 2, 0, false);
            pGround->add_triangle(0, 2, 3, 0, false);
            param.scene->meshes.push_back(pGround);
            Object* pObject = new Object;
            pObject->motion_steps = 0;
            pObject->motion.clear();
            pObject->name = "$$GROUND_OBJECT$$";
            pObject->mesh = pGround;
            pObject->dupli_generated = make_float3(0.0f, 0.0f, 0.0f);
            pObject->dupli_uv = make_float2(0.0f, 0.0f);
            pObject->random_id = hash_int_2d(hash_string(pObject->name.c_str()), 0);
            switch (param.eGroundType)
            {
            case GROUND_VISIBLE:
                pObject->is_shadow_catcher = false;
                break;
            case GROUND_SHADOW_CATCHER:
                pObject->is_shadow_catcher = true;
                pObject->visibility &= ~(PATH_RAY_REFLECT | PATH_RAY_TRANSMIT | PATH_RAY_DIFFUSE | PATH_RAY_GLOSSY | PATH_RAY_VOLUME_SCATTER | PATH_RAY_SHADOW);
                break;
            default:
                break;
            }
            param.scene->objects.push_back(pObject);
        }
*/
    }

//{{ azureheaven : 2019-01-21, Subdivision
    {
        param.scene->camera->update_matrices();
        foreach(Object* object, param.scene->objects)
        {
            if (object->mesh == nullptr || object->mesh->subdivision_type == Mesh::SUBDIVISION_NONE || object->mesh->subd_params == NULL)
                continue;
            SubdParams& sdparams = *object->mesh->subd_params;
            sdparams.camera = param.scene->camera;

            float3 oldP = transform_point(&sdparams.objecttoworld, make_float3(0, 0, 0));
            float3 newP = transform_point(&object->tfm, make_float3(0, 0, 0));
            float3 camP = transform_point(&param.scene->camera->tfm, make_float3(0, 0, 0));

            /* 해당 물체가 더 가까이 있는 경우 transform assign */
            if ((len(oldP - camP) > len(newP - camP)))
            {
                sdparams.objecttoworld = object->tfm;
            }

        }
    }
//}} azureheaven : 2019-01-21, Subdivision


//{{ robobeg: 2018-03-14, MESH_LIGHT_SAMPLING_WEIGHT
    param.scene->light_manager->mesh_light_sampling_weight = state.mesh_light_sampling_weight;
//}} robobeg: 2018-03-14, MESH_LIGHT_SAMPLING_WEIGHT

    param.session_params.tile_size.x = min(param.session_params.tile_size.x, 64);
    param.session_params.tile_size.y = min(param.session_params.tile_size.y, 64);
    if (param.session_params.tile_size.x == 0)
        param.session_params.tile_size.x = 64;
    if (param.session_params.tile_size.y == 0)
        param.session_params.tile_size.y = 64;
    if (param.session_params.samples == 0)
        param.session_params.samples = 1;

    ///* Camera width/height override? */
    if (state.buffer_x <= 0 )
        state.buffer_x = param.scene->camera->width;
    param.buffer_params.width = state.buffer_x;
    if (state.buffer_y <= 0)
        state.buffer_y = param.scene->camera->height;
    param.buffer_params.height = state.buffer_y;

    ///* Calculate Viewplane */
    //options.m_pScene->camera->compute_auto_viewplane();

    param.vecMovieFormat = state.vecMovieFormat;
    param.vecImageFormat = state.vecImageFormat;
    param.bUseAnimatedSeed = state.bUseAnimatedSeed;

    if ( param.bAnimation == true && param.strMoviePreset.empty() == false )
    {
        foreach(const MovieFormat& format, param.vecMovieFormat)
        {
            if (format.name == param.strMoviePreset)
            {
                if (format.width > 0)
                {
                    state.buffer_x = param.buffer_params.width = format.width;
                }
                if (format.height > 0)
                {
                    state.buffer_y = param.buffer_params.height = format.height;
                }
                if (format.fps > 0)
                {
                    param.iFps = format.fps;
                    param.fFpsBase = format.fps_base;
                }
                break;
            }
        }
    }

    param.buffer_params.full_width = param.buffer_params.width;
    param.buffer_params.full_height = param.buffer_params.height;

    param.buffer_params.passes = param.scene->film->passes;

//{{ robobeg: 2018-01-15
    //buffer_params.denoising_data_pass = param.scene->film->denoising_data_pass;
    //buffer_params.denoising_clean_pass = param.scene->film->denoising_clean_pass;
    //buffer_params.denoising_data_pass = param.scene->film->denoising_data_offset;
    param.buffer_params.denoising_flags = param.scene->film->denoising_flags;
//}} robobeg: 2018-01-15

    foreach(const auto& transJoint, param.scene->joints)
    {
        transJoint.second->apply(param.scene);
    }

    if (state.postprocessGraph != nullptr)
    {
        param.postprocess->prepare(state.base, state.resolution_x, state.resolution_y, state.buffer_x, state.buffer_y, param.scene->camera->focaldistance, state.postprocessGraph);
        delete(state.postprocessGraph);

        if (state.has_error_reported() == true)
        {
            g_upCyclesStandalone->Exit(EXIT_FAILURE);
        }
    }



	return true;
}
