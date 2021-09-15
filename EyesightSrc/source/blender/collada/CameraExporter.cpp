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
 * Contributor(s): Chingiz Dyussenov, Arystanbek Dyussenov, Jan Diederich, Tod Liverseed,
 *                 Nathan Letwory
 *
 * ***** END GPL LICENSE BLOCK *****
 */

/** \file blender/collada/CameraExporter.cpp
 *  \ingroup collada
 */


#include <string>

#include "COLLADASWCamera.h"

extern "C" {
#include "DNA_camera_types.h"
}
#include "CameraExporter.h"

#include "collada_internal.h"
//{{ robobeg : 2017-11-16

#include "BKE_camera.h"

#include "MEM_guardedalloc.h"
#include "RNA_types.h"
#include "RNA_access.h"
#include "RNA_blender_cpp.h"
#include "RNA_blender.h"
//}} robobeg : 2017-11-16

//{{ robobeg : 2017-11-29
#include "app/eyesight_version.h"
//}} robobeg : 2017-11-29

CamerasExporter::CamerasExporter(COLLADASW::StreamWriter *sw, const ExportSettings *export_settings) : COLLADASW::LibraryCameras(sw), export_settings(export_settings) {
}

template<class Functor>
void forEachCameraObjectInExportSet(Scene *sce, Functor &f, LinkNode *export_set)
{
	LinkNode *node;
	for (node = export_set; node; node = node->next) {
		Object *ob = (Object *)node->link;

		if (ob->type == OB_CAMERA && ob->data) {
			f(ob, sce);
		}
	}
}

void CamerasExporter::exportCameras(Scene *sce)
{
	openLibrary();
	
	forEachCameraObjectInExportSet(sce, *this, this->export_settings->export_set);
	
	closeLibrary();
}
void CamerasExporter::operator()(Object *ob, Scene *sce)
{
	Camera *cam = (Camera *)ob->data;
	std::string cam_id(get_camera_id(ob));
	std::string cam_name(id_name(cam));

	switch (cam->type) {
		case CAM_PANO:
		case CAM_PERSP:
		{
			COLLADASW::PerspectiveOptic persp(mSW);

//{{ robobeg : 2017-11-29
            //persp.setXFov(RAD2DEGF(focallength_to_fov(cam->lens, cam->sensor_x)), "xfov");
			//persp.setAspectRatio((float)(sce->r.xsch) / (float)(sce->r.ysch), false, "aspect_ratio");
            float sizex = sce->r.xsch * sce->r.xasp;
            float sizey = sce->r.ysch * sce->r.yasp;
            persp.setAspectRatio( sizex / sizey, false, "aspect_ratio");
            if (cam->sensor_fit != CAMERA_SENSOR_FIT_VERT)
                persp.setXFov(RAD2DEGF(focallength_to_fov(cam->lens, cam->sensor_x)), false, "xfov");
            else
                persp.setYFov(RAD2DEGF(focallength_to_fov(cam->lens, cam->sensor_y)), false, "yfov");
//}} robobeg : 2017-11-29
			persp.setZFar(cam->clipend, false, "zfar");
			persp.setZNear(cam->clipsta, false, "znear");
			COLLADASW::Camera ccam(mSW, &persp, cam_id, cam_name);
//{{ robobeg : 2017-11-20
			//exportBlenderProfile(ccam, cam);
            exportBlenderProfile(ccam, cam, ob, sce);
//}} robobeg : 2017-11-20
			addCamera(ccam);

			break;
		}
		case CAM_ORTHO:
		default:
		{
			COLLADASW::OrthographicOptic ortho(mSW);
//{{ robobeg : 2017-11-29
			//ortho.setXMag(cam->ortho_scale / 2, "xmag");
			//ortho.setAspectRatio((float)(sce->r.xsch) / (float)(sce->r.ysch), false, "aspect_ratio");
            float sizex = sce->r.xsch * sce->r.xasp;
            float sizey = sce->r.ysch * sce->r.yasp;
            ortho.setAspectRatio(sizex / sizey, false, "aspect_ratio");
//{{ robobeg: 2018-06-27
            //int sensor_fit = BKE_camera_sensor_fit(cam->sensor_fit, sizex, sizey);
            int sensor_fit = cam->sensor_fit;
//}} robobeg: 2018-06-27
            if (sensor_fit != CAMERA_SENSOR_FIT_VERT)
                ortho.setXMag(cam->ortho_scale / 2, false, "xmag");
            else
                ortho.setYMag(cam->ortho_scale / 2, false, "ymag");
//}} robobeg : 2017-11-29
			ortho.setZFar(cam->clipend, false, "zfar");
			ortho.setZNear(cam->clipsta, false, "znear");
			COLLADASW::Camera ccam(mSW, &ortho, cam_id, cam_name);
//{{ robobeg : 2017-11-20
			//exportBlenderProfile(ccam, cam);
            exportBlenderProfile(ccam, cam, ob, sce);
//}} robobeg : 2017-11-20
			addCamera(ccam);
			break;
		}
	}
}

#define _MATRIX_ITEM_INDEX(_row, _col) ((4 * (_col)) + (_row))
#define _MATRIX_ITEM_PTR(  _mat, _row, _col) ((_mat).data + _MATRIX_ITEM_INDEX(_row, _col))
#define _MATRIX_ITEM(      _mat, _row, _col) ((_mat).data  [_MATRIX_ITEM_INDEX(_row, _col)])


//{{ robobeg : 2017-11-20
//bool CamerasExporter::exportBlenderProfile(COLLADASW::Camera &cm,Camera *cam)
bool CamerasExporter::exportBlenderProfile(COLLADASW::Camera &cm, Camera *cam, Object* ob, Scene* sce)
//}} robobeg : 2017-11-20
{
//{{ robobeg: 2018-03-08, EYESIGHT COMPATIBILITY
    if (this->export_settings->use_eyesight_profile)
    {
        PointerRNA scene_ptr;
        PointerRNA object_ptr;
        PointerRNA camera_ptr;
        RNA_id_pointer_create(&sce->id, &scene_ptr);
        RNA_id_pointer_create(&ob->id, &object_ptr);
        RNA_id_pointer_create(&cam->id, &camera_ptr);
        BL::Scene b_scene(scene_ptr);
        BL::RenderSettings b_render_settings(b_scene.render());
        BL::Object b_object(object_ptr);
        BL::Camera b_camera(camera_ptr);
        PointerRNA ccamera = RNA_pointer_get(&b_camera.ptr, "cycles");

        //cm.addExtraTechniqueParameter(EYESIGHT_DAE_PROFILE, "resolution_x", (float)b_render_settings.resolution_x());
        //cm.addExtraTechniqueParameter(EYESIGHT_DAE_PROFILE, "resolution_y", (float)b_render_settings.resolution_y());
        cm.addExtraTechniqueParameter(EYESIGHT_DAE_PROFILE, "resolution_x", (int)b_render_settings.resolution_x());
        cm.addExtraTechniqueParameter(EYESIGHT_DAE_PROFILE, "resolution_y", (int)b_render_settings.resolution_y());


        float sizex = sce->r.xsch * sce->r.xasp;
        float sizey = sce->r.ysch * sce->r.yasp;
        cm.addExtraTechniqueParameter(EYESIGHT_DAE_PROFILE, "lens_mm", cam->lens);

        //DOF
        {
            float fDofApertureFstop = 0.f;
            float fDofApertureRadius = 0.f;
            bool bDof = false;

            int aperture_type = RNA_enum_get(&ccamera, "aperture_type");
            if (aperture_type == 1)
            {
                float fstop = RNA_float_get(&ccamera, "aperture_fstop");
                if (fstop > 0.f)
                {
                    fDofApertureFstop = std::max(fstop, 1e-5f);
                    bDof = true;
                }
            }
            else
            {
                fDofApertureRadius = RNA_float_get(&ccamera, "aperture_size");
                if (fDofApertureRadius > 0.f)
                    bDof = true;
            }
            if (bDof == true )
            {
                if ( aperture_type == 1 )
                    cm.addExtraTechniqueParameter(EYESIGHT_DAE_PROFILE, "dof_aperture_fstop", fDofApertureFstop);
                else
                    cm.addExtraTechniqueParameter(EYESIGHT_DAE_PROFILE, "dof_aperture_radius", fDofApertureRadius);

                BL::Object b_dof_object = b_camera.dof_object();
                float fDofDistance = 0.f;
                if (!b_dof_object)
                    fDofDistance = b_camera.dof_distance();
                else
                {
                    /* for dof object, return distance along camera Z direction */
                    BL::Array<float, 16> mat_obj = b_object.matrix_world();
                    BL::Array<float, 16> mat_dofmat = b_dof_object.matrix_world();

                    float view_dir[3] = { _MATRIX_ITEM(mat_obj, 0, 2), _MATRIX_ITEM(mat_obj, 1, 2), _MATRIX_ITEM(mat_obj, 2, 2) };
                    normalize_v3(view_dir);
                    float obj_pos[3] = { _MATRIX_ITEM(mat_obj, 0, 3), _MATRIX_ITEM(mat_obj, 1, 3), _MATRIX_ITEM(mat_obj, 2, 3) };
                    float dofobj_pos[3] = { _MATRIX_ITEM(mat_dofmat, 0, 3), _MATRIX_ITEM(mat_dofmat, 1, 3), _MATRIX_ITEM(mat_dofmat, 2, 3) };
                    sub_v3_v3(obj_pos, dofobj_pos);
                    fDofDistance = fabsf(dot_v3v3(view_dir, obj_pos));
                }
                cm.addExtraTechniqueParameter(EYESIGHT_DAE_PROFILE, "dof_distance", fDofDistance);
                cm.addExtraTechniqueParameter(EYESIGHT_DAE_PROFILE, "dof_aperture_blades", RNA_int_get(&ccamera, "aperture_blades"));
                cm.addExtraTechniqueParameter(EYESIGHT_DAE_PROFILE, "dof_aperture_rotation", RAD2DEG(RNA_float_get(&ccamera, "aperture_rotation")));
                cm.addExtraTechniqueParameter(EYESIGHT_DAE_PROFILE, "dof_aperture_ratio", RNA_float_get(&ccamera, "aperture_ratio"));
            }
        }

        std::string strPanType = "";
        if (cam->type == CAM_PANO )
        {
            int panorama_type = RNA_enum_get(&ccamera, "panorama_type");
            
            switch (panorama_type)
            {
            case 0: //PANORAMA_EQUIRECTANGULAR
                strPanType = "equirectangular";
                break;
            case 1: //PANORAMA_FISHEYE_EQUIDISTANT
                strPanType = "fisheye_equidistant";
                break;
            case 2: //PANORAMA_FISHEYE_EQUISOLID
                strPanType = "fisheye_equisolid";
                break;
            case 3: //PANORAMA_MIRRORBALL
            default:
                strPanType = "mirrorball";
                break;
            }
            cm.addExtraTechniqueParameter(EYESIGHT_DAE_PROFILE, "panorama_fisheye_lens_mm", RNA_float_get(&ccamera, "fisheye_lens"));
            cm.addExtraTechniqueParameter(EYESIGHT_DAE_PROFILE, "panorama_fisheye_fov", RAD2DEG(RNA_float_get(&ccamera, "fisheye_fov")));
            cm.addExtraTechniqueParameter(EYESIGHT_DAE_PROFILE, "panorama_latitude_min", RAD2DEG(RNA_float_get(&ccamera, "latitude_min")));
            cm.addExtraTechniqueParameter(EYESIGHT_DAE_PROFILE, "panorama_latitude_max", RAD2DEG(RNA_float_get(&ccamera, "latitude_max")));
            cm.addExtraTechniqueParameter(EYESIGHT_DAE_PROFILE, "panorama_longitude_min", RAD2DEG(RNA_float_get(&ccamera, "longitude_min")));
            cm.addExtraTechniqueParameter(EYESIGHT_DAE_PROFILE, "panorama_longitude_max", RAD2DEG(RNA_float_get(&ccamera, "longitude_max")));

            cm.addExtraTechniqueParameter(EYESIGHT_DAE_PROFILE, "panorama_type", strPanType);
        }
    }
//}} robobeg: 2018-03-08, EYESIGHT COMPATIBILITY

//{{ robobeg: 2018-03-08, EYESIGHT COMPATIBILITY
    if ( this->export_settings->use_blender_profile )
//}} robobeg: 2018-03-08, EYESIGHT COMPATIBILITY
    {

	    cm.addExtraTechniqueParameter("blender","shiftx",cam->shiftx);
	    cm.addExtraTechniqueParameter("blender","shifty",cam->shifty);
	    cm.addExtraTechniqueParameter("blender","YF_dofdist",cam->YF_dofdist);

    }
	return true;

}

