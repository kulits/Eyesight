
/* COLLADABU_ASSERT, may be able to remove later */
#include "COLLADABUPlatform.h"

#include "collada/collada_TransformReader.h"
//#include "util/util_bli_math_matrix.h"
//#include "util/util_bli_math_rotation.h"

CCL_NAMESPACE_BEGIN

ColladaTransformReader::ColladaTransformReader(ColladaUnitConverter& conv) : unit_converter(conv)
{
	/* pass */
}

Transform ColladaTransformReader::get_node_transform(
	/*float mat[4][4],*/
    //Transform& mat,
	const COLLADAFW::Node *node
//{{ robobeg : 2017-11-06
	//std::map<COLLADAFW::UniqueId, Animation> *animation_map,
	//Object *ob
//}} robobeg : 2017-11-06
    )
{
//{{ robobeg : 2017-11-06
	//get_node_mat(mat, node, animation_map, ob, NULL);
    return get_node_transform(node, nullptr);
//}} robobeg : 2017-11-06
}

Transform ColladaTransformReader::get_node_transform(
    //float mat[4][4],
    const COLLADAFW::Node *node,
    //{{ robobeg : 2017-11-06
    //std::map<COLLADAFW::UniqueId, Animation> *animation_map,
    //Object *ob,
    //float parent_mat[4][4]
    //}} robobeg : 2017-11-06
    const Transform* parent_mat
    )
{
	//float cur[4][4];
	//float copy[4][4];


	//unit_m4(mat);
    Transform mat = transform_identity();
    Transform cur;
	for (unsigned int i = 0; i < node->getTransformations().getCount(); i++) 
    {
		const COLLADAFW::Transformation *tm = node->getTransformations()[i];
		COLLADAFW::Transformation::TransformationType type = tm->getTransformationType();
		switch (type) 
        {
			case COLLADAFW::Transformation::MATRIX:
				// When matrix AND Trans/Rot/Scale are defined for a node,
				// then this is considered as redundant information.
				// So if we find a Matrix we use that and return.
				//dae_matrix_to_mat4(tm, mat);
                mat = unit_converter.convertMatrix4(((const COLLADAFW::Matrix *)tm)->getMatrix());
				if (parent_mat) 
                {
					//mul_m4_m4m4(mat, parent_mat, mat);
                    mat = (*parent_mat) * mat;
				}
				return mat;
                //cur = unit_converter.convertMatrix4(((const COLLADAFW::Matrix *)tm)->getMatrix());
                break;
			case COLLADAFW::Transformation::TRANSLATE:
                //dae_translate_to_mat4(tm, cur);
                cur = transform_translate(unit_converter.convertVector3(((const COLLADAFW::Translate *)tm)->getTranslation()));
				break;
			case COLLADAFW::Transformation::ROTATE:
				//dae_rotate_to_mat4(tm, cur);
                cur = transform_rotate(((const COLLADAFW::Rotate *)tm)->getRotationAngle(),
                    unit_converter.convertVector3(((const COLLADAFW::Rotate *)tm)->getRotationAxis()));
				break;
			case COLLADAFW::Transformation::SCALE:
                //dae_scale_to_mat4(tm, cur);
                cur = transform_scale(unit_converter.convertVector3(((const COLLADAFW::Scale *)tm)->getScale()));
				break;
			case COLLADAFW::Transformation::LOOKAT:
			case COLLADAFW::Transformation::SKEW:
				fprintf(stderr, "LOOKAT and SKEW transformations are not supported yet.\n");
				break;
		}
        //copy_m4_m4(copy, mat);
        //mul_m4_m4m4(mat, copy, cur);
        mat = mat * cur;
		
//{{ robobeg : 2017-11-06
		//if (animation_map) {
		//	// AnimationList that drives this Transformation
		//	const COLLADAFW::UniqueId& anim_list_id = tm->getAnimationList();
		//
		//	// store this so later we can link animation data with ob
		//	Animation anim = {ob, node, tm};
		//	(*animation_map)[anim_list_id] = anim;
		//}
//}} robobeg : 2017-11-06
	}

	if (parent_mat) 
    {
        mat = (*parent_mat) * mat;
		//mul_m4_m4m4(mat, parent_mat, mat);
	}

    return mat;
}

//void ColladaTransformReader::dae_rotate_to_mat4(COLLADAFW::Transformation *tm, float m[4][4])
//{
//	COLLADAFW::Rotate *ro = (COLLADAFW::Rotate *)tm;
//	COLLADABU::Math::Vector3& axis = ro->getRotationAxis();
//	const float angle = (float)DEG2RAD(ro->getRotationAngle());
//	const float ax[] = {(float)axis[0], (float)axis[1], (float)axis[2]};
//	// float quat[4];
//	// axis_angle_to_quat(quat, axis, angle);
//	// quat_to_mat4(m, quat);
//	axis_angle_to_mat4(m, ax, angle);
//}
////
//void ColladaTransformReader::dae_translate_to_mat4(COLLADAFW::Transformation *tm, float m[4][4])
//{
//	COLLADAFW::Translate *tra = (COLLADAFW::Translate *)tm;
//	COLLADABU::Math::Vector3& t = tra->getTranslation();
//
//	unit_m4(m);
//
//	m[3][0] = (float)t[0];
//	m[3][1] = (float)t[1];
//	m[3][2] = (float)t[2];
//}

//void ColladaTransformReader::dae_scale_to_mat4(COLLADAFW::Transformation *tm, float m[4][4])
//{
//	COLLADABU::Math::Vector3& s = ((COLLADAFW::Scale *)tm)->getScale();
//	float size[3] = {(float)s[0], (float)s[1], (float)s[2]};
//	size_to_mat4(m, size);
//}

//void ColladaTransformReader::dae_matrix_to_mat4(COLLADAFW::Transformation *tm, float m[4][4])
//{
//	unit_converter->dae_matrix_to_mat4_(m, ((COLLADAFW::Matrix *)tm)->getMatrix());
//}

//void ColladaTransformReader::dae_translate_to_v3(COLLADAFW::Transformation *tm, float v[3])
//{
//	dae_vector3_to_v3(((COLLADAFW::Translate *)tm)->getTranslation(), v);
//}

//void ColladaTransformReader::dae_scale_to_v3(COLLADAFW::Transformation *tm, float v[3])
//{
//	dae_vector3_to_v3(((COLLADAFW::Scale *)tm)->getScale(), v);
//}

//void ColladaTransformReader::dae_vector3_to_v3(const COLLADABU::Math::Vector3 &v3, float v[3])
//{
//	v[0] = v3.x;
//	v[1] = v3.y;
//	v[2] = v3.z;
//}


CCL_NAMESPACE_END