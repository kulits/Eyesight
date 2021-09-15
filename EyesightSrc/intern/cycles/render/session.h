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

#ifndef __SESSION_H__
#define __SESSION_H__

//{{ robobeg : 2017, VFLS, DISTRIBUTED SERVER
#include <atomic>
#include <boost/scoped_ptr.hpp>
//}} robobeg : 2017, VFLS, DISTRIBUTED SERVER


#include "render/buffers.h"
#include "device/device.h"
#include "render/shader.h"
#include "render/tile.h"

#include "util/util_color.h"
#include "util/util_progress.h"
#include "util/util_stats.h"
#include "util/util_thread.h"
#include "util/util_vector.h"

CCL_NAMESPACE_BEGIN

class BufferParams;
class Device;
class DeviceScene;
class DeviceRequestedFeatures;
//{{ robobeg: 2018-03-07
#ifdef WITH_CYCLES_OPENGL
class DisplayBuffer;
#endif /* WITH_CYCLES_OPENGL */
//}} robobeg: 2018-03-07
class Progress;
class RenderBuffers;
class Scene;

/* Session Parameters */

class SessionParams {
public:
	DeviceInfo device;
	bool background;
	bool progressive_refine;
//{{ robobeg: 2018-05-28
	//string output_path;
//}} robobeg: 2018-05-28

	bool progressive;
	bool experimental;
	int samples;
	int2 tile_size;
	TileOrder tile_order;
	int start_resolution;
	int pixel_size;
	int threads;
//{{ robobeg: 2018-03-30
    //bool keep_tile_buffers;
//}} robobeg: 2018-03-30
//{{ robobeg: 2018-04-02
    bool benchmark_mode;
//}} robobeg: 2018-04-02

	bool display_buffer_linear;

	bool use_denoising;
//{{ robobeg: 2018-05-06
    ColorWeightingType denoising_color_weighting;
//}} robobeg: 2018-05-06
	int denoising_radius;
    int denoising_final_radius;
//{{ robobeg: 2018-05-28
    int denoising_temporal_radius;
    int denoising_final_temporal_radius;
    float denoising_temporal_factor;
//}} robobeg: 2018-05-28
//{{ robobeg: 2018-03-13
    //int denoising_minmax_radius;
//}} robobeg: 2018-03-13
    float denoising_strength;
//{{ robobeg: 2018-01-18
	float denoising_clean_strength;
    float denoising_ao_strength;
//}} robobeg: 2018-01-18
	float denoising_feature_strength;
    //float denoising_shadow_strength;
    float denoising_etc_strength;
#ifdef __DENOISING_ENHANCE_DOF__
    float denoising_dof_radius;
    float denoising_clean_dof_radius;
    float denoising_ao_dof_radius;
    float denoising_etc_dof_radius;
#endif __DENOISING_ENHANCE_DOF__
	bool denoising_relative_pca;
    float denoising_clamp_difference;
    float denoising_clean_clamp_difference;
    float denoising_ao_clamp_difference;
    float denoising_feature_clamp_difference;
    float denoising_roughness_threshold;

//{{ robobeg: 2018-01-15
    //bool denoising_shadow_ab;
    //bool denoising_double;
    //bool denoising_both;
    int device_occupation_level;
//}} robobeg: 2018-01-15
	
//{{ azureheaven : 2019-01-21, Subdivision
	float dicing_rate;
    float offscreen_dicing_scale;
	int max_subdivisions;
//}} azureheaven : 2019-01-21, Subdivision

	double cancel_timeout;
	double reset_timeout;
	double text_timeout;
	double progressive_update_timeout;

	ShadingSystem shadingsystem;

    std::string  device_warnings;

	SessionParams()
	{
		background = false;
		progressive_refine = false;
//{{ robobeg: 2018-05-28
		//output_path = "";
//}} robobeg: 2018-05-28

		progressive = false;
		experimental = false;
		samples = INT_MAX;
		tile_size = make_int2(64, 64);
		start_resolution = INT_MAX;
		pixel_size = 1;
		threads = 0;
//{{ robobeg: 2018-03-30
        //keep_tile_buffers = false;
//}} robobeg: 2018-03-30
//{{ robobeg: 2018-04-02
        benchmark_mode = false;
//}} robobeg: 2018-04-02

		use_denoising = false;
//{{ robobeg: 2018-05-06
        denoising_color_weighting = COLOR_WEIGHTING_LUMINANCE;
//}} robobeg: 2018-05-06
		denoising_radius = 8;
        denoising_final_radius = 4;
//{{ robobeg: 2018-03-13
//{{ robobeg: 2018-05-28
        denoising_temporal_radius = 0;
        denoising_final_temporal_radius = 0;
        denoising_temporal_factor = 1.f;
//}} robobeg: 2018-05-28
        //denoising_minmax_radius = 0;
//}} robobeg: 2018-03-13
		denoising_strength = 0.0f;
//{{ robobeg: 2018-01-15
        denoising_clean_strength = 0.0f;
        denoising_ao_strength = 0.0f;
        denoising_etc_strength = 0.0f;
        denoising_feature_strength = 0.0f;
//}} robobeg: 2018-01-15
#ifdef __DENOISING_ENHANCE_DOF__
        denoising_dof_radius = 1.73f;
        denoising_clean_dof_radius = 1.73f;
        denoising_ao_dof_radius = 1.73f;
        denoising_etc_dof_radius = 1.73f;
#endif __DENOISING_ENHANCE_DOF__
        //denoising_shadow_strength = 0.0f;
		denoising_relative_pca = false;
        denoising_clamp_difference = 0.f;
        denoising_clean_clamp_difference = 0.f;
        denoising_ao_clamp_difference = 0.f;
        denoising_feature_clamp_difference = 0.f;
        denoising_roughness_threshold = 0.31f;
//{{ robobeg: 2018-01-15
        //denoising_shadow_ab = true;
        //denoising_double = false;
        //denoising_both = true;
//}} robobeg: 2018-01-15

		display_buffer_linear = false;

		cancel_timeout = 0.1;
		reset_timeout = 0.1;
		text_timeout = 1.0;
		progressive_update_timeout = 1.0;

		shadingsystem = SHADINGSYSTEM_SVM;
		tile_order = TILE_CENTER;
        device_occupation_level = 6;

        dicing_rate = 1.0f;
        offscreen_dicing_scale = 4.0f;
        max_subdivisions = 12;

        device_warnings = "";
	}

	bool modified(const SessionParams& params) const
	{ return !( device == params.device
        && background == params.background
		&& progressive_refine == params.progressive_refine
//{{ robobeg: 2018-05-28
		//&& output_path == params.output_path
//}} robobeg: 2018-05-28
//{{ robobeg : 2017-10-16, sample 개수가 달라져도 session 새로 시작
		/* && samples == params.samples */
		&& samples == params.samples
//}} robobeg : 2017-10-16
		&& progressive == params.progressive
		&& experimental == params.experimental
//{{ robobeg: 2018-03-30
        //&& keep_tile_buffers == params.keep_tile_buffers
//}} robobeg: 2018-03-30
//{{ robobeg: 2018-04-02
        && benchmark_mode == params.benchmark_mode
//}} robobeg: 2018-04-02
		&& tile_size == params.tile_size
		&& start_resolution == params.start_resolution
		&& pixel_size == params.pixel_size
		&& threads == params.threads
		&& display_buffer_linear == params.display_buffer_linear
		&& cancel_timeout == params.cancel_timeout
		&& reset_timeout == params.reset_timeout
		&& text_timeout == params.text_timeout
		&& progressive_update_timeout == params.progressive_update_timeout
		&& tile_order == params.tile_order
		&& shadingsystem == params.shadingsystem
        && device_occupation_level == params.device_occupation_level
        && dicing_rate == params.dicing_rate
        && offscreen_dicing_scale == params.offscreen_dicing_scale
        && max_subdivisions == params.max_subdivisions
        ); }

};

/* Session
 *
 * This is the class that contains the session thread, running the render
 * control loop and dispatching tasks. */

class Session {
public:
	//Device *device;
	//Scene *scene;
	//RenderBuffers *buffers;
	//DisplayBuffer *display;
	//Progress progress;
	//SessionParams params;
	//TileManager tile_manager;
	//Stats stats;

	//function<void(RenderTile&)> write_render_tile_cb;
	//function<void(RenderTile&, bool)> update_render_tile_cb;
//{{ robobeg : 2017-10-18
    enum EStatus
    {
        STATUS_IDLE = 0,
        STATUS_IN_PROGRESS = 1,
        STATUS_PAUSED = 2,
        STATUS_FINISHED = 3,
        STATUS_CANCELED = 4,
    };
//}} robobeg : 2017-10-18

//{{ robobeg : 2017-10-16
    explicit Session(const SessionParams& params);
	explicit Session(const SessionParams& params, Device*);
//}} robobeg : 2017-10-16
	~Session();

//{{ robboeg: 2018-08-24
    void start(int iUpdateFrame = 0);
//}} robboeg: 2018-08-24
#ifdef WITH_CYCLES_OPENGL
	bool draw(const BufferParams& params, const DeviceDrawParams& draw_params);
#endif WITH_CYCLES_OPENGL
	void wait();

	bool ready_to_reset();
//{{ robobeg: 2018-05-29
	//void reset(const BufferParams& params, int samples);
    void reset(const BufferParams& params, int samples, bool bNextFrame = false);
//}} robobeg: 2018-05-29
//{{ robobeg : 2017-10-16
	//void set_samples(int samples);
//}} robobeg : 2017-10-16

	void set_pause(bool pause);

//{{ robobeg: 2018-01-22
	//void update_scene();
    void update_scene__sessionthread();
//}} robobeg: 2018-01-22
	void load_kernels(bool lock_scene=true);

	void device_free();

	/* Returns the rendering progress or 0 if no progress can be determined
	 * (for example, when rendering with unlimited samples). */
	//float get_progress();

//{{ robobeg : 2017-10-16

    void                _set_scene( Scene* scene_ ) { scene = scene_; }
	Scene*	            get_scene() { return scene; }
    Device*             get_device() { return device; }

	void				get_device_stats(Stats& stats_);
	void				update_device_stats_mem_peak();

    bool				is_session_params_modified(const SessionParams& params_) const { return m_sessionParams__main.modified(params_); }
	const SessionParams&
                        get_session_params() const { return m_sessionParams__main; }
	const BufferParams&	get_buffer_params() const { return m_bufferParams__main; }
    const BufferParams&	_get_buffer_params__sessionthread() const { return tile_manager.m_bufferParams__sessionthread; }

	void				set_update_render_tile_cb(function<void(RenderTile&, bool)> fn) { update_render_tile_cb__devicetask = fn; }
    void				set_write_render_tile_cb(function<void(RenderTile&)> fn)	{ write_render_tile_cb__devicetask = fn; }


    EStatus				get_status() const { return m_eStatus__atomic.load(); }

	void				reset_progress()					{ return m_progress.reset(); }
	void				reset_progress_sample()				{ m_progress.reset_sample(); }
	void				set_progress_total_pixel_samples(uint64_t total_pixel_samples_) { m_progress.set_total_pixel_samples(total_pixel_samples_); }
//{{ robobeg: 2018-06-25
    uint64_t            get_progress_total_pixel_samples() {return m_progress.get_total_pixel_samples(); }
    void				set_progress_total_denoise_samples(uint64_t total_denoise_samples_) { m_progress.set_total_denoise_samples(total_denoise_samples_); }
    uint64_t            get_progress_total_denoise_samples() { return m_progress.get_total_denoise_samples(); }
//}} robobeg: 2018-06-25

//{{ robobeg: 2018-06-25
	//void				add_progress_samples_update(uint64_t pixel_samples_, int tile_sample) { m_progress.add_samples_update(pixel_samples_, tile_sample); }
    void				add_progress_samples_update(uint64_t pixel_samples_, uint64_t denoise_samples_, int tile_sample)
                        { m_progress.add_samples_update(pixel_samples_, denoise_samples_, tile_sample); }
//}} robobeg: 2018-06-25

	bool				check_canceled()					{ return m_progress.get_cancel(); }
	void				set_cancel(const char* pszMsg)		{ return m_progress.set_cancel(pszMsg); }
	bool				have_progress_error()				{ return m_progress.get_error(); }
	const std::string	get_progress_error_message()		{ return m_progress.get_error_message(); }
	float				get_progress_progress()				{ return m_progress.get_progress(); }
//{{ robobeg: 2018-06-25
    float				get_progress_denoise_progress()				{ return m_progress.get_denoise_progress(); }
//}} robobeg: 2018-06-25

//{{ robobeg: 2018-06-25
	//void				get_progress_time(double& dTotalTime, double& dRenderTime) { m_progress.get_time(dTotalTime, dRenderTime); }
    void				get_progress_time(double& dTotalTime, double& dRenderTime, double& dDenoiseTime) { m_progress.get_time(dTotalTime, dRenderTime, dDenoiseTime); }
//}} robobeg: 2018-06-25
	void				get_progress_status(std::string& strStatus, std::string& strSubStatus) { m_progress.get_status(strStatus, strSubStatus); }
	void				set_progress_sync_status(const std::string& status_, const std::string& substatus_)
	{
		m_progress.set_sync_status(status_, substatus_);
	}
	void				set_progress_update_callback(function<void(void)> function)
	{
		m_progress.set_update_callback(function);
	}
	void				set_progress_cancel_callback(function<void(void)> function)
	{
		m_progress.set_cancel_callback(function);
	}

    void				set_session_params_denoise(bool use_denoising, ColorWeightingType eColorWeighting, int radius, int final_radius
//{{ robobeg: 2018-05-28
        , int temporal_radius, int final_temporal_radius, float temporal_factor
//}} robobeg: 2018-05-28
        , float strength, float clean_strength, float ao_strength
        , float feature_strength, float etc_strength, 
#ifdef __DENOISING_ENHANCE_DOF__
        float dof_radius, float clean_dof_radius, float ao_dof_radius, float etc_dof_radius,
#endif __DENOISING_ENHANCE_DOF__        
        bool relative_pca, 
        float clamp_difference, float clean_clamp_difference, float ao_clamp_difference, float feature_clamp_difference
        , float denoising_roughness_threshold);
//}} robobeg : 2017-10-16

	/* Get maximum number of closures to be used in kernel. */

//{{ robobeg: 2018-03-30
    int                 get_pass_rect(PassType type, float exposure, int sample, int components, const BoundBox2Di& box, float *pixels, int pixel_stride = 0);
//}} robobeg: 2018-03-30

    RenderTile::Task    get_render_state() const { return m_eRenderState__tile_mutex; }

//{{ robobeg: 2018-09-08
    std::string         get_warning();
//}} robobeg: 2018-09-08


private:
	//struct DelayedReset {
	//	thread_mutex mutex;
	//	bool do_reset;
	//	BufferParams params;
	//	int samples;
	//} delayed_reset;

//{{ robobeg : 2017-10-18
	//void run();
    void _run__sessionthread();
//}} robobeg : 2017-10-18

//{{ robobeg: 2018-01-12
    //void update_status_time__sessionthread(bool show_pause = false, bool show_done = false);
    void _update_status_time__sessionthread(bool show_pause = false, bool show_done = false, int x = -1, int y = -1);
//}} robobeg: 2018-01-12

#ifdef WITH_CYCLES_OPENGL
    void _tonemap__sessionthread(int sample);
#endif WITH_CYCLES_OPENGL
    void _render__sessionthread();
//{{ robobeg: 2018-05-29
	//void reset__sessionthread(const BufferParams& params, int samples);
    void _reset__sessionthread(const BufferParams& params, int samples, bool bNextFrame);
//}} robobeg: 2018-05-29

	void _run_cpu__sessionthread();
#ifdef WITH_CYCLES_OPENGL
	bool draw_cpu(const BufferParams& params, const DeviceDrawParams& draw_params);
#endif WITH_CYCLES_OPENGL

//{{ robobeg: 2018-05-29
	void _reset_cpu(const BufferParams& params, int samples, bool bNextFrame);
//}} robobeg: 2018-05-29

	//void _run_gpu__sessionthread();
	//bool draw_gpu(const BufferParams& params, const DeviceDrawParams& draw_params);
	//void reset_gpu(const BufferParams& params, int samples);

//{{ robobeg : 2017-10-18
	//unsigned get_num_tiles(Device *tile_device);
//}} robobeg : 2017-10-18
	bool acquire_tile__devicetask(Device *tile_device, RenderTile& tile);
	void update_tile_sample__devicetask(RenderTile& tile);
	void release_tile__devicetask(RenderTile& tile);

//{{ robobeg: 2018-03-31
	//void map_neighbor_tiles__devicetask(RenderTile *tiles, Device *tile_device);
    //void unmap_neighbor_tiles__devicetask(RenderTile *tiles, Device *tile_device);
    void map_neighbor_tiles__devicetask(vector<RenderTile>& vectiles, RenderTile *tile, Device *tile_device);
    void unmap_neighbor_tiles__devicetask(vector<RenderTile>& vectiles, Device *tile_device);
//}} robobeg: 2018-03-31
	DeviceRequestedFeatures get_requested_device_features();
	bool update_progressive_refine__sessionthread(bool cancel);
	int					get_max_closure_count();


	void _cancel_existing_session_thread();
    bool _get_cancel__devicetask();



private:

	Device *device;
	Scene *scene;
	RenderBuffers *buffers;
//{{ robobeg: 2018-03-07
#ifdef WITH_CYCLES_OPENGL
    DisplayBuffer *display;
#endif /* WITH_CYCLES_OPENGL */
//}} robobeg: 2018-03-07
//{{ robobeg : 2017-10-16
	//Progress progress;
	//SessionParams params;
	Progress		m_progress;
	SessionParams	m_sessionParams__main;

	BufferParams	m_bufferParams__main;
//}} robobeg : 2017-10-16
//{{ robobeg: 2018-05-29
    bool            m_bBufferParamsInitialized__main;
//}} robobeg: 2018-05-29
	TileManager tile_manager;
//{{ robobeg : 2017-10-17
	//Stats stats;
//}} robobeg : 2017-10-17

//{{ robobeg: 2018-08-24
    int             m_iUpdateFrame__sessionthread;
//}} robobeg: 2018-08-24

    SessionParams	m_sessionParams__sessionthread;
//{{ robobeg: 2008-05-28
    //BufferParams	m_buerParams__sessionthread;
//}} robobeg: 2008-05-28


    struct DelayedReset 
    {
        thread_mutex mutex;
//{{ robobeg: 2018-05-29
        //bool        do_reset;
        enum EResetType
        {
            RESET_NONE,
            RESET_FULL,
            RESET_FRAME
        };
        EResetType  eResetType;
//}} robobeg: 2018-05-29
        BufferParams params;
        int         samples;

        DelayedReset()
//{{ robobeg: 2018-05-29
            //: do_reset(false)
            : eResetType( RESET_NONE )
//}} robobeg: 2018-05-29
            , samples(0)
        {
        }
    }               m_delayed_reset__mutex;


    function<void(RenderTile&)>			write_render_tile_cb__devicetask;
    function<void(RenderTile&, bool)>   update_render_tile_cb__devicetask;

	//bool device_use_gl;

	thread *session_thread;
//{{ robobeg: 2018-05-24
    RenderTile::Task    m_eRenderState__tile_mutex;
    int                 m_iNumProcessingTiles__tile_mutex;
	thread_condition_variable tile_cond;
//}} robobeg: 2018-05-24


//{{ robobeg: 2018-03-07
#ifdef WITH_CYCLES_OPENGL
	volatile bool display_outdated;
#endif /* WITH_CYCLES_OPENGL */
//}} robobeg: 2018-03-07

	//volatile bool gpu_draw_ready;
	//volatile bool gpu_need_tonemap;
	//thread_condition_variable gpu_need_tonemap_cond;

//{{ robobeg : 2017-10-18
	//bool pause;
    std::atomic<EStatus>
                    m_eStatus__atomic;
//}} robobeg : 2017-10-18
	thread_condition_variable pause_cond;
	thread_mutex pause_mutex;
	thread_mutex tile_mutex__devicetask;

	thread_mutex buffers_mutex;
//{{ robobeg: 2018-03-07
#ifdef WITH_CYCLES_OPENGL
	thread_mutex display_mutex;
#endif WITH_CYCLES_OPENGL
//}} robobeg: 2018-03-07

	bool kernels_loaded;
	DeviceRequestedFeatures loaded_kernel_features;

	double reset_time;

	/* progressive refine */
	double last_update_time;




	/* ** Split kernel routines ** */

	/* Maximumnumber of closure during session lifetime. */
	int max_closure_global;

};

CCL_NAMESPACE_END

#endif /* __SESSION_H__ */

