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

//{{ robobeg: 2018-05-09
#include "render/animation.h"
#include "render/anientity.h"
//}} robobeg: 2018-05-09
#include "render/background.h"
#include "render/camera.h"
#include "device/device.h"
#include "render/graph.h"
#include "render/integrator.h"
#include "render/light.h"
#include "render/mesh.h"
#include "render/nodes.h"
#include "render/object.h"
//#include "render/osl.h"
#include "render/scene.h"
#include "render/shader.h"
#include "render/svm.h"
#include "render/tables.h"

#include "util/util_foreach.h"

CCL_NAMESPACE_BEGIN

thread_mutex ShaderManager::lookup_table_mutex;
vector<float> ShaderManager::beckmann_table;
bool ShaderManager::beckmann_table_ready = false;
//{{ robobeg: 2018-08-14, OVERLAPPED_MATERIALS
std::atomic<unsigned>   ShaderManager::ms_uUniqueCounter__atmoic(0);
//}} robobeg: 2018-08-14, OVERLAPPED_MATERIALS

/* Beckmann sampling precomputed table, see bsdf_microfacet.h */

/* 2D slope distribution (alpha = 1.0) */
static float beckmann_table_P22(const float slope_x, const float slope_y)
{
	return expf(-(slope_x*slope_x + slope_y*slope_y));
}

/* maximal slope amplitude (range that contains 99.99% of the distribution) */
static float beckmann_table_slope_max()
{
	return 6.0;
}


/* MSVC 2015 needs this ugly hack to prevent a codegen bug on x86
 * see T50176 for details
 */
#if defined(_MSC_VER) && (_MSC_VER == 1900)
#  define MSVC_VOLATILE volatile
#else
#  define MSVC_VOLATILE
#endif

/* Paper used: Importance Sampling Microfacet-Based BSDFs with the
 * Distribution of Visible Normals. Supplemental Material 2/2.
 *
 * http://hal.inria.fr/docs/01/00/66/20/ANNEX/supplemental2.pdf
 */
static void beckmann_table_rows(float *table, int row_from, int row_to)
{
	/* allocate temporary data */
	const int DATA_TMP_SIZE = 512;
	vector<double> slope_x(DATA_TMP_SIZE);
	vector<double> CDF_P22_omega_i(DATA_TMP_SIZE);

	/* loop over incident directions */
	for(int index_theta = row_from; index_theta < row_to; index_theta++) {
		/* incident vector */
		const float cos_theta = index_theta / (BECKMANN_TABLE_SIZE - 1.0f);
		const float sin_theta = safe_sqrtf(1.0f - cos_theta*cos_theta);

		/* for a given incident vector
		 * integrate P22_{omega_i}(x_slope, 1, 1), Eq. (10) */
		slope_x[0] = (double)-beckmann_table_slope_max();
		CDF_P22_omega_i[0] = 0;

		for(MSVC_VOLATILE int index_slope_x = 1; index_slope_x < DATA_TMP_SIZE; ++index_slope_x) {
			/* slope_x */
			slope_x[index_slope_x] = (double)(-beckmann_table_slope_max() + 2.0f * beckmann_table_slope_max() * index_slope_x/(DATA_TMP_SIZE - 1.0f));

			/* dot product with incident vector */
			float dot_product = fmaxf(0.0f, -(float)slope_x[index_slope_x]*sin_theta + cos_theta);
			/* marginalize P22_{omega_i}(x_slope, 1, 1), Eq. (10) */
			float P22_omega_i = 0.0f;

			for(int j = 0; j < 100; ++j) {
				float slope_y = -beckmann_table_slope_max() + 2.0f * beckmann_table_slope_max() * j * (1.0f/99.0f);
				P22_omega_i += dot_product * beckmann_table_P22((float)slope_x[index_slope_x], slope_y);
			}

			/* CDF of P22_{omega_i}(x_slope, 1, 1), Eq. (10) */
			CDF_P22_omega_i[index_slope_x] = CDF_P22_omega_i[index_slope_x - 1] + (double)P22_omega_i;
		}

		/* renormalize CDF_P22_omega_i */
		for(int index_slope_x = 1; index_slope_x < DATA_TMP_SIZE; ++index_slope_x)
			CDF_P22_omega_i[index_slope_x] /= CDF_P22_omega_i[DATA_TMP_SIZE - 1];

		/* loop over random number U1 */
		int index_slope_x = 0;

		for(int index_U = 0; index_U < BECKMANN_TABLE_SIZE; ++index_U) {
			const double U = 0.0000001 + 0.9999998 * index_U / (double)(BECKMANN_TABLE_SIZE - 1);

			/* inverse CDF_P22_omega_i, solve Eq.(11) */
			while(CDF_P22_omega_i[index_slope_x] <= U)
				++index_slope_x;

			const double interp =
				(CDF_P22_omega_i[index_slope_x] - U) /
				(CDF_P22_omega_i[index_slope_x] - CDF_P22_omega_i[index_slope_x - 1]);

			/* store value */
			table[index_U + index_theta*BECKMANN_TABLE_SIZE] = (float)(
				interp * slope_x[index_slope_x - 1] +
				    (1.0 - interp) * slope_x[index_slope_x]);
		}
	}
}

#undef MSVC_VOLATILE

static void beckmann_table_build(vector<float>& table)
{
	table.resize(BECKMANN_TABLE_SIZE*BECKMANN_TABLE_SIZE);

	/* multithreaded build */
	TaskPool pool;

	for(int i = 0; i < BECKMANN_TABLE_SIZE; i+=8)
		pool.push(function_bind(&beckmann_table_rows, &table[0], i, i+8));

//{{ robobeg : 2017-10-24
	//pool.wait_work();
    pool.wait(false, true);
//}} robobeg : 2017-10-24
}

/* Shader */

NODE_DEFINE(Shader)
{
	NodeType* type = NodeType::add("shader", create);

	SOCKET_BOOLEAN(use_mis, "UseMIS", true);
	SOCKET_BOOLEAN(use_transparent_shadow, "UseTransparentShadow", true);
	SOCKET_BOOLEAN(heterogeneous_volume, "HeterogeneousVolume", true);

	static NodeEnum volume_sampling_method_enum;
	volume_sampling_method_enum.insert("distance", VOLUME_SAMPLING_DISTANCE);
	volume_sampling_method_enum.insert("equiangular", VOLUME_SAMPLING_EQUIANGULAR);
	volume_sampling_method_enum.insert("multiple_importance", VOLUME_SAMPLING_MULTIPLE_IMPORTANCE);
	SOCKET_ENUM(volume_sampling_method, "VolumeSamplingMethod", volume_sampling_method_enum, VOLUME_SAMPLING_DISTANCE);

	static NodeEnum volume_interpolation_method_enum;
	volume_interpolation_method_enum.insert("linear", VOLUME_INTERPOLATION_LINEAR);
	volume_interpolation_method_enum.insert("cubic", VOLUME_INTERPOLATION_CUBIC);
	SOCKET_ENUM(volume_interpolation_method, "VolumeInterpolationMethod", volume_interpolation_method_enum, VOLUME_INTERPOLATION_LINEAR);

	static NodeEnum displacement_method_enum;
	displacement_method_enum.insert("bump", DISPLACE_BUMP);
	displacement_method_enum.insert("true", DISPLACE_TRUE);
	displacement_method_enum.insert("both", DISPLACE_BOTH);
	SOCKET_ENUM(displacement_method, "DisplacementMethod", displacement_method_enum, DISPLACE_BUMP);

//{{ robobeg: 2018-04-19, REFLECT AO FACTOR
    SOCKET_BOOLEAN(use_local_tuning, "UseLocalTuning", false);
    SOCKET_FLOAT(diffuse_ao_factor, "DiffuseAOFactor", 1.f);
    SOCKET_FLOAT(glossy_ao_factor, "GlossyAOFactor", 1.f);
    SOCKET_FLOAT(transmission_ao_factor, "TransmissionAOFactor", 0.f);
    SOCKET_FLOAT(subsurface_ao_factor, "SubsurfaceAOFactor", 0.f);
    SOCKET_FLOAT(subsurface_factor, "SubsurfaceFactor", 1.f);
//}} robobeg: 2018-04-19, REFLECT AO FACTOR
//{{ robobeg: 2019-09-23, DENOISE ENHANCE REFLECTION
    SOCKET_BOOLEAN(denoise_enhance_reflection, "DenoiseEnhanceReflection", false);
    SOCKET_BOOLEAN(denoise_enhance_transmission, "DenoiseEnhanceTransmission", true);
//}} robobeg: 2019-09-23, DENOISE ENHANCE REFLECTION
	return type;
}

//{{ robobeg: 2018-04-19
Shader::Shader(const Shader& ref)
    : Node(node_type)
{
//{{ robobeg: 2019-10-19
    name = ref.name;
//}} robobeg: 2019-10-19
//{{ robobeg: 2018-05-15
    background = ref.background;
//}} robobeg: 2018-05-15
//{{ robobeg: 2018-08-14, OVERLAPPED_MATERIALS
    unique_id = ref.unique_id;
//}} robobeg: 2018-08-14, OVERLAPPED_MATERIALS

    use_mis = ref.use_mis;
    use_transparent_shadow = ref.use_transparent_shadow;
    heterogeneous_volume = ref.heterogeneous_volume;
    volume_sampling_method = ref.volume_sampling_method;
    volume_interpolation_method = ref.volume_interpolation_method;
    displacement_method = ref.displacement_method;
    use_local_tuning = ref.use_local_tuning;
    diffuse_ao_factor = ref.diffuse_ao_factor;
    glossy_ao_factor = ref.glossy_ao_factor;
    transmission_ao_factor = ref.transmission_ao_factor;
    subsurface_ao_factor = ref.subsurface_ao_factor;
    subsurface_factor = ref.subsurface_factor;
//{{ azureheaven, 2019-01-23, Adaptive Image Resolution
	pixel_per_uvratio = ref.pixel_per_uvratio;
//}} azureheaven, 2019-01-23, Adaptive Image Resolution
//{{ robobeg: 2019-09-23, DENOISE ENHANCE REFLECTION
    denoise_enhance_reflection = ref.denoise_enhance_reflection;
    denoise_enhance_transmission = ref.denoise_enhance_transmission;
//}} robobeg: 2019-09-23, DENOISE ENHANCE REFLECTION
    _init();
}
//}} robobeg: 2018-04-19



Shader::Shader()
: Node(node_type)
{
//{{ robobeg: 2018-08-14, OVERLAPPED_MATERIALS
    unique_id = ShaderManager::get_unique_id__threadsafe();
//}} robobeg: 2018-08-14, OVERLAPPED_MATERIALS
	
//{{ azureheaven, 2019-01-23, Adaptive Image Resolution
	pixel_per_uvratio = 0.0f;
//}} azureheaven, 2019-01-23, Adaptive Image Resolution

    displacement_method = DISPLACE_BUMP;

//{{ robobeg: 2018-0419
//	pass_id = 0;
//
//	graph = NULL;
//
//	has_surface = false;
//	has_surface_transparent = false;
//	has_surface_emission = false;
//	has_surface_bssrdf = false;
//	has_volume = false;
//	has_displacement = false;
//	has_bump = false;
//	has_bssrdf_bump = false;
//	has_surface_spatial_varying = false;
//	has_volume_spatial_varying = false;
//	has_object_dependency = false;
//	has_attribute_dependency = false;
//	has_integrator_dependency = false;
//	has_volume_connected = false;
////{{ azureheaven, 20180404, Bevel Improvement
//	has_bevel = false;
////}} azureheaven, 20180404, Bevel Improvement
//	displacement_method = DISPLACE_BUMP;
//
//	id = -1;
//	used = false;
//
//	need_update = true;
//	need_update_mesh = true;

    _init();
//}} robobeg: 2018-0419
}

Shader::~Shader()
{
	delete graph;
}

//{{ robobeg: 2018-0419
void Shader::_init()
{
    _init_has();
//{{ robobeg: 2018-05-15
    background = false;
//}} robobeg: 2018-05-15
    has_volume_connected = false;
    graph = NULL;

    pass_id = 0;


    id = -1;
    used = false;

    need_update = true;
    need_update_mesh = true;
}

void Shader::_init_has()
{
    has_surface = false;
    has_surface_transparent = false;
    has_surface_emission = false;
    has_surface_bssrdf = false;
    has_volume = false;
    has_displacement = false;
    has_bump = false;
    has_bssrdf_bump = false;
    has_surface_spatial_varying = false;
    has_volume_spatial_varying = false;
    has_object_dependency = false;
    has_attribute_dependency = false;
    has_integrator_dependency = false;

    //{{ azureheaven, 20180404, Bevel Improvement
    has_bevel = false;
    //}} azureheaven, 20180404, Bevel Improvement
    has_surface_random_walk_bssrdf = false;
}
//}} robobeg: 2018-0419

bool Shader::is_constant_emission(float3 *emission)
{
	ShaderInput *surf = graph->output()->input("Surface");

	if(!surf->link || surf->link->parent->type != EmissionNode::node_type) {
		return false;
	}

	EmissionNode *node = (EmissionNode*) surf->link->parent;

	assert(node->input("Color"));
	assert(node->input("Strength"));

	if(node->input("Color")->link || node->input("Strength")->link) {
		return false;
	}

	*emission = node->color*node->strength;

	return true;
}

void Shader::set_graph(ShaderGraph *graph_)
{
	/* do this here already so that we can detect if mesh or object attributes
	 * are needed, since the node attribute callbacks check if their sockets
	 * are connected but proxy nodes should not count */
	if(graph_) {
		graph_->remove_proxy_nodes();

		if(displacement_method != DISPLACE_BUMP) {
			graph_->compute_displacement_hash();
		}
	}

	/* update geometry if displacement changed */
	if(displacement_method != DISPLACE_BUMP) {
		const char *old_hash = (graph)? graph->displacement_hash.c_str() : "";
		const char *new_hash = (graph_)? graph_->displacement_hash.c_str() : "";

		if(strcmp(old_hash, new_hash) != 0) {
			need_update_mesh = true;
		}
	}

	/* assign graph */
	delete graph;
	graph = graph_;

	/* Store info here before graph optimization to make sure that
	 * nodes that get optimized away still count. */
	has_volume_connected = (graph->output()->input("Volume")->link != NULL);
}

//{{ robobeg: 2018-06-18
ShaderGraph* Shader::shared_clone_and_get_org_graph()
{
    if (graph == nullptr)
        return nullptr;

    ShaderGraph* graph_org = graph;
    ShaderGraph* graph_clone = graph->copy( true );

    /* do this here already so that we can detect if mesh or object attributes
    * are needed, since the node attribute callbacks check if their sockets
    * are connected but proxy nodes should not count */
    if (graph_clone) {
        graph_clone->remove_proxy_nodes();

        if (displacement_method != DISPLACE_BUMP) {
            graph_clone->compute_displacement_hash();
        }
    }

    /* update geometry if displacement changed */
    if (displacement_method != DISPLACE_BUMP) {
        const char *old_hash = (graph_org) ? graph_org->displacement_hash.c_str() : "";
        const char *new_hash = (graph_clone) ? graph_clone->displacement_hash.c_str() : "";

        if (strcmp(old_hash, new_hash) != 0) {
            need_update_mesh = true;
        }
    }

    /* assign graph */
    graph = graph_clone;

    /* Store info here before graph optimization to make sure that
    * nodes that get optimized away still count. */
    has_volume_connected = (graph->output()->input("Volume")->link != NULL);

    return graph_org;
}
//}} robobeg: 2018-06-18



void Shader::tag_update(Scene *scene)
{
	/* update tag */
	need_update = true;
	scene->shader_manager->need_update = true;

	/* if the shader previously was emissive, update light distribution,
	 * if the new shader is emissive, a light manager update tag will be
	 * done in the shader manager device update. */
	if(use_mis && has_surface_emission)
		scene->light_manager->need_update = true;

	/* Special handle of background MIS light for now: for some reason it
	 * has use_mis set to false. We are quite close to release now, so
	 * better to be safe.
	 */

//{{ robobeg: 2018-05-15
	//if(this == scene->default_background &&
	//   scene->light_manager->has_background_light(scene))
	//{
	//	scene->light_manager->need_update = true;
	//}
//}} robobeg: 2018-05-15

	/* quick detection of which kind of shaders we have to avoid loading
	 * e.g. surface attributes when there is only a volume shader. this could
	 * be more fine grained but it's better than nothing */
	OutputNode *output = graph->output();
	bool prev_has_volume = has_volume;
	has_surface = has_surface || output->input("Surface")->link;
	has_volume = has_volume || output->input("Volume")->link;
	has_displacement = has_displacement || output->input("Displacement")->link;

	/* get requested attributes. this could be optimized by pruning unused
	 * nodes here already, but that's the job of the shader manager currently,
	 * and may not be so great for interactive rendering where you temporarily
	 * disconnect a node */

	AttributeRequestSet prev_attributes = attributes;

	attributes.clear();
	foreach(ShaderNode *node, graph->nodes)
		node->attributes(this, &attributes);

	if(has_displacement && displacement_method == DISPLACE_BOTH) {
		attributes.add(ATTR_STD_POSITION_UNDISPLACED);
	}
	
	/* compare if the attributes changed, mesh manager will check
	 * need_update_mesh, update the relevant meshes and clear it. */
	if(attributes.modified(prev_attributes)) {
		need_update_mesh = true;
		scene->mesh_manager->need_update = true;
	}

	if(has_volume != prev_has_volume) {
		scene->mesh_manager->need_flags_update = true;
		scene->object_manager->need_flags_update = true;
	}
}

void Shader::tag_used(Scene *scene)
{
	/* if an unused shader suddenly gets used somewhere, it needs to be
	 * recompiled because it was skipped for compilation before */
	if(!used) {
		need_update = true;
		scene->shader_manager->need_update = true;
	}
}

//{{ robobeg: 2018-05-09
/*virtual*/
void Shader::evaluate(float t, const AniEntity* pAniEntity, Scene* pScene)
{
    if (this->graph == nullptr)
        return;
    if (pAniEntity == nullptr || pScene == nullptr)
        return;
    if (pAniEntity->m_pNode != this || pAniEntity->m_vecAniProperties.empty() == true)
        return;

    bool bModified = false;
    float fEval = 0.f;
    float2 f2Eval = make_float2(0, 0);
    float3 f3Eval = make_float3(0, 0, 0);
    Transform tfm = transform_identity();

    foreach(const AniProperty& aniprop, pAniEntity->m_vecAniProperties)
    {
        if (aniprop.m_pAnimation == nullptr)
            continue;

        ustring strKey = aniprop.m_ustrProperty;

        ShaderNode* pNode = graph->find_node(strKey);
        const SocketType* pSocketType = nullptr;
        if (pNode != nullptr && pNode->inputs.size() == 0 && pNode->type->inputs.size() == 1)
        {
            pSocketType = &pNode->type->inputs[0];
        }
        else if (pNode != nullptr && pNode->inputs.size() == 1 && pNode->inputs[0]->link == nullptr)
        {
            pSocketType = &pNode->inputs[0]->socket_type;
        }
        else
        {
            auto token = strKey.find(':');
            if (token != std::string::npos)
            {
                ustring strNodeName = strKey.substr(0, token);
                ustring strValName = strKey.substr(token + 1, strKey.length());

                pNode = graph->find_node(strNodeName);
                if ( pNode != nullptr )
                {
                    ShaderInput* pInput = pNode->input(strValName);
                    if (pInput != nullptr && pInput->link == nullptr )
                    {
                        pSocketType = &pInput->socket_type;
                    }
                    else
                    {
                        pSocketType = pNode->type->find_input(strValName);
                    }
                }
            }
        }

        if (pSocketType == nullptr)
            continue;

        switch (pSocketType->type)
        {
        case SocketType::BOOLEAN:
            aniprop.m_pAnimation->evaluate(t, &fEval, 1);
            fEval *= aniprop.m_fFactor;
            {
                bool bEval = (fEval >= 0.5f) ? true : false;
                if (((Node*)pNode)->get_bool(*pSocketType) != bEval)
                {
                    ((Node*)pNode)->set(*pSocketType, bEval);
                    bModified = true;
                }
            }
            break;
        case SocketType::FLOAT:
            aniprop.m_pAnimation->evaluate(t, &fEval, 1);
            fEval *= aniprop.m_fFactor;
            if (((Node*)pNode)->get_float(*pSocketType) != fEval)
            {
                ((Node*)pNode)->set(*pSocketType, fEval);
                bModified = true;
            }
            break;
        case SocketType::INT:
            aniprop.m_pAnimation->evaluate(t, &fEval, 1);
            fEval *= aniprop.m_fFactor;
            {
                int iEval = (int)fEval;
                if (((Node*)pNode)->get_int(*pSocketType) != iEval)
                {
                    ((Node*)pNode)->set(*pSocketType, iEval);
                    bModified = true;
                }
            }
            break;
        case SocketType::UINT:
            aniprop.m_pAnimation->evaluate(t, &fEval, 1);
            fEval *= aniprop.m_fFactor;
            {
                int uEval = (uint)fEval;
                if (((Node*)pNode)->get_uint(*pSocketType) != uEval)
                {
                    ((Node*)pNode)->set(*pSocketType, uEval);
                    bModified = true;
                }
            }
            break;
        case SocketType::POINT2:
            if (aniprop.m_pAnimation->get_dimension() == 1 && aniprop.m_iIndex >= 0 && aniprop.m_iIndex < 2)
            {
                aniprop.m_pAnimation->evaluate(t, &fEval, 1);
                fEval *= aniprop.m_fFactor;
                f2Eval = ((Node*)pNode)->get_float2(*pSocketType);
                f2Eval[aniprop.m_iIndex] = fEval;
            }
            else if (aniprop.m_pAnimation->get_dimension() >= 2 && aniprop.m_iIndex == 0)
            {
                aniprop.m_pAnimation->evaluate(t, &f2Eval.x, 2);
                f2Eval *= aniprop.m_fFactor;
            }
            else
            {
                assert(0);
                continue;
            }
            if (((Node*)pNode)->get_float2(*pSocketType) != f2Eval)
            {
                ((Node*)pNode)->set(*pSocketType, f2Eval);
                bModified = true;
            }
            break;
        case SocketType::COLOR:
        case SocketType::VECTOR:
        case SocketType::POINT:
        case SocketType::NORMAL:
            if (aniprop.m_pAnimation->get_dimension() == 1 && aniprop.m_iIndex >= 0 && aniprop.m_iIndex < 3)
            {
                aniprop.m_pAnimation->evaluate(t, &fEval, 1);
                fEval *= aniprop.m_fFactor;
                f3Eval = ((Node*)pNode)->get_float3(*pSocketType);
                f3Eval[aniprop.m_iIndex] = fEval;
            }
            else if (aniprop.m_pAnimation->get_dimension() == 1 && aniprop.m_iIndex == 3)
            {
                continue;
            }
            else if (aniprop.m_pAnimation->get_dimension() >= 3 && aniprop.m_iIndex == 0)
            {
                aniprop.m_pAnimation->evaluate(t, &f3Eval.x, 3);
                f3Eval *= aniprop.m_fFactor;
            }
            else
            {
                assert(0);
                continue;
            }
            if (((Node*)pNode)->get_float3(*pSocketType) != f3Eval)
            {
                ((Node*)pNode)->set(*pSocketType, f3Eval);
                bModified = true;
            }
            break;
        case SocketType::TRANSFORM:
            {
                if (aniprop.m_pAnimation->get_dimension() != 12 && aniprop.m_pAnimation->get_dimension() != 16 )
                {
                    assert(0);
                    continue;
                }

                DecomposedTransform dtfm;
                float remainder;
                size_t szIndex = aniprop.m_pAnimation->find_index(t, remainder);
                switch (aniprop.m_pAnimation->get_interpolation_type(szIndex))
                {
                case Animation::INTERPOLATION_STEP:
                    {
                        Transform tfm;
                        aniprop.m_pAnimation->get_output(szIndex, &tfm.x.x, 12);
                    }
                    break;
                case Animation::INTERPOLATION_BEZIER:
                    {
                        Transform tfmA, tfmB, tfmC, tfmD;
                        aniprop.m_pAnimation->get_output(szIndex, &tfmA.x.x, 12);
                        aniprop.m_pAnimation->get_outtangent(szIndex, &tfmB.x.x, 12);
                        aniprop.m_pAnimation->get_intangent(szIndex + 1, &tfmC.x.x, 12);
                        aniprop.m_pAnimation->get_output(szIndex + 1, &tfmD.x.x, 12);
                        DecomposedTransform dtfmB, dtfmC, dtfmD;
                        transform_decompose(&dtfm, &tfmA);
                        transform_decompose(&dtfmB, &tfmB);
                        transform_decompose(&dtfmC, &tfmC);
                        transform_decompose(&dtfmD, &tfmD);
                        dtfm.x = quat_bezier(dtfm.x, dtfmB.x, dtfmC.x, dtfmD.x, remainder);
                        dtfm.y = bezier(dtfm.y, dtfmB.y, dtfmC.y, dtfmD.y, remainder);
                        dtfm.z = bezier(dtfm.z, dtfmB.z, dtfmC.z, dtfmD.z, remainder);
                        dtfm.w = bezier(dtfm.w, dtfmB.w, dtfmC.w, dtfmD.w, remainder);
                        transform_compose(&tfm, &dtfm);
                    }
                    break;
                default:
                    //case Animation::INTERPOLATION_LINEAR:
                    {
                        Transform tfmA, tfmB;
                        aniprop.m_pAnimation->get_output(szIndex, &tfmA.x.x, 12);
                        aniprop.m_pAnimation->get_output(szIndex + 1, &tfmB.x.x, 12);
                        DecomposedTransform dtfmB;
                        transform_decompose(&dtfm, &tfmA);
                        transform_decompose(&dtfmB, &tfmB);
                        dtfm.x = quat_lerp(dtfm.x, dtfmB.x, remainder);
                        dtfm.y = lerp(dtfm.y, dtfmB.y, remainder);
                        dtfm.z = lerp(dtfm.z, dtfmB.z, remainder);
                        dtfm.w = lerp(dtfm.w, dtfmB.w, remainder);
                        transform_compose(&tfm, &dtfm);
                    }
                    break;
                }//switch
                if (((Node*)pNode)->get_transform(*pSocketType) != tfm)
                {
                    ((Node*)pNode)->set(*pSocketType, tfm);
                    bModified = true;
                }
                break;
            }
            break;
        default:
            break;
        }
    }

    if (bModified == true)
    {
        tag_update(pScene);
    }
}
//}} robobeg: 2018-05-09



/* Shader Manager */

ShaderManager::ShaderManager()
{
	need_update = true;
//{{ robobeg: 2018-0419
    has_surface_random_walk_bssrdf = false;
    has_surface_non_random_walk_bssrdf = false;
    has_only_volume = false;
//}} robobeg: 2018-0419
	beckmann_table_offset = TABLE_OFFSET_INVALID;
}

ShaderManager::~ShaderManager()
{
}

ShaderManager *ShaderManager::create(Scene *scene, int shadingsystem)
{
	ShaderManager *manager;

	(void)shadingsystem;  /* Ignored when built without OSL. */

//#ifdef WITH_OSL
//	if(shadingsystem == SHADINGSYSTEM_OSL) {
//		manager = new OSLShaderManager();
//	}
//	else
//#endif
	{
		manager = new SVMShaderManager();
	}
	
	add_default(scene);

	return manager;
}

uint ShaderManager::get_attribute_id(ustring name)
{
	thread_scoped_spin_lock lock(attribute_lock_);

	/* get a unique id for each name, for SVM attribute lookup */
	AttributeIDMap::iterator it = unique_attribute_id.find(name);

	if(it != unique_attribute_id.end())
		return it->second;
	
	uint id = (uint)ATTR_STD_NUM + unique_attribute_id.size();
	unique_attribute_id[name] = id;
	return id;
}

uint ShaderManager::get_attribute_id(AttributeStandard std)
{
	return (uint)std;
}

int ShaderManager::get_shader_id(Shader *shader, bool smooth)
{
	/* get a shader id to pass to the kernel */
	int id = shader->id;

	/* smooth flag */
	if(smooth)
		id |= SHADER_SMOOTH_NORMAL;
	
	/* default flags */
	id |= SHADER_CAST_SHADOW|SHADER_AREA_LIGHT;
	
	return id;
}

//{{ azureheaven, 2019-01-23, Adaptive Image Resolution
/* camera space */
bool triangle_clip(float3* vert, float3* uv, float nearclip, int & n_triangle)
{
	float3 vert_in[3];
	vert_in[0] = vert[0];
	vert_in[1] = vert[1];
	vert_in[2] = vert[2];

	float3 uv_in[3];
	uv_in[0] = uv[0];
	uv_in[1] = uv[1];
	uv_in[2] = uv[2];
	
	int vert_back[3] = { -1, -1, -1 };
	int vert_front[3] = { -1, -1, -1 };
	int num_back = 0;
	int num_front = 0;
	for (int i = 0; i < 3; i++)
	{
		if (vert_in[i].z < nearclip)
		{
			vert_back[num_back] = i;
			num_back++;
		}
		else
		{
			vert_front[num_front] = i;
			num_front++;
		}
	}

	switch (num_back)
	{
	case 0:
		n_triangle = 1;
		break;
	case 1:
	{
		n_triangle = 2;

		vert[0] = vert_in[vert_front[0]];
		vert[1] = vert_in[vert_front[1]];
		uv[0] = uv_in[vert_front[0]];
		uv[1] = uv_in[vert_front[1]];
		for (int i = 0; i < 2; i++)
		{
			float3 diff = vert_in[vert_front[i]] - vert_in[vert_back[0]];
			float3 diff_uv = uv_in[vert_front[i]] - uv_in[vert_back[0]];
			float t = (nearclip - vert_in[vert_back[0]].z) / diff.z;


			vert[2 + i] = vert_in[vert_back[0]] + diff * t;
			uv[2 + i] = uv_in[vert_back[0]] + diff_uv * t;
		}
	}
	break;
	case 2:
	{
		n_triangle = 1;

		vert[0] = vert_in[vert_front[0]];
		uv[0] = uv_in[vert_front[0]];
		for (int i = 0; i < 2; i++)
		{
			float3 diff = vert_in[vert_front[0]] - vert_in[vert_back[i]];
			float3 diff_uv = uv_in[vert_front[0]] - uv_in[vert_back[i]];
			float t = (nearclip - vert_in[vert_back[i]].z) / diff.z;


			vert[1 + i] = vert_in[vert_back[i]] + diff * t;
			uv[1 + i] = uv_in[vert_back[i]] + diff_uv * t;
		}
	}
	break;
	case 3:
	default:
		n_triangle = 0;
		return false;
	}
	return true;
}

/* plane (0 ~ width, 0 ~ height)과 triangle의 접하는 여부 확인 
   plane의 boundary를 포함하는 4개의 line과 triangle 사이의 intersection point로 판단 */
bool triangle_box_intersection(float3* vert, float width, float height, int n_triangle)
{
	bool ret = false;

	int line_a[3] = { 0, 0, 1 };
	int line_b[3] = { 1, 2, 2 };

	for (int t = 0; t < n_triangle; t++)
	{
		if (t > 0)
		{
			line_b[1] = 3;
			line_b[2] = 3;
		}

		bool inner = true;
		for (int i = 0; i < 3; i++)
		{
			if (vert[i].x < 0.0f || vert[i].x > width || vert[i].y < 0.0f || vert[i].y > height)
			{
				inner = false;
				break;
			}
		}

		/* 모두 삼각형 안에 있으면 true */
		if (inner == true)
			return true;

		std::vector<float2> intersects;
		for (int i = 0; i < 3; i++)
		{
			float3 diff = vert[line_a[i]] - vert[line_b[i]];
			float3 min_line = min(vert[line_a[i]], vert[line_b[i]]);
			float3 max_line = max(vert[line_a[i]], vert[line_b[i]]);
			if (diff.x == 0.0f)
			{
				if (min_line.y < 0.0f && max_line.y > 0.0f)
					intersects.push_back(make_float2(vert[line_a[i]].x, 0.0f));
				if (min_line.y < height && max_line.y > height)
					intersects.push_back(make_float2(vert[line_a[i]].x, height));
			}
			else if (diff.y == 0.0f)
			{
				if (min_line.x < 0.0f && max_line.x > 0.0f)
					intersects.push_back(make_float2(0.0f, vert[line_a[i]].y));
				if (min_line.x < width && max_line.x > width)
					intersects.push_back(make_float2(width, vert[line_a[i]].y));
			}
			else
			{
				float a = diff.y / diff.x;
				float b = vert[line_a[i]].y - a * vert[line_a[i]].x;

				if (min_line.x < 0.0f && max_line.x > 0.0f)
					intersects.push_back(make_float2(0.0f, b));
				if (min_line.x < width && max_line.x > width)
					intersects.push_back(make_float2(width, a * width + b));
				if (min_line.y < 0.0f && max_line.y > 0.0f)
					intersects.push_back(make_float2(-b / a, 0.0f));
				if (min_line.y < height && max_line.y > height)
					intersects.push_back(make_float2((height - b) / a, height));
			}
		}

		size_t num_intersects = intersects.size();

		/* 접점이 8개가 넘으면 triangle이 plane을 덮는 형태 */
		if (num_intersects >= 8)
			ret = true;

		for (int i = 0; i < num_intersects; i++)
		{
			/* plane과 intersect하면 true */
			if ((intersects[i].x == 0.0f || intersects[i].x == width) && (intersects[i].y > 0.0f && intersects[i].y < height)
				|| (intersects[i].y == 0.0f || intersects[i].y == height) && (intersects[i].x > 0.0f && intersects[i].x < width))
				ret = true;
		}

		/* 덮는 형태도 아니고, intersection도 없으면 거짓 */

		if (ret == true)
			return ret;
	}
	return ret;
}
//}} azureheaven, 2019-01-23, Adaptive Image Resolution

void ShaderManager::device_update_shaders_used(Scene *scene)
{
	/* figure out which shaders are in use, so SVM/OSL can skip compiling them
	 * for speed and avoid loading image textures into memory */
	uint id = 0;
	foreach(Shader *shader, scene->shaders) {
		shader->used = false;
		shader->id = id++;
//{{ azureheaven, 2019-01-23, Adaptive Image Resolution
		shader->pixel_per_uvratio = 0.0f;
//}} azureheaven, 2019-01-23, Adaptive Image Resolution
	}

	scene->default_surface->used = true;
	scene->default_light->used = true;
//{{ robobeg: 2018-05-15
    scene->default_background_light->used = true;
    scene->default_world->used = true;
//}} robobeg: 2018-05-15
	scene->default_background->used = true;
	scene->default_empty->used = true;

//{{ robobeg: 2018-05-15
	//if(scene->background->shader)
	//	scene->background->shader->used = true;
//}} robobeg: 2018-05-15
	
//{{ azureheaven, 2019-01-23, Adaptive Image Resolution
	//foreach(Mesh *mesh, scene->meshes)
	//	foreach(Shader *shader, mesh->used_shaders)
	//		shader->used = true;

	/* mesh에서 탐색하는 대신, object에서 탐색. 
		물론 instancing을 고려하면 이 방법이 더 느리지만, mipmapping을 위해 수행한다. (어차피 큰 차이 안날 것) */
#ifdef WITH_CYCLES_STANDALONE
    Camera* cam = scene->camera;
    cam->update(scene);
#else   WITH_CYCLES_STANDALONE
	Camera* cam = scene->dicing_camera;
	cam->update(scene);
#endif  WITH_CYCLES_STANDALONE

	/* 1. 각 mesh 별로 가장 가까운 Transform을 고른다. */
	std::map<Mesh*, Transform> objecttoworlds;
	foreach(Object* object, scene->objects)
	{
		Mesh* mesh = object->mesh;
		AttributeSet& attributes = mesh->subdivision_type != Mesh::SUBDIVISION_NONE ? mesh->subd_attributes : mesh->attributes;

		bool use_uv = attributes.find(ATTR_STD_UV);
		foreach(Shader *shader, mesh->used_shaders)
		{
			if (use_uv)
			{
				auto iter = objecttoworlds.find(mesh);
				if (iter == objecttoworlds.end())
				{
					objecttoworlds.insert(std::pair<Mesh*, Transform>(mesh, object->tfm));
				}
				else
				{
					float dis_old = transform_origin_distance(&cam->tfm, &iter->second);
					float dis_new = transform_origin_distance(&cam->tfm, &object->tfm);
					if (dis_new < dis_old)
					{
						objecttoworlds[mesh] = object->tfm;
					}
				}
			}
			shader->used = true;
		}
	}

	if (scene->params.use_mip == true)
	{
		foreach(const auto & iter, objecttoworlds)
		{
			/* 2. 각 mesh 별로 저장된 transform을 이용하여 최대 Triangle 획득 */
			Transform cameratoobject = transform_inverse(iter.second) * cam->tfm;
			Transform objecttocamera = cam->worldtocamera * iter.second;
			ProjectionTransform full_cameratoraster = cam->full_cameratoraster;

			float3 cam_p = transform_point(&cameratoobject, make_float3(0.0f, 0.0f, 0.0f));
			float3 cam_d = transform_direction(&cameratoobject, make_float3(0.0f, 0.0f, 1.0f));

			float focallength = cam->sensordepth * 0.001f;// (cam->sensorwidth * 0.5f) / tanf(cam->fov * 0.5f) * 0.001f;

			float largest_area = 0.0f;
			float largest_uv_area = 0.0f;

			float3 vert[4];
			float3 uv[4];

			Mesh* mesh = iter.first;
			if (mesh->subd_faces.size() > 0)
			{
				/* Subdivision */
				const Attribute * attr = mesh->subd_attributes.find(ATTR_STD_UV);
				if (attr != nullptr)
				{
					float3 t_vert[4];
					float3 t_uv[4];

					const float3 * uvs = attr->data_float3();

					/* triangle의 거리 및 면적으로 확인 후 판단 */
					float curr_len = 0.0f;
					float curr_area = 0.0f;
					float curr_uv_area = 0.0f;
					int vi[3];

					size_t num_faces = mesh->subd_faces.size();
					for (size_t f = 0; f < num_faces; f++)
					{
						Mesh::SubdFace face = mesh->subd_faces[f];

						vi[0] = mesh->subd_face_corners[face.start_corner + 0];
						vi[2] = mesh->subd_face_corners[face.start_corner + 1];
						vert[0] = mesh->verts[vi[0]];
						vert[2] = mesh->verts[vi[2]];
						uv[0] = uvs[face.start_corner + 0];
						uv[2] = uvs[face.start_corner + 1];
						/* triangle fan 형식으로 area 계산.. Concave 있는 물체 처리가 안될 것 */
						for (int i = 2; i < face.num_corners; i++)
						{
							vi[1] = vi[2];
							uv[1] = uv[2];
							vert[1] = vert[2];

							vi[2] = mesh->subd_face_corners[face.start_corner + i];
							uv[2] = uvs[face.start_corner + i];
							vert[2] = mesh->verts[vi[2]];

							//curr_len = max(cam->nearclip, len(((vert[0] + vert[1] + vert[2]) / 3) - cam_p)); // 너무 가까우면 적절한 값 부여
							//curr_area = tilted_triangle_area(vert[0], vert[1], vert[2], cam_d) / (curr_len * curr_len);
							//vert[0] = transform_perspective(&proj_tfm, vert[0]);
							//vert[1] = transform_perspective(&proj_tfm, vert[1]);
							//vert[2] = transform_perspective(&proj_tfm, vert[2]);
							//Transform proj_tfm = iter.second;
							//vert[0] = transform_point(&proj_tfm, vert[0]);
							//vert[1] = transform_point(&proj_tfm, vert[1]);
							//vert[2] = transform_point(&proj_tfm, vert[2]);

							t_vert[0] = transform_point(&objecttocamera, vert[0]);
							t_vert[1] = transform_point(&objecttocamera, vert[1]);
							t_vert[2] = transform_point(&objecttocamera, vert[2]);

							t_uv[0] = uv[0];
							t_uv[1] = uv[1];
							t_uv[2] = uv[2];

							int n_triangle = 1;
							if (cam->type == CAMERA_PERSPECTIVE)
							{
								/* 카메라에 너무 근접할 때 Projection이 잘 못 계산되는 오류 방지 (Triangle 자르기)*/
								if (!triangle_clip(t_vert, t_uv, cam->nearclip, n_triangle))
									continue;
								//if (vert[0].z < focallength &&
								//	vert[1].z < focallength &&
								//	vert[2].z < focallength)
								//	continue;
							}

							t_vert[0] = transform_perspective(&full_cameratoraster, t_vert[0]);
							t_vert[1] = transform_perspective(&full_cameratoraster, t_vert[1]);
							t_vert[2] = transform_perspective(&full_cameratoraster, t_vert[2]);
							if (n_triangle > 1)
								t_vert[3] = transform_perspective(&full_cameratoraster, t_vert[3]);
							if (!triangle_box_intersection(t_vert, cam->full_width, cam->full_height, n_triangle))
								continue;
							curr_area = triangle_area(make_float3(t_vert[0].x, t_vert[0].y, 0.0f)
													, make_float3(t_vert[1].x, t_vert[1].y, 0.0f)
													, make_float3(t_vert[2].x, t_vert[2].y, 0.0f));
							curr_uv_area = triangle_area(t_uv[0], t_uv[1], t_uv[2]);
							if (n_triangle > 1)
							{
								curr_area += triangle_area(make_float3(t_vert[0].x, t_vert[0].y, 0.0f)
														 , make_float3(t_vert[1].x, t_vert[1].y, 0.0f)
														 , make_float3(t_vert[3].x, t_vert[3].y, 0.0f));
								curr_uv_area += triangle_area(t_uv[0], t_uv[1], t_uv[3]);
							}
							if (largest_area < curr_area)
							{
								largest_area = curr_area;
								largest_uv_area = curr_uv_area;
							}

						}
					}
				}
				else
					continue;
			}
			else
			{
				const Attribute * attr = mesh->attributes.find(ATTR_STD_UV);
				if (attr != nullptr)
				{
					const float3 * uvs = attr->data_float3();

					/* triangle의 거리 및 면적으로 확인 후 판단 */
					float curr_len = 0.0f;
					float curr_area = 0.0f;
					float curr_uv_area = 0.0f;

					size_t num_faces = mesh->num_triangles();
					for (size_t f = 0; f < num_faces; f++)
					{
						vert[0] = mesh->verts[mesh->triangles[3 * f + 0]];
						vert[1] = mesh->verts[mesh->triangles[3 * f + 1]];
						vert[2] = mesh->verts[mesh->triangles[3 * f + 2]];
						uv[0] = uvs[3 * f + 0];
						uv[1] = uvs[3 * f + 1];
						uv[2] = uvs[3 * f + 2];

						//curr_len = max(cam->nearclip, len(((vert[0] + vert[1] + vert[2]) / 3) - cam_p)); // 너무 가까우면 적절한 값 부여
						//curr_area = tilted_triangle_area(vert[0], vert[1], vert[2], cam_d) / (curr_len * curr_len);
						//ProjectionTransform proj_tfm = cam->worldtoraster * iter.second;
						//vert[0] = transform_perspective(&proj_tfm, vert[0]);
						//vert[1] = transform_perspective(&proj_tfm, vert[1]);
						//vert[2] = transform_perspective(&proj_tfm, vert[2]);
						//Transform proj_tfm = iter.second;
						//vert[0] = transform_point(&proj_tfm, vert[0]);
						//vert[1] = transform_point(&proj_tfm, vert[1]);
						//vert[2] = transform_point(&proj_tfm, vert[2]);
						vert[0] = transform_point(&objecttocamera, vert[0]);
						vert[1] = transform_point(&objecttocamera, vert[1]);
						vert[2] = transform_point(&objecttocamera, vert[2]);

						int n_triangle = 1;
						if (cam->type == CAMERA_PERSPECTIVE)
						{
							/* 카메라에 너무 근접할 때 Projection이 잘 못 계산되는 오류 방지 (Triangle 자르기)*/
							if (!triangle_clip(vert, uv, cam->nearclip, n_triangle))
								continue;
							//if (vert[0].z < focallength &&
							//	vert[1].z < focallength &&
							//	vert[2].z < focallength)
							//	continue;
						}
						vert[0] = transform_perspective(&full_cameratoraster, vert[0]);
						vert[1] = transform_perspective(&full_cameratoraster, vert[1]);
						vert[2] = transform_perspective(&full_cameratoraster, vert[2]);
						if (n_triangle > 1)
							vert[3] = transform_perspective(&full_cameratoraster, vert[3]);
						if (!triangle_box_intersection(vert, cam->full_width, cam->full_height, n_triangle))
							continue;
						curr_area = triangle_area(make_float3(vert[0].x, vert[0].y, 0.0f)
												, make_float3(vert[1].x, vert[1].y, 0.0f)
												, make_float3(vert[2].x, vert[2].y, 0.0f));
						curr_uv_area = triangle_area(uv[0], uv[1], uv[2]);
						if (n_triangle > 1)
						{
							curr_area += triangle_area(make_float3(vert[0].x, vert[0].y, 0.0f)
													, make_float3(vert[1].x, vert[1].y, 0.0f)
													, make_float3(vert[3].x, vert[3].y, 0.0f));
							curr_uv_area += triangle_area(uv[0], uv[1], uv[3]);
						}

						if (largest_area < curr_area)
						{
							largest_area = curr_area;
							largest_uv_area = curr_uv_area;
						}
					}
				}
				else
					continue;
			}

			/* 3. 각 mesh가 사용하고 있는 shader에 assign
			      유효한 Triangle이 없으면 임의의 작은 값을 넣는다.
				  Mipmap이 꺼져있는 상태와 구별짓기 위함 */
			float pixel_per_uvratio = 0.0f;
			if (largest_area > 0.0f)
			{
				pixel_per_uvratio = largest_area * scene->params.texel_per_pixel;
				pixel_per_uvratio = largest_uv_area > 0.0f ? pixel_per_uvratio / largest_uv_area : 0.0f;
			}
			else
				pixel_per_uvratio = expf(-1);

			foreach(Shader *shader, mesh->used_shaders)
			{
				if (shader->pixel_per_uvratio < pixel_per_uvratio)
					shader->pixel_per_uvratio = pixel_per_uvratio;
			}
		}
	}
//}} azureheaven, 2019-01-23, Adaptive Image Resolution

	foreach(Light *light, scene->lights)
		if(light->shader)
			light->shader->used = true;
//{{ robobeg: 2018-06-21
    if (scene->background_light && scene->background_light->shader)
        scene->background_light->shader->used = true;
//}} robobeg: 2018-06-21
}

void ShaderManager::device_update_common(Device *device,
                                         DeviceScene *dscene,
                                         Scene *scene,
                                         Progress& /*progress*/)
{
	dscene->shaders.free();

	if(scene->shaders.size() == 0)
		return;

	KernelShader *kshader = dscene->shaders.alloc(scene->shaders.size());
	bool has_volumes = false;
	bool has_transparent_shadow = false;
//{{ robobeg: 2018-04-19
    has_surface_random_walk_bssrdf = false;
    has_surface_non_random_walk_bssrdf = false;
    has_only_volume = false;
//}} robobeg: 2018-04-19

    foreach(Shader *shader, scene->shaders) {
        uint flag = 0;

        if (shader->use_mis)
            flag |= SD_USE_MIS;
        if (shader->has_surface_transparent && shader->use_transparent_shadow)
            flag |= SD_HAS_TRANSPARENT_SHADOW;
        if (shader->has_volume) {
            flag |= SD_HAS_VOLUME;
            has_volumes = true;

            /* todo: this could check more fine grained, to skip useless volumes
             * enclosed inside an opaque bsdf.
             */
            flag |= SD_HAS_TRANSPARENT_SHADOW;
        }
        /* in this case we can assume transparent surface */
        if (shader->has_volume_connected && !shader->has_surface)
        {
            flag |= SD_HAS_ONLY_VOLUME;
//{{ robobeg: 2018-04-19
            has_only_volume = true;
//}} robobeg: 2018-04-19
        }
		if(shader->heterogeneous_volume && shader->has_volume_spatial_varying)
			flag |= SD_HETEROGENEOUS_VOLUME;
		if(shader->has_attribute_dependency)
			flag |= SD_NEED_ATTRIBUTES;
		if(shader->has_bssrdf_bump)
			flag |= SD_HAS_BSSRDF_BUMP;
		if(device->info.has_volume_decoupled) {
			if(shader->volume_sampling_method == VOLUME_SAMPLING_EQUIANGULAR)
				flag |= SD_VOLUME_EQUIANGULAR;
			if(shader->volume_sampling_method == VOLUME_SAMPLING_MULTIPLE_IMPORTANCE)
				flag |= SD_VOLUME_MIS;
		}
		if(shader->volume_interpolation_method == VOLUME_INTERPOLATION_CUBIC)
			flag |= SD_VOLUME_CUBIC;
		if(shader->has_bump)
			flag |= SD_HAS_BUMP;
		if(shader->displacement_method != DISPLACE_BUMP)
			flag |= SD_HAS_DISPLACEMENT;
//{{ azureheaven, 20180404, Bevel Improvement
		if(shader->has_bevel)
			flag |= SD_HAS_BEVEL;
//}} azureheaven, 20180404, Bevel Improvement
//{{ robobeg: 2018-04-19, REFLECT AO FACTOR
        if (shader->use_local_tuning)
            flag |= SD_USE_LOCAL_TUNING;
//}} robobeg: 2018-04-19, REFLECT AO FACTOR
//{{ robobeg: 2019-09-23, DENOISE ENHANCE REFLECTION
        if (shader->denoise_enhance_reflection)
            flag |= SD_DENOISE_ENHANCE_REFLECTION;
        if (shader->denoise_enhance_transmission)
            flag |= SD_DENOISE_ENHANCE_TRANSMISSION;
//}} robobeg: 2019-09-23, DENOISE ENHANCE REFLECTION
//{{ robobeg: 2018-04-19
        if (shader->has_surface_random_walk_bssrdf)
            has_surface_random_walk_bssrdf = true;
        else if (shader->has_surface_bssrdf)
            has_surface_non_random_walk_bssrdf = true;

//}} robobeg: 2018-04-19

		/* constant emission check */
		float3 constant_emission = make_float3(0.0f, 0.0f, 0.0f);
		if(shader->is_constant_emission(&constant_emission))
			flag |= SD_HAS_CONSTANT_EMISSION;

		/* regular shader */
		kshader->flags = flag;
		kshader->pass_id = shader->pass_id;
		kshader->constant_emission[0] = constant_emission.x;
		kshader->constant_emission[1] = constant_emission.y;
		kshader->constant_emission[2] = constant_emission.z;
//{{ robobeg: 2018-04-19, REFLECT AO FACTOR
        kshader->diffuse_ao_factor = shader->diffuse_ao_factor;
        kshader->glossy_ao_factor = shader->glossy_ao_factor;
        kshader->transmission_ao_factor = shader->transmission_ao_factor;
        kshader->subsurface_ao_factor = shader->subsurface_ao_factor;
        kshader->subsurface_factor = shader->subsurface_factor;
//}} robobeg: 2018-04-19, REFLECT AO FACTOR
//{{ robobeg: 2018-08-14, OVERLAPPED_MATERIALS
        kshader->unique_id = shader->unique_id;
//}} robobeg: 2018-08-14, OVERLAPPED_MATERIALS
		kshader++;

		has_transparent_shadow |= (flag & SD_HAS_TRANSPARENT_SHADOW) != 0;
	}

	dscene->shaders.copy_to_device();

	/* lookup tables */
	KernelTables *ktables = &dscene->data.tables;

	/* beckmann lookup table */
	if(beckmann_table_offset == TABLE_OFFSET_INVALID) {
		if(!beckmann_table_ready) {
			thread_scoped_lock lock(lookup_table_mutex);
			if(!beckmann_table_ready) {
				beckmann_table_build(beckmann_table);
				beckmann_table_ready = true;
			}
		}
		beckmann_table_offset = scene->lookup_tables->add_table(dscene, beckmann_table);
	}
	ktables->beckmann_offset = (int)beckmann_table_offset;

	/* integrator */
	KernelIntegrator *kintegrator = &dscene->data.integrator;
	kintegrator->use_volumes = has_volumes;
	/* TODO(sergey): De-duplicate with flags set in integrator.cpp. */
	kintegrator->transparent_shadows = has_transparent_shadow;
//{{ robobeg: 2018-04-19
    if (scene->integrator && ( has_surface_random_walk_bssrdf != scene->integrator->has_surface_random_walk_bssrdf
        || has_surface_non_random_walk_bssrdf != scene->integrator->has_surface_non_random_walk_bssrdf
        || has_only_volume != scene->integrator->has_only_volume ) )
    {
        scene->integrator->need_update = true;
    }
//}} robobeg: 2018-04-19
}

void ShaderManager::device_free_common(Device *, DeviceScene *dscene, Scene *scene)
{
	scene->lookup_tables->remove_table(&beckmann_table_offset);

	dscene->shaders.free();
}

void ShaderManager::add_default(Scene *scene)
{
	/* default surface */
	{
		ShaderGraph *graph = new ShaderGraph();

		DiffuseBsdfNode *diffuse = new DiffuseBsdfNode();
		diffuse->color = make_float3(0.8f, 0.8f, 0.8f);
		graph->add(diffuse);

		graph->connect(diffuse->output("BSDF"), graph->output()->input("Surface"));

		Shader *shader = new Shader();
		shader->name = "default_surface";
		shader->graph = graph;
		scene->shaders.push_back(shader);
		scene->default_surface = shader;
	}

	/* default light */
	{
		ShaderGraph *graph = new ShaderGraph();

		EmissionNode *emission = new EmissionNode();
		emission->color = make_float3(0.8f, 0.8f, 0.8f);
		emission->strength = 0.0f;
		graph->add(emission);

		graph->connect(emission->output("Emission"), graph->output()->input("Surface"));

		Shader *shader = new Shader();
		shader->name = "default_light";
		shader->graph = graph;
		scene->shaders.push_back(shader);
		scene->default_light = shader;
	}

//{{ robobeg: 2018-05-15
    /* default backgroud light */
    {
        ShaderGraph *graph = new ShaderGraph();

        Shader *shader = new Shader();
        shader->name = "default_backround_light";
        shader->graph = graph;
        shader->background = true;
        scene->shaders.push_back(shader);
        scene->default_background_light = shader;
    }

    /* default world */
    {
        ShaderGraph *graph = new ShaderGraph();

        Shader *shader = new Shader();
        shader->name = "default_world";
        shader->graph = graph;
        shader->background = true;
        scene->shaders.push_back(shader);
        scene->default_world = shader;
    }
//}} robobeg: 2018-05-15

	/* default background */
	{
		ShaderGraph *graph = new ShaderGraph();

		Shader *shader = new Shader();
		shader->name = "default_background";
		shader->graph = graph;
//{{ robobeg: 2018-05-15
        shader->background = true;
//}} robobeg: 2018-05-15
		scene->shaders.push_back(shader);
		scene->default_background = shader;
	}

	/* default empty */
	{
		ShaderGraph *graph = new ShaderGraph();

		Shader *shader = new Shader();
		shader->name = "default_empty";
		shader->graph = graph;
		scene->shaders.push_back(shader);
		scene->default_empty = shader;
	}
}

void ShaderManager::get_requested_graph_features(ShaderGraph *graph,
                                                 DeviceRequestedFeatures *requested_features)
{
	foreach(ShaderNode *node, graph->nodes) {
		requested_features->max_nodes_group = max(requested_features->max_nodes_group,
		                                          node->get_group());
		requested_features->nodes_features |= node->get_feature();
		if(node->special_type == SHADER_SPECIAL_TYPE_CLOSURE) {
			BsdfNode *bsdf_node = static_cast<BsdfNode*>(node);
			if(CLOSURE_IS_VOLUME(bsdf_node->closure)) {
				requested_features->nodes_features |= NODE_FEATURE_VOLUME;
			}
			else if(CLOSURE_IS_PRINCIPLED(bsdf_node->closure)) {
				requested_features->use_principled = true;
			}
		}
		if(node->has_surface_bssrdf()) {
			requested_features->use_subsurface = true;
		}
		if(node->has_surface_transparent()) {
			requested_features->use_transparent = true;
		}
		if(node->has_raytrace()) {
			requested_features->use_shader_raytrace = true;
		}
	}
}

void ShaderManager::get_requested_features(Scene *scene,
                                           DeviceRequestedFeatures *requested_features)
{
	requested_features->max_nodes_group = NODE_GROUP_LEVEL_0;
	requested_features->nodes_features = 0;
	for(int i = 0; i < scene->shaders.size(); i++) {
		Shader *shader = scene->shaders[i];
		/* Gather requested features from all the nodes from the graph nodes. */
		get_requested_graph_features(shader->graph, requested_features);
		ShaderNode *output_node = shader->graph->output();
		if(output_node->input("Displacement")->link != NULL) {
			requested_features->nodes_features |= NODE_FEATURE_BUMP;
			if(shader->displacement_method == DISPLACE_BOTH) {
				requested_features->nodes_features |= NODE_FEATURE_BUMP_STATE;
			}
		}
		/* On top of volume nodes, also check if we need volume sampling because
		 * e.g. an Emission node would slip through the NODE_FEATURE_VOLUME check */
		if(shader->has_volume)
			requested_features->use_volume |= true;
	}
}

void ShaderManager::free_memory()
{
	beckmann_table.free_memory();
}

//{{ robobeg: 2018-08-14, OVERLAPPED_MATERIALS
/*static*/
unsigned ShaderManager::get_unique_id__threadsafe()
{
    unsigned uCounter = 0;
    while ((uCounter = ms_uUniqueCounter__atmoic.fetch_add(1)) == 0);
    return uCounter;
}
//}} robobeg: 2018-08-14, OVERLAPPED_MATERIALS



CCL_NAMESPACE_END

