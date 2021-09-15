

#ifndef __COLLADA_INTERNAL_H__
#define __COLLADA_INTERNAL_H__

#include <string>
#include <vector>
#include <map>

#include "COLLADAFWFileInfo.h"
#include "Math/COLLADABUMathMatrix4.h"

//#include "DNA_armature_types.h"
//#include "DNA_material_types.h"
//#include "DNA_object_types.h"
//#include "DNA_scene_types.h"

//#include "BLI_math.h"
//#include "BLI_linklist.h"
//#include "util/util_bli_linklist.h"
#include "util/util_transform.h"

CCL_NAMESPACE_BEGIN

class Object;
class Material;


class ColladaUnitConverter
{
private:
	COLLADAFW::FileInfo::Unit unit;
	COLLADAFW::FileInfo::UpAxisType up_axis;

	//float x_up_mat4[4][4];
	//float y_up_mat4[4][4];
	//float z_up_mat4[4][4];
	//float scale_mat4[4][4];
    Transform   m_trXup;
    Transform   m_trYup;
    Transform   m_trZup;

    float       m_fLinearMeter;
    Transform   m_trTransform;
    //Transform   m_trScale;
	
public:

	enum UnitSystem {
		None,
		Metric,
		Imperial
	};

	// Initialize with Z_UP, since Blender uses right-handed, z-up
    ColladaUnitConverter();

	void read_asset(const COLLADAFW::FileInfo *asset, const float3& f3Trans, const float3& f3Rot, float fScale);

	//void convertVector3(COLLADABU::Math::Vector3 &vec, float *v);
    static float3 convertVector3(const COLLADABU::Math::Vector3 &vec);
	
    ColladaUnitConverter::UnitSystem isMetricSystem(void);
	
	float getLinearMeter(void);

    float getAngularFactor();
		
	// TODO need also for angle conversion, time conversion...

    //void dae_matrix_to_mat4_(float out[4][4], const COLLADABU::Math::Matrix4& in);
    static Transform convertMatrix4(const COLLADABU::Math::Matrix4& in);

	//void mat4_to_dae(float out[4][4], float in[4][4]);
	//void mat4_to_dae_double(double out[4][4], float in[4][4]);

	//float(&get_rotation())[4][4];
	//float(&get_scale())[4][4];
	//void calculate_scale(Scene &sce);

    //const Transform& get_rotation() const;

    //const Transform& get_scale() const { return m_trScale;  }

    const Transform& get_transform() const { return m_trTransform; }

    //void calculate_scale();

};

//extern void clear_global_id_map();
/** Look at documentation of translate_map */
//extern std::string translate_id(const std::string &id);
//extern std::string translate_id(const char *idString);

//extern std::string id_name(void *id);

//extern std::string get_geometry_id(Object *ob);
//extern std::string get_geometry_id(Object *ob, bool use_instantiation);

//extern std::string get_light_id(Object *ob);

//extern std::string get_joint_id(Bone *bone, Object *ob_arm);
//extern std::string get_joint_sid(Bone *bone, Object *ob_arm);

//extern std::string get_camera_id(Object *ob);

//extern std::string get_material_id(Material *mat);
//extern std::string get_material_id_from_id(std::string id);

//extern std::string get_morph_id(Object *ob);

CCL_NAMESPACE_END

#endif /* __COLLADA_INTERNAL_H__ */
