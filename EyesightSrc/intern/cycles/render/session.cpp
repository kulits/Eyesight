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

#include <string.h>
#include <limits.h>
//{{ robobeg : 2017-10-23
#include <boost/thread.hpp>
//}} robobeg : 2017-10-23

#include "render/buffers.h"
#include "render/camera.h"
#include "device/device.h"
#include "render/graph.h"
#include "render/integrator.h"
#include "render/mesh.h"
#include "render/object.h"
#include "render/scene.h"
#include "render/session.h"
//{{ robobeg: 2018-01-19, SHADER_SIMPLIFICATION
//#include "render/bake.h"
//}} robobeg: 2018-01-19, SHADER_SIMPLIFICATION

#include "util/util_foreach.h"
#include "util/util_function.h"
#include "util/util_logging.h"
#include "util/util_math.h"
//{{ robobeg: 2018-03-07
#ifdef WITH_CYCLES_OPENGL
#include "util/util_opengl.h"
#endif WITH_CYCLES_OPENGL
//}} robobeg: 2018-03-07
#include "util/util_task.h"
#include "util/util_time.h"

CCL_NAMESPACE_BEGIN

/* Note about  preserve_tile_device option for tile manager:
 * progressive refine and viewport rendering does requires tiles to
 * always be allocated for the same device
 */
 //{{ robobeg : 2017-10-16
 //{{ robobeg: 2018-01-22
 Session::Session(const SessionParams& params_, Device* device)
 //}} robobeg: 2018-01-22
 //}} robobeg : 2017-10-16
 :
 //{{ robobeg : 2017-10-16
 device(device)
 , scene(nullptr)
 , buffers(nullptr)
#ifdef WITH_CYCLES_OPENGL
 , display(nullptr)
#endif WITH_CYCLES_OPENGL
 , m_progress()
 //}} robobeg : 2017-10-16
 , m_sessionParams__main(params_)
 , m_sessionParams__sessionthread(params_)
 , m_iUpdateFrame__sessionthread(-1)
//}} robobeg: 2018-08-24
 //{{ robobeg : 2017-10-17
 , m_bufferParams__main()
 //{{ robobeg: 2018-05-29
 , m_bBufferParamsInitialized__main(false)
 //}} robobeg: 2018-05-29
 //{{ robobeg: 2018-05-28
 //, m_bufferParams__sessionthread()
 //}} robobeg: 2018-05-28
 //}} robobeg : 2017-10-17
 , tile_manager(params_.progressive, params_.samples, params_.tile_size, params_.start_resolution,
 params_.background == false || params_.progressive_refine, params_.background, params_.tile_order,
 //{{ robobeg: 2018-03-30 
 //params_.keep_tile_buffers,
 //}} robobeg: 2018-03-30 
 //{{ robobeg: 2018-01-22
 //max(params_.device.multi_devices.size(), 1), params.pixel_size),
 max((int)device->info.multi_devices.size(), 1), params_.pixel_size)
 //}} robobeg: 2018-01-22
 //{{ robobeg : 2017-10-16
 //, stats()
 , write_render_tile_cb__devicetask()
 , update_render_tile_cb__devicetask()
 //, delayed_reset()
 //, device_use_gl(false)
 , session_thread(nullptr)
#ifdef WITH_CYCLES_OPENGL
 , display_outdated(false)
#endif WITH_CYCLES_OPENGL
 //, gpu_draw_ready(false)
 //, gpu_need_tonemap(false)
 //, gpu_need_tonemap_cond()
 //{{ robobeg : 2017-10-18
 , m_eStatus__atomic(STATUS_IDLE)
 //}} robobeg : 2017-10-18
 , pause_cond()
 , pause_mutex()
 , tile_mutex__devicetask()
 //{{ robobeg: 2018-05-24
 , tile_cond()
 //}} robobeg: 2018-05-24
 , buffers_mutex()
#ifdef WITH_CYCLES_OPENGL
 , display_mutex()
#endif WITH_CYCLES_OPENGL
 , kernels_loaded(false)
 , loaded_kernel_features()
 , reset_time(0.0)
 , last_update_time(0.0)
 , max_closure_global(1)
 //}} robobeg : 2017-10-16
 //{{ robobeg: 2018-05-24
 , m_eRenderState__tile_mutex(RenderTile::PATH_TRACE)
 , m_iNumProcessingTiles__tile_mutex(0)
//}} robobeg: 2018-05-24
{
	//device_use_gl = ((params_.device.type != DEVICE_CPU) && !params_.background);

//{{ robobeg: 2018-01-25
    // device 만들기 전에 미리 설정해 주어야 한다.
	//TaskScheduler::init(params_.threads);
	//device = Device::create(params_.device, stats, params_.background);
//}} robobeg : 2018-01-25

//{{ robobeg: 2018-05-28
	//if (params_.background && params_.output_path.empty()) 
    if (params_.background)
//}} robobeg: 2018-05-28
    {
		buffers = NULL;
#ifdef WITH_CYCLES_OPENGL
		display = NULL;
#endif WITH_CYCLES_OPENGL
	}
	else
	{
		buffers = new RenderBuffers(device);
#ifdef WITH_CYCLES_OPENGL
		display = new DisplayBuffer(device, params_.display_buffer_linear);
#endif WITH_CYCLES_OPENGL
	}

	session_thread = NULL;


	reset_time = 0.0;
	last_update_time = 0.0;

//{{ robobeg : 2017-10-17
	//delayed_reset.do_reset = false;
	//delayed_reset.samples = 0;
//}} robobeg : 2017-10-17

#ifdef WITH_CYCLES_OPENGL
	display_outdated = false;
#endif WITH_CYCLES_OPENGL
	//gpu_draw_ready = false;
	//gpu_need_tonemap = false;
//{{ robobeg : 2017-10-17
	//pause = false;
//}} robobeg : 2017-10-17
	kernels_loaded = false;

	/* TODO(sergey): Check if it's indeed optimal value for the split kernel. */
	max_closure_global = 1;
}


void	Session::_cancel_existing_session_thread()
{
	if (session_thread)
	{
		/* wait for session thread to end */
		if ( device )
			device->task_cancel(true);
		m_progress.set_cancel("Exiting");

		//gpu_need_tonemap = false;
		//gpu_need_tonemap_cond.notify_all();

		{
			thread_scoped_lock pause_lock(pause_mutex);
//{{ robobeg : 2017-10-18
			//pause = false;
            EStatus status = STATUS_PAUSED;
            m_eStatus__atomic.compare_exchange_strong(status, STATUS_IN_PROGRESS);
//}} robobeg : 2017-10-18
		}
//{{ robobeg: 2018-05-24
        tile_cond.notify_all();
//}} robobeg: 2018-05-24
		pause_cond.notify_all();


		wait();

//{{ robobeg : 2017, VFLS, CYCLES STANDALONE
        m_eStatus__atomic.store(STATUS_CANCELED);
//}} robobeg : 2017, VFLS, CYCLES STANDALONE
	}
}

Session::~Session()
{
	//if(session_thread) {
	//	/* wait for session thread to end */
	//	m_progress.set_cancel("Exiting");

	//	gpu_need_tonemap = false;
	//	gpu_need_tonemap_cond.notify_all();

	//	{
	//		thread_scoped_lock pause_lock(pause_mutex);
	//		pause = false;
	//	}
	//	pause_cond.notify_all();

	//	wait();
	//}

//{{ robobeg : 2017-10-16
	_cancel_existing_session_thread();
//}} robobeg : 2017-10-16

//{{ robobeg: 2018-05-28
//#ifdef WITH_CYCLES_OPENGL
//	if(!m_sessionParams__main.output_path.empty()) {
//		/* tonemap and write out image if requested */
//
//		delete display;
//
//		display = new DisplayBuffer(device, false);
////{{ robobeg: 2018-03-31
//		//display->reset(buffers->params);
//        display->reset(buffers->get_params());
////}} robobeg: 2018-03-31
//        // 이미 thread 종료되었기 때문에 상관 없다.
//        _tonemap__sessionthread(m_sessionParams__main.samples);
//
//		m_progress.set_status("Writing Image", m_sessionParams__main.output_path);
//		display->write(m_sessionParams__main.output_path);
//	}
//#endif WITH_CYCLES_OPENGL
//}} robobeg: 2018-05-28

	/* clean up */
	tile_manager.device_free();

	delete buffers;
#ifdef WITH_CYCLES_OPENGL
	delete display;
#endif WITH_CYCLES_OPENGL
	delete scene;
	delete device;

	TaskScheduler::exit();
}

//{{ robobeg : 2017-10-17
void Session::get_device_stats(Stats& stats_)
{
	assert(device != nullptr);
	device->get_stats(stats_);
}

void Session::update_device_stats_mem_peak()
{
	assert(device != nullptr);
	device->update_stats_mem_peak();
}
//}} robobeg : 2017-10-17


void Session::start( int iUpdateFrame )
{
//{{ robobeg : 2017-10-16
	_cancel_existing_session_thread();
//}} robobeg : 2017-10-16

    m_eStatus__atomic.store(STATUS_IN_PROGRESS);
    m_iUpdateFrame__sessionthread = iUpdateFrame;

//{{ robobeg : 2017-10-18
	//session_thread = new thread(function_bind(&Session::run, this));
    session_thread = new thread(function_bind(&Session::_run__sessionthread, this));
//}} robobeg : 2017-10-18
}

bool Session::ready_to_reset()
{
	double dt = time_dt() - reset_time;

#ifdef WITH_CYCLES_OPENGL
	if(!display_outdated)
#endif WITH_CYCLES_OPENGL
		return (dt > m_sessionParams__main.reset_timeout);
#ifdef WITH_CYCLES_OPENGL
	else
		return (dt > m_sessionParams__main.cancel_timeout);
#endif WITH_CYCLES_OPENGL
}

/* GPU Session */

//void Session::reset_gpu(const BufferParams& buffer_params, int samples)
//{
//	thread_scoped_lock pause_lock(pause_mutex);
//
//	/* block for buffer access and reset immediately. we can't do this
//	 * in the thread, because we need to allocate an OpenGL buffer, and
//	 * that only works in the main thread */
//	thread_scoped_lock display_lock(display_mutex);
//	thread_scoped_lock buffers_lock(buffers_mutex);
//
//	display_outdated = true;
//	reset_time = time_dt();
//
//	reset_(buffer_params, samples);
//
//	gpu_need_tonemap = false;
//	gpu_need_tonemap_cond.notify_all();
//
//	pause_cond.notify_all();
//}

//bool Session::draw_gpu(const BufferParams& buffer_params, const DeviceDrawParams& draw_params)
//{
//	/* block for buffer access */
//	thread_scoped_lock display_lock(display_mutex);
//
//	/* first check we already rendered something */
//	if(gpu_draw_ready) {
//		/* then verify the buffers have the expected size, so we don't
//		 * draw previous results in a resized window */
//		if(!buffer_params.modified(display->params)) {
//			/* for CUDA we need to do tonemapping still, since we can
//			 * only access GL buffers from the main thread */
//			if(gpu_need_tonemap) {
//				thread_scoped_lock buffers_lock(buffers_mutex);
//				tonemap(tile_manager.state.sample);
//				gpu_need_tonemap = false;
//				gpu_need_tonemap_cond.notify_all();
//			}
//
//			display->draw(device, draw_params);
//
//			if(display_outdated && (time_dt() - reset_time) > m_sessionParams__main.text_timeout)
//				return false;
//
//			return true;
//		}
//	}
//
//	return false;
//}

//void Session::_run_gpu__sessionthread()
//{
//	bool tiles_written = false;
//
//	reset_time = time_dt();
//	last_update_time = time_dt();
//
//	m_progress.set_render_start_time();
//
//	while(!m_progress.get_cancel()) {
//		/* advance to next tile */
//		bool no_tiles = !tile_manager.next();
//
//        if (m_sessionParams__sessionthread.background)
//        {
//			/* if no work left and in background mode, we can stop immediately */
//			if(no_tiles)
//            {
//				//m_progress.set_status("Finished");
//				break;
//			}
//		}
//		else {
//			/* if in interactive mode, and we are either paused or done for now,
//			 * wait for pause condition notify to wake up again */
//			thread_scoped_lock pause_lock(pause_mutex);
//            bool pause = m_eStatus__atomic.load() == STATUS_PAUSED;
//			if(!pause && !tile_manager.done()) 
//            {
//				/* reset could have happened after no_tiles was set, before this lock.
//				 * in this case we shall not wait for pause condition
//				 */
//			}
//			else if(pause || no_tiles) 
//            {
//                _update_status_time__sessionthread(pause, no_tiles);
//
//				while(1)
//                {
//					scoped_timer pause_timer;
//					pause_cond.wait(pause_lock);
//                    pause = m_eStatus__atomic.load() == STATUS_PAUSED;
//					if(pause) 
//                    {
//                        m_progress.add_skip_time(pause_timer, m_sessionParams__sessionthread.background);
//					}
//
//                    _update_status_time__sessionthread(pause, no_tiles);
//					m_progress.set_update();
//                    pause = m_eStatus__atomic.load() == STATUS_PAUSED;
//					if(!pause)
//						break;
//				}
//			}
//
//			if(m_progress.get_cancel())
//				break;
//		}
//
//		if(!no_tiles) {
//			/* update scene */
//			scoped_timer update_timer;
//			update_scene();
//            m_progress.add_skip_time(update_timer, m_sessionParams__sessionthread.background);
//
//			if(!device->error_message().empty())
//				m_progress.set_error(device->error_message());
//
//			if(m_progress.get_cancel())
//				break;
//		}
//
//		if(!no_tiles) {
//			/* buffers mutex is locked entirely while rendering each
//			 * sample, and released/reacquired on each iteration to allow
//			 * reset and draw in between */
//			thread_scoped_lock buffers_lock(buffers_mutex);
//
//			/* update status and timing */
//            _update_status_time__sessionthread();
//
//			/* render */
//			render();
//
////{{ robobeg : 2017-10-23
//            //device->task_wait();
//            //bool bCanceled = false;
//            //while (!bCanceled && device->task_try_wait() == true
//            //    || bCanceled && device->task_try_cancel() == false)
//            //{
//            //    if (device->have_error() == true
//            //        || m_progress.get_cancel() == true)
//            //        bCanceled = true;
//
//            //    boost::this_thread::sleep_for(boost::chrono::milliseconds(500));
//            //}
//            device->task_wait(false);
////}} robobeg : 2017-10-23
//
//			if(!device->error_message().empty())
//				m_progress.set_cancel(device->error_message());
//
//			/* update status and timing */
//            _update_status_time__sessionthread();
//
//			gpu_need_tonemap = true;
//			gpu_draw_ready = true;
//			m_progress.set_update();
//
//			/* wait for tonemap */
//            if (!m_sessionParams__sessionthread.background) {
//				while(gpu_need_tonemap) {
//					if(m_progress.get_cancel())
//						break;
//
//					gpu_need_tonemap_cond.wait(buffers_lock);
//				}
//			}
//
//			if(!device->error_message().empty())
//				m_progress.set_error(device->error_message());
//
//            tiles_written = update_progressive_refine__sessionthread(m_progress.get_cancel());
//
//			if(m_progress.get_cancel())
//				break;
//		}
//	}
//
//
//
////{{ robobeg : 2017-10-18
//    if (m_progress.get_cancel())
//    {
//        _update_status_time__sessionthread(false, true);
//        m_progress.set_status("Canceled", m_progress.get_cancel_message());
//        m_eStatus__atomic.store(STATUS_CANCELED);
//    }
//    else
//    {
//        _update_status_time__sessionthread(false, true);
//        m_progress.set_status("Finished");
//        m_eStatus__atomic.store(STATUS_FINISHED);
//    }
////}} robobeg : 2017-10-18
//
//    if (!tiles_written)
//        update_progressive_refine__sessionthread(true);
//}

/* CPU Session */

//{{ robobeg: 2018-05-29
//void Session::_reset_cpu(const BufferParams& buffer_params, int samples)
void Session::_reset_cpu(const BufferParams& buffer_params, int samples, bool bMoveFrame)
//}} robobeg: 2018-05-29
{
    thread_scoped_lock reset_lock(m_delayed_reset__mutex.mutex);
	thread_scoped_lock pause_lock(pause_mutex);

#ifdef WITH_CYCLES_OPENGL
	display_outdated = true;
#endif WITH_CYCLES_OPENGL
	reset_time = time_dt();

//{{ robobeg: 2018-05-29
    if (m_bBufferParamsInitialized__main == false)
    {
        m_bBufferParamsInitialized__main = true;
        bMoveFrame = false;
    }
    if ( bMoveFrame == false )
        m_bufferParams__main = m_delayed_reset__mutex.params = buffer_params;
//}} robobeg: 2018-05-29
    m_delayed_reset__mutex.samples = samples;
//{{ robobeg: 2018-05-29
    //m_delayed_reset__mutex.do_reset = true;
    m_delayed_reset__mutex.eResetType = (bMoveFrame == false) ? DelayedReset::RESET_FULL : DelayedReset::RESET_FRAME;
//}} robobeg: 2018-05-29
	device->task_cancel(false);
//{{ robobeg: 2018-05-24
    tile_cond.notify_all();
//}} robobeg: 2018-05-24
	pause_cond.notify_all();

}

#ifdef WITH_CYCLES_OPENGL
bool Session::draw_cpu(const BufferParams& buffer_params, const DeviceDrawParams& draw_params)
{
	thread_scoped_lock display_lock(display_mutex);

	/* first check we already rendered something */
	if(display->draw_ready()) {
		/* then verify the buffers have the expected size, so we don't
		 * draw previous results in a resized window */
		if(!buffer_params.modified(display->params)) {
			display->draw(device, draw_params);

			if(display_outdated && (time_dt() - reset_time) > m_sessionParams__main.text_timeout)
				return false;

			return true;
		}
	}

	return false;
}
#endif WITH_CYCLES_OPENGL

//{{ robobeg : 2017-10-18
//unsigned Session::get_num_tiles(Device *tile_device)
//{
//	thread_scoped_lock tile_lock(tile_mutex);
//
//	/* get next tile from manager */
//	int device_num = device->device_number(tile_device);
//
//	return tile_manager.get_num_tiles(device_num);
//}
//}} robobeg : 2017-10-18


bool Session::acquire_tile__devicetask(Device *tile_device, RenderTile& rtile)
{
	if (m_progress.get_cancel()) {
		if (m_sessionParams__sessionthread.progressive_refine == false) {
			/* for progressive refine current sample should be finished for all tiles */
			return false;
		}
	}

    thread_scoped_lock tile_lock(tile_mutex__devicetask);

	/* get next tile from manager */
	Tile *tile;
	int device_num = device->device_number(tile_device);

//{{ robobeg: 2018-05-24
    //if (!tile_manager.next_tile__tile_mutex__devicetask(tile, device_num))
    //    return false;
    if (m_sessionParams__sessionthread.progressive == true)
    {
        if (!tile_manager.next_tile__tile_mutex(tile, tile_device, device_num, RenderTile::PATH_TRACE))
            return false;
    }
    else
    {
	    while (1)
	    {
		    if (m_progress.get_cancel()) {
			    if (m_sessionParams__sessionthread.progressive_refine == false) {
				    /* for progressive refine current sample should be finished for all tiles */
				    return false;
			    }
		    }

		    if (true == tile_manager.next_tile__tile_mutex(tile, tile_device, device_num, m_eRenderState__tile_mutex))
		    {
			    break;
		    }
		    else
		    {
			    if (m_eRenderState__tile_mutex == RenderTile::FINISH)
				    return false;
			    tile_cond.wait(tile_lock);
		    }
	    }
        m_iNumProcessingTiles__tile_mutex++;
    }


//}} robobeg: 2018-05-24	
	/* fill render tile */
	rtile.x = tile_manager.state.buffer.full_x + tile->x;
	rtile.y = tile_manager.state.buffer.full_y + tile->y;
	rtile.w = tile->w;
	rtile.h = tile->h;
	rtile.start_sample = tile_manager.state.sample;
    rtile.num_samples = tile_manager.state.num_samples;
	rtile.resolution = tile_manager.state.resolution_divider;
	rtile.tile_index = tile->index;
	rtile.task = (tile->state == Tile::DENOISE)? RenderTile::DENOISE: RenderTile::PATH_TRACE;

	tile_lock.unlock();

	/* in case of a permanent buffer, return it, otherwise we will allocate
	 * a new temporary buffer */
	if(buffers) {
		tile_manager.state.buffer.get_offset_stride(rtile.offset, rtile.stride);

		rtile.buffer = buffers->buffer.device_pointer;
		rtile.buffers = buffers;

		device->map_tile(tile_device, rtile);

		return true;
	}

	if(tile->buffers == NULL) {
		/* fill buffer parameters */
//{{ robobeg : 2017-10-17
		//BufferParams buffer_params = tile_manager.params;
		BufferParams buffer_params = tile_manager.m_bufferParams__sessionthread;
//}} robobeg : 2017-10-17
		buffer_params.full_x = rtile.x;
		buffer_params.full_y = rtile.y;
		buffer_params.width = rtile.w;
		buffer_params.height = rtile.h;

		/* allocate buffers */
//{{ robobeg: 2018-03-30
        RenderBuffers* pBuffers = new RenderBuffers(tile_device);
        //pBuffers->reset(buffer_params, m_sessionParams__sessionthread.keep_tile_buffers );
        pBuffers->reset(buffer_params, true);
        tile->buffers = pBuffers;
//}} robobeg: 2018-03-30
	}

//{{ robobeg: 2018-03-31
	//tile->buffers->params.get_offset_stride(rtile.offset, rtile.stride);
    tile->buffers->get_params().get_offset_stride(rtile.offset, rtile.stride);
//}} robobeg: 2018-03-31

	rtile.buffer = tile->buffers->buffer.device_pointer;
	rtile.buffers = tile->buffers;
	rtile.sample = tile_manager.state.sample;

	/* this will tag tile as IN PROGRESS in blender-side render pipeline,
	 * which is needed to highlight currently rendering tile before first
	 * sample was processed for it
	 */
	update_tile_sample__devicetask(rtile);

	return true;
}

void Session::update_tile_sample__devicetask(RenderTile& rtile)
{
    thread_scoped_lock tile_lock(tile_mutex__devicetask);

    if (update_render_tile_cb__devicetask) {
		if(m_sessionParams__sessionthread.progressive_refine == false) {
			/* todo: optimize this by making it thread safe and removing lock */

            update_render_tile_cb__devicetask(rtile, true);
		}
	}

//{{ robobeg: 2018-01-12
    //_update_status_time__sessionthread();
    _update_status_time__sessionthread( false, false, rtile.x, rtile.y);
//}} robobeg: 2018-01-12
}

void Session::release_tile__devicetask(RenderTile& rtile)
{
    thread_scoped_lock tile_lock(tile_mutex__devicetask);

	m_progress.add_finished_tile(rtile.task == RenderTile::DENOISE);

//{{ robobeg: 2018-03-14, LIGHT_ROUND_ROBIN_SAMPLING  
    //bool delete_tile;
	//if(tile_manager.finish_tile(rtile.tile_index, delete_tile)) 
    if (tile_manager.finish_tile__tile_mutex(rtile))
//}} robobeg: 2018-03-14, LIGHT_ROUND_ROBIN_SAMPLING  
    {
        if (write_render_tile_cb__devicetask && m_sessionParams__sessionthread.progressive_refine == false) {
            write_render_tile_cb__devicetask(rtile);

		}
//{{ robobeg: 2018-03-30
		//if(delete_tile)
//        if (delete_tile  )
////}} robobeg: 2018-03-30
//        {
//            //if (m_sessionParams__sessionthread.keep_tile_buffers == false)
//            //{
//            //    tile_manager.state.tiles[rtile.tile_index].buffers = NULL;
//            //    if (rtile.buffers )
//            //        delete rtile.buffers;
//
//            //}
//            //else
//            //{
//                if (rtile.buffers)
//                {
//                    rtile.buffers->copy_from_device();
//                    rtile.buffers->device_free();
//                }
//            //}
//		}		
	}
	else {
        if (update_render_tile_cb__devicetask && m_sessionParams__sessionthread.progressive_refine == false) {
            update_render_tile_cb__devicetask(rtile, false);
		}
	}

//{{ robobeg: 2018-06-25
    if (m_sessionParams__sessionthread.progressive == false && (--m_iNumProcessingTiles__tile_mutex) == 0)
    {
		RenderTile::Task eRenderState = m_eRenderState__tile_mutex;
		eRenderState = m_eRenderState__tile_mutex;
		switch (eRenderState)
		{
		case RenderTile::PATH_TRACE:
			if (false == tile_manager.is_tiles_done__tile_mutex(RenderTile::PATH_TRACE))
				break;
			if (m_sessionParams__sessionthread.use_denoising == false)
			{
				m_eRenderState__tile_mutex = RenderTile::FINISH;
				tile_cond.notify_all();
			}
			else
			{
				TileManager::EAppendResult eResult = tile_manager.append_to_denoise_buffers__tile_mutex();
				if (eResult == TileManager::APPEND_COMPLETE)
				{
					m_eRenderState__tile_mutex = RenderTile::DENOISE;
//{{ robobeg: 2018-06-25
                    m_progress.set_denoise_start_time();
//}} robobeg: 2018-06-25
					tile_cond.notify_all();
				}
				else
				{
					m_eRenderState__tile_mutex = RenderTile::FINISH;
					tile_cond.notify_all();
				}
			}
			break;
		case RenderTile::DENOISE:
			if (false == tile_manager.is_tiles_done__tile_mutex(RenderTile::DENOISE))
				break;
			m_eRenderState__tile_mutex = RenderTile::FINISH;
			tile_cond.notify_all();
			break;
		default:
		case RenderTile::FINISH:
			assert(0);
			tile_cond.notify_all();
			break;
		}
    }
//}} robobeg: 2018-06-25

    _update_status_time__sessionthread();
}

static int _get_denoising_offset(PassType ePassType)
{
    switch (ePassType)
    {
    case PASS_DENOISING_NORMAL:
        return DENOISING_PASS_NORMAL;
    case PASS_DENOISING_NORMAL_VAR:
        return DENOISING_PASS_NORMAL_VAR;
    case PASS_DENOISING_ALBEDO:
        return DENOISING_PASS_ALBEDO;
    case PASS_DENOISING_ALBEDO_VAR:
        return DENOISING_PASS_ALBEDO_VAR;
    case PASS_DENOISING_DEPTH:
        return DENOISING_PASS_DEPTH;
    case PASS_DENOISING_DEPTH_VAR:
        return DENOISING_PASS_DEPTH_VAR;
#ifdef __DENOISING_ENHANCE_DOF__
    case PASS_DENOISING_DOF:
        return DENOISING_PASS_DOF;
#endif __DENOISING_ENHANCE_DOF__
    //case PASS_DENOISING_TRANSMISSION:
    //    return DENOISING_PASS_TRANSMISSION;
    //case PASS_DENOISING_TRANSMISSION_VAR:
    //    return DENOISING_PASS_TRANSMISSION_VAR;
    //case PASS_DENOISING_SHADOW:
    //    return DENOISING_PASS_SHADOW;
    //case PASS_DENOISING_SHADOW_VAR:
    //    return DENOISING_PASS_SHADOW_VAR;
    default:
        return -1;
    }
    return -1;
}

//{{ robobeg: 2018-03-30
int     Session::get_pass_rect(PassType type, float exposure, int sample, int components, const BoundBox2Di& box, float *pixels, int pixel_stride)
{
    //if (m_sessionParams__main.keep_tile_buffers == false)
    //    return 0;

    int denoise_offset = -1;
    if (type <= PASS_CATEGORY_LIGHT_END)
    {
    }
    else if (type <= PASS_DENOISING_END)
    {
        if (m_bufferParams__main.have_denoising_pass() == false)
            return 0;
        denoise_offset = _get_denoising_offset(type);
        if (denoise_offset < 0)
            return 0;
    }
    else
        return 0;

    thread_scoped_lock cache_lock(tile_manager.state_cache_mutex);

    //if (tile_manager.is_keep_tile_buffers() == false)
    //    return 0;

    const TileManager::StateCache& cache = tile_manager.state_cache;
    BoundBox2Di tilebox;
    BoundBox2Di clampbox;
    bool bUnfinished = false;
    bool bUpdated = false;
    bool bRet;
    foreach(Tile* tile, cache.tiles)
    {
        if (tile == nullptr || tile->buffers == nullptr )
        {
            continue;
        }
        tilebox.left = cache.buffer.full_x + tile->x;
        tilebox.right = tilebox.left + tile->w;
        tilebox.bottom = cache.buffer.full_y + tile->y;
        tilebox.top = tilebox.bottom + tile->h;

        clampbox = tilebox;
        clampbox.clamp(box);
        if (clampbox.empty())
            continue;
        if (tile == nullptr || tile->buffers == nullptr)
        {
            continue;
        }
        if (tile->buffers->is_host_data_updated() == false)
        {
            bUnfinished = true;
            continue;
        }

        float *pixels_clamp = pixels + (pixel_stride * (clampbox.bottom-box.bottom) + (clampbox.left-box.left)) * components;
        clampbox.left -= tilebox.left;
        clampbox.right -= tilebox.left;
        clampbox.bottom -= tilebox.bottom;
        clampbox.top -= tilebox.bottom;
        //assert(tile->buffers->is_host_data_updated() == true);
        bRet = (denoise_offset >= 0)
            ? tile->buffers->get_denoising_pass_rect(denoise_offset, exposure, sample, components, clampbox, pixels_clamp, pixel_stride)
            : tile->buffers->get_pass_rect(type, exposure, sample, components, clampbox, pixels_clamp, pixel_stride);
        //assert(tile->buffers->is_host_data_updated() == true);
        bUpdated = true;
    }
    if (bUpdated == false)
        return 0;
    if (bUnfinished == true)
        return 2;
    return 1;
}
//}} robobeg: 2018-03-30

//{{ robobeg: 2018-03-31
//void Session::map_neighbor_tiles__devicetask(RenderTile *tiles, Device *tile_device)
void Session::map_neighbor_tiles__devicetask(vector<RenderTile>& vecrtiles, RenderTile* rtile_center, Device *tile_device)
//}} robobeg: 2018-03-31
{
    if (tile_device->info.type == DEVICE_CPU)
    {
        assert(vecrtiles.empty() == false && tile_device != nullptr);

        int passes_stride = tile_manager.m_bufferParams__sessionthread.get_passes_size();
        int2 tile_size = m_sessionParams__sessionthread.tile_size;
        thread_scoped_lock tile_lock(tile_mutex__devicetask);

        int iNumFrames = m_sessionParams__sessionthread.denoising_temporal_radius * 2 + 1;

        assert(vecrtiles.size() == iNumFrames * 9);

        int center_idx = rtile_center->tile_index;
        assert(tile_manager.state.tiles[center_idx].state == Tile::DENOISE);
        BufferParams buffer_params = tile_manager.m_bufferParams__sessionthread;
        int4 image_region = make_int4(buffer_params.full_x, buffer_params.full_y,
            buffer_params.full_x + buffer_params.width, buffer_params.full_y + buffer_params.height);
        for (int iFrame = 0; iFrame < iNumFrames; iFrame++)
        {
            int iFrameBase = iFrame * 9;
            int idx_backup = 0;
            //{{ robobeg : 2017-10-17
            //BufferParams buffer_params = tile_manager.params;
            //}} robobeg : 2017-10-17

            //{{ robobeg: 2018-03-31
            //int     iStatus = 0;
            //float4 combined_constant;
            //}} robobeg: 2018-03-31
            vecrtiles[iFrameBase + 4].start_sample = rtile_center->start_sample;
            vecrtiles[iFrameBase + 4].num_samples = rtile_center->num_samples;
            vecrtiles[iFrameBase + 4].sample = rtile_center->sample;
            vecrtiles[iFrameBase + 4].resolution = rtile_center->resolution;
            vecrtiles[iFrameBase + 4].tile_index = rtile_center->tile_index;
            int iTileFrameIndex = tile_manager.state.tiles[center_idx].vecpDenoiseBuffers.size() - iNumFrames + iFrame;

            for (int dy = -1, i = 0; dy <= 1; dy++)
            {
                for (int dx = -1; dx <= 1; dx++, i++)
                {
                    int px = rtile_center->x + dx*tile_size.x;
                    int py = rtile_center->y + dy*tile_size.y;
                    RenderTile& rtile = vecrtiles[iFrameBase + i];

                    if (px >= image_region.x && py >= image_region.y &&
                        px < image_region.z && py < image_region.w && iTileFrameIndex >= 0)
                    {
                        int tile_index = center_idx + dy*tile_manager.state.tile_stride + dx;
                        const Tile *tile = &tile_manager.state.tiles[tile_index];
                        assert(tile->vecpDenoiseBuffers[iTileFrameIndex] != nullptr);

                        rtile.task = RenderTile::DENOISE;
                        rtile.x = tile_manager.state.buffer.full_x + tile->x;
                        rtile.y = tile_manager.state.buffer.full_y + tile->y;
                        rtile.w = tile->w;
                        rtile.h = tile->h;
                        rtile.buffers = tile->vecpDenoiseBuffers[iTileFrameIndex];
                        //rtiles[i].buffer = tile->buffers->buffer.device_pointer;
                        rtile.tile_index = tile_index;
                        rtile.buffer = (device_ptr) rtile.buffers->buffer.host_pointer;
                        //{{ robobeg: 2018-03-31
                        //tile->buffers->params.get_offset_stride(rtiles[i].offset, rtiles[i].stride);
                        rtile.buffers->get_params().get_offset_stride(rtile.offset, rtile.stride);
                        //}} robobeg: 2018-03-31
                    }
                    else
                    {
                        rtile.task = RenderTile::DENOISE;
                        rtile.buffer = (device_ptr) nullptr;
                        rtile.buffers = nullptr;
                        rtile.x = clamp(px, image_region.x, image_region.z);
                        rtile.y = clamp(py, image_region.y, image_region.w);
                        rtile.w = rtile.h = 0;
                        rtile.tile_index = -1;
                    }
                }
            }
        }
    }
    else
    {

        assert(vecrtiles.empty() == false && tile_device != nullptr);

        vector<RenderTile> vecrtiles_backup(vecrtiles);
        foreach(RenderTile& rtile, vecrtiles)
            rtile.reset();

        int passes_stride = tile_manager.m_bufferParams__sessionthread.get_passes_size();
        int2 tile_size = m_sessionParams__sessionthread.tile_size;
        thread_scoped_lock tile_lock(tile_mutex__devicetask);

        int iNumFrames = m_sessionParams__sessionthread.denoising_temporal_radius * 2 + 1;

        assert(vecrtiles.size() == iNumFrames * 9);

        int center_idx = rtile_center->tile_index;
        assert(tile_manager.state.tiles[center_idx].state == Tile::DENOISE);
        BufferParams buffer_params = tile_manager.m_bufferParams__sessionthread;
        int4 image_region = make_int4(buffer_params.full_x, buffer_params.full_y,
            buffer_params.full_x + buffer_params.width, buffer_params.full_y + buffer_params.height);
        for (int iFrame = 0; iFrame < iNumFrames; iFrame++)
        {
            int iFrameBase = iFrame * 9;
            int idx_backup = 0;
            //{{ robobeg : 2017-10-17
            //BufferParams buffer_params = tile_manager.params;
            //}} robobeg : 2017-10-17

            //{{ robobeg: 2018-03-31
            //int     iStatus = 0;
            //float4 combined_constant;
            //}} robobeg: 2018-03-31
            vecrtiles[iFrameBase + 4].start_sample = rtile_center->start_sample;
            vecrtiles[iFrameBase + 4].num_samples = rtile_center->num_samples;
            vecrtiles[iFrameBase + 4].sample = rtile_center->sample;
            vecrtiles[iFrameBase + 4].resolution = rtile_center->resolution;
            vecrtiles[iFrameBase + 4].tile_index = rtile_center->tile_index;
            int iTileFrameIndex = tile_manager.state.tiles[center_idx].vecpDenoiseBuffers.size() - iNumFrames + iFrame;

            for (int dy = -1, i = 0; dy <= 1; dy++)
            {
                for (int dx = -1; dx <= 1; dx++, i++)
                {
                    int px = rtile_center->x + dx*tile_size.x;
                    int py = rtile_center->y + dy*tile_size.y;
                    RenderTile& rtile = vecrtiles[iFrameBase + i];

                    if (px >= image_region.x && py >= image_region.y &&
                        px < image_region.z && py < image_region.w && iTileFrameIndex >= 0)
                    {
                        int tile_index = center_idx + dy*tile_manager.state.tile_stride + dx;
                        const Tile *tile = &tile_manager.state.tiles[tile_index];
                        assert(tile->vecpDenoiseBuffers[iTileFrameIndex] != nullptr);

                        rtile.task = RenderTile::DENOISE;
                        rtile.x = tile_manager.state.buffer.full_x + tile->x;
                        rtile.y = tile_manager.state.buffer.full_y + tile->y;
                        rtile.w = tile->w;
                        rtile.h = tile->h;
                        rtile.buffers = tile->vecpDenoiseBuffers[iTileFrameIndex];
                        //rtiles[i].buffer = tile->buffers->buffer.device_pointer;
                        rtile.tile_index = tile_index;

                        //{{ robobeg: 2018-03-31
                        //tile->buffers->params.get_offset_stride(rtiles[i].offset, rtiles[i].stride);
                        rtile.buffers->get_params().get_offset_stride(rtile.offset, rtile.stride);
                        //}} robobeg: 2018-03-31

                        int j = 0;
                        for (j = 0; j < 9; j++)
                        {
                            RenderTile& rbackup = vecrtiles_backup[iFrameBase + j];
                            if (rtile.x == rbackup.x && rtile.y == rbackup.y && rtile.w == rbackup.w && rtile.h == rbackup.h)
                            {
                                rtile.buffer = rbackup.buffer; rbackup.buffer = 0;
                                break;
                            }
                        }
                    }
                    else
                    {
                        rtile.task = RenderTile::DENOISE;
                        rtile.buffer = (device_ptr) nullptr;
                        rtile.buffers = nullptr;
                        rtile.x = clamp(px, image_region.x, image_region.z);
                        rtile.y = clamp(py, image_region.y, image_region.w);
                        rtile.w = rtile.h = 0;
                        rtile.tile_index = -1;
                    }
                }
            }

            for (int dy = -1, i = 0; dy <= 1; dy++)
            {
                for (int dx = -1; dx <= 1; dx++, i++)
                {
                    RenderTile& rtile = vecrtiles[iFrameBase + i];
                    if (rtile.buffer == 0)
                    {
                        for (; idx_backup < 9; idx_backup++)
                        {
                            RenderTile& rbackup = vecrtiles_backup[iFrameBase + idx_backup];
                            if (rbackup.buffer)
                            {
                                rtile.buffer = rbackup.buffer;
                                rbackup.buffer = 0;
                                if (rtile.buffers != nullptr && rtile.w != 0 && rtile.h != 0)
                                {
                                    device_memory mem(tile_device, "", MEM_READ_WRITE);
                                    mem.data_elements = 1;
                                    mem.data_size = mem.data_width = tile_size.x * tile_size.y * passes_stride;
                                    mem.data_height = 0;
                                    mem.data_depth = 0;
                                    mem.data_type = TYPE_FLOAT;
                                    mem.device_pointer = rtile.buffer;
                                    mem.device_size = mem.data_size * sizeof(float);
                                    mem.host_pointer = rtile.buffers->buffer.host_pointer;
                                    mem.device_copy_to(0, rtile.buffers->get_width() * passes_stride, rtile.buffers->get_height(), sizeof(float));
                                }
                                break;
                            }
                        }
                        if (idx_backup >= 9)
                        {
                            device_memory mem(tile_device, "", MEM_READ_WRITE);
                            mem.data_elements = 1;
                            mem.data_size = mem.data_width = tile_size.x * tile_size.y * passes_stride;
                            mem.data_height = 0;
                            mem.data_depth = 0;
                            mem.data_type = TYPE_FLOAT;
                            if (rtile.buffers != nullptr && rtile.w != 0 && rtile.h != 0)
                            {
                                mem.host_pointer = rtile.buffers->buffer.host_pointer;
                                mem.device_copy_to(0, rtile.buffers->get_width() * passes_stride, rtile.buffers->get_height(), sizeof(float));
                            }
                            else
                            {
                                mem.device_alloc();
                            }
                            rtile.buffer = mem.device_pointer;
                        }
                    }

                }
            }

            //assert(rtiles[4].buffers);
            //{{ robobeg: 2018-03-31
            //if (iStatus == 1)
            //    return false;
            //}} robobeg: 2018-03-31

            //device->map_neighbor_tiles(tile_device, tiles);
            //{{ robobeg: 2018-03-31
            //return true;
            //}} robobeg: 2018-03-31

            for (; idx_backup < 9; idx_backup++)
            {
                RenderTile& rbackup = vecrtiles_backup[iFrameBase + idx_backup];
                if (rbackup.buffer == 0)
                    continue;
                device_memory mem(tile_device, "", MEM_READ_WRITE);
                mem.data_elements = 1;
                mem.data_size = mem.data_width = tile_size.x * tile_size.y * passes_stride;
                mem.data_height = 0;
                mem.data_depth = 0;
                mem.data_type = TYPE_FLOAT;
                mem.device = tile_device;
                mem.device_pointer = rbackup.buffer;
                mem.device_size = mem.data_size * sizeof(float);
                tile_device->mem_free(mem);
                rbackup.reset();
            }
        }
    }
}

void Session::unmap_neighbor_tiles__devicetask(vector<RenderTile>& vecrtiles, Device *tile_device)
{
    assert(vecrtiles.empty() == false && tile_device != nullptr);

    if (tile_device->info.type == DEVICE_CPU)
    {
    }
    else
    {

        int passes_stride = tile_manager.m_bufferParams__sessionthread.get_passes_size();
        int2 tile_size = m_sessionParams__sessionthread.tile_size;

        thread_scoped_lock tile_lock(tile_mutex__devicetask);

        foreach(RenderTile& rtile, vecrtiles)
        {
            if (rtile.buffer == 0)
                continue;

            device_memory mem(tile_device, "", MEM_READ_WRITE);
            mem.data_elements = 1;
            mem.data_size = mem.data_width = tile_size.x * tile_size.y * passes_stride;
            mem.data_height = 0;
            mem.data_depth = 0;
            mem.data_type = TYPE_FLOAT;
            mem.device = tile_device;
            mem.device_pointer = rtile.buffer;
            mem.device_size = mem.data_size * sizeof(float);
            tile_device->mem_free(mem);
            rtile.reset();

        }
    }
}

//{{ robobeg: 2018-05-25
//void Session::unmap_neighbor_tiles__devicetask(RenderTile *tiles, Device *tile_device)
//{
//    thread_scoped_lock tile_lock(tile_mutex__devicetask);
//	device->unmap_neighbor_tiles(tile_device, tiles);
//}
//}} robobeg: 2018-05-25

void Session::_run_cpu__sessionthread()
{
	bool tiles_written = false;

	last_update_time = time_dt();

//{{ robobeg : 2017-10-17
	{
		/* reset once to start */
        thread_scoped_lock reset_lock(m_delayed_reset__mutex.mutex);
//{{ robobeg: 2018-05-29
        DelayedReset::EResetType eType = m_delayed_reset__mutex.eResetType;
        if (eType != DelayedReset::RESET_NONE)
        {
		    thread_scoped_lock buffers_lock(buffers_mutex);
    #ifdef WITH_CYCLES_OPENGL
		    thread_scoped_lock display_lock(display_mutex);
    #endif WITH_CYCLES_OPENGL

            //reset__sessionthread(m_delayed_reset__mutex.params, m_delayed_reset__mutex.samples);
            _reset__sessionthread(m_delayed_reset__mutex.params, m_delayed_reset__mutex.samples, eType == DelayedReset::RESET_FRAME );
            //m_delayed_reset__mutex.do_reset = false;
            m_delayed_reset__mutex.eResetType = DelayedReset::RESET_NONE;
        }
//}} robobeg: 2018-05-29
	}
//}} robobeg : 2017-10-17

	while(!m_progress.get_cancel()) {
		/* advance to next tile */
        bool no_tiles = !tile_manager.next__sessionthread();
		bool need_tonemap = false;

		if(m_sessionParams__sessionthread.background) {
			/* if no work left and in background mode, we can stop immediately */
			if(no_tiles)
            {
				//m_progress.set_status("Finished");
				break;
			}
		}
		else {
			/* if in interactive mode, and we are either paused or done for now,
			 * wait for pause condition notify to wake up again */
			thread_scoped_lock pause_lock(pause_mutex);

            bool pause = m_eStatus__atomic.load() == STATUS_PAUSED;

//{{ robobeg: 2018-05-29
            //if (!pause && m_delayed_reset__mutex.do_reset)
            bool bReset = false;
            if (!pause && m_delayed_reset__mutex.eResetType != DelayedReset::RESET_NONE )

			{
				/* reset once to start */
                thread_scoped_lock reset_lock(m_delayed_reset__mutex.mutex);
                DelayedReset::EResetType eResetType = m_delayed_reset__mutex.eResetType;
                if (eResetType != DelayedReset::RESET_NONE)
                {
                    thread_scoped_lock buffers_lock(buffers_mutex);
#ifdef WITH_CYCLES_OPENGL
                    thread_scoped_lock display_lock(display_mutex);
#endif WITH_CYCLES_OPENGL

                    //reset__sessionthread(m_delayed_reset__mutex.params, m_delayed_reset__mutex.samples);
                    _reset__sessionthread(m_delayed_reset__mutex.params, m_delayed_reset__mutex.samples, eResetType == DelayedReset::RESET_FRAME);
                    //m_delayed_reset__mutex.do_reset = false;
                    m_delayed_reset__mutex.eResetType = DelayedReset::RESET_NONE;
                    bReset = true;
                }
			}
			//else
            if ( bReset == false )
//}} robobeg: 2018-05-29
            {
			    if(pause || no_tiles) {
                    _update_status_time__sessionthread(pause, no_tiles);

				    while(1) {
					    scoped_timer pause_timer;
					    pause_cond.wait(pause_lock);
                        bool pause = m_eStatus__atomic.load() == STATUS_PAUSED;
					    if(pause) {
						    m_progress.add_skip_time(pause_timer, m_sessionParams__sessionthread.background);
					    }

                        _update_status_time__sessionthread(pause, no_tiles);
					    m_progress.set_update();

                        pause = m_eStatus__atomic.load() == STATUS_PAUSED;
					    if(!pause)
						    break;
				    }
			    }
            }

			if(m_progress.get_cancel())
				break;
		}

		if(!no_tiles) {
			/* buffers mutex is locked entirely while rendering each
			 * sample, and released/reacquired on each iteration to allow
			 * reset and draw in between */
			thread_scoped_lock buffers_lock(buffers_mutex);

			/* update scene */
			scoped_timer update_timer;
            update_scene__sessionthread();
			m_progress.add_skip_time(update_timer, m_sessionParams__sessionthread.background);

			if(!device->error_message().empty())
				m_progress.set_error(device->error_message());

			if(m_progress.get_cancel())
				break;

			/* update status and timing */
            _update_status_time__sessionthread();

			/* render */
            _render__sessionthread();

			/* update status and timing */
            _update_status_time__sessionthread();

			if(!m_sessionParams__sessionthread.background)
				need_tonemap = true;

			if(!device->error_message().empty())
				m_progress.set_error(device->error_message());
		}

//{{ robobeg : 2017-10-23
		//device->task_wait();
        //bool bCanceled = false;
        //while (!bCanceled && device->task_try_wait() == true
        //    || bCanceled && device->task_try_cancel() == false)
        //{
        //    if (device->have_error() == true
        //        || m_progress.get_cancel() == true)
        //        bCanceled = true;

        //    boost::this_thread::sleep_for(boost::chrono::milliseconds(500));
        //}
        device->task_wait(false);
//}} robobeg : 2017-10-23

//{{ robobeg: 2018-05-29
		{
            bool bReset = false;
            if (m_delayed_reset__mutex.eResetType != DelayedReset::RESET_NONE)
            {
                //{{ robobeg : 2017-10-17
                thread_scoped_lock reset_lock(m_delayed_reset__mutex.mutex);
                //}} robobeg : 2017-10-17
                DelayedReset::EResetType eResetType = m_delayed_reset__mutex.eResetType;
                if ( eResetType != DelayedReset::RESET_NONE )
                {
                    thread_scoped_lock buffers_lock(buffers_mutex);
#ifdef WITH_CYCLES_OPENGL
                    thread_scoped_lock display_lock(display_mutex);
#endif WITH_CYCLES_OPENGL

                    //{{ robobeg : 2017-10-17
                    //if (m_delayed_reset__mutex.do_reset)
                    //{
                        /* reset rendering if request from main thread */
                    //reset__sessionthread(m_delayed_reset__mutex.params, m_delayed_reset__mutex.samples);
                    _reset__sessionthread(m_delayed_reset__mutex.params, m_delayed_reset__mutex.samples, eResetType == DelayedReset::RESET_FRAME);
                    //m_delayed_reset__mutex.do_reset = false;
                    m_delayed_reset__mutex.eResetType = DelayedReset::RESET_NONE;
                    //}
                    bReset = true;
                }
            }
			//else 
#ifdef WITH_CYCLES_OPENGL
            if( bReset == false && need_tonemap) 
            {
                thread_scoped_lock buffers_lock(buffers_mutex);
                thread_scoped_lock display_lock(display_mutex);

				/* tonemap only if we do not reset, we don't we don't
				 * want to show the result of an incomplete sample */

                _tonemap__sessionthread(tile_manager.state.sample);
			}
#endif WITH_CYCLES_OPENGL

			if(!device->error_message().empty())
				m_progress.set_error(device->error_message());

            tiles_written = update_progressive_refine__sessionthread(m_progress.get_cancel());
		}
//}} robobeg: 2018-05-29

		m_progress.set_update();
	}

//{{ robobeg : 2017-10-18
    if (m_progress.get_cancel())
    {
        _update_status_time__sessionthread(false, true);
        m_progress.set_status("Canceled ", m_progress.get_cancel_message());
        m_eStatus__atomic.store(STATUS_CANCELED);
    }
    else
    {
        _update_status_time__sessionthread(false, true);
        m_progress.set_status("Finished ");
        m_eStatus__atomic.store(STATUS_FINISHED);
    }
//}} robobeg : 2017-10-18

	if(!tiles_written)
        update_progressive_refine__sessionthread(true);
}

DeviceRequestedFeatures Session::get_requested_device_features()
{
	/* TODO(sergey): Consider moving this to the Scene level. */
	DeviceRequestedFeatures requested_features;
	requested_features.experimental = m_sessionParams__main.experimental;

	scene->shader_manager->get_requested_features(
	        scene,
	        &requested_features);
	if(!m_sessionParams__main.background) {
		/* Avoid too much re-compilations for viewport render. */
		requested_features.max_nodes_group = NODE_GROUP_LEVEL_MAX;
		requested_features.nodes_features = NODE_FEATURE_ALL;
	}

	/* This features are not being tweaked as often as shaders,
	 * so could be done selective magic for the viewport as well.
	 */
	requested_features.use_hair = false;
	requested_features.use_object_motion = false;
	requested_features.use_camera_motion = scene->camera->use_motion();
	foreach(Object *object, scene->objects) {
		Mesh *mesh = object->mesh;
		if(mesh->num_curves()) {
			requested_features.use_hair = true;
		}
		requested_features.use_object_motion |= object->use_motion() | mesh->use_motion_blur;
		requested_features.use_camera_motion |= mesh->use_motion_blur;
#ifdef WITH_OPENSUBDIV
		if(mesh->subdivision_type != Mesh::SUBDIVISION_NONE) {
			requested_features.use_patch_evaluation = true;
		}
#endif
		if(object->is_shadow_catcher) {
			requested_features.use_shadow_tricks = true;
		}
	}

//{{ robobeg: 2018-01-19, SHADER_SIMPLIFICATION
	//BakeManager *bake_manager = scene->bake_manager;
	//requested_features.use_baking = bake_manager->get_baking();
//}} robobeg: 2018 - 01 - 19, SHADER_SIMPLIFICATION
	requested_features.use_integrator_branched = (scene->integrator->method == Integrator::BRANCHED_PATH);
	requested_features.use_denoising = m_sessionParams__main.use_denoising;

	return requested_features;
}

void Session::load_kernels(bool lock_scene)
{
	thread_scoped_lock scene_lock;
	if(lock_scene) {
		scene_lock = thread_scoped_lock(scene->mutex);
	}

	DeviceRequestedFeatures requested_features = get_requested_device_features();

	if(!kernels_loaded || loaded_kernel_features.modified(requested_features)) {
		m_progress.set_status("Loading render kernels (may take a few minutes the first time)");

		scoped_timer timer;

		VLOG(2) << "Requested features:\n" << requested_features;
        std::string strWarning;

        if (device->load_kernels(requested_features) == false )
        {
			string message = device->error_message();
			if(message.empty())
				message = "Failed loading render kernel, see console for errors";

			m_progress.set_error(message);
			m_progress.set_status("Error", message);
			m_progress.set_update();
			return;
		}

		m_progress.add_skip_time(timer, false);
		VLOG(1) << "Total time spent loading kernels: " << time_dt() - timer.get_start();

		kernels_loaded = true;
		loaded_kernel_features = requested_features;
	}
}

//{{ robobeg : 2017-10-18
//void Session::run()
void Session::_run__sessionthread()
//}} robobeg : 2017-10-18
{
	/* load kernels */
	load_kernels();
    if (m_progress.get_cancel())
    {
        _update_status_time__sessionthread(false, true);
        m_progress.set_status("Canceled ", m_progress.get_cancel_message());
        m_eStatus__atomic.store(STATUS_CANCELED);
    }
    else
    {
    //{{ robobeg: 2018-05-24
        {
            thread_scoped_lock tile_lock(tile_mutex__devicetask);
            m_eRenderState__tile_mutex = RenderTile::PATH_TRACE;
            m_iNumProcessingTiles__tile_mutex = 0;
        }
    //}} robobeg: 2018-05-24

	    /* session thread loop */
	    m_progress.set_status("Waiting for render to start");

	    /* run */
        {
		    /* reset number of rendered samples */
		    m_progress.reset_sample();

		    //if(device_use_gl)
      //          _run_gpu__sessionthread();
		    //else
                _run_cpu__sessionthread();
	    }

        /* progress update */
        if (!m_progress.get_cancel())
            m_progress.set_update();
    }
}

#ifdef WITH_CYCLES_OPENGL
bool Session::draw(const BufferParams& buffer_params, const DeviceDrawParams &draw_params)
{
	//if(device_use_gl)
	//	return draw_gpu(buffer_params, draw_params);
	//else
		return draw_cpu(buffer_params, draw_params);
}
#endif WITH_CYCLES_OPENGL


//{{ robobeg: 2018-05-29
//void Session::reset__sessionthread(const BufferParams& buffer_params, int samples)
void Session::_reset__sessionthread(const BufferParams& buffer_params, int samples, bool bNextFrame)
//}} robobeg: 2018-05-29
{
//{{ robobeg: 2018-05-29
    //if (buffers && buffer_params.modified(tile_manager.m_bufferParams__sessionthread))
    if (bNextFrame == false && buffers && buffer_params.modified(tile_manager.m_bufferParams__sessionthread))
//}} robobeg: 2018-05-29
    {
		//gpu_draw_ready = false;
		buffers->reset(buffer_params);
#ifdef WITH_CYCLES_OPENGL
		if(display) {
			display->reset(buffer_params);
		}
#endif WITH_CYCLES_OPENGL
	}

//{{ robobeg: 2018-05-28
	//m_bufferParams__sessionthread = buffer_params;
    //tile_manager.m_bufferParams__sessionthread = buffer_params;
//}} robobeg: 2018-05-28
    m_sessionParams__sessionthread.samples = samples;
//{{ robobeg: 2018-05-29
    //tile_manager.reset__sessionthread(buffer_params, samples);
    if (bNextFrame == false)
        tile_manager.reset__sessionthread(buffer_params, samples);
    else
        tile_manager.reset_for_next_frame__sessionthread(samples);
//}} robobeg: 2018-05-29
	m_progress.reset_sample();

	bool show_progress = m_sessionParams__sessionthread.background || tile_manager.get_num_effective_samples() != INT_MAX;
	m_progress.set_total_pixel_samples(show_progress? tile_manager.state.total_pixel_samples : 0);
//{{ robobeg: 2018-06-25
    m_progress.set_total_denoise_samples(show_progress ? tile_manager.state.total_denoise_samples : 0);
//}} robobeg: 2018-06-25

//{{ robobeg: 2018-06-25
	//if(!m_sessionParams__sessionthread.background)
	//	m_progress.set_start_time();
    m_progress.set_start_time();
//}} robobeg: 2018-06-25
	m_progress.set_render_start_time();
}


//{{ robobeg : 2017-10-16
void	Session::set_session_params_denoise( bool use_denoising, ColorWeightingType eColorWeighting, int radius, int final_radius,
//{{ robobeg: 2018-05-28
    int temporal_radius, int final_temporal_radius, float temporal_factor,
//}} robobeg: 2018-05-28
    float strength, float clean_strength, float ao_strength, float feature_strength, 
    float etc_strength, 
#ifdef __DENOISING_ENHANCE_DOF__
    float dof_radius, float clean_dof_radius, float ao_dof_radius, float etc_dof_radius,
#endif __DENOISING_ENHANCE_DOF__
    bool relative_pca,
    //, float minmax_radius
    float clamp_difference, float clean_clamp_difference, float ao_clamp_difference, float feature_clamp_difference,
    float denoising_roughness_threshold)
{
	_cancel_existing_session_thread();

    radius = max(radius, 0);
    final_radius = clamp(final_radius, 0, radius);
    temporal_radius = max(temporal_radius, 0);
    final_temporal_radius = clamp(final_temporal_radius, 0, temporal_radius);

    tile_manager.schedule_denoising = use_denoising;
//{{ robobeg: 2018-05-28
    tile_manager.denoising_temporal_radius = temporal_radius;
    tile_manager.denoising_final_temporal_radius = final_temporal_radius;
//}} robobeg: 2018-05-28
//{{ robobeg: 2018-05-28

    //if (use_denoising)
    //{
    //    tile_manager.preserve_tile_device = true;
    //}

    m_sessionParams__sessionthread.use_denoising = m_sessionParams__main.use_denoising = use_denoising;
    m_sessionParams__sessionthread.denoising_color_weighting = m_sessionParams__main.denoising_color_weighting = eColorWeighting;
    m_sessionParams__sessionthread.denoising_radius = m_sessionParams__main.denoising_radius = radius;
//{{ robobeg: 2018-05-28
    m_sessionParams__sessionthread.denoising_final_radius = m_sessionParams__main.denoising_final_radius = final_radius;
    m_sessionParams__sessionthread.denoising_temporal_radius = m_sessionParams__main.denoising_temporal_radius = temporal_radius;
    m_sessionParams__sessionthread.denoising_final_temporal_radius = m_sessionParams__main.denoising_final_temporal_radius = final_temporal_radius;
    m_sessionParams__sessionthread.denoising_temporal_factor = m_sessionParams__main.denoising_temporal_factor = temporal_factor;
//}] robobeg: 2018-05-28
    m_sessionParams__sessionthread.denoising_strength = m_sessionParams__main.denoising_strength = strength;
    m_sessionParams__sessionthread.denoising_clean_strength = m_sessionParams__main.denoising_clean_strength = clean_strength;
    m_sessionParams__sessionthread.denoising_ao_strength = m_sessionParams__main.denoising_ao_strength = ao_strength;
    m_sessionParams__sessionthread.denoising_feature_strength = m_sessionParams__main.denoising_feature_strength = feature_strength;
    m_sessionParams__sessionthread.denoising_etc_strength = m_sessionParams__main.denoising_etc_strength = etc_strength;
#ifdef __DENOISING_ENHANCE_DOF__
    m_sessionParams__sessionthread.denoising_dof_radius = m_sessionParams__main.denoising_dof_radius = dof_radius;
    m_sessionParams__sessionthread.denoising_clean_dof_radius = m_sessionParams__main.denoising_clean_dof_radius = clean_dof_radius;
    m_sessionParams__sessionthread.denoising_ao_dof_radius = m_sessionParams__main.denoising_ao_dof_radius = ao_dof_radius;
    m_sessionParams__sessionthread.denoising_etc_dof_radius = m_sessionParams__main.denoising_etc_dof_radius = etc_dof_radius;
#endif __DENOISING_ENHANCE_DOF__
    m_sessionParams__sessionthread.denoising_relative_pca = m_sessionParams__main.denoising_relative_pca = relative_pca;
    m_sessionParams__sessionthread.denoising_clamp_difference = m_sessionParams__main.denoising_clamp_difference = clamp_difference;
    m_sessionParams__sessionthread.denoising_clean_clamp_difference = m_sessionParams__main.denoising_clean_clamp_difference = clean_clamp_difference;
    m_sessionParams__sessionthread.denoising_ao_clamp_difference = m_sessionParams__main.denoising_ao_clamp_difference = ao_clamp_difference;
    m_sessionParams__sessionthread.denoising_feature_clamp_difference = m_sessionParams__main.denoising_feature_clamp_difference = feature_clamp_difference;
    //m_sessionParams__sessionthread.denoising_minmax_radius = m_sessionParams__main.denoising_minmax_radius = minmax_radius;
    //m_sessionParams__sessionthread.denoising_double = m_sessionParams__main.denoising_double = use_double;

    m_sessionParams__sessionthread.denoising_roughness_threshold = m_sessionParams__main.denoising_roughness_threshold = denoising_roughness_threshold;

}
//}} robobeg : 2017-10-16


//{{ robobeg: 2018-05-29
//void Session::reset(const BufferParams& buffer_params, int samples)
void Session::reset(const BufferParams& buffer_params, int samples, bool bMoveFrame)
//}} robobeg: 2018-05-29
{
//{{ robobeg : 2017-10-16
	//_cancel_existing_session_thread();
//}} robobeg : 2017-10-16

	//if(device_use_gl)
	//	reset_gpu(buffer_params, samples);
	//else
//{{ robobeg: 2018-05-29
	//_reset_cpu(buffer_params, samples);
    _reset_cpu(buffer_params, samples, bMoveFrame);
//}} robobeg: 2018-05-29
}


//{{ robobeg : 2017-10-16
//void Session::set_samples(int samples)
//{
//	if(samples != params.samples) {
//		params.samples = samples;
//		tile_manager.set_samples(samples);
//
//		{
//			thread_scoped_lock pause_lock(pause_mutex);
//		}
//		pause_cond.notify_all();
//	}
//}
//}} robobeg : 2017-10-16

void Session::set_pause(bool pause_)
{
	bool notify = false;

//{{ robobeg : 2017-10-18
	//{
	//	thread_scoped_lock pause_lock(pause_mutex);

	//	if(pause != pause_) {
	//		pause = pause_;
	//		notify = true;
	//	}
	//}
    {
        thread_scoped_lock pause_lock(pause_mutex);

        if (pause_ == false)
        {
            EStatus eStatus = STATUS_PAUSED;
            notify = m_eStatus__atomic.compare_exchange_strong(eStatus, STATUS_IN_PROGRESS);
        }
        else
        {
            EStatus eStatus = STATUS_IN_PROGRESS;
            notify = m_eStatus__atomic.compare_exchange_strong(eStatus, STATUS_PAUSED);
        }
    }
//}} robobeg : 2017-10-18

	if(notify)
		pause_cond.notify_all();
}

void Session::wait()
{
    if (session_thread)
    {
	    session_thread->join();
	    delete session_thread;

	    session_thread = NULL;
    }
}

void Session::update_scene__sessionthread()
{
	thread_scoped_lock scene_lock(scene->mutex);

	/* update camera if dimensions changed for progressive render. the camera
	 * knows nothing about progressive or cropped rendering, it just gets the
	 * image dimensions passed in */
	Camera *cam = scene->camera;
	int width = tile_manager.state.buffer.full_width;
	int height = tile_manager.state.buffer.full_height;
	int resolution = tile_manager.state.resolution_divider;

	if(width != cam->width || height != cam->height) {
		cam->width = width;
		cam->height = height;
		cam->resolution = resolution;
		cam->tag_update();
	}

	/* number of samples is needed by multi jittered
	 * sampling pattern and by baking */
	Integrator *integrator = scene->integrator;
//{{ robobeg: 2018-01-19, SHADER_SIMPLIFICATION
	//BakeManager *bake_manager = scene->bake_manager;
//}} robobeg: 2018-01-19, SHADER_SIMPLIFICATION

	if(integrator->sampling_pattern == SAMPLING_PATTERN_CMJ 
//{{ robobeg: 2018-01-19, SHADER_SIMPLIFICATION
        //|| bake_manager->get_baking()
//}} robobeg: 2018-01-19, SHADER_SIMPLIFICATION
        )
	{
		int aa_samples = tile_manager.num_samples;

		if(aa_samples != integrator->aa_samples) {
			integrator->aa_samples = aa_samples;
			integrator->tag_update(scene);
		}
	}

	/* update scene */
	if(scene->need_update()) 
    {
		load_kernels(false);

		/* Update max_closures. */
		KernelIntegrator *kintegrator = &scene->dscene.data.integrator;
        if (m_sessionParams__sessionthread.background) {
			kintegrator->max_closures = get_max_closure_count();
		}
		else {
			/* Currently viewport render is faster with higher max_closures, needs investigating. */
			kintegrator->max_closures = 64;
		}

		m_progress.set_status("Updating Scene");
        MEM_GUARDED_CALL(&m_progress, scene->device_update, device, m_progress);
	}
}

static int numDigits(int number)
{
    int digits = 0;
    if (number <= 0) digits = 1;
    else
    {
        while (number)
        {
            number /= 10;
            digits++;
        }
    }
    return digits;
}

//{{ robobeg: 2018-01-12
//void Session::_update_status_time__sessionthread(bool show_pause, bool show_done)
void Session::_update_status_time__sessionthread(bool show_pause, bool show_done, int x, int y)
//}} robobeg: 2018-01-12
{
	int progressive_sample = tile_manager.state.sample;
	int num_samples = tile_manager.get_num_effective_samples();

	int tile = m_progress.get_rendered_tiles();
	int num_tiles = tile_manager.state.num_tiles;

	/* update status */
	string status, substatus;

	if(!m_sessionParams__sessionthread.progressive) 
    {
//{{ robobeg: 2018-01-22
        //const bool is_cpu = m_sessionParams__sessionthread.device.type == DEVICE_CPU;
//        const bool is_cpu = device->info.type == DEVICE_CPU;
////}} robobeg: 2018-01-22
//		const bool rendering_finished = (tile == num_tiles);
//		const bool is_last_tile = (tile + 1) == num_tiles;

//{{ robobeg: 2018-01-12
        //if ( x >= 0 && y >= 0 )
        //    substatus = string_printf("Rendered (%d,%d) %d/%d Tiles", x, y, tile, num_tiles);
        //else
        //if (!rendering_finished && (device->show_samples() || (is_cpu && is_last_tile))) {
        //    /* Some devices automatically support showing the sample number:
        //    * - CUDADevice
        //    * - OpenCLDevice when using the megakernel (the split kernel renders multiple
        //    *   samples at the same time, so the current sample isn't really defined)
        //    * - CPUDevice when using one thread
        //    * For these devices, the current sample is always shown.
        //    *
        //    * The other option is when the last tile is currently being rendered by the CPU.
        //    */
        //    substatus += string_printf("    Samples %*d/%d,", numDigits(num_samples), m_progress.get_current_sample(), num_samples);
        //}

        // reading is safe
        switch (m_eRenderState__tile_mutex)
        {
        case RenderTile::PATH_TRACE:
            status = "Rendering";
            break;
        case RenderTile::DENOISE:
            status = "Filtering";
            break;
        default:
            status = "Rendered ";
            break;
        }

        int tile_width = numDigits(num_tiles);
        substatus = string_printf("Tiles Total %d/Rendered %*d", num_tiles, tile_width, tile);

        if (m_sessionParams__sessionthread.use_denoising) {
            substatus += string_printf("/Filtered %*d", tile_width, m_progress.get_denoised_tiles());
		}
	}
	else if(tile_manager.num_samples == INT_MAX)
    {
        status = "Rendering";
        substatus = string_printf("Sample %d", progressive_sample + 1);
    }
    else
    {
        status = "Rendering";
        substatus = string_printf("Sample %d/%d",
            progressive_sample + 1,
            num_samples);
    }
	
	if(show_pause) {
		status = "Paused   ";
	}
	else if(show_done) {
		status = "Done     ";
		m_progress.set_end_time(); /* Save end time so that further calls to get_time are accurate. */
	}

	m_progress.set_status(status, substatus);
}

void Session::_render__sessionthread()
{
    /* Clear buffers. */
	//if(buffers && tile_manager.state.sample == tile_manager.range_start_sample) {
    if(buffers && tile_manager.state.sample == 0) {	
           buffers->zero();
	}

	/* Add path trace task. */
	DeviceTask task(DeviceTask::RENDER);
	
//{{ robobeg : 2017-10-18
	//task.get_num_tiles = function_bind(&Session::get_num_tiles, this, _1);
//}} robobeg : 2017-10-18
	task.acquire_tile = function_bind(&Session::acquire_tile__devicetask, this, _1, _2);
    task.release_tile = function_bind(&Session::release_tile__devicetask, this, _1);
//{{ robobeg: 2018-05-25
    //task.map_neighbor_tiles = function_bind(&Session::map_neighbor_tiles__devicetask, this, _1, _2);
    task.map_neighbor_tiles = function_bind(&Session::map_neighbor_tiles__devicetask, this, _1, _2, _3);
	task.unmap_neighbor_tiles = function_bind(&Session::unmap_neighbor_tiles__devicetask, this, _1, _2);
//}} robobeg: 2018-05-25
//{{ robobeg : 2017-10-18
	//task.get_cancel = function_bind(&Progress::get_cancel, &this->m_progress);
    task.get_cancel = function_bind(&Session::_get_cancel__devicetask, this);
//}} robobeg : 2017-10-18
	task.update_tile_sample = function_bind(&Session::update_tile_sample__devicetask, this, _1);
//{{ robobeg: 2018-06-25
	//task.update_progress_sample = function_bind(&Progress::add_samples, &this->m_progress, _1, _2);
    task.update_progress_sample = function_bind(&Progress::add_samples, &this->m_progress, _1, _2, _3);
//}} robobeg: 2018-06-25
	task.need_finish_queue = m_sessionParams__sessionthread.progressive_refine;
//{{ robobeg: 2018-03-14, LIGHT_ROUND_ROBIN_SAMPLING
	//task.integrator_branched = scene->integrator->method == Integrator::BRANCHED_PATH;
//}} robobeg: 2018-03-14, LIGHT_ROUND_ROBIN_SAMPLING
    task.requested_tile_size = m_sessionParams__sessionthread.tile_size;
//{{ robobeg : 2017-10-17
	//task.passes_size = tile_manager.params.get_passes_size();
//{{ robobeg: 2018-05-28
    //task.passes_size = m_bufferParams__sessionthread.get_passes_size();
    task.passes_size = tile_manager.m_bufferParams__sessionthread.get_passes_size();
//}} robobeg: 2018-05-28
//}} robobeg : 2017-10-17
//{{ robobeg : 2017-10-25
    task.w = m_sessionParams__sessionthread.tile_size.x;
    task.h = m_sessionParams__sessionthread.tile_size.y;
//}} robobeg : 2017-10-25
    if (m_sessionParams__sessionthread.use_denoising) {
        task.denoising_color_weighting = m_sessionParams__sessionthread.denoising_color_weighting;
        task.denoising_radius = m_sessionParams__sessionthread.denoising_radius;
//{{ robobeg: 2018-05-28
        task.denoising_final_radius = m_sessionParams__sessionthread.denoising_final_radius;
        task.denoising_temporal_radius = m_sessionParams__sessionthread.denoising_temporal_radius;
        task.denoising_final_temporal_radius = m_sessionParams__sessionthread.denoising_final_temporal_radius;
        task.denoising_temporal_factor = m_sessionParams__sessionthread.denoising_temporal_factor;
//}} robobeg: 2018-05-28
//{{ robobeg: 2018-03-13
        //task.denoising_clean_strength = m_sessionParams__sessionthread.denoising_minmax_radius;
//}} robobeg: 2018-03-13
        task.denoising_strength = m_sessionParams__sessionthread.denoising_strength;
        task.denoising_clean_strength = m_sessionParams__sessionthread.denoising_clean_strength;
        task.denoising_ao_strength = m_sessionParams__sessionthread.denoising_ao_strength;
        task.denoising_feature_strength = m_sessionParams__sessionthread.denoising_feature_strength;
        //task.denoising_shadow_strength = m_sessionParams__sessionthread.denoising_shadow_strength;
        task.denoising_etc_strength = m_sessionParams__sessionthread.denoising_etc_strength;
#ifdef __DENOISING_ENHANCE_DOF__
        task.denoising_dof_radius = m_sessionParams__sessionthread.denoising_dof_radius;
        task.denoising_clean_dof_radius = m_sessionParams__sessionthread.denoising_clean_dof_radius;
        task.denoising_ao_dof_radius = m_sessionParams__sessionthread.denoising_ao_dof_radius;
        task.denoising_etc_dof_radius = m_sessionParams__sessionthread.denoising_etc_dof_radius;
#endif __DENOISING_ENHANCE_DOF__
        task.denoising_relative_pca = m_sessionParams__sessionthread.denoising_relative_pca;
        task.denoising_clamp_difference = m_sessionParams__sessionthread.denoising_clamp_difference;
        task.denoising_clean_clamp_difference = m_sessionParams__sessionthread.denoising_clean_clamp_difference;
        task.denoising_ao_clamp_difference = m_sessionParams__sessionthread.denoising_ao_clamp_difference;
        task.denoising_feature_clamp_difference = m_sessionParams__sessionthread.denoising_feature_clamp_difference;
        //task.denoising_double = m_sessionParams__sessionthread.denoising_double;
//}} robobeg: 2018-01-12
		assert(!scene->film->need_update);
		task.pass_stride = scene->film->pass_stride;
		task.pass_denoising_data = scene->film->denoising_data_offset;
		//task.pass_denoising_clean = scene->film->denoising_clean_offset;
//{{ robobeg: 2018-01-15
        task.denoising_flags = scene->film->denoising_flags;
//}} robobeg: 2018-01-15
        if ((task.denoising_flags&DENOISING_AO))
//{{ robobeg: 2018-05-28
            //task.denoising_ao_offset = m_bufferParams__sessionthread.get_pass_offset(PASS_AO);
            task.denoising_ao_offset = tile_manager.m_bufferParams__sessionthread.get_pass_offset(PASS_AO);
//}} robobeg: 2018-05-28
        else
            task.denoising_ao_offset = 0;

        scene->film->denoising_roughness_threshold = m_sessionParams__sessionthread.denoising_roughness_threshold;
        scene->film->tag_update(scene);
	}
//{{ robobeg: 2018-04-01
    task.subtask = false;
    //task.keep_tile_buffers = m_sessionParams__sessionthread.keep_tile_buffers;
    task.benchmark = m_sessionParams__sessionthread.benchmark_mode;
    task.device_occupation = 1 << (clamp(m_sessionParams__sessionthread.device_occupation_level, 0, 8));
    task.update_frame = m_iUpdateFrame__sessionthread;
//}} robobeg: 2018-04-01

	device->task_add(task);
}

#ifdef WITH_CYCLES_OPENGL
void Session::_tonemap__sessionthread(int sample)
{
	/* add tonemap task */
	DeviceTask task(DeviceTask::FILM_CONVERT);

	task.x = tile_manager.state.buffer.full_x;
	task.y = tile_manager.state.buffer.full_y;
	task.w = tile_manager.state.buffer.width;
	task.h = tile_manager.state.buffer.height;
	task.rgba_byte = display->rgba_byte.device_pointer;
	task.rgba_half = display->rgba_half.device_pointer;
	task.buffer = buffers->buffer.device_pointer;
	task.sample = sample;
	tile_manager.state.buffer.get_offset_stride(task.offset, task.stride);

	if(task.w > 0 && task.h > 0)
    {
		device->task_add(task);
//{{ robobeg : 2017-10-23
        //device->task_wait();
        device->task_wait(false);
//}} robobeg : 2017-10-23

		/* set display to new size */
		display->draw_set(task.w, task.h);
	}

	display_outdated = false;
}
#endif WITH_CYCLES_OPENGL

bool Session::update_progressive_refine__sessionthread(bool cancel)
{
	int sample = tile_manager.state.sample + 1;
//{{ robobeg: 2018-03-14, LIGHT_ROUND_ROBIN_SAMPLING
	//bool write = sample == tile_manager.num_samples || cancel;
    bool write = sample >= tile_manager.num_samples || cancel;
//}} robobeg: 2018-03-14, LIGHT_ROUND_ROBIN_SAMPLING

	double current_time = time_dt();

	if(current_time - last_update_time < m_sessionParams__sessionthread.progressive_update_timeout) {
		/* if last sample was processed, we need to write buffers anyway  */
		if(!write && sample != 1)
			return false;
	}

	if(m_sessionParams__sessionthread.progressive_refine) {
		foreach(Tile& tile, tile_manager.state.tiles) {
			if(!tile.buffers) {
				continue;
			}

			RenderTile rtile;
			rtile.x = tile_manager.state.buffer.full_x + tile.x;
			rtile.y = tile_manager.state.buffer.full_y + tile.y;
			rtile.w = tile.w;
			rtile.h = tile.h;
			rtile.sample = sample;
			rtile.buffers = tile.buffers;
// 이미 devicetask 쓰레드는 종료된 상태라서 이렇게 해도 안전하다
			if(write) 
            {
                if (write_render_tile_cb__devicetask)
                    write_render_tile_cb__devicetask(rtile);
			}
			else {
                if (update_render_tile_cb__devicetask)
                    update_render_tile_cb__devicetask(rtile, true);
			}
		}
	}

	last_update_time = current_time;

	return write;
}

void Session::device_free()
{
//{{ robobeg : 2017-10-16
	_cancel_existing_session_thread();
//}} robobeg : 2017-10-16

	scene->device_free();

	tile_manager.device_free();

	/* used from background render only, so no need to
	 * re-create render/display buffers here
	 */
}

int Session::get_max_closure_count()
{
	int max_closures = 0;
	for(int i = 0; i < scene->shaders.size(); i++) {
		int num_closures = scene->shaders[i]->graph->get_num_closures();
		max_closures = max(max_closures, num_closures);
	}
	max_closure_global = max(max_closure_global, max_closures);
	return max_closure_global;
}

bool	Session::_get_cancel__devicetask()
{
    if (device && device->have_error())
        return true;
    if (m_progress.get_cancel() == true)
        return true;
    if (m_eStatus__atomic.load() == STATUS_PAUSED)
    {
        m_progress.set_status("Pausing", "");
        return true;
    }

    return false;
}

//{{ robobeg: 2018-09-08
std::string Session::get_warning()
{
    return m_sessionParams__main.device_warnings;
}
//}} robobeg: 2018-09-08


CCL_NAMESPACE_END

