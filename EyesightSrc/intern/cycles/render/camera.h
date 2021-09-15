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

#ifndef __CAMERA_H__
#define __CAMERA_H__

#include "kernel/kernel_types.h"

#include "graph/node.h"

#include "util/util_boundbox.h"
#include "util/util_projection.h"
#include "util/util_transform.h"
#include "util/util_types.h"

CCL_NAMESPACE_BEGIN

class Device;
class DeviceScene;
class Scene;

/* Camera
 *
 * The camera parameters are quite standard, tested to be both compatible with
 * Renderman, and Blender after remapping.
 */

class Camera : public Node {
public:
	NODE_DECLARE

	/* Specifies an offset for the shutter's time interval. */
	enum MotionPosition {
		/* Shutter opens at the current frame. */
		MOTION_POSITION_START = 0,
		/* Shutter is fully open at the current frame. */
		MOTION_POSITION_CENTER = 1,
		/* Shutter closes at the current frame. */
		MOTION_POSITION_END = 2,

		MOTION_NUM_POSITIONS,
	};

	/* Specifies rolling shutter effect. */
	enum RollingShutterType {
		/* No rolling shutter effect. */
		ROLLING_SHUTTER_NONE = 0,
		/* Sensor is being scanned vertically from top to bottom. */
		ROLLING_SHUTTER_TOP = 1,

		ROLLING_SHUTTER_NUM_TYPES,
	};

	/* Stereo Type */
	enum StereoEye {
		STEREO_NONE,
		STEREO_LEFT,
		STEREO_RIGHT,
	};

//{{ robobeg: 2018-05-14
    enum ShutterCurvePreset
    {
        SHUTTER_CURVE_NONE = -1,
        SHUTTER_CURVE_SMOOTH = 0,
        SHUTTER_CURVE_ROUND,
        SHUTTER_CURVE_ROOT,
        SHUTTER_CURVE_SHARP,
        SHUTTER_CURVE_LINE,
        SHUTTER_CURVE_MAX,
        SHUTTER_CURVE_NUMS
    };

    static const float  s_afShutterCurvePreset[SHUTTER_CURVE_NUMS][RAMP_TABLE_SIZE];
//}} robobeg: 2018-05-14


	/* motion blur */
	float shuttertime;
	MotionPosition motion_position;
	array<float> shutter_curve;
//{{ robobeg: 2018-06-04
    ShutterCurvePreset shutter_curve_preset;
//}} robobeg: 2018-06-04
	size_t shutter_table_offset;

	/* ** Rolling shutter effect. ** */
	/* Defines rolling shutter effect type. */
	RollingShutterType rolling_shutter_type;
	/* Specifies exposure time of scanlines when using
	 * rolling shutter effect.
	 */
	float rolling_shutter_duration;

	/* depth of field */
	float focaldistance;
	float aperturesize;
	uint blades;
	float bladesrotation;

	/* type */
	CameraType type;
	float fov;

	/* panorama */
	PanoramaType panorama_type;
	float fisheye_fov;
	float fisheye_lens;
	float latitude_min;
	float latitude_max;
	float longitude_min;
	float longitude_max;

	/* panorama stereo */
	StereoEye stereo_eye;
	bool use_spherical_stereo;
	float interocular_distance;
	float convergence_distance;
	bool use_pole_merge;
	float pole_merge_angle_from;
	float pole_merge_angle_to;

	/* anamorphic lens bokeh */
	float aperture_ratio;

	/* sensor */
	float sensorwidth;
	float sensorheight;
//{{ robobeg : 2017-12-20
    float sensordepth;
//}} robobeg : 2017-12-20

	/* clipping */
	float nearclip;
	float farclip;

	/* screen */
	int width, height;
	int resolution;
	BoundBox2D viewplane;
	/* width and height change during preview, so we need these for calculating dice rates. */
	int full_width, full_height;
	/* controls how fast the dicing rate falls off for geometry out side of view */
//{{ robobeg: 2019-05-13
	//float offscreen_dicing_scale;
//}} robobeg: 2019-05-13

	/* border */
	BoundBox2D border;
	BoundBox2D viewport_camera_border;

	/* transformation */
	Transform matrix;
//{{ robobeg: 2018-05-02
    Transform tfm;
//}} robobeg: 2018-05-02
//{{ robobeg: 2019-10-25, MATERIAL SCALE FACTOR
    float material_scale;
//}} robobeg: 2019-10-25, MATERIAL SCALE FACTOR

	/* motion */
//{{ robobeg: 2018-05-11
    uint    motion_steps;
//}} robobeg: 2018-05-11
	array<Transform> motion;
//{{ robobeg: 2018-05-11
	//bool use_perspective_motion;
//}} robobeg: 2018-05-11
	float fov_pre, fov_post;

	/* computed camera parameters */
	ProjectionTransform screentoworld;
	ProjectionTransform rastertoworld;
	ProjectionTransform ndctoworld;
	Transform cameratoworld;

	ProjectionTransform worldtoraster;
	ProjectionTransform worldtoscreen;
	ProjectionTransform worldtondc;
	Transform worldtocamera;

	ProjectionTransform rastertocamera;
	ProjectionTransform cameratoraster;
//{{ azureheaven, 2019-01-23, Adaptive Image Resolution
	ProjectionTransform full_cameratoraster;
//}} azureheaven, 2019-01-23, Adaptive Image Resolution
//{{ robobeg: 2019-10-25, MATERIAL SCALE FACTOR
    Transform   rastertoscreen;
//}} robobeg: 2019-10-25, MATERIAL SCALE FACTOR

	float3 dx;
	float3 dy;

	float3 full_dx;
	float3 full_dy;

	float3 frustum_right_normal;
	float3 frustum_top_normal;

	/* update */
	bool need_update;
	bool need_device_update;
	bool need_flags_update;
	int previous_need_motion;

	/* Kernel camera data, copied here for dicing. */
	KernelCamera kernel_camera;
	array<DecomposedTransform> kernel_camera_motion;

//{{ robobeg: 2018-05-09

    enum EDescriptionType
    {
        UNDEFINED,
        SINGLE_X,
        SINGLE_Y,
        X_AND_Y,
        ASPECTRATIO_AND_X,
        ASPECTRATIO_AND_Y,
    };

    EDescriptionType        m_eDaeDescriptionType;
    float                   m_fDaeXFovOrXMag;
    float                   m_fDaeYFovOrYMag;
    float                   m_fDaeAspectRatio;

    static const ustring    s_xfov;
    static const ustring    s_yfov;
    static const ustring    s_xmag;
    static const ustring    s_ymag;
    static const ustring    s_aspect_ratio;
    static const ustring    s_znear;
    static const ustring    s_zfar;
    static const ustring    s_resolution_x;
    static const ustring    s_resolution_y;
    static const ustring    s_lens_mm;
    static const ustring    s_dof_aperture_fstop;
    static const ustring    s_dof_aperture_radius;
    static const ustring    s_dof_distance;
    static const ustring    s_dof_aperture_blades;
    static const ustring    s_dof_aperture_rotation;
    static const ustring    s_dof_aperture_ratio;
    static const ustring    s_panorama_type;
    static const ustring    s_panorama_fisheye_lens_mm;
    static const ustring    s_panorama_fisheye_fov;
    static const ustring    s_panorama_latitude_min;
    static const ustring    s_panorama_latitude_max;
    static const ustring    s_panorama_longitude_min;
    static const ustring    s_panorama_longitude_max;

    static const ustring    s_motionblur_shutter_curve_preset;
    static const ustring    s_motionblur_motion_position;
    static const ustring    s_motionblur_rolling_shutter_type;
    static const ustring    s_motionblur_shuttertime;
//}} robobeg: 2018-05-09

	/* functions */
	Camera();
	~Camera();
	
	void compute_auto_viewplane();

	void update(Scene *scene);

	void device_update(Device *device, DeviceScene *dscene, Scene *scene);
	void device_update_volume(Device *device, DeviceScene *dscene, Scene *scene);
	void device_free(Device *device, DeviceScene *dscene, Scene *scene);

	bool modified(const Camera& cam);
	bool motion_modified(const Camera& cam);
	void tag_update();

	/* Public utility functions. */
	BoundBox viewplane_bounds_get();

	/* Calculates the width of a pixel at point in world space. */
//{{ robobeg: 2019-05-13
	//float world_to_raster_size(float3 P);
    float world_to_raster_size(float3 P, float offscreen_dicing_scale);
//}} robobeg: 2019-05-13

	/* Motion blur. */
	float motion_time(int step) const;
	int motion_step(float time) const;
	bool use_motion() const;

//{{ robobeg: 2018-05-02
    Transform calc_local_transform() const;
    void    update_matrix();
    static Transform calc_local_transform(CameraType type, PanoramaType panorama_type);
    static Transform calc_matrix(const Transform& tfm, CameraType type, PanoramaType panorama_type);
//}} robobeg: 2018-05-02
//{{ robobeg: 2019-10-25, MATERIAL SCALE FACTOR
    void    update_matrices();
//}} robobeg: 2019-10-25, MATERIAL SCALE FACTOR


//{{ robobeg: 2018-05-09
    virtual void evaluate(float, const AniEntity*, Scene*);
//}} robobeg: 2018-05-09

private:
	/* Private utility functions. */
	float3 transform_raster_to_world(float raster_x, float raster_y);
};

CCL_NAMESPACE_END

#endif /* __CAMERA_H__ */

