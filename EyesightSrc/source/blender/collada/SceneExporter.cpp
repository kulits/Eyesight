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

/** \file blender/collada/SceneExporter.cpp
 *  \ingroup collada
 */

extern "C" {
	#include "BLI_utildefines.h"
	#include "BKE_object.h"
	#include "BLI_listbase.h"
}

#include "SceneExporter.h"
#include "collada_utils.h"
//{{ robobeg : 2017-11-16
#include "MEM_guardedalloc.h"
#include "RNA_types.h"
#include "RNA_access.h"
#include "RNA_blender_cpp.h"
#include "RNA_blender.h"
//}} robobeg : 2017-11-16

//{{ robobeg : 2017-11-29
#include "app/eyesight_version.h"
//}} robobeg : 2017-11-29

SceneExporter::SceneExporter(COLLADASW::StreamWriter *sw, ArmatureExporter *arm, const ExportSettings *export_settings)
	: COLLADASW::LibraryVisualScenes(sw), arm_exporter(arm), export_settings(export_settings)
{
//{{ robobeg : 2017-11-21
    m_bSceneCyclesSquare = false;
//}} robobeg : 2017-11-21
}

void SceneExporter::setExportTransformationType(BC_export_transformation_type transformation_type)
{
	this->transformation_type = transformation_type;
}

void SceneExporter::exportScene(Scene *sce)
{
//{{ robobeg : 2017-11-21
    {
        m_bSceneCyclesSquare = false;
        PointerRNA scene_ptr;
        RNA_id_pointer_create(&sce->id, &scene_ptr);
        PointerRNA cscene = RNA_pointer_get(&scene_ptr, "cycles");
        m_bSceneCyclesSquare = RNA_boolean_get(&cscene, "use_square_samples") ? true : false;
    }
//}} robobeg : 2017-11-21

	// <library_visual_scenes> <visual_scene>
	std::string id_naming = id_name(sce);
	openVisualScene(translate_id(id_naming), id_naming);
	exportHierarchy(sce);
	closeVisualScene();
	closeLibrary();
}

void SceneExporter::exportHierarchy(Scene *sce)
{	
	LinkNode *node;
	std::vector<Object *> base_objects;

	// Ensure all objects in the export_set are marked
	for (node = this->export_settings->export_set; node; node = node->next) {
		Object *ob = (Object *) node->link;
		ob->id.tag |= LIB_TAG_DOIT;
	}
	
	// Now find all exportable base ojects (highest in export hierarchy)
	for (node = this->export_settings->export_set; node; node = node->next) {
		Object *ob = (Object *) node->link;
		if (bc_is_base_node(this->export_settings->export_set, ob)) {
			switch (ob->type) {
				case OB_MESH:
				case OB_CAMERA:
				case OB_LAMP:
				case OB_EMPTY:
				case OB_ARMATURE:
					base_objects.push_back(ob);
					break;
			}
		}
	}

	// And now export the base objects:
	for (int index = 0; index < base_objects.size(); index++) {
		Object *ob = base_objects[index];
		if (bc_is_marked(ob)) {
			bc_remove_mark(ob);
			writeNodes(ob, sce);
		}
	}
}

//{{ robobeg: 2018-03-08, EYESIGHT COMPATIBILITY
bool SceneExporter::exportObjectCommonBlenderProfile(COLLADASW::Node &cnode, Object* object)
{
    if (object == nullptr)
        return false;

    if (this->export_settings->use_eyesight_profile)
    {

        PointerRNA object_ptr;
        RNA_id_pointer_create(&object->id, &object_ptr);
//{{ robobeg: 2018-06-12
        BL::Object b_object(object_ptr);
        cnode.addExtraTechniqueParameter(EYESIGHT_DAE_PROFILE, "visible", b_object.hide_render() ? 0.0f : 1.0f);
//}} robobeg: 2018-06-12

        PointerRNA cvisibility = RNA_pointer_get(&object_ptr, "cycles_visibility");
        if (!RNA_boolean_get(&cvisibility, "camera"))
            cnode.addExtraTechniqueParameter(EYESIGHT_DAE_PROFILE, "cvisibility.camera", false);
        if (!RNA_boolean_get(&cvisibility, "diffuse"))
            cnode.addExtraTechniqueParameter(EYESIGHT_DAE_PROFILE, "cvisibility.diffuse", false);
        if (!RNA_boolean_get(&cvisibility, "glossy"))
            cnode.addExtraTechniqueParameter(EYESIGHT_DAE_PROFILE, "cvisibility.glossy", false);
        if (!RNA_boolean_get(&cvisibility, "transmission"))
            cnode.addExtraTechniqueParameter(EYESIGHT_DAE_PROFILE, "cvisibility.transmission", false);
        if (!RNA_boolean_get(&cvisibility, "shadow"))
            cnode.addExtraTechniqueParameter(EYESIGHT_DAE_PROFILE, "cvisibility.shadow", false);
        if (!RNA_boolean_get(&cvisibility, "scatter"))
            cnode.addExtraTechniqueParameter(EYESIGHT_DAE_PROFILE, "cvisibility.scatter", false);

//{{ robobeg: 2019-10-25, MATERIAL SCALE FACTOR
        PointerRNA cycles_ptr = RNA_pointer_get(&object_ptr, "cycles");

        float material_scale = RNA_float_get(&cycles_ptr, "material_scale");
        if (material_scale != 0.f)
            cnode.addExtraTechniqueParameter(EYESIGHT_DAE_PROFILE, "material_scale", material_scale);
        float ao_scale = RNA_float_get(&cycles_ptr, "ao_scale");
        if (ao_scale != 0.f)
            cnode.addExtraTechniqueParameter(EYESIGHT_DAE_PROFILE, "ao_scale", ao_scale);
        if (RNA_boolean_get(&cycles_ptr, "overlap_tolerant"))
            cnode.addExtraTechniqueParameter(EYESIGHT_DAE_PROFILE, "overlap_tolerant", true);
//}} robobeg: 2019-10-25, MATERIAL SCALE FACTOR

    }

    return true;
}



bool SceneExporter::exportObjectMeshBlenderProfile(COLLADASW::Node &cnode, Object* object)
{
    if (object == nullptr )
        return false;

    exportObjectCommonBlenderProfile(cnode, object);

    if (this->export_settings->use_eyesight_profile)
    {
        PointerRNA object_ptr;
        RNA_id_pointer_create(&object->id, &object_ptr);
        PointerRNA cycles_ptr = RNA_pointer_get(&object_ptr, "cycles");
        if (RNA_boolean_get(&cycles_ptr, "is_shadow_catcher") )
            cnode.addExtraTechniqueParameter(EYESIGHT_DAE_PROFILE, "is_shadow_catcher", true);
        //cnode.addExtraTechniqueParameter(EYESIGHT_DAE_PROFILE, "pass_id", RNA_int_get(&object_ptr, "pass_index"));
//{{ robobeg: 2019-09-19, TERMINATOR PROBLEM REFINEMENT
        if (!RNA_boolean_get(&cycles_ptr, "refine_terminator"))
            cnode.addExtraTechniqueParameter(EYESIGHT_DAE_PROFILE, "refine_terminator", false);
//}} robobeg: 2019-09-19, TERMINATOR PROBLEM REFINEMENT
//{{ robobeg: 2019-10-25, MATERIAL SCALE FACTOR
        if (RNA_boolean_get(&cycles_ptr, "overlap_tolerant"))
            cnode.addExtraTechniqueParameter(EYESIGHT_DAE_PROFILE, "overlap_tolerant", true);
//}} robobeg: 2019-10-25, MATERIAL SCALE FACTOR

//{{ azureheaven : 2019-01-21, Subdivision
        bool use_subdivision = false;

        if (this->export_settings->export_mesh_type == BC_MESH_TYPE_RENDER)
        {
            BL::Object b_object(object_ptr);
            PointerRNA cobj = RNA_pointer_get(&b_object.ptr, "cycles");

            if (cobj.data && b_object.modifiers.length() > 0 /*&& experimental*/)
            {
                BL::Modifier mod = b_object.modifiers[b_object.modifiers.length() - 1];
                //bool enabled = preview ? mod.show_viewport() : mod.show_render();

                if (/*enabled &&*/ mod.type() == BL::Modifier::type_SUBSURF && RNA_boolean_get(&cobj, "use_adaptive_subdivision"))
                {
                    BL::SubsurfModifier subsurf(mod);

                    if (subsurf.subdivision_type() == BL::SubsurfModifier::subdivision_type_CATMULL_CLARK) {
                        cnode.addExtraTechniqueEnumParameter(EYESIGHT_DAE_PROFILE, "subdivision_type", "catmull_clark");
                    }
                    else {
                        cnode.addExtraTechniqueEnumParameter(EYESIGHT_DAE_PROFILE, "subdivision_type", "linear");
                    }
                    cnode.addExtraTechniqueParameter(EYESIGHT_DAE_PROFILE, "dicing_rate", RNA_float_get(&cobj, "dicing_rate"));
                    use_subdivision = true;
                }
            }
        }
        if (!use_subdivision)
            cnode.addExtraTechniqueEnumParameter(EYESIGHT_DAE_PROFILE, "subdivision_type", "none");
//}} azureheaven : 2019-01-21, Subdivision

        RNA_id_pointer_create(&object->id, &object_ptr);
    }
    return true;
}

bool SceneExporter::exportObjectLightBlenderProfile(COLLADASW::Node &cnode, Object* object)
{
    if (object == nullptr)
        return false;

    exportObjectCommonBlenderProfile(cnode, object);

    if (this->export_settings->use_eyesight_profile)
    {

        PointerRNA object_ptr;
        RNA_id_pointer_create(&object->id, &object_ptr);
        BL::Object b_object(object_ptr);
        BL::Lamp b_lamp(b_object.data());
        PointerRNA clamp_ptr = RNA_pointer_get(&b_lamp.ptr, "cycles");

        cnode.addExtraTechniqueParameter(EYESIGHT_DAE_PROFILE, "cast_shadow", RNA_boolean_get(&clamp_ptr, "cast_shadow") ? true : false);
        cnode.addExtraTechniqueParameter(EYESIGHT_DAE_PROFILE, "use_mis", RNA_boolean_get(&clamp_ptr, "use_multiple_importance_sampling") ? true : false);
        cnode.addExtraTechniqueParameter(EYESIGHT_DAE_PROFILE, "max_bounces", RNA_int_get(&clamp_ptr, "max_bounces"));
        int samples = RNA_int_get(&clamp_ptr, "samples");
//{{ robobeg : 2017-11-21
        if (m_bSceneCyclesSquare)
            samples = samples * samples;
        cnode.addExtraTechniqueParameter(EYESIGHT_DAE_PROFILE, "samples", samples);
//}} robobeg : 2017-11-21
    }

    return true;
}


bool SceneExporter::exportObjectCameraBlenderProfile(COLLADASW::Node &cnode, Object* object)
{
    if (object == nullptr)
        return false;

    if (this->export_settings->use_eyesight_profile)
    {

        PointerRNA object_ptr;
        RNA_id_pointer_create(&object->id, &object_ptr);

//{{ robobeg: 2019-10-25, MATERIAL SCALE FACTOR

        PointerRNA cycles_ptr = RNA_pointer_get(&object_ptr, "cycles");

        float material_scale = RNA_float_get(&cycles_ptr, "material_scale");
        if (material_scale != 0.f)
            cnode.addExtraTechniqueParameter(EYESIGHT_DAE_PROFILE, "material_scale", material_scale);
//}} robobeg: 2019-10-25, MATERIAL SCALE FACTOR

    }

    return true;

}

//}} robobeg: 2018-03-08, EYESIGHT COMPATIBILITY


void SceneExporter::writeNodes(Object *ob, Scene *sce)
{
	// Add associated armature first if available
	bool armature_exported = false;
	Object *ob_arm = bc_get_assigned_armature(ob);
	if (ob_arm != NULL) {
		armature_exported = bc_is_in_Export_set(this->export_settings->export_set, ob_arm);
		if (armature_exported && bc_is_marked(ob_arm)) {
			bc_remove_mark(ob_arm);
			writeNodes(ob_arm, sce);
			armature_exported = true;
		}
	}

	COLLADASW::Node colladaNode(mSW);
	colladaNode.setNodeId(translate_id(id_name(ob)));
	colladaNode.setNodeName(translate_id(id_name(ob)));
	colladaNode.setType(COLLADASW::Node::NODE);

	colladaNode.start();

	std::list<Object *> child_objects;

	// list child objects
	LinkNode *node;
	for (node=this->export_settings->export_set; node; node=node->next) {
		// cob - child object
		Object *cob = (Object *)node->link;

		if (cob->parent == ob) {
			switch (cob->type) {
				case OB_MESH:
				case OB_CAMERA:
				case OB_LAMP:
				case OB_EMPTY:
				case OB_ARMATURE:
					if (bc_is_marked(cob))
						child_objects.push_back(cob);
					break;
			}
		}
	}

	if (ob->type == OB_MESH && armature_exported)
		// for skinned mesh we write obmat in <bind_shape_matrix>
		TransformWriter::add_node_transform_identity(colladaNode);
	else {
		TransformWriter::add_node_transform_ob(colladaNode, ob, this->transformation_type);
	}

	// <instance_geometry>
	if (ob->type == OB_MESH) {
		bool instance_controller_created = false;
		if (armature_exported) {
			instance_controller_created = arm_exporter->add_instance_controller(ob);
		}
		if (!instance_controller_created) 
        {
			COLLADASW::InstanceGeometry instGeom(mSW);
			instGeom.setUrl(COLLADASW::URI(COLLADABU::Utils::EMPTY_STRING, get_geometry_id(ob, this->export_settings->use_object_instantiation)));
			instGeom.setName(translate_id(id_name(ob)));
			InstanceWriter::add_material_bindings(instGeom.getBindMaterial(), 
				    ob, 
					this->export_settings->active_uv_only, 
					this->export_settings->export_texture_type);

			instGeom.add();
//{{ robobeg : 2017-11-20
            exportObjectMeshBlenderProfile(colladaNode, ob);
//}} robobeg : 2017-11-20
		}
	}

	// <instance_controller>
	else if (ob->type == OB_ARMATURE) 
    {
		arm_exporter->add_armature_bones(ob, sce, this, child_objects);
	}

	// <instance_camera>
	else if (ob->type == OB_CAMERA) 
    {
//{{ robobeg : 2017-12-20
		COLLADASW::InstanceCamera instCam(mSW, COLLADASW::URI(COLLADABU::Utils::EMPTY_STRING, get_camera_id(ob))
            , "", translate_id(id_name(ob)));
//}} robobeg : 2017-12-20

//{{ robobeg : 2017-11-20
        exportObjectCameraBlenderProfile(colladaNode, ob);
//}} robobeg : 2017-11-20

		instCam.add();
	}

	// <instance_light>
	else if (ob->type == OB_LAMP) 
    {
//{{ robobeg : 2017-12-20
		COLLADASW::InstanceLight instLa(mSW, COLLADASW::URI(COLLADABU::Utils::EMPTY_STRING, get_light_id(ob))
            , "", translate_id(id_name(ob)));
//}} robobeg : 2017-12-20
		instLa.add();
//{{ robobeg : 2017-11-20
        exportObjectLightBlenderProfile(colladaNode, ob);
//}} robobeg : 2017-11-20
	}

	// empty object
	else if (ob->type == OB_EMPTY) { // TODO: handle groups (OB_DUPLIGROUP
		if ((ob->transflag & OB_DUPLIGROUP) == OB_DUPLIGROUP && ob->dup_group) {
			GroupObject *go = NULL;
			Group *gr = ob->dup_group;
			/* printf("group detected '%s'\n", gr->id.name + 2); */
			for (go = (GroupObject *)(gr->gobject.first); go; go = go->next) {
				printf("\t%s\n", go->ob->id.name);
			}
		}
	}

	if (ob->type == OB_ARMATURE) {
		colladaNode.end();
	}

//{{ robobeg: 2018-03-08, EYESIGHT COMPATIBILITY
    if (this->export_settings->use_blender_profile)
//}} robobeg: 2018-03-08, EYESIGHT COMPATIBILITY
    {
	    if (BLI_listbase_is_empty(&ob->constraints) == false) {
		    bConstraint *con = (bConstraint *) ob->constraints.first;
		    while (con) {
//{{ robobeg: 2018-03-08, EYESIGHT COMPATIBILITY
			    std::string con_name(translate_id_org(con->name));
//}} robobeg: 2018-03-08, EYESIGHT COMPATIBILITY
			    std::string con_tag = con_name + "_constraint";
			    printf("%s\n", con_name.c_str());
			    printf("%s\n\n", con_tag.c_str());

			    colladaNode.addExtraTechniqueChildParameter("blender",con_tag,"type",con->type);
			    colladaNode.addExtraTechniqueChildParameter("blender",con_tag,"enforce",con->enforce);
			    colladaNode.addExtraTechniqueChildParameter("blender",con_tag,"flag",con->flag);
			    colladaNode.addExtraTechniqueChildParameter("blender",con_tag,"headtail",con->headtail);
			    colladaNode.addExtraTechniqueChildParameter("blender",con_tag,"lin_error",con->lin_error);
			    colladaNode.addExtraTechniqueChildParameter("blender",con_tag,"own_space",con->ownspace);
			    colladaNode.addExtraTechniqueChildParameter("blender",con_tag,"rot_error",con->rot_error);
			    colladaNode.addExtraTechniqueChildParameter("blender",con_tag,"tar_space",con->tarspace);
			    colladaNode.addExtraTechniqueChildParameter("blender",con_tag,"lin_error",con->lin_error);
			
			    //not ideal: add the target object name as another parameter. 
			    //No real mapping in the .dae
			    //Need support for multiple target objects also.
			    const bConstraintTypeInfo *cti = BKE_constraint_typeinfo_get(con);
			    ListBase targets = {NULL, NULL};
			    if (cti && cti->get_constraint_targets) {
			
				    bConstraintTarget *ct;
				    Object *obtar;
			
				    cti->get_constraint_targets(con, &targets);

//{{ robobeg: 2018-03-08, EYESIGHT COMPATIBILITY
                    if (this->export_settings->use_blender_profile)
//}} robobeg: 2018-03-08, EYESIGHT COMPATIBILITY
                    {
                        for (ct = (bConstraintTarget *)targets.first; ct; ct = ct->next) {
                            obtar = ct->tar;
                            std::string tar_id((obtar) ? id_name(obtar) : "");
                            colladaNode.addExtraTechniqueChildParameter("blender", con_tag, "target_id", tar_id);
                        }
                    }

				    if (cti->flush_constraint_targets)
					    cti->flush_constraint_targets(con, &targets, 1);

			    }

			    con = con->next;
		    }
	    }
    }

	for (std::list<Object *>::iterator i = child_objects.begin(); i != child_objects.end(); ++i) {
		if (bc_is_marked(*i)) {
			bc_remove_mark(*i);
			writeNodes(*i, sce);
		}
	}

	if (ob->type != OB_ARMATURE)
		colladaNode.end();
}

