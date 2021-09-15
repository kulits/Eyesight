/*
 * ***** BEGIN GPL LICENSE BLOCK *****
 *
 * This program is free software; you can redistribute it and/or
 * modify it under the terms of the GNU General Public License
 * as published by the Free Software Foundation; either version 2
 * of the License, or (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program; if not, write to the Free Software Foundation,
 * Inc., 51 Franklin Street, Fifth Floor, Boston, MA 02110-1301, USA.
 *
 * Contributor(s): Chingiz Dyussenov, Arystanbek Dyussenov, Jan Diederich, Tod Liverseed.
 *
 * ***** END GPL LICENSE BLOCK *****
 */

#include <stdlib.h>
#include <stdio.h>
#include <math.h>
//{{ robobeg: 2018-06-15
#include <set>
//}} robobeg: 2018-06-15
extern "C" 
{
#include "DNA_scene_types.h"
#include "DNA_object_types.h"
#include "DNA_anim_types.h"
#include "DNA_action_types.h"
#include "DNA_curve_types.h"
#include "DNA_lamp_types.h"
#include "DNA_camera_types.h"
#include "DNA_armature_types.h"
#include "DNA_material_types.h"
#include "DNA_constraint_types.h"
#include "DNA_scene_types.h"
//{{ robobeg: 2018-06-12
#include "DNA_node_types.h"
//}} robobeg: 2018-06-12

#include "BLI_math.h"
#include "BLI_string.h"
#include "BLI_listbase.h"
#include "BLI_utildefines.h"

#include "BKE_DerivedMesh.h"
#include "BKE_fcurve.h"
#include "BKE_animsys.h"
#include "BKE_scene.h"
#include "BKE_action.h" // pose functions
#include "BKE_armature.h"
#include "BKE_object.h"
#include "BKE_constraint.h"
//{{ robobeg: 2018-06-12
#include "BKE_context.h"
#include "BKE_node.h"
//}} robobeg: 2018-06-12
#include "BIK_api.h"
#include "ED_object.h"
}

#include "MEM_guardedalloc.h"

//{{ robobeg: 2018-06-14
#include "RNA_types.h"
#include "RNA_access.h"
#include "RNA_blender_cpp.h"
#include "collada_RNA_utils.h"
//}} robobeg: 2018-06-14

#include "COLLADASWSource.h"
#include "COLLADASWInstanceGeometry.h"
#include "COLLADASWInputList.h"
#include "COLLADASWPrimitves.h"
#include "COLLADASWVertices.h"
#include "COLLADASWLibraryAnimations.h"
#include "COLLADASWParamTemplate.h"
#include "COLLADASWParamBase.h"
#include "COLLADASWSampler.h"
#include "COLLADASWConstants.h"
#include "COLLADASWBaseInputElement.h"

#include "EffectExporter.h"

#include "collada_internal.h"

#include "IK_solver.h"

#include <vector>
#include <algorithm> // std::find





//{{ robobeg: 2018-06-15
struct SocketValue
{
    int     type;
    int     iValue;
    float   afValue[4];

    SocketValue()
        : type(-1)
    {}

    bool    get(int type_, PointerRNA& ptr_, const char* name_);
};
//}} robobeg: 2018-06-15

class AnimationExporter: COLLADASW::LibraryAnimations
{
private:
//{{ robobeg: 2018-06-20
    bContext  *mContext;
//}} robobeg: 2018-06-20
	Main *m_bmain;
	Scene *scene;
	COLLADASW::StreamWriter *sw;

//{{ robobeg: 2018-06-15
    std::set<std::string>  m_setAnimation;
//}} robobeg: 2018-06-15

public:

//{{ robobeg: 2018-06-20
	//AnimationExporter(COLLADASW::StreamWriter *sw, const ExportSettings *export_settings):
    AnimationExporter(COLLADASW::StreamWriter *sw, bContext* C, const ExportSettings *export_settings) :
//}} robobeg: 2018-06-20
		COLLADASW::LibraryAnimations(sw),
//{{ robobeg: 2018-06-20
        mContext(C),
        m_bmain(CTX_data_main(C)),
        scene(CTX_data_scene(C)),
//}} robobeg: 2018-06-20
		export_settings(export_settings)
	{
		this->sw = sw;
	}

//{{ robobeg: 2018-06-20
	//bool exportAnimations(Main *bmain, Scene *sce);
    bool exportAnimations();
//}} robobeg: 2018-06-20

	// called for each exported object
	void operator() (Object *ob);
	
//{{ robobeg: 2018-06-12
    static BL::ShaderNode extract_nodes_socket(struct bNodeTree* tree, const char* rna_path, std::string& strSocketName, SocketValue& svalue);
    static FCurve*        find_node_curve(FCurve* fcu, struct bNodeTree* tree, BL::ShaderNode bnode, const std::string& strSocketName, SocketValue& value);
//}} robobeg: 2018-06-12

protected:
	const ExportSettings *export_settings;

//{{ robobeg: 2018-06-12
	//void dae_animation(Object *ob, FCurve *fcu, char *transformName, bool is_param, Material *ma = NULL);


    void dae_material_animation_recursively(Material *ma, bNodeTree* btree);

    bool dae_material_animation(FCurve *fcu, const char* pNodeName, const char* pSocketName, Material *ma, int socket_type);
//}} robobeg: 2018-06-12

	void export_object_constraint_animation(Object *ob);

	//void export_morph_animation(Object *ob);

	void write_bone_animation_matrix(Object *ob_arm, Bone *bone);

	void write_bone_animation(Object *ob_arm, Bone *bone);

	void sample_and_write_bone_animation(Object *ob_arm, Bone *bone, int transform_type);

	bool is_bone_deform_group(Bone * bone);

	void sample_and_write_bone_animation_matrix(Object *ob_arm, Bone *bone);

	void sample_animation(float *v, std::vector<float> &frames, int type, Bone *bone, Object *ob_arm, bPoseChannel *pChan);

	void sample_animation(std::vector<float[4][4]> &mats, std::vector<float> &frames, Bone *bone, Object *ob_arm, bPoseChannel *pChan);

	// dae_bone_animation -> add_bone_animation
	// (blend this into dae_bone_animation)
	void dae_bone_animation(std::vector<float> &fra, float *v, int tm_type, int axis, std::string ob_name, std::string bone_name);

	void dae_baked_animation(std::vector<float> &fra, Object *ob_arm, Bone *bone);

	void dae_baked_object_animation(std::vector<float> &fra, Object *ob);

	float convert_time(float frame);

	float convert_angle(float angle);

	std::string get_semantic_suffix(COLLADASW::InputSemantic::Semantics semantic);

    enum ParamType
    {
        PARAM_TYPE_DEFAULT = 0, // axis or XYZ
        PARAM_TYPE_ANGLE = 1,
        PARAM_TYPE_TRANSFORM = 2,
        PARAM_TYPE_AXIS_ANGLE = 3,
    };
//{{ robobeg: 2018-06-20
	//void add_source_parameters(COLLADASW::SourceBase::ParameterNameList& param,
	//                           COLLADASW::InputSemantic::Semantics semantic, bool is_rot, const char *axis, bool transform);
    void add_source_parameters(COLLADASW::SourceBase::ParameterNameList& param,
        COLLADASW::InputSemantic::Semantics semantic, ParamType eParamType, const char *axis = nullptr);

//}} robobeg: 2018-06-20

	void get_source_values(BezTriple *bezt, COLLADASW::InputSemantic::Semantics semantic, float factor, float offset, float *values, int *length);

	float* get_eul_source_for_quat(Object *ob );

//{{ robobeg: 2018-06-12

    bool is_flat_line(std::vector<float> &values, int channel_count);
    void export_keyframed_animation_set(Object *ob);
//{{ robobeg: 2018-06-20
    //void create_keyframed_animation(Object *ob, FCurve *fcu, char *transformName, bool is_param, Material *ma = NULL);

    enum EValueType
    {
        VALUE_TYPE_FLOAT= 0,
        VALUE_TYPE_ANGLE = 1,
        VALUE_TYPE_VECTOR = 2,
        VALUE_TYPE_COLOR = 3,
    };

    void create_keyframed_animation(FCurve *fcu, std::string ob_name, std::string path, std::string target, EValueType eType, float factor = 1.f, float offset = 0.f);
//}} robobeg: 2018-06-20
	//void export_sampled_animation_set(Object *ob);
	//void export_sampled_transrotloc_animation(Object *ob, std::vector<float> &ctimes);
	void export_sampled_matrix_animation(Object *ob, std::vector<float> &ctimes);
    void export_sampled_location_animation(Object *ob, std::vector<float> &ctimes);
    void export_sampled_rotation_animation(Object *ob, std::vector<float> &ctimes);
    void export_sampled_scale_animation(Object *ob, std::vector<float> &ctimes);

    void export_sampled_camera_fov_len_animation(Object *ob, std::vector<float> &ctimes);
    
    void create_sampled_animation(int channel_count, std::vector<float> &times, std::vector<float> &values
        , std::string ob_name, std::string path, std::string target_sid, bool is_rot, std::string axis="");

	void evaluate_anim_with_constraints(Object *ob, float ctime);

	std::string create_source_from_fcurve(COLLADASW::InputSemantic::Semantics semantic, FCurve *fcu, const std::string& anim_id, const char *axis_name);
    std::string create_source_from_fcurve(COLLADASW::InputSemantic::Semantics semantic, FCurve *fcu, const std::string& anim_id, const char *axis_name, EValueType eType, float factor = 1.f, float offset = 0.f);
//}} robobeg: 2018-06-12

	//std::string create_lens_source_from_fcurve(Camera *cam, COLLADASW::InputSemantic::Semantics semantic, FCurve *fcu, const std::string& anim_id);

	std::string create_source_from_array(COLLADASW::InputSemantic::Semantics semantic, float *v, int tot, bool is_rot, const std::string& anim_id, const char *axis_name);

	std::string create_source_from_vector(COLLADASW::InputSemantic::Semantics semantic, std::vector<float> &fra, bool is_rot, const std::string& anim_id, const char *axis_name);

	std::string create_xyz_source(float *v, int tot, const std::string& anim_id);
//{{ robobeg: 2018-06-20
    std::string create_axis_angle_source(float *v, int tot, const std::string& anim_id);
//}} robobeg: 2018-06-20
	std::string create_4x4_source(std::vector<float> &times, std::vector<float> &values, const std::string& anim_id);
	std::string create_4x4_source(std::vector<float> &frames, Object * ob_arm, Bone *bone, const std::string& anim_id);

	std::string create_interpolation_source(FCurve *fcu, const std::string& anim_id, const char *axis_name, bool *has_tangents);

	std::string fake_interpolation_source(int tot, const std::string& anim_id, const char *axis_name);

	// for rotation, axis name is always appended and the value of append_axis is ignored
    std::string get_transform_sid(int tm_type, const char *axis_name);
	//std::string get_transform_sid(char *rna_path, int tm_type, const char *axis_name, bool append_axis);
	//std::string get_light_param_sid(char *rna_path, int tm_type, const char *axis_name, bool append_axis);
	//std::string get_camera_param_sid(char *rna_path, int tm_type, const char *axis_name, bool append_axis);

//{{ robobeg: 2018-06-20
	//void find_keyframes(Object *ob, std::vector<float> &fra, const char *prefix, const char *tm_name);
    void find_keyframes(AnimData* adt, std::vector<float> &fra, const char *prefix, const char *tm_name, bool armature );
//}} robobeg: 2018-06-20
    void find_keyframes(AnimData* adt, std::vector<float> &fra);
//{{ robobeg: 2018-06-20
    void find_keyframes(AnimData* adt, std::vector<float> &fra, const char *prefix, int num_name, const char *tm_name[], bool armature);
//}} robobeg: 2018-06-20
	//void find_sampleframes(Object *ob, std::vector<float> &fra);


	void make_anim_frames_from_targets(Object *ob, std::vector<float> &frames );

//{{ robobeg: 2018-06-20
	//void find_rotation_frames(Object *ob, std::vector<float> &fra, const char *prefix, int rotmode);
//}} robobeg: 2018-06-20

	// enable fcurves driving a specific bone, disable all the rest
	// if bone_name = NULL enable all fcurves
	void enable_fcurves(bAction *act, char *bone_name);

	bool hasAnimations(Scene *sce);

	char *extract_transform_name(char *rna_path);

	std::string getObjectBoneName(Object *ob, const FCurve * fcu);
	std::string getAnimationPathId(const FCurve *fcu);

	void getBakedPoseData(Object *obarm, int startFrame, int endFrame, bool ActionBake, bool ActionBakeFirstFrame);

	bool validateConstraints(bConstraint *con);


};
