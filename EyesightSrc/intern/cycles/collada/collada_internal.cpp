
/* COLLADABU_ASSERT, may be able to remove later */
#include "COLLADABUPlatform.h"
//#include "collada_utils.h"
#include "collada/collada_internal.h"
#include "util/util_projection.h"

//#include "util/util_bli_linklist.h"
//#include "util/util_bli_math_base.h"
//#include "util/util_bli_math_rotation.h"
//#include "util/util_bli_math_matrix.h"


CCL_NAMESPACE_BEGIN

ColladaUnitConverter::ColladaUnitConverter() : unit(), up_axis(COLLADAFW::FileInfo::Z_UP)
{
    //axis_angle_to_mat4_single(x_up_mat4, 'Y', -0.5 * M_PI);
    //axis_angle_to_mat4_single(y_up_mat4, 'X', 0.5 * M_PI);
    //unit_m4(z_up_mat4);
    //unit_m4(scale_mat4);

    m_trXup = transform_rotate(-0.5f * M_PI_F, make_float3(0, 1, 0));
    m_trYup = transform_rotate(0.5f * M_PI_F, make_float3(1, 0, 0));
    m_trZup = transform_identity();

    m_fLinearMeter = 1.f;
    m_trTransform = transform_identity();
    /*m_trScale = transform_identity();*/
}

void ColladaUnitConverter::read_asset(const COLLADAFW::FileInfo *asset, const float3& f3Trans, const float3& f3Rot, float fScale)
{
	unit = asset->getUnit();
	up_axis = asset->getUpAxisType();

    m_fLinearMeter = unit.getLinearUnitMeter();

    //float bl_scale = 1.0f;
    //float fScale = getLinearMeter() / bl_scale;
    //m_trScale = transform_scale(fScale, fScale, fScale);

    Transform trTranslate = transform_translate(f3Trans);
    Transform trRotate = transform_euler(f3Rot);
    Transform trScale = transform_scale(m_fLinearMeter * fScale, m_fLinearMeter * fScale, m_fLinearMeter * fScale);
    Transform trAxisConv = m_trZup;
    switch (up_axis)
    {
    case COLLADAFW::FileInfo::X_UP:
        trAxisConv = m_trXup;
        break;
    case COLLADAFW::FileInfo::Y_UP:
        trAxisConv = m_trYup;
        break;
    default:
        trAxisConv = m_trZup;
        break;
    }//switch

    m_trTransform = trTranslate * trRotate * trAxisConv * trScale;
}

ColladaUnitConverter::UnitSystem ColladaUnitConverter::isMetricSystem()
{
	switch (unit.getLinearUnitUnit()) 
    {
		case COLLADAFW::FileInfo::Unit::MILLIMETER:
		case COLLADAFW::FileInfo::Unit::CENTIMETER:
		case COLLADAFW::FileInfo::Unit::DECIMETER:
		case COLLADAFW::FileInfo::Unit::METER:
		case COLLADAFW::FileInfo::Unit::KILOMETER:
			return ColladaUnitConverter::Metric;
		case COLLADAFW::FileInfo::Unit::INCH:
		case COLLADAFW::FileInfo::Unit::FOOT:
		case COLLADAFW::FileInfo::Unit::YARD:
			return ColladaUnitConverter::Imperial;
		default:
			return ColladaUnitConverter::None;
	}
}

float ColladaUnitConverter::getLinearMeter()
{
	//return (float)unit.getLinearUnitMeter();
    return m_fLinearMeter;
}


float ColladaUnitConverter::getAngularFactor()
{
    switch (unit.getAngularUnit())
    {
    case COLLADAFW::FileInfo::Unit::DEGREES:
        return M_RAD_PER_DEG_F;
    case COLLADAFW::FileInfo::Unit::RADIANS:
        return 1.f;
    default:
        assert(0);
        return 1.f;
    }
}

/*static*/
float3 ColladaUnitConverter::convertVector3(const COLLADABU::Math::Vector3 &vec)
{
    return make_float3(vec.x, vec.y, vec.z);
}

//void ColladaUnitConverter::convertVector3(COLLADABU::Math::Vector3 &vec, float *v)
//{
//	v[0] = vec.x;
//	v[1] = vec.y;
//	v[2] = vec.z;
//}

// TODO need also for angle conversion, time conversion...
//
//void ColladaUnitConverter::dae_matrix_to_mat4_(float out[4][4], const COLLADABU::Math::Matrix4& in)
//{
//	// in DAE, matrices use columns vectors, (see comments in COLLADABUMathMatrix4.h)
//	// so here, to make a blender matrix, we swap columns and rows
//	for (int i = 0; i < 4; i++) {
//		for (int j = 0; j < 4; j++) {
//			out[i][j] = in[j][i];
//		}
//	}
//}

/*static*/
Transform ColladaUnitConverter::convertMatrix4(const COLLADABU::Math::Matrix4& in)
{
    //for (int i = 0; i < 4; i++) {
    //    for (int j = 0; j < 4; j++) {
    //        out[i][j] = in[j][i];
    //    }
    //}

    return make_transform(
        in[0][0], in[0][1], in[0][2], in[0][3],
        in[1][0], in[1][1], in[1][2], in[1][3],
        in[2][0], in[2][1], in[2][2], in[2][3]);
}

//void ColladaUnitConverter::mat4_to_dae(float out[4][4], float in[4][4])
//{
//	transpose_m4_m4(out, in);
//}
//
//void ColladaUnitConverter::mat4_to_dae_double(double out[4][4], float in[4][4])
//{
//	float mat[4][4];
//
//	mat4_to_dae(mat, in);
//
//	for (int i = 0; i < 4; i++)
//		for (int j = 0; j < 4; j++)
//			out[i][j] = mat[i][j];
//}

//float(&ColladaUnitConverter::get_rotation())[4][4]
//{
//	switch (up_axis) {
//		case COLLADAFW::FileInfo::X_UP:
//			return x_up_mat4;
//			break;
//		case COLLADAFW::FileInfo::Y_UP:
//			return y_up_mat4;
//			break;
//		default:
//			return z_up_mat4;
//			break;
//	}
//}

//const Transform& ColladaUnitConverter::get_rotation() const
//{
//    switch (up_axis)
//    {
//    case COLLADAFW::FileInfo::X_UP:
//        return m_trXup;
//    case COLLADAFW::FileInfo::Y_UP:
//        return m_trYup;
//    default:
//        return m_trZup;
//    }
//
//}

//float(&ColladaUnitConverter::get_scale())[4][4]
//{
//	return scale_mat4;
//}

//void ColladaUnitConverter::calculate_scale(Scene &sce)
//void ColladaUnitConverter::calculate_scale()
//{
//	//PointerRNA scene_ptr, unit_settings;
//	//PropertyRNA *system_ptr, *scale_ptr;
//	//RNA_id_pointer_create(&sce.id, &scene_ptr);
//
//	//unit_settings = RNA_pointer_get(&scene_ptr, "unit_settings");
//	//system_ptr    = RNA_struct_find_property(&unit_settings, "system");
//	//scale_ptr     = RNA_struct_find_property(&unit_settings, "scale_length");
//
//	//int   type    = RNA_property_enum_get(&unit_settings, system_ptr);
//
//    float bl_scale = 1.0f;
//
//	//switch (type) {
//	//	case USER_UNIT_NONE:
//	//		bl_scale = 1.0; // map 1 Blender unit to 1 Meter
//	//		break;
//
//	//	case USER_UNIT_METRIC:
//	//		bl_scale = RNA_property_float_get(&unit_settings, scale_ptr);
//	//		break;
//
//	//	default :
//	//		bl_scale = RNA_property_float_get(&unit_settings, scale_ptr);
//	//		// it looks like the conversion to Imperial is done implicitly.
//	//		// So nothing to do here.
//	//		break;
//	//}
//
//	float rescale[3];
//	rescale[0] = rescale[1] = rescale[2] = getLinearMeter() / bl_scale;
//
//	size_to_mat4(scale_mat4, rescale);
//}

/**
 * Translation map.
 * Used to translate every COLLADA id to a valid id, no matter what "wrong" letters may be
 * included. Look at the IDREF XSD declaration for more.
 * Follows strictly the COLLADA XSD declaration which explicitly allows non-english chars,
 * like special chars (e.g. micro sign), umlauts and so on.
 * The COLLADA spec also allows additional chars for member access ('.'), these
 * must obviously be removed too, otherwise they would be heavily misinterpreted.
 */
//const unsigned char translate_start_name_map[256] = {
//
//	95, 95, 95, 95, 95, 95, 95, 95,
//	95, 95, 95, 95, 95, 95, 95, 95,
//	95, 95, 95, 95, 95, 95, 95, 95,
//	95, 95, 95, 95, 95, 95, 95, 95,
//	95, 95, 95, 95, 95, 95, 95, 95,
//	95, 95, 95, 95, 95, 95, 95, 95,
//	95, 95, 95, 95, 95, 95, 95, 95,
//	95, 95, 95, 95, 95, 95, 95, 95,
//	95, 65, 66, 67, 68, 69, 70, 71,
//	72, 73, 74, 75, 76, 77, 78, 79,
//	80, 81, 82, 83, 84, 85, 86, 87,
//	88, 89, 90, 95, 95, 95, 95, 95,
//	95, 97, 98, 99, 100, 101, 102, 103,
//	104, 105, 106, 107, 108, 109, 110, 111,
//	112, 113, 114, 115, 116, 117, 118, 119,
//	120, 121, 122, 95, 95, 95, 95, 95,
//
//	128, 129, 130, 131, 132, 133, 134, 135,
//	136, 137, 138, 139, 140, 141, 142, 143,
//	144, 145, 146, 147, 148, 149, 150, 151,
//	152, 153, 154, 155, 156, 157, 158, 159,
//	160, 161, 162, 163, 164, 165, 166, 167,
//	168, 169, 170, 171, 172, 173, 174, 175,
//	176, 177, 178, 179, 180, 181, 182, 183,
//	184, 185, 186, 187, 188, 189, 190, 191,
//	192, 193, 194, 195, 196, 197, 198, 199,
//	200, 201, 202, 203, 204, 205, 206, 207,
//	208, 209, 210, 211, 212, 213, 214, 215,
//	216, 217, 218, 219, 220, 221, 222, 223,
//	224, 225, 226, 227, 228, 229, 230, 231,
//	232, 233, 234, 235, 236, 237, 238, 239,
//	240, 241, 242, 243, 244, 245, 246, 247,
//	248, 249, 250, 251, 252, 253, 254, 255
//};

//const unsigned char translate_name_map[256] = {
//
//	95, 95, 95, 95, 95, 95, 95, 95,
//	95, 95, 95, 95, 95, 95, 95, 95,
//	95, 95, 95, 95, 95, 95, 95, 95,
//	95, 95, 95, 95, 95, 95, 95, 95,
//	95, 95, 95, 95, 95, 95, 95, 95,
//	95, 95, 95, 95, 95, 45, 95, 95,
//	48, 49, 50, 51, 52, 53, 54, 55,
//	56, 57, 95, 95, 95, 95, 95, 95,
//	95, 65, 66, 67, 68, 69, 70, 71,
//	72, 73, 74, 75, 76, 77, 78, 79,
//	80, 81, 82, 83, 84, 85, 86, 87,
//	88, 89, 90, 95, 95, 95, 95, 95,
//	95, 97, 98, 99, 100, 101, 102, 103,
//	104, 105, 106, 107, 108, 109, 110, 111,
//	112, 113, 114, 115, 116, 117, 118, 119,
//	120, 121, 122, 95, 95, 95, 95, 95,
//
//	128, 129, 130, 131, 132, 133, 134, 135,
//	136, 137, 138, 139, 140, 141, 142, 143,
//	144, 145, 146, 147, 148, 149, 150, 151,
//	152, 153, 154, 155, 156, 157, 158, 159,
//	160, 161, 162, 163, 164, 165, 166, 167,
//	168, 169, 170, 171, 172, 173, 174, 175,
//	176, 177, 178, 179, 180, 181, 182, 183,
//	184, 185, 186, 187, 188, 189, 190, 191,
//	192, 193, 194, 195, 196, 197, 198, 199,
//	200, 201, 202, 203, 204, 205, 206, 207,
//	208, 209, 210, 211, 212, 213, 214, 215,
//	216, 217, 218, 219, 220, 221, 222, 223,
//	224, 225, 226, 227, 228, 229, 230, 231,
//	232, 233, 234, 235, 236, 237, 238, 239,
//	240, 241, 242, 243, 244, 245, 246, 247,
//	248, 249, 250, 251, 252, 253, 254, 255
//};

//typedef std::map< std::string, std::vector<std::string> > map_string_list;
//map_string_list global_id_map;

//void clear_global_id_map()
//{
//	global_id_map.clear();
//}

/** Look at documentation of translate_map */
//std::string translate_id(const char *idString)
//{
//	std::string id = std::string(idString);
//	return translate_id(id);
//}

//std::string translate_id(const std::string &id)
//{
//	if (id.size() == 0) {
//		return id;
//	}
//
//	std::string id_translated = id;
//	id_translated[0] = translate_start_name_map[(unsigned int)id_translated[0]];
//	for (unsigned int i = 1; i < id_translated.size(); i++) {
//		id_translated[i] = translate_name_map[(unsigned int)id_translated[i]];
//	}
//	// It's so much workload now, the if () should speed up things.
//	if (id_translated != id) {
//		// Search duplicates
//		map_string_list::iterator iter = global_id_map.find(id_translated);
//		if (iter != global_id_map.end()) {
//			unsigned int i = 0;
//			bool found = false;
//			for (i = 0; i < iter->second.size(); i++) {
//				if (id == iter->second[i]) {
//					found = true;
//					break;
//				}
//			}
//			bool convert = false;
//			if (found) {
//				if (i > 0) {
//					convert = true;
//				}
//			}
//			else {
//				convert = true;
//				global_id_map[id_translated].push_back(id);
//			}
//			if (convert) {
//				std::stringstream out;
//				out << ++i;
//				id_translated += out.str();
//			}
//		}
//		else { global_id_map[id_translated].push_back(id); }
//	}
//	return id_translated;
//}

//std::string id_name(void *id)
//{
//	return ((ID *)id)->name + 2;
//}

//std::string get_geometry_id(Object *ob)
//{
//	return translate_id(id_name(ob->data)) + "-mesh";
//}

//std::string get_geometry_id(Object *ob, bool use_instantiation)
//{
//	std::string geom_name = (use_instantiation) ? id_name(ob->data) : id_name(ob);
//
//	return translate_id(geom_name) + "-mesh";
//}

//std::string get_light_id(Object *ob)
//{
//	return translate_id(id_name(ob)) + "-light";
//}

//std::string get_joint_id(Bone *bone, Object *ob_arm)
//{
//	return translate_id(id_name(ob_arm) + "_" + bone->name);
//}

//std::string get_joint_sid(Bone *bone, Object *ob_arm)
//{
//	return translate_id(bone->name);
//}

//std::string get_camera_id(Object *ob)
//{
//	return translate_id(id_name(ob)) + "-camera";
//}

//std::string get_material_id(Material *mat)
//{
//	std::string id = id_name(mat);
//	return get_material_id_from_id(id);
//}

//std::string get_material_id_from_id(std::string id)
//{
//	return translate_id(id) + "-material";
//}

//std::string get_morph_id(Object *ob)
//{
//	return translate_id(id_name(ob)) + "-morph";
//}


CCL_NAMESPACE_END