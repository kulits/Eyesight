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

#include "app/eyesight_xml.h"
#include "app/eyesight_standalone.h"

#include <boost/filesystem.hpp>
#include <boost/algorithm/string.hpp>
#ifdef _WIN32
#include <io.h>
#endif  _WIN32
#include <stdio.h>

#ifdef __APPLE__ 
#include <stdlib.h>
#include <string.h>
#include <errno.h>
#include <mach-o/dyld.h>
#endif
#ifndef _WIN32
#include <unistd.h>
#endif 
#ifdef _WIN32
#include <WinUser.h>
#endif _WIN32
#include <memory>
#include "render/animation.h"
#include "render/anientity.h"
#include "render/background.h"
#include "render/buffers.h"
#include "render/camera.h"
#include "render/joint.h"
#include "render/mesh.h"
#include "render/object.h"
#include "device/device.h"



#include "render/integrator.h"
#include "util/util_args.h"
#include "util/util_color.h"
#include "util/util_foreach.h"
#include "util/util_function.h"
#include "util/util_image.h"
#include "util/util_math.h"
#include "util/util_logging.h"
#include "util/util_path.h"
#include "util/util_progress.h"
#include "util/util_string.h"
#include "util/util_time.h"
#include "util/util_transform.h"
#include "util/util_version.h"
#include "util/util_types.h"
#include "util/util_bli_path_util.h"
#include "util/util_hash.h"
#include "util/util_bli_utildefines.h"


#ifdef WITH_CYCLES_STANDALONE_GUI
#include "util/util_view.h"
#include "app/eyesight_ui.h"
#endif

#include "app/jpeglib_stub_api.h"

#include "postprocess/postprocess_defines.h"
#include "postprocess/postprocess_postprocess.h"
#include "postprocess/postprocess_workscheduler.h"

#include "movie/movie_writeavi.h"



namespace fs = boost::filesystem;

CCL_NAMESPACE_BEGIN

/* wrap to avoid macro calling functions multiple times */
static inline unsigned short _ftoshort(float val)
{
    return (unsigned short)((val >= 1.0f - 0.5f / 65535) ? 65535 : (val <= 0.0f) ? 0 : (val * 65535.0f + 0.5f));
}

static inline unsigned int _ftoint(float val)
{
    return (unsigned int)((val >= 1.0f - 0.5f / 4294967295u) ? 4294967295u : (val <= 0.0f) ? 0 : (val * 4294967295.0f + 0.5f));
}

static inline unsigned char _ftochar(float val)
{
    return (unsigned char)(((val) <= 0.0f) ? 0 : (((val) > (1.0f - 0.5f / 255.0f)) ? 255 : ((255.0f * (val)) + 0.5f)));
}

//Options		options;
std::unique_ptr<Cycles_Standalone>	g_upCyclesStandalone;


/*static*/
const char* Cycles_Standalone::_get_pass_name(PassType type)
{
    switch (type)
    {
#define MAP_PASS(passname, passtype) case passtype: return passname;
        /* NOTE: Keep in sync with defined names from DNA_scene_types.h */
    MAP_PASS("Combined", PASS_COMBINED);
    MAP_PASS("Depth", PASS_DEPTH);

    MAP_PASS("Normal", PASS_NORMAL);
    MAP_PASS("UV", PASS_UV);
    MAP_PASS("IndexOB", PASS_OBJECT_ID);
    MAP_PASS("IndexMA", PASS_MATERIAL_ID);
    MAP_PASS("Vector", PASS_MOTION);
    
#ifdef __KERNEL_DEBUG__
    MAP_PASS("Debug BVH Traversed Nodes", PASS_BVH_TRAVERSED_NODES);
    MAP_PASS("Debug BVH Traversed Instances", PASS_BVH_TRAVERSED_INSTANCES);
    MAP_PASS("Debug BVH Intersections", PASS_BVH_INTERSECTIONS);
    MAP_PASS("Debug Ray Bounces", PASS_RAY_BOUNCES);
#endif

    MAP_PASS("Debug Render Time", PASS_RENDER_TIME);

    MAP_PASS("Mist", PASS_MIST);
    MAP_PASS("Emit", PASS_EMISSION);
    MAP_PASS("Env", PASS_BACKGROUND);
    MAP_PASS("AO", PASS_AO);
    MAP_PASS("Shadow", PASS_SHADOW);

    MAP_PASS("DiffDir", PASS_DIFFUSE_DIRECT);
    MAP_PASS("DiffInd", PASS_DIFFUSE_INDIRECT);
    MAP_PASS("DiffCol", PASS_DIFFUSE_COLOR);

    MAP_PASS("GlossDir", PASS_GLOSSY_DIRECT);
    MAP_PASS("GlossInd", PASS_GLOSSY_INDIRECT);
    MAP_PASS("GlossCol", PASS_GLOSSY_COLOR);

    MAP_PASS("TransDir", PASS_TRANSMISSION_DIRECT);
    MAP_PASS("TransInd", PASS_TRANSMISSION_INDIRECT);
    MAP_PASS("TransCol", PASS_TRANSMISSION_COLOR);

    MAP_PASS("SubsurfaceDir", PASS_SUBSURFACE_DIRECT);
    MAP_PASS("SubsurfaceInd", PASS_SUBSURFACE_INDIRECT);
    MAP_PASS("SubsurfaceCol", PASS_SUBSURFACE_COLOR);

    MAP_PASS("VolumeDir", PASS_VOLUME_DIRECT);
    MAP_PASS("VolumeInd", PASS_VOLUME_INDIRECT);

    MAP_PASS("Denoising Normal", PASS_DENOISING_NORMAL);
    MAP_PASS("Denoising Normal Variance", PASS_DENOISING_NORMAL_VAR);
    MAP_PASS("Denoising Albedo", PASS_DENOISING_ALBEDO);
    MAP_PASS("Denoising Albedo Variance", PASS_DENOISING_ALBEDO_VAR);
    MAP_PASS("Denoising Depth", PASS_DENOISING_DEPTH);
    MAP_PASS("Denoising Depth Variance", PASS_DENOISING_DEPTH_VAR);
#ifdef __DENOISING_ENHANCE_DOF__
    MAP_PASS("Denoising DOF", PASS_DENOISING_DOF);
#endif __DENOISING_ENHANCE_DOF__
    //MAP_PASS("Denoising Trans", PASS_DENOISING_TRANSMISSION);
    //MAP_PASS("Denoising Trans Variance", PASS_DENOISING_TRANSMISSION_VAR);
    //MAP_PASS("Denoising Shadow", PASS_DENOISING_SHADOW);
    //MAP_PASS("Denoising Shadow Variance", PASS_DENOISING_SHADOW_VAR);

    MAP_PASS("Postprocessed Image", PASS_POSTPROCESS_IMAGE);
    MAP_PASS("Postprocessed Depth", PASS_POSTPROCESS_DEPTH);

#undef MAP_PASS
    default:
        return "";
    }
    return "";
}



/*static*/
PassType Cycles_Standalone::_get_pass_type(const char* pName)
{
    if (pName == nullptr || pName[0] == 0)
        return PASS_NONE;
#define MAP_PASS(passname, passtype) if(strcmp(pName,passname)==0) return passtype;
    /* NOTE: Keep in sync with defined names from DNA_scene_types.h */
    MAP_PASS("Combined", PASS_COMBINED);
    MAP_PASS("Depth", PASS_DEPTH);
    MAP_PASS("Mist", PASS_MIST);
    MAP_PASS("Normal", PASS_NORMAL);
    MAP_PASS("IndexOB", PASS_OBJECT_ID);
    MAP_PASS("UV", PASS_UV);
    MAP_PASS("Vector", PASS_MOTION);
    MAP_PASS("IndexMA", PASS_MATERIAL_ID);

    MAP_PASS("DiffDir", PASS_DIFFUSE_DIRECT);
    MAP_PASS("GlossDir", PASS_GLOSSY_DIRECT);
    MAP_PASS("TransDir", PASS_TRANSMISSION_DIRECT);
    MAP_PASS("SubsurfaceDir", PASS_SUBSURFACE_DIRECT);

    MAP_PASS("DiffInd", PASS_DIFFUSE_INDIRECT);
    MAP_PASS("GlossInd", PASS_GLOSSY_INDIRECT);
    MAP_PASS("TransInd", PASS_TRANSMISSION_INDIRECT);
    MAP_PASS("SubsurfaceInd", PASS_SUBSURFACE_INDIRECT);

    MAP_PASS("DiffCol", PASS_DIFFUSE_COLOR);
    MAP_PASS("GlossCol", PASS_GLOSSY_COLOR);
    MAP_PASS("TransCol", PASS_TRANSMISSION_COLOR);
    MAP_PASS("SubsurfaceCol", PASS_SUBSURFACE_COLOR);

    MAP_PASS("VolumeDir", PASS_VOLUME_DIRECT);
    MAP_PASS("VolumeInd", PASS_VOLUME_INDIRECT);

    MAP_PASS("Emit", PASS_EMISSION);
    MAP_PASS("Env", PASS_BACKGROUND);
    MAP_PASS("AO", PASS_AO);
    MAP_PASS("Shadow", PASS_SHADOW);

#ifdef __KERNEL_DEBUG__
    MAP_PASS("Debug BVH Traversed Nodes", PASS_BVH_TRAVERSED_NODES);
    MAP_PASS("Debug BVH Traversed Instances", PASS_BVH_TRAVERSED_INSTANCES);
    MAP_PASS("Debug BVH Intersections", PASS_BVH_INTERSECTIONS);
    MAP_PASS("Debug Ray Bounces", PASS_RAY_BOUNCES);
#endif

    MAP_PASS("Debug Render Time", PASS_RENDER_TIME);

    MAP_PASS("Denoising Normal", PASS_DENOISING_NORMAL);
    MAP_PASS("Denoising Normal Variance", PASS_DENOISING_NORMAL_VAR);
    MAP_PASS("Denoising Albedo", PASS_DENOISING_ALBEDO);
    MAP_PASS("Denoising Albedo Variance", PASS_DENOISING_ALBEDO_VAR);
    MAP_PASS("Denoising Depth", PASS_DENOISING_DEPTH);
    MAP_PASS("Denoising Depth Variance", PASS_DENOISING_DEPTH_VAR);
#ifdef __DENOISING_ENHANCE_DOF__
    MAP_PASS("Denoising DOF", PASS_DENOISING_DOF);
#endif __DENOISING_ENHANCE_DOF__
    //MAP_PASS("Denoising Trans", PASS_DENOISING_TRANSMISSION);
    //MAP_PASS("Denoising Trans Variance", PASS_DENOISING_TRANSMISSION_VAR);
    //MAP_PASS("Denoising Shadow", PASS_DENOISING_SHADOW);
    //MAP_PASS("Denoising Shadow Variance", PASS_DENOISING_SHADOW_VAR);

#undef MAP_PASS
    return  PASS_NONE;
}






int postprocess_get_render_layer_width()
{
    return g_upCyclesStandalone->GetBufferParams().width;
}

int postprocess_get_render_layer_height()
{
    return g_upCyclesStandalone->GetBufferParams().height;
}

const float* postprocess_find_render_layer_pass(const char*, const char*, const char* pPassName)
{
    PassType ePassId = Cycles_Standalone::_get_pass_type(pPassName);
    if (ePassId == PASS_NONE )
        return nullptr;
    return g_upCyclesStandalone->_GetPassBuffer_Exclusive(ePassId);
}

void   postprocess_write_postprocessed_result(int width, int height, const float* data, const float* depth)
{
    if (width == 0 || height == 0)
        return;

    if (data)
    {
        g_upCyclesStandalone->_SetPostprocessBuffer(width, height, data, depth);
    }
}

void postprocess_query_render_layer_pass_info(Pass& pass, const char*, const char*, const char* pPassName)
{
    pass.type = PASS_NONE;
    PassType ePassId = Cycles_Standalone::_get_pass_type(pPassName);
    if (ePassId == PASS_NONE )
        return;
    const auto& passes = g_upCyclesStandalone->GetBufferParams().passes;
    for (int i = 0; i < passes.size(); i++ )
    {
        const Pass& pass_ = passes[i];
        if (pass_.type == ePassId)
        {
            pass = pass_;
            return;
        }
    }
}


/*CONSTRUCTOR*/		Cycles_Standalone::Cycles_Standalone()
    : m_pDevice(nullptr)
    , m_pSession(nullptr)
    , m_pScene(nullptr)
    , m_pPostprocess(nullptr)
    , m_strFilepath()
    , m_vecExtraPath()
    , m_vecDaeFilepath()
    , m_uResourceImportFlags(RESOURCE_IMPORT_COLLADA_OBJECT | RESOURCE_IMPORT_COLLADA_CAMERA | RESOURCE_IMPORT_COLLADA_LIGHT)
    //, m_bDaeClockwiseWinding(false)
    , m_strPostprocess()
    , m_strCamera()
    , m_strPreset()
    , m_eCameraModType(CAMERA_MOD_NEARFAR)
    , m_bShowLight(false)
    , m_scene_params()
    , m_buffer_params()
    , m_session_params()
    , m_bBackground(false)
    , m_bProgressLine(false)
    , m_bQuiet(false)
    , m_bAutoExit(false)
    , m_bDestructor(false)
    , m_bMenuUI(false)
    //, show_help(false)
    , m_bInteractive(false)
    , m_bPause(false)
    , m_eGroundType(GROUND_NONE)
    , m_fGroundHeight(0.f)
    , m_bAbsoluteGroundHeight(false)
    , m_bTransparent(false)
    , m_bAlphaAdjust(false)
    , m_iRandomSeed(0)
    , m_bUseAnimatedSeed(false)

    , m_bInSimulation(false)
    , m_uSimulationResultReady(0)
    , m_uPostprocessResultReady(0)

    , m_strLogFile()
    , m_BufferModifiedBox__mutex()
    , m_eBufferPassID__mutex(PASS_COMBINED)

    , m_strEnvironmentMap()

    , m_scopedTimer()
    , m_bBenchmark(false)
    , m_dLastStatusTime(0.0)
    , m_eCyclesStatus(CYCLES_STATUS_IN_PROGRESS)
    , m_bAnimation(false)
    , m_bCyclic(false)
    , m_fTimeStart(-FLT_MAX)
    , m_fTimeEnd(FLT_MAX)
    , m_iFrameStart(INT_MIN)
    , m_iFrameEnd(INT_MAX)
    , m_iFrameCurrent(INT_MIN)
    , m_fSubFrame(0.f)
    , m_iFramesToRender(0)
    , m_iFps(24)
    , m_fFpsBase(1.f)
    , m_iFrameCount(0)
    //, m_eImageFormat(IMAGE_FORMAT_UNDEFINED)
    //, m_uImageSubformat(0)
    , m_movieConfig()
    , m_strMovieCommonDir()
    , m_strMovieTmpDir()
    , m_strMovieTmpFile()
    , m_pMovieHandle(nullptr)
    , m_pMovieContext(nullptr)
    , m_iTmpFileCount__atomic(0)
{
    m_vGroundColor = make_float3(0.8f, 0.8f, 0.8f);
	m_buffer_params.width = m_buffer_params.height = 0;
    memset(m_aiBufferComponents, 0, sizeof(m_aiBufferComponents));

    m_vPresetEuler = make_float3(0, 0, 0);

    m_vEnvironmentColor = make_float3(0, 0, 0);
    m_fEnvironmentEffect = 1.f;
    m_eEnvironmentProjection = NODE_ENVIRONMENT_EQUIRECTANGULAR;
    m_vEnvironmentEuler = make_float3(0, 0, 0);

    m_vLightColor = make_float3(1, 1, 1);
    m_fLightIntensity = 1.f;


    m_dAnimationStartTime = 0.0;
    m_dAnimationFrameTime = 0.0;
}

/*DESTRUCTOR*/		Cycles_Standalone::~Cycles_Standalone()
{
    m_bDestructor = true;
	ExitCyclesSession();
}


static void session_print(const string& str, bool bOverwriteLine )
{
	/* print with carriage return to overwrite previous */
    if (bOverwriteLine == true)
    {
        printf("\r%s", str.c_str());
        /* add spaces to overwrite longer previous print */
        static int maxlen = 0;
        int len = str.size();
        maxlen = max(len, maxlen);

        for (int i = len; i < maxlen; i++)
            printf(" ");
    }
    else
    {
        printf("%s\n", str.c_str());
    }

    /* flush because we don't write an end of line */
    fflush(stdout);


}

std::string timecode_string_from_time_simple(const double time_seconds)
{
    /* format 00:00:00.00 (hr:min:sec) string has to be 12 long */
    const int  hr = ((int)time_seconds) / (60 * 60);
    const int min = (((int)time_seconds) / 60) % 60;
    const int sec = ((int)time_seconds) % 60;
    const int hun = ((int)(time_seconds   * 100.0)) % 100;

    if (hr) {
        return string_printf("%.2d:%.2d:%.2d.%.2d", hr, min, sec, hun);
    }

    return string_printf("%.2d:%.2d.%.2d", min, sec, hun);
}

std::string timecode_string_from_time_simple2(const double time_seconds)
{
    /* format 00:00:00.00 (hr:min:sec) string has to be 12 long */
    const int  hr = ((int)time_seconds) / (60 * 60);
    const int min = (((int)time_seconds) / 60) % 60;
    const int sec = ((int)time_seconds) % 60;

    if (hr) {
        return string_printf("%0.2d_%0.2d_%0.2d", hr, min, sec);
    }

    return string_printf("%0.2d_%0.2d", min, sec);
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

void Cycles_Standalone::_session_print_status()
{
    double time = m_scopedTimer.get_time();
    if (time - m_dLastStatusTime < 10.0)
        return;
    m_dLastStatusTime = time;

	string status, substatus;

	/* get status */
	Session* pSession = g_upCyclesStandalone->GetSession();
    float progress = pSession->get_progress_progress();
    float denoise_progress = pSession->get_progress_denoise_progress();
    uint64_t pixel_samples = pSession->get_progress_total_pixel_samples();
    uint64_t denoise_samples = pSession->get_progress_total_denoise_samples();

	pSession->get_progress_status(status, substatus);
    int iProgress = 0;
    float estimated_progress = 0.f;
    if (denoise_samples == 0)
    {
        estimated_progress = clamp(progress, 0.f, 1.f);
    }
    else
    {
        estimated_progress = clamp((progress + denoise_progress) * 0.5f, 0.f, 1.f);
    }

	if(substatus != "")
		status += ": " + substatus;

    if (IsAnimation() == true)
    {
        int iFrameStart = GetFrameStart();
        int iFrameEnd = GetFrameEnd();
        int iFrameCurrent = GetFrameCurrent();
        int iFramesToRender = GetFramesToRender();
        int iFrameCount = GetFrameCount();
        double dFrameTime = GetFrameTime();
        double dPreFrameTime = GetPreFrameTime();
        int iFrameRadius = GetFrameRadius();
        int iFinalFrameRadius = GetFinalFrameRadius();

        int iActualFrame = iFrameCurrent;
        if (IsUsingDenoising())
        {
            RenderTile::Task eRenderTask = pSession->get_render_state();
            if (iFrameCount >= 0 && eRenderTask != RenderTile::PATH_TRACE)
            {
                iActualFrame -= iFrameRadius + iFinalFrameRadius;
                if (g_upCyclesStandalone->IsCyclic() && iActualFrame < iFrameStart)
                {
                    int diff = (iFrameStart - iActualFrame) % (iFrameEnd - iFrameStart + 1);
                    if (diff == 0)
                        iActualFrame = iFrameStart;
                    else
                        iActualFrame = iFrameEnd - diff + 1;
                }
            }
        }

        int frame_width = numDigits(iFramesToRender);
        substatus = string_printf("Frames Total %d/Rendered %*d", iFramesToRender, frame_width, (iFrameCount >= 0) ? iFrameCount : 0);
        int framenum_width = numDigits(iFrameEnd);
        substatus += string_printf(" (Frame %*d)", framenum_width, iActualFrame);

        bool bFinished = iFrameCount >= iFramesToRender;
        if (bFinished == true)
        {
            status = "Finished ";
            iProgress = 100;
        }
        else
        {
            float frame_progress = clamp((float)iFrameCount / (float)iFramesToRender, 0.f, 1.f);
            frame_progress += (max(min(iFrameRadius * 2 + iFrameCount, iFrameRadius * 2), 0) + estimated_progress) / (float)(iFramesToRender * (iFrameRadius * 2 + 1));
            iProgress = clamp((int)(frame_progress * 100), 0, 100);
        }
    }
    else
    {
        bool bSimulationResultReady = (GetSimultionResultReady() & Cycles_Standalone::RESULT_READY) != 0;
        if (bSimulationResultReady == true)
        {
            if (HasPostprocess())
            {
                if ((g_upCyclesStandalone->GetPostprocessResultReady() & Cycles_Standalone::RESULT_READY) == 0)
                    status = "Postproc.";
                else
                    status = "Finished ";
            }
        }
        iProgress = (bSimulationResultReady == true) ? 100 : clamp((int)(estimated_progress * 100), 0, 100);
    }


	/* print status */
    if (m_bProgressLine == false)
    {
        status = string_printf("Progress %2d%%   %s", iProgress, status.c_str());
        session_print(status, true);
    }
    else
    {
        status = string_printf("@Progress %2d%%   %s", iProgress, status.c_str());
        session_print(status, false);
    }
}

//static BufferParams& m_buffer_params
//{
//	static BufferParams buffer_params;
//	buffer_params.width = options.m_iWidth;
//	buffer_params.height = options.m_iHeight;
//	buffer_params.full_width = options.m_iWidth;
//	buffer_params.full_height = options.m_iHeight;
//
//	return buffer_params;//}


const float* Cycles_Standalone::_GetPassBuffer_Exclusive(PassType passID)
{
    if (passID >= PASS_DENOISING_END)
        return nullptr;
    if (m_pSession == nullptr)
        return nullptr;
    if (m_aiBufferComponents[passID] <= 0)
        return nullptr;
    if (m_avecBuffer__mutex[passID].empty() == true)
    {
        int wh = m_buffer_params.width * m_buffer_params.height;
        m_avecBuffer__mutex[passID].resize(wh*m_aiBufferComponents[passID], 0.f);
        BoundBox2Di box;

        box.left = m_buffer_params.full_x;
        box.bottom = m_buffer_params.full_y;
        box.right = box.left + m_buffer_params.width;
        box.top = box.bottom + m_buffer_params.height;
        m_pSession->get_pass_rect(passID, m_pSession->get_scene()->film->exposure, m_session_params.samples, m_aiBufferComponents[passID], box
            , m_avecBuffer__mutex[passID].data(), m_buffer_params.width);
    }
    return m_avecBuffer__mutex[passID].data();
}


bool    Cycles_Standalone::GetModifiedBuffer(PassType eIDType, BoundBox2Di& box, std::vector<float>& vecBuffer_, bool bForce_, bool bChangeState_ )
{
    int buffer_width = m_buffer_params.width;
    int buffer_height = m_buffer_params.height;
    int iComponents = 0;
    {
        thread_scoped_lock lock(m_mutexVecBuffer__mutex);

        if (eIDType < PassType(0) || eIDType >= PASS_POSTPROCESS_END)
            return false;
        iComponents = m_aiBufferComponents[eIDType];
        if (iComponents == 0)
            return false;
        if (bForce_ == true || eIDType != m_eBufferPassID__mutex)
        {
            box.left = 0;
            box.bottom = 0;
            box.right = buffer_width;
            box.top = buffer_height;
        }
        else
        {
            box = m_BufferModifiedBox__mutex;
        }
        if (bChangeState_ == true)
        {
            if (eIDType != m_eBufferPassID__mutex)
                m_eBufferPassID__mutex = eIDType;
            m_BufferModifiedBox__mutex.reset();
        }
        if (box.empty() == true)
            return false;
    }

    int width = box.width();
    int height = box.height();
    vecBuffer_.resize(width * height * 4);
    memset(vecBuffer_.data(), 0, sizeof(float) * (width * height * 4));
    int x, y;

    if (eIDType == PASS_POSTPROCESS_IMAGE || eIDType == PASS_POSTPROCESS_DEPTH )
    {
        const float* pSrc = ((const float*)m_avecBuffer__mutex[eIDType].data()) + (buffer_width * box.bottom + box.left) * iComponents;
        float* pDst = (float*)vecBuffer_.data();

        switch (iComponents)
        {
        case 1:
            for (y = box.bottom; y < box.top; y++, pSrc += (buffer_width - width))
            {
                for (x = box.left; x < box.right; x++, pSrc++, pDst += 4)
                {
                    pDst[0] = pSrc[0];
                    pDst[1] = pSrc[0];
                    pDst[2] = pSrc[0];
                    pDst[3] = 1.f;
                }
            }
            break;
        case 2:
            for (y = box.bottom; y < box.top; y++, pSrc += (buffer_width - width) * 2)
            {
                for (x = box.left; x < box.right; x++, pSrc += 2, pDst += 4)
                {
                    pDst[0] = pSrc[0];
                    pDst[1] = pSrc[1];
                    pDst[2] = 0.f;
                    pDst[3] = 1.f;
                }
            }
            break;
        case 3:
            for (y = box.bottom; y < box.top; y++, pSrc += (buffer_width - width) * 3 )
            {
                for (x = box.left; x < box.right; x++, pSrc += 3, pDst += 4 )
                {
                    pDst[0] = pSrc[0];
                    pDst[1] = pSrc[1];
                    pDst[2] = pSrc[2];
                    pDst[3] = 1.f;
                }
            }
            break;
        case 4:
            for (y = box.bottom; y < box.top; y++)
            {
                memcpy(pDst, pSrc, sizeof(float) * 4 * width);
                pSrc += buffer_width * 4;
                pDst += width * 4;
            }
            break;
        }
    }
    else if ( m_pSession != nullptr )
    {
        BoundBox2Di box_pass = box;
        box_pass.left += m_buffer_params.full_x;
        box_pass.right += m_buffer_params.full_x;
        box_pass.bottom += m_buffer_params.full_y;
        box_pass.top += m_buffer_params.full_y;
        m_pSession->get_pass_rect(eIDType, m_pSession->get_scene()->film->exposure, m_session_params.samples, 4
            , box_pass, vecBuffer_.data(), width);
    }
    return true;
}


bool Cycles_Standalone::_SetPostprocessBuffer(int width, int height, const float* data, const float* depth)
{
    if (width != m_buffer_params.width || height != m_buffer_params.height || data == nullptr )
        return false;

    thread_scoped_lock lock(m_mutexVecBuffer__mutex);

    float* pDest = (float*)m_avecBuffer__mutex[PASS_POSTPROCESS_IMAGE].data();
    memcpy(pDest, data, sizeof(float) * 4 * width*height);

    if (depth)
    {
        pDest = (float*)m_avecBuffer__mutex[PASS_POSTPROCESS_DEPTH].data();
        memcpy(pDest, depth, sizeof(float) * width * height);
    }

    if (m_eBufferPassID__mutex == PASS_POSTPROCESS_IMAGE 
        || depth && m_eBufferPassID__mutex == PASS_POSTPROCESS_DEPTH )
    {
        m_BufferModifiedBox__mutex.left = 0;
        m_BufferModifiedBox__mutex.bottom = 0;
        m_BufferModifiedBox__mutex.right = width;
        m_BufferModifiedBox__mutex.top = height;
    }

    m_uPostprocessResultReady |= RESULT_READY | RESULT_ONCE_READY;

    return true;

}



void	Cycles_Standalone::_WriteRenderTileCB__devicetask(RenderTile& rtile, bool bUpdate, bool bHeightlight)
{
	int sample = rtile.sample;
	if (bUpdate == true && sample == 0)
		return;

	RenderBuffers *buffers = rtile.buffers;
    if (buffers == nullptr || buffers->is_host_data_updated() == false)
        return;

	const BufferParams& params = buffers->get_params();

	int x = params.full_x - m_buffer_params.full_x;
	int y = params.full_y - m_buffer_params.full_y;
	float exposure = m_pSession->get_scene()->film->exposure;

    BoundBox2Di box;
    box.bottom = y;
    box.top = min(y + rtile.h, m_buffer_params.height);
    box.left = x;
    box.right = min(x + rtile.w, m_buffer_params.width);

    if (bUpdate == true )
	{
		thread_scoped_lock lock(m_mutexVecBuffer__mutex);
        if (m_eBufferPassID__mutex == PASS_COMBINED)
            m_BufferModifiedBox__mutex.merge(box);
	}
    else
    {
        thread_scoped_lock lock(m_mutexVecBuffer__mutex);
        const auto& passes = m_buffer_params.passes;
        bool bModified = false;
        if (m_eBufferPassID__mutex >= PASS_COMBINED && m_eBufferPassID__mutex < PASS_CATEGORY_LIGHT_END)
            bModified = true;
        if ((m_buffer_params.denoising_flags & DENOISING_ALL_PASSES) != 0
            && (m_buffer_params.denoising_flags & DENOISING_STORE_PASSES) != 0)
        {
            if (m_eBufferPassID__mutex >= PASS_DENOISING_NORMAL && m_eBufferPassID__mutex < PASS_DENOISING_END )
                bModified = true;
        }

        if ( bModified == true )
            m_BufferModifiedBox__mutex.merge(box);
    }
}


bool    Cycles_Standalone::IsSimulationInProgress()
{
    return m_pSession != nullptr && m_pSession->get_status() == Session::STATUS_IN_PROGRESS;
}

void Cycles_Standalone::InitCyclesSession()
{
	m_pSession = new Session(m_session_params, m_pDevice);
    m_pSession->_set_scene(m_pScene);
	m_pScene = nullptr;
    m_pDevice = nullptr;

    printf("tile size : %d %d\n", m_session_params.tile_size.x, m_session_params.tile_size.y);

    m_pSession->set_session_params_denoise( (m_buffer_params.denoising_flags & DENOISING_ALL_PASSES) != 0
        , m_session_params.denoising_color_weighting
        , m_session_params.denoising_radius
        , m_session_params.denoising_final_radius
//{{ robobeg: 2018-05-28
        , ( m_bAnimation ) ? m_session_params.denoising_temporal_radius : 0
        , (m_bAnimation) ? m_session_params.denoising_final_temporal_radius : 0
        , m_session_params.denoising_temporal_factor
//}} robobeg: 2018-05-28
        , m_session_params.denoising_strength, m_session_params.denoising_clean_strength, m_session_params.denoising_ao_strength
        , m_session_params.denoising_feature_strength, m_session_params.denoising_etc_strength
#ifdef __DENOISING_ENHANCE_DOF__
        , m_session_params.denoising_dof_radius, m_session_params.denoising_clean_dof_radius, m_session_params.denoising_ao_dof_radius, m_session_params.denoising_etc_dof_radius
#endif __DENOISING_ENHANCE_DOF__
        , m_session_params.denoising_relative_pca
        , m_session_params.denoising_clamp_difference, m_session_params.denoising_clean_clamp_difference, m_session_params.denoising_ao_clamp_difference
        , m_session_params.denoising_feature_clamp_difference
        , m_session_params.denoising_roughness_threshold
        );

	m_pSession->reset(m_buffer_params, m_session_params.samples);

    m_pSession->set_write_render_tile_cb(function_bind(&Cycles_Standalone::_WriteRenderTileCB__devicetask, this, _1, false, false));
    m_pSession->set_update_render_tile_cb(function_bind(&Cycles_Standalone::_WriteRenderTileCB__devicetask, this, _1, true, _2));

    if (IsBackground())
    {
        if (!m_bQuiet && !m_bBenchmark)
        {
            m_dLastStatusTime = m_scopedTimer.get_time();
            m_pSession->set_progress_update_callback(function_bind(&Cycles_Standalone::_session_print_status, this));
        }
    }
#ifdef WITH_CYCLES_STANDALONE_GUI
	else
	{
		m_pSession->set_progress_update_callback(function_bind(&view_redraw));
	}
#endif WITH_CYCLES_STANDALONE_GUI

    m_bInSimulation = true;

    float fStart = 0.f;
    float fEnd = 0.f;
    bool bHasAnimation = false;
    if (m_pSession->get_scene()->animations.empty() == false)
    {
        foreach(Animation* pAnimation, m_pSession->get_scene()->animations)
        {
            assert(pAnimation != nullptr);
            if (bHasAnimation == false)
            {
                fStart = pAnimation->m_vecfInput.front();
                fEnd = pAnimation->m_vecfInput.back();
                bHasAnimation = true;
            }
            else
            {
                fStart = min(fStart, pAnimation->m_vecfInput.front());
                fEnd = max(fEnd, pAnimation->m_vecfInput.back());
            }
        }
    }
    if (m_fTimeStart != -FLT_MAX)
        fStart = m_fTimeStart;
    if (m_fTimeEnd != FLT_MAX)
        fEnd = m_fTimeEnd;
    fEnd = max(fEnd, fStart);
    fStart *= (m_iFps / m_fFpsBase);
    fEnd *= (m_iFps / m_fFpsBase);
    m_fSubFrame = clamp(m_fSubFrame, 0.f, 1.f);

    if (m_iFrameStart == INT_MIN)
    {
        m_iFrameStart = (int)floorf(fStart);
    }

    if (m_iFrameEnd == INT_MAX)
    {
        if (m_bCyclic == true)
        {
            m_iFrameEnd = (int)floorf(fEnd);
            if (fEnd - m_iFrameEnd <= FLT_EPSILON)
                m_iFrameEnd--;
        }
        else
            m_iFrameEnd = (int)ceilf(fEnd);
    }
    m_iFrameEnd = max(m_iFrameStart, m_iFrameEnd);
    int iFrameNums = m_iFrameEnd - m_iFrameStart + 1;
    if (m_iFrameCurrent == INT_MIN)
    {
        m_iFrameCurrent = m_iFrameStart;
    }
    else
    {
        m_iFrameCurrent = max(min(m_iFrameCurrent, m_iFrameEnd), m_iFrameStart);
    }

    m_iFramesToRender = m_iFrameEnd - m_iFrameCurrent + 1;

    m_iFrameCount = 0;
    if (m_bAnimation == true && m_session_params.use_denoising == true)
    {
        m_iFrameCurrent -= m_session_params.denoising_temporal_radius + m_session_params.denoising_final_temporal_radius;
        m_iFrameCount -= (m_session_params.denoising_temporal_radius + m_session_params.denoising_final_temporal_radius) * 2;
        if (m_bCyclic == true && m_iFrameCurrent < m_iFrameStart)
        {
            int diff = (m_iFrameStart - m_iFrameCurrent) % iFrameNums;
            if (diff == 0)
                m_iFrameCurrent = m_iFrameStart;
            else
                m_iFrameCurrent = m_iFrameEnd - diff + 1;
        }
    }

    if (bHasAnimation == true)
    {
        _UpdateAnimation();
    }
    else
    {
        m_pSession->get_scene()->integrator->seed = (m_bUseAnimatedSeed == false) ? m_iRandomSeed : hash_int_2d(m_iFrameCurrent, m_iRandomSeed);
        m_pSession->get_scene()->integrator->tag_update(m_pSession->get_scene());
    }
    m_pSession->reset_progress();
    m_dAnimationStartTime = time_dt();
    m_pSession->start( (m_iFrameCount >= 0) ? 0 : -1);
}


bool  Cycles_Standalone::HasPostprocess() const
{ 
    if (m_pPostprocess == nullptr)
        return false;
    Postprocess::EState eState = m_pPostprocess->GetState();
    return eState != Postprocess::STATE_INITIALIZED;

}


int     Cycles_Standalone::GetFrameRadius() const
{
    if (m_bAnimation == true && m_session_params.use_denoising == true)
        return m_session_params.denoising_temporal_radius;
    return 0;
}

int     Cycles_Standalone::GetFinalFrameRadius() const
{
    if (m_bAnimation == true && m_session_params.use_denoising == true)
        return m_session_params.denoising_final_temporal_radius;
    return 0;
}




void Cycles_Standalone::WaitCyclesSession( bool bAsync )
{
   if ( m_pSession == nullptr )
    {
        m_eCyclesStatus = CYCLES_STATUS_ERROR;
    }
    else
    {
        while (m_eCyclesStatus == CYCLES_STATUS_IN_PROGRESS)
        {
            Session::EStatus status = m_pSession->get_status();
            bool bQuit = (status == Session::STATUS_FINISHED || status == Session::STATUS_CANCELED);

            if (bAsync == true && bQuit == false)
                break;

            m_pSession->wait();
            status = m_pSession->get_status();
            if (status != Session::STATUS_FINISHED)
            {
                m_eCyclesStatus = CYCLES_STATUS_CANCELED;
                break;
            }

            {
                Stats stats;
                m_pSession->get_device_stats(stats);
                float mem_used = (float)stats.mem_used / 1024.0f / 1024.0f;
                float mem_peak = (float)stats.mem_peak / 1024.0f / 1024.0f;
                if ( m_bAnimation == true )
                    LOG(INFO) << "Mem stats (Frame " << m_iFrameCurrent << ") : used " << mem_used << " / peak " << mem_peak << " MBytes";
                else
                    LOG(INFO) << "Mem stats : used " << mem_used << " / peak " << mem_peak << " MBytes";
            }

            m_uSimulationResultReady |= RESULT_READY | RESULT_ONCE_READY;
            if (m_pPostprocess && m_pPostprocess->get_state() == Postprocess::STATE_PREPARED)
            {
                //WorkScheduler::initialize(true /*use_opencl*/, system_cpu_thread_count());
                m_pPostprocess->execute();
                //WorkScheduler::deinitialize();

            }

            const std::string& strOutputFilepath = g_upCyclesStandalone->GetOutputFilepath();
            PassType eLayer = PASS_NONE;
            bool bHasPostprocess = HasPostprocess();
            bool bPostprocessResultReady = (GetPostprocessResultReady() & RESULT_READY) != 0;

            if (bHasPostprocess == false )
                eLayer = PASS_COMBINED;
            else if (bHasPostprocess == true && bPostprocessResultReady == true)
                eLayer = PASS_POSTPROCESS_IMAGE;

            int iActualFrameCurrent = m_iFrameCurrent;
            if (m_bAnimation == true && m_session_params.use_denoising == true)
            {
                iActualFrameCurrent -= m_session_params.denoising_temporal_radius + m_session_params.denoising_final_temporal_radius;
                if (m_bCyclic && iActualFrameCurrent < m_iFrameStart)
                {
                    int diff = (m_iFrameStart - iActualFrameCurrent) % (m_iFrameEnd - m_iFrameStart + 1);
                    if (diff == 0)
                        iActualFrameCurrent = m_iFrameStart;
                    else
                        iActualFrameCurrent = m_iFrameEnd - diff + 1;
                }
            }

            if (strOutputFilepath.empty() == true )
            {
                if (eLayer == PASS_NONE)
                {
                    LOG(ERROR) << "Postprocessing failed.";
                    m_eCyclesStatus = CYCLES_STATUS_FINISHED_ERROR;
                    break;
                }
            }
            else
            {
                if (eLayer == PASS_NONE)
                {
                    LOG(ERROR) << "Saving the result to '" << strOutputFilepath.c_str() << "' failed.";
                    m_eCyclesStatus = CYCLES_STATUS_FINISHED_ERROR;
                    break;
                }

                if (m_imageFormat.format != IMAGE_FORMAT_UNDEFINED)
                {
                    if (m_iFrameCount >= 0 )
                    {
                        char aszPath[1024];
                        strcpy(aszPath, strOutputFilepath.c_str());
                        if (m_bAnimation == true)
                        {
                            bool bRet = BLI_path_frame(aszPath, iActualFrameCurrent, fast_log10_uint((uint)m_iFrameEnd) + 1);
                            if (bRet == false)
                            {
                                LOG(ERROR) << "Error while writing frame " << iActualFrameCurrent;
                                m_eCyclesStatus = CYCLES_STATUS_FINISHED_ERROR;
                                break;
                            }
                        }
                        if ( SaveImage(aszPath, eLayer, m_imageFormat) == true)
                        {
                            LOG(INFO) << "Simultion result is saved to '" << strOutputFilepath.c_str() << "'";
                        }
                        else
                        {
                            LOG(ERROR) << "Saving the result to '" << strOutputFilepath.c_str() << "' failed.";
                            m_eCyclesStatus = CYCLES_STATUS_FINISHED_ERROR;
                            break;
                        }
                    }
                }
                else if (m_bAnimation == true && m_movieConfig.format.container.empty() == false
                    && m_movieConfig.format.encoder.empty() == false )
                {
                    if (m_iFrameCount >= 0 )
                    {
                        if (SaveMovie(eLayer, m_iFrameCount) == true)
                        {
                            LOG(INFO) << "Simultion result is saved to '" << strOutputFilepath.c_str() << "'";
                        }
                        else
                        {
                            if (m_pMovieHandle)
                            {
                                if (m_pMovieContext)
                                {
                                    m_pMovieHandle->context_free(m_pMovieContext);
                                    m_pMovieContext = nullptr;
                                }
                                m_pMovieHandle = nullptr;
                            }

                            if (m_strMovieTmpDir.empty() == true)
                            {
                                if (m_strMovieTmpFile.empty() == false)
                                {
                                    path_remove(path_join(m_strMovieCommonDir, m_strMovieTmpFile));
                                }
                            }
                            else
                            {
                                path_remove_all(path_join(m_strMovieCommonDir, m_strMovieTmpDir));
                            }
                            m_strMovieCommonDir.clear();
                            m_strMovieTmpDir.clear();
                            m_strMovieTmpFile.clear();

                            LOG(ERROR) << "Saving the result to '" << strOutputFilepath.c_str() << "' failed.";
                            m_eCyclesStatus = CYCLES_STATUS_FINISHED_ERROR;
                            break;
                        }
                    }
                }
            }

            if (m_bAnimation == false)
            {
                m_eCyclesStatus = CYCLES_STATUS_FINISHED_OK;
                break;
            }
            else
            {
                _ResetVecBuffers();

                m_iFrameCount++;

                if (m_iFrameCount >= m_iFramesToRender )
                {
                    if (m_pMovieHandle)
                    {
                        if (m_pMovieContext)
                        {
                            m_pMovieHandle->end_movie(m_pMovieContext);
                            m_pMovieHandle->context_free(m_pMovieContext);
                            m_pMovieContext = nullptr;
                            m_pMovieHandle = nullptr;

                            if (m_movieConfig.format.Is2ndPassRequired() == false )
                            {
                                if (strOutputFilepath.empty() == false )
                                    path_remove(strOutputFilepath);
                                if (strOutputFilepath.empty() == true || m_movieConfig.strPath.empty() == true)
                                {
                                    LOG(ERROR) << "Saving Movie : internal error";
                                    m_eCyclesStatus = CYCLES_STATUS_FINISHED_ERROR;
                                    goto save_movie_cleanup;
                                }
                                fs::path tmp_path = fs::path(m_movieConfig.strPath);
                                fs::path to_path = fs::path(strOutputFilepath);
                                boost::system::error_code er;
                                fs::rename(tmp_path, to_path, er);
                                if (er)
                                {
                                    LOG(ERROR) << "Renaming '" << m_movieConfig.strPath.c_str() << "' to '" << strOutputFilepath.c_str() << "' failed :"
                                        << er.message().c_str();
                                    m_eCyclesStatus = CYCLES_STATUS_FINISHED_ERROR;
                                }
                                else
                                {
                                    m_eCyclesStatus = CYCLES_STATUS_FINISHED_OK;
                                }
                            }
                            else
                            {
#ifdef _WIN32

                                std::string strffmpeg;
                                strffmpeg = path_standardized_join(GetExecutingpath(), "ffmpeg.exe");
                                if (strffmpeg.empty() == true)
                                {
                                    LOG(ERROR) << "Cannot locate the customized ffmpeg executable";
                                    m_eCyclesStatus = CYCLES_STATUS_FINISHED_ERROR;
                                    goto save_movie_cleanup;
                                }

                                LOG(INFO) << "2nd-pass '" << m_movieConfig.strPath.c_str() << "' to generate '" << strOutputFilepath.c_str();
                                {
                                    std::string strTmpFilterFile;
                                    std::string strTmpFiltertPath;
                                    if (m_movieConfig.format.filter.empty() == false )
                                    {
                                        strTmpFilterFile = _CreateTempFile();
                                        strTmpFiltertPath = path_join(path_join(m_strMovieCommonDir, m_strMovieTmpDir), strTmpFilterFile);

                                        std::ofstream out(strTmpFiltertPath);
                                        out << m_movieConfig.format.filter;
                                        out.close();
                                        if ( !out )
                                        {
                                            LOG(ERROR) << "Filter info cannot saved to a script file.";
                                            m_eCyclesStatus = CYCLES_STATUS_FINISHED_ERROR;
                                            path_remove(strTmpFiltertPath);
                                            goto save_movie_cleanup;
                                        }
                                    }
                                    {
                                        std::string strTmpOutputFile;
                                        if (m_movieConfig.format.ext.empty() == false)
                                            strTmpOutputFile = _CreateTempFile() + std::string(m_movieConfig.format.ext.c_str());
                                        else
                                            strTmpOutputFile = _CreateTempFile();
                                        std::string strTmpOutputPath = path_join(path_join(m_strMovieCommonDir, m_strMovieTmpDir), strTmpOutputFile);

                                        fs::path old_path(fs::current_path());
                                        boost::system::error_code ec;
                                        fs::current_path(fs::path(path_join(m_strMovieCommonDir,m_strMovieTmpDir)), ec);
                                        if (!ec)
                                        {
                                            std::string strSystemCommand;
                                            strSystemCommand = std::string("\"");
                                            strSystemCommand += std::string("\"") + strffmpeg + std::string("\" -y");
                                            if (m_bQuiet == true)
                                                strSystemCommand += " -hide_banner";
                                            if (m_movieConfig.format.container.empty() == false )
                                                strSystemCommand += string_printf(" -f \"%s\"", m_movieConfig.format.container.c_str());
                                            strSystemCommand += std::string(" -i ") + m_strMovieTmpFile;
                                            if (strTmpFilterFile.empty() == false )
                                                strSystemCommand += std::string(" -filter_complex_script ") + strTmpFilterFile;
                                            if (m_movieConfig.format.convert.empty() == false)
                                                strSystemCommand += " " + std::string(m_movieConfig.format.convert.c_str());
                                            strSystemCommand += std::string(" ") + strTmpOutputFile;
                                            strSystemCommand += std::string("\"");

                                            LOG(INFO) << "SystemCommand : " << strSystemCommand.c_str();
                                            google::FlushLogFiles(google::GLOG_INFO);
                                            google::FlushLogFiles(google::GLOG_WARNING);
                                            google::FlushLogFiles(google::GLOG_ERROR);
                                            google::FlushLogFiles(google::GLOG_FATAL);

                                            int iErrorCode = ::system(strSystemCommand.c_str());
                                            fs::current_path(old_path, ec);
                                            if (iErrorCode == EXIT_SUCCESS)
                                            {
                                                path_remove(strOutputFilepath);
                                                fs::path tmp_path = fs::path(strTmpOutputPath);
                                                fs::path to_path = fs::path(strOutputFilepath);

                                                boost::system::error_code er;
                                                fs::rename(tmp_path, to_path, er);
                                                if (er)
                                                {
                                                    path_remove(strOutputFilepath);
                                                    LOG(ERROR) << "2nd pass failed with error :" << er.message().c_str();
                                                    m_eCyclesStatus = CYCLES_STATUS_FINISHED_ERROR;
                                                }
                                                else
                                                {
                                                    LOG(INFO) << strOutputFilepath.c_str() << " is generated";
                                                    m_eCyclesStatus = CYCLES_STATUS_FINISHED_OK;
                                                }
                                            }
                                            else
                                            {
                                                path_remove(strOutputFilepath);
                                                LOG(ERROR) << "2nd pass failed with error code " << iErrorCode;
                                                m_eCyclesStatus = CYCLES_STATUS_FINISHED_ERROR;
                                            }
                                        }
                                        else
                                        {
                                            LOG(ERROR) << "2nd pass failed with error: " << ec.message().c_str();
                                            m_eCyclesStatus = CYCLES_STATUS_FINISHED_ERROR;
                                        }
                                        path_remove(strTmpOutputPath);
                                    }
                                    path_remove(strTmpFiltertPath);

                                }

#else //_WIN32


                                std::string strffmpeg;
                                strffmpeg = path_standardized_join(GetExecutingpath(), "ffmpeg");
                                if (strffmpeg.empty() == true)
                                {
                                    LOG(ERROR) << "Cannot locate the customized ffmpeg executable";
                                    m_eCyclesStatus = CYCLES_STATUS_FINISHED_ERROR;
                                    goto save_movie_cleanup;
                                }

                                LOG(INFO) << "2nd-pass '" << m_movieConfig.strPath.c_str() << "' to generate '" << strOutputFilepath.c_str();
                                {
                                    std::string strTmpFilterFile;
                                    std::string strTmpFiltertPath;
                                    if (m_movieConfig.format.filter.empty() == false )
                                    {
                                        strTmpFilterFile = _CreateTempFile();
                                        strTmpFiltertPath = path_join(path_join(m_strMovieCommonDir, m_strMovieTmpDir), strTmpFilterFile);

                                        std::ofstream out(strTmpFiltertPath);
                                        out << m_movieConfig.format.filter;
                                        out.close();
                                        if ( !out )
                                        {
                                            LOG(ERROR) << "Filter info cannot saved to a script file.";
                                            m_eCyclesStatus = CYCLES_STATUS_FINISHED_ERROR;
                                            path_remove(strTmpFiltertPath);
                                            goto save_movie_cleanup;
                                        }
                                    }
                                    {
                                        std::string strTmpOutputFile;
                                        if (m_movieConfig.format.ext.empty() == false)
                                            strTmpOutputFile = _CreateTempFile() + std::string(m_movieConfig.format.ext.c_str());
                                        else
                                            strTmpOutputFile = _CreateTempFile();
                                        std::string strTmpOutputPath = path_join(path_join(m_strMovieCommonDir, m_strMovieTmpDir), strTmpOutputFile);

                                        fs::path old_path(fs::current_path());
                                        boost::system::error_code ec;
                                        fs::current_path(fs::path(GetExecutingpath()), ec);
                                        if (!ec)
                                        {
                                            std::string strSystemCommand;
                                            strSystemCommand += std::string("\"") + strffmpeg + std::string("\" -y");
                                            if (m_bQuiet == true)
                                                strSystemCommand += " -hide_banner";
                                            if (m_movieConfig.format.container.empty() == false )
                                                strSystemCommand += string_printf(" -f \"%s\"", m_movieConfig.format.container.c_str());
                                            strSystemCommand += std::string(" -i '") + path_join(path_join(m_strMovieCommonDir, m_strMovieTmpDir),m_strMovieTmpFile) + std::string("'");
                                            if (strTmpFilterFile.empty() == false )
                                                strSystemCommand += std::string(" -filter_complex_script '") + path_join(path_join(m_strMovieCommonDir, m_strMovieTmpDir),strTmpFilterFile) + std::string("'");
                                            if (m_movieConfig.format.convert.empty() == false)
                                                strSystemCommand += " " + std::string(m_movieConfig.format.convert.c_str());
                                            strSystemCommand += std::string(" '") + strTmpOutputPath + std::string("'");

                                            LOG(INFO) << "SystemCommand : " << strSystemCommand.c_str();
                                            google::FlushLogFiles(google::GLOG_INFO);
                                            google::FlushLogFiles(google::GLOG_WARNING);
                                            google::FlushLogFiles(google::GLOG_ERROR);
                                            google::FlushLogFiles(google::GLOG_FATAL);

                                            int iErrorCode = ::system(strSystemCommand.c_str());
                                            fs::current_path(old_path, ec);
                                            if (iErrorCode == EXIT_SUCCESS)
                                            {
                                                path_remove(strOutputFilepath);
                                                fs::path tmp_path = fs::path(strTmpOutputPath);
                                                fs::path to_path = fs::path(strOutputFilepath);

                                                boost::system::error_code er;
                                                fs::rename(tmp_path, to_path, er);
                                                if (er)
                                                {
                                                    path_remove(strOutputFilepath);
                                                    LOG(ERROR) << "2nd pass failed with error :" << er.message().c_str();
                                                    m_eCyclesStatus = CYCLES_STATUS_FINISHED_ERROR;
                                                }
                                                else
                                                {
                                                    LOG(INFO) << strOutputFilepath.c_str() << " is generated";
                                                    m_eCyclesStatus = CYCLES_STATUS_FINISHED_OK;
                                                }
                                            }
                                            else
                                            {
                                                path_remove(strOutputFilepath);
                                                LOG(ERROR) << "2nd pass failed with error code " << iErrorCode;
                                                m_eCyclesStatus = CYCLES_STATUS_FINISHED_ERROR;
                                            }
                                        }
                                        else
                                        {
                                            LOG(ERROR) << "2nd pass failed with error: " << ec.message().c_str();
                                            m_eCyclesStatus = CYCLES_STATUS_FINISHED_ERROR;
                                        }
                                        path_remove(strTmpOutputPath);
                                    }
                                    path_remove(strTmpFiltertPath);

                                }
#endif // _WIN32
                            }
                        }
                        else
                        {
                            LOG(ERROR) << "Saving Movie : internal error 2";
                            m_eCyclesStatus = CYCLES_STATUS_FINISHED_ERROR;
                        }
save_movie_cleanup:
                        if (m_strMovieTmpDir.empty() == true)
                        {
                            if (m_strMovieTmpFile.empty() == false)
                            {
                                path_remove(path_join(m_strMovieCommonDir, m_strMovieTmpFile));
                            }
                        }
                        else
                        {
                            path_remove_all(path_join(m_strMovieCommonDir, m_strMovieTmpDir));
                        }
                        m_strMovieCommonDir.clear();
                        m_strMovieTmpDir.clear();
                        m_strMovieTmpFile.clear();
                        m_pMovieHandle = nullptr;
                    }
                    else
                    {
                        m_eCyclesStatus = CYCLES_STATUS_FINISHED_OK;
                    }
                    m_dAnimationFrameTime = time_dt();
                    break;
                }

                m_iFrameCurrent++;
                if (m_bCyclic == true && m_iFrameCurrent > m_iFrameEnd)
                    m_iFrameCurrent = m_iFrameStart;

                if (m_pPostprocess)
                    m_pPostprocess->reset_to_prepare();

//{{ robobeg: 2018-05-29
                //m_pSession->reset(m_buffer_params, m_session_params.samples);
                m_pSession->reset(m_buffer_params, m_session_params.samples, true);
//}} robobeg: 2018-05-29
                if (m_pSession->get_scene()->animations.empty() == false)
                    _UpdateAnimation();

                if ( m_bUseAnimatedSeed == true )
                    m_pSession->get_scene()->integrator->seed = hash_int_2d(m_iFrameCurrent, m_iRandomSeed);

                m_uSimulationResultReady &= ~RESULT_READY;
                m_uPostprocessResultReady &= ~RESULT_READY;
                m_pSession->reset_progress();
                if (m_iFrameCount <= 0 )
                    m_dAnimationPreFrameTime = time_dt();
                m_dAnimationFrameTime = time_dt();
                m_pSession->start( (m_iFrameCount >= 0) ? 0 : -1);
            }
        }
    }
}


void Cycles_Standalone::ExitCyclesSession()
{
    m_bInSimulation = false;

    if (m_pMovieHandle)
    {
        if (m_pMovieContext)
        {
            m_pMovieHandle->context_free(m_pMovieContext);
            m_pMovieContext = nullptr;
        }
        m_pMovieHandle = nullptr;

        if (m_strMovieTmpDir.empty() == true)
        {
            if (m_strMovieTmpFile.empty() == false)
            {
                path_remove(path_join(m_strMovieCommonDir, m_strMovieTmpFile));
            }
        }
        else
        {
            path_remove_all(path_join(m_strMovieCommonDir, m_strMovieTmpDir));
        }
        m_strMovieCommonDir.clear();
        m_strMovieTmpDir.clear();
        m_strMovieTmpFile.clear();
    }

    if (m_pScene) {
        delete m_pScene;
        m_pScene = NULL;
    }

	if (m_pSession) {
		delete m_pSession;
		m_pSession = NULL;
	}

    if (m_pDevice) {
        delete m_pDevice;
        m_pDevice = NULL;
    }

    if (m_pPostprocess)
    {
        delete m_pPostprocess;
        m_pPostprocess = nullptr;
    }

    if (IsBackground() && !m_bQuiet )
	{
        std::string strTime = timecode_string_from_time_simple(m_scopedTimer.get_time());
        if (m_bProgressLine == false)
        {
            session_print("Finished Rendering.", true);
        }
        else
        {
            session_print("@Finished", false);
        }
        
        printf("\nTotal elapsed time : %s\n", strTime.c_str());
        fflush(stdout);
	}

    if ( !m_bDestructor )
    {
        google::FlushLogFiles(google::GLOG_INFO);
        google::FlushLogFiles(google::GLOG_WARNING);
        google::FlushLogFiles(google::GLOG_ERROR);
        google::FlushLogFiles(google::GLOG_FATAL);
    }
}





bool Cycles_Standalone::_InitCyclesScene()
{
    TaskScheduler::init(m_session_params.threads);
    m_pDevice = Device::create(m_session_params.device, m_session_params.background);
    if (m_pDevice == nullptr)
        return false;
    m_pScene = new Scene(m_scene_params, m_pDevice);
    if (m_pScene == nullptr)
        return false;
    m_pPostprocess = new Postprocess;
    if (m_pPostprocess == nullptr)
        return false;

//{{ robobeg: 2018-03-14
    {
        printf("Created Device:\n");
        printf("    %-10s%s%s\n",
            Device::string_from_type(m_session_params.device.type).c_str(),
            m_session_params.device.description.c_str(),
            (m_session_params.device.display_device) ? " (display)" : "");
        if (m_session_params.device.type == DEVICE_MULTI)
        {
            foreach(const auto& info, m_session_params.device.multi_devices)
            {
                printf("        %-10s%s%s\n",
                    Device::string_from_type(info.type).c_str(),
                    info.description.c_str(),
                    (info.display_device) ? " (display)" : "");
            }
        }
    }
//}} robobeg: 2018-03-14


	/* Read XML */

    XmlReadFileParam xmlParam(m_session_params, m_buffer_params, m_vecMovieFormat, m_vecImageFormat);

    xmlParam.scene = m_pScene;
    xmlParam.postprocess = m_pPostprocess;
    xmlParam.strExeBase = m_strExecutingPath;
    xmlParam.strFilepath = m_strFilepath;
    xmlParam.vecExtraPath = m_vecExtraPath;

    xmlParam.vecStrParam = m_vecStrParam;

    xmlParam.uResourceImportFlags = m_uResourceImportFlags;
    xmlParam.bAnimation = m_bAnimation;

    xmlParam.bUseAnimatedSeed = m_bUseAnimatedSeed;
    xmlParam.fTimeStart = m_fTimeStart;
    xmlParam.fTimeEnd = m_fTimeEnd;
    xmlParam.iFrameStart = m_iFrameStart;
    xmlParam.iFrameEnd = m_iFrameEnd;
    xmlParam.iFrameCurrent = m_iFrameCurrent;
    xmlParam.fSubFrame = m_fSubFrame;
    xmlParam.iFps = m_iFps;
    xmlParam.fFpsBase = m_fFpsBase;
    xmlParam.strMoviePreset = m_strMovieFormat;
    xmlParam.strImagePreset = m_strImageFormat;
    xmlParam.vecDaeFilepath = m_vecDaeFilepath;
    //xmlParam.bColladaClockwise = m_bDaeClockwiseWinding;
    //xmlParam.strDaeFilepath.clear();
    //xmlParam.bColladaClockwise = false;
    xmlParam.strPreset = m_strPreset;
    xmlParam.vPresetEuler = m_vPresetEuler;
    xmlParam.strPostprocess = m_strPostprocess;
    xmlParam.strCamera = m_strCamera;
    xmlParam.eCameraModType = m_eCameraModType;
    xmlParam.eGroundType = m_eGroundType;
    xmlParam.vGroundColor = m_vGroundColor;
    xmlParam.strGroundMaterial = m_strGroundMaterial;
    xmlParam.fGroundHeight = m_fGroundHeight;
    xmlParam.bAbsGroundHeight = m_bAbsoluteGroundHeight;
    xmlParam.bShowLight = m_bShowLight;
    xmlParam.envMap.m_strFilepath = m_strEnvironmentMap;
    xmlParam.envMap.m_f3Color = m_vEnvironmentColor;
    xmlParam.envMap.m_fLightingEffect = m_fEnvironmentEffect;
    xmlParam.envMap.m_eProjection = m_eEnvironmentProjection;
    xmlParam.envMap.m_tfm = transform_euler(m_vEnvironmentEuler);

    xmlParam.fLightIntensity = m_fLightIntensity;
    xmlParam.vLightColor = m_vLightColor;
	
//{{ azureheaven: 20190228, spot control
	xmlParam.strNodeIdToHide = m_strNodeIdToHide;
//}} azureheaven: 20190228, spot control

    if (xml_read_file(xmlParam) == false)
	{
		return false;
	}

    m_bUseAnimatedSeed = xmlParam.bUseAnimatedSeed;
    m_fTimeStart = xmlParam.fTimeStart;
    m_fTimeEnd = xmlParam.fTimeEnd;
    m_iFrameStart = xmlParam.iFrameStart;
    m_iFrameEnd = xmlParam.iFrameEnd;
    m_iFrameCurrent = xmlParam.iFrameCurrent;
    m_fSubFrame = xmlParam.fSubFrame;
    m_iFps = xmlParam.iFps;
    m_fFpsBase = xmlParam.fFpsBase;

    if (m_strOutputFilepath.empty() == false)
    {
        std::string strAppendExp;

        std::string strExt = boost::algorithm::to_lower_copy(path_ext(m_strOutputFilepath));

        ImageFormat imageFormat;
        imageFormat.format = IMAGE_FORMAT_UNDEFINED;
        unsigned uSubFormat = 0;
        bool bImageSet = false;
        if (m_strImageFormat.empty() == false)
        {
            foreach(const ImageFormat& format, m_vecImageFormat)
            {
                if (format.name == m_strImageFormat)
                {
                    imageFormat = format;
                    bImageSet = true;
                    break;
                }
            }
            if (bImageSet == false)
            {
                LOG(ERROR) << "Image format '" << m_strImageFormat.c_str() << "' is not found";
                return false;
            }
        }
        if (bImageSet == false && strExt.empty() == false)
        {
            imageFormat.format = util_image_format_from_ext(strExt.c_str(), uSubFormat);
            if (imageFormat.format != IMAGE_FORMAT_UNDEFINED)
            {
                foreach(const ImageFormat& format, m_vecImageFormat)
                {
                    if (format.format == imageFormat.format
                        && (format.nchannels == 3 && !m_bTransparent || format.nchannels == 4 && m_bTransparent) )
                    {
                        imageFormat = format;
                        bImageSet = true;
                        break;
                    }
                }
                if (bImageSet == false)
                {
                    foreach(const ImageFormat& format, m_vecImageFormat)
                    {
                        if (format.format == imageFormat.format)
                        {
                            imageFormat = format;
                            bImageSet = true;
                            break;
                        }
                    }
                }
            }
        }

        if (m_bAnimation == true)
        {
            bool bSet = false;
            if (m_strMovieFormat.empty() == false)
            {
                foreach(const MovieFormat& format, m_vecMovieFormat)
                {
                    if (format.name == m_strMovieFormat)
                    {
                        m_movieConfig.format = format;
                        if (m_movieConfig.format.ext.empty() == true && strExt.empty() == false)
                            m_movieConfig.format.ext = strExt;
                        bSet = true;
                        break;
                    }
                }
                if (bSet == false)
                {
                    LOG(ERROR) << "Animation format '" << m_strMovieFormat.c_str() << "' is not found";
                    return false;
                }
            }
            if (bSet == false && strExt.empty() == false)
            {
                foreach(const MovieFormat& format, m_vecMovieFormat)
                {
                    if (format.ext == strExt)
                    {
                        m_movieConfig.format = format;
                        bSet = true;
                        break;
                    }
                    foreach(const auto& ext, format.exts)
                    {
                        if (ext == strExt)
                        {
                            m_movieConfig.format = format;
                            m_movieConfig.format.ext = strExt;
                            bSet = true;
                            goto movie_format_out;
                        }
                    }
                }
            }
movie_format_out:
            if ( bSet == false )
            {
                ustring ustrContainer = movie_guess_format(strExt.c_str());
                if (ustrContainer.empty() == true)
                {
                    if (bImageSet == false )
                    {
                        strExt = strAppendExp = ".mp4";
                        m_strOutputFilepath += strAppendExp;
                        ustrContainer = ustring("mp4");
                        LOG(WARNING) << "Supported animation output file extension is not specified. '.mp4' is used instead.";
                    }
                    else
                    {
                        m_imageFormat = imageFormat;
                        //m_uImageSubformat = uSubFormat;
                        goto out;
                    }
                }
                foreach(const MovieFormat& format, m_vecMovieFormat)
                {
                    if (format.container == ustrContainer)
                    {
                        m_movieConfig.format = format;
                        if (m_movieConfig.format.ext.empty() == true && strExt.empty() == false)
                            m_movieConfig.format.ext = strExt;
                        bSet = true;
                    }
                }
                if ( bSet == false )
                {
                    //ustring ustrCodec = movie_guess_codec(ustrContainer, strExt.c_str());
                    //if (ustrCodec == nullptr)
                    //{
                    //    LOG(ERROR) << "No encoding codec is guessed from '" << strExt.c_str() << "'";
                    //    return false;
                    //}
                    //m_movieConfig.format.container = ustrContainer;
                    //m_movieConfig.format.encoder = ustrCodec;
                    //if (strExt.empty() == false)
                    //    m_movieConfig.format.ext = strExt;
                    if (bImageSet == false)
                    {
                        LOG(ERROR) << "No encoding codec is guessed from '" << strExt.c_str() << "'";
                        return false;
                    }
                    else
                    {
                        m_imageFormat = imageFormat;
                        //m_uImageSubformat = uSubFormat;
                        goto out;
                    }
                }
            }
            m_imageFormat.format = IMAGE_FORMAT_UNDEFINED;
        }
        else
        {
            if (bImageSet == false )
            {
                strExt = strAppendExp = ".png";
                m_strOutputFilepath += strAppendExp;
                imageFormat.format = IMAGE_FORMAT_PNG;
                {
                    foreach(const ImageFormat& format, m_vecImageFormat)
                    {
                        if (format.format == imageFormat.format
                            && (format.nchannels == 3 && !m_bTransparent || format.nchannels == 4 && m_bTransparent))
                        {
                            imageFormat = format;
                            bImageSet = true;
                            break;
                        }
                    }
                    if (bImageSet == false)
                    {
                        foreach(const ImageFormat& format, m_vecImageFormat)
                        {
                            if (format.format == imageFormat.format)
                            {
                                imageFormat = format;
                                bImageSet = true;
                                break;
                            }
                        }
                    }
                }
                LOG(WARNING) << "supported output file extension is not specified. '.png' is used instead.";
            }
            m_imageFormat = imageFormat;
            //m_uImageSubformat = uSubFormat;
        }
    out:;
    }

    m_pScene->background->transparent = m_bTransparent;
    m_pScene->integrator->seed = m_iRandomSeed;

    int wh = m_buffer_params.width * m_buffer_params.height;
	{
		thread_scoped_lock   lock(m_mutexVecBuffer__mutex);

        for (unsigned long index = 0; index < PASS_POSTPROCESS_END; index++)
        {
            m_avecBuffer__mutex[index].resize(0);
            m_aiBufferComponents[index] = 0;
        }
        size_t size = m_buffer_params.passes.size();
        for (size_t i = 0; i < size; i++ )
        {
            const Pass& pass = m_buffer_params.passes[i];
            if (pass.type <= PASS_CATEGORY_LIGHT_END)
            {
                m_aiBufferComponents[pass.type] = pass.components;
            }
        }
        if ((m_buffer_params.denoising_flags & DENOISING_ALL_PASSES) != 0
            && (m_buffer_params.denoising_flags & DENOISING_STORE_PASSES) != 0 )
        {
            m_aiBufferComponents[PASS_DENOISING_NORMAL] = 4;
            m_aiBufferComponents[PASS_DENOISING_NORMAL_VAR] = 4;
            m_aiBufferComponents[PASS_DENOISING_ALBEDO] = 4;
            m_aiBufferComponents[PASS_DENOISING_ALBEDO_VAR] = 4;
            m_aiBufferComponents[PASS_DENOISING_DEPTH] = 1;
            m_aiBufferComponents[PASS_DENOISING_DEPTH_VAR] = 1;
#ifdef __DENOISING_ENHANCE_DOF__
            m_aiBufferComponents[PASS_DENOISING_DOF] = 1;
#endif  __DENOISING_ENHANCE_DOF__
            //m_aiBufferComponents[PASS_DENOISING_TRANSMISSION] = 1;
            //m_aiBufferComponents[PASS_DENOISING_TRANSMISSION_VAR] = 1;
            //m_aiBufferComponents[PASS_DENOISING_SHADOW] = 1;
            //m_aiBufferComponents[PASS_DENOISING_SHADOW_VAR] = 1;
        }
        m_avecBuffer__mutex[PASS_POSTPROCESS_IMAGE].resize(wh * 4);
        m_aiBufferComponents[PASS_POSTPROCESS_IMAGE] = 4;
        m_avecBuffer__mutex[PASS_POSTPROCESS_DEPTH].resize(wh);
        m_aiBufferComponents[PASS_POSTPROCESS_DEPTH] = 1;
	}

    m_scene_params = m_pScene->params;

	return true;
}

void                Cycles_Standalone::_ResetVecBuffers()
{
    thread_scoped_lock   lock(m_mutexVecBuffer__mutex);

    for (unsigned long index = 0; index < PASS_DENOISING_END; index++)
    {
        m_avecBuffer__mutex[index].resize(0);
    }
    
    if (m_eBufferPassID__mutex < PASS_DENOISING_END )
        m_BufferModifiedBox__mutex.reset();
}


void                Cycles_Standalone::_UpdateAnimation()
{
    if (!m_bAnimation || m_pSession == nullptr || m_pSession->get_scene() == nullptr )
        return;
    Scene* pScene = m_pSession->get_scene();
    float fTime = (float)( m_iFrameCurrent + m_fSubFrame ) / (m_iFps / m_fFpsBase);

    AniEntity* pCameraEntity = nullptr;
    foreach(AniEntity* pAniEntity, pScene->anientities)
    {
        if (pAniEntity)
        {
            pAniEntity->evaluate(fTime, pScene);
            if (pAniEntity->m_pNode == pScene->camera)
                pCameraEntity = pAniEntity;
        }
    }
    if (pCameraEntity)
    {
        pScene->camera->fov_pre = pScene->camera->fov_post = pScene->camera->fov;
    }
    foreach(const auto& transJoint, pScene->joints)
    {
        transJoint.second->evaluate(transJoint.first, fTime, pScene);
    }

    {
        ccl::BoundBox bbox = BoundBox::empty;
        bbox = BoundBox::empty;
        foreach(Mesh* mesh, pScene->meshes)
        {
            mesh->compute_bounds();
        }
        foreach(Object* object, pScene->objects)
        {
            object->compute_bounds(false);
            bbox.grow_safe(object->bounds);
        }

        float3 vBoxCenter = bbox.center();
        ccl::float3 vBoxSize = bbox.size();
        float fBoxRadius = ccl::len(vBoxSize) * 0.5f;

        ccl::float3 vCameraCenter = make_float3(pScene->camera->tfm.x.w, pScene->camera->tfm.y.w, pScene->camera->tfm.z.w);
        switch (m_eCameraModType)
        {
        case CAMERA_MOD_NEARFAR:
        case CAMERA_MOD_VIEWALL:
            {
                ccl::float3 vCameraDir = ccl::normalize(ccl::make_float3(pScene->camera->matrix.x.z, pScene->camera->matrix.y.z, pScene->camera->matrix.z.z));
                {
                    pScene->camera->nearclip = 0.0001f;
                    float fCameraToBoxCenter = ccl::len(vCameraCenter - vBoxCenter);
                    pScene->camera->farclip = (fBoxRadius + fCameraToBoxCenter) * 4.f + 0.0001f;
                    pScene->camera->tag_update();
                }
            }
            break;
        default:
        //case CAMERA_MOD_NONE:
            break;
        }

        float fMaxRayDepth = ccl::len(vCameraCenter - vBoxCenter) + fBoxRadius * 3.f;
        if (pScene->integrator->clamp_ray_length != fMaxRayDepth )
        {
            pScene->integrator->clamp_ray_length = fMaxRayDepth;
            pScene->integrator->tag_update(pScene);
        }
    }

    Scene::MotionType eMotionType = pScene->need_motion();
    if (eMotionType != Scene::MOTION_NONE)
    {
        Camera prevcam = *(pScene->camera);

        int frame_center = m_iFrameCurrent;
        float subframe_center = m_fSubFrame;
        float frame_center_delta = 0.f;

        std::set<float> motion_times;
        motion_times.insert(-1.0f);
        motion_times.insert(1.f);
        foreach(const auto& transJoint, pScene->joints)
        {
            transJoint.second->prepare_motion_blur(motion_times, false);
        }

        if (eMotionType == Scene::MOTION_BLUR
            && pScene->camera->motion_position != Camera::MOTION_POSITION_CENTER)
        {
            float shuttertime = pScene->camera->shuttertime;
            if (pScene->camera->motion_position == Camera::MOTION_POSITION_END) {
                frame_center_delta = -shuttertime * 0.5f;
            }
            else {
                assert(pScene->camera->motion_position == Camera::MOTION_POSITION_START);
                frame_center_delta = shuttertime * 0.5f;
            }
            float fframe = frame_center + subframe_center + frame_center_delta;
            float fTime_ = fframe / (m_iFps / m_fFpsBase);
            if (pCameraEntity)
                pCameraEntity->evaluate(fTime_, pScene);
            foreach(const auto& transJoint, pScene->joints)
            {
                transJoint.second->evaluate_motion_blur(transJoint.first, fTime_, 0.f, pScene);
            }
        }

        foreach(float relative_time, motion_times) 
        {
            /* center time is already handled. */
            if (relative_time == 0.0f) {
                continue;
            }

            /* fixed shutter time to get previous and next frame for motion pass */
            float shuttertime = pScene->motion_shutter_time();

            /* compute frame and subframe time */
            float fframe = frame_center + subframe_center + frame_center_delta + relative_time * shuttertime * 0.5f;
            float fTime_ = fframe / (m_iFps / m_fFpsBase);
            if (pCameraEntity)
                pCameraEntity->evaluate(fTime_, pScene);
            foreach(const auto& transJoint, pScene->joints)
            {
                transJoint.second->evaluate_motion_blur(transJoint.first, fTime_, relative_time, pScene);
            }
            if (pCameraEntity)
            {
                if (pScene->camera->type == CAMERA_PERSPECTIVE)
                {
                    if (relative_time == -1.0f)
                    {
                        pScene->camera->fov_pre = pScene->camera->fov;
                    }
                    else if (relative_time == 1.0f)
                    {
                        pScene->camera->fov_post = pScene->camera->fov;
                    }
                }
            }
        }
        if (pCameraEntity)
            pCameraEntity->evaluate(fTime, pScene);

        if (pScene->camera->motion_modified(prevcam))
            pScene->camera->tag_update();
    }

    pScene->integrator->seed = (m_bUseAnimatedSeed == false) ? m_iRandomSeed : hash_int_2d(m_iFrameCurrent, m_iRandomSeed);
    pScene->integrator->tag_update(pScene);
}


bool                Cycles_Standalone::HavePassIDBuffer(PassType type)
{
    if (type < PassType(0) || type >= PASS_POSTPROCESS_END)
        return false;
    if (m_aiBufferComponents[type] > 0)
        return true;
    return false;
}


const std::string&	Cycles_Standalone::GetFilepath() const
{
	return m_strFilepath;
}


const std::string&	Cycles_Standalone::GetOutputFilepath() const
{
    return m_strOutputFilepath;
}

void    Cycles_Standalone::_SetFilepath(const char* pszFile)
{
	if (pszFile != nullptr && pszFile[0] != 0)
    {
        fs::path full_path(fs::system_complete(fs::path(pszFile)));
        m_strFilepath = path_standardize(full_path.string());
    }
	else
    {
		m_strFilepath.clear();
    }
}

void      Cycles_Standalone::_AppendExtraPath(const char* pszFile)
{
    if (pszFile != nullptr && pszFile[0] != 0)
    {
        fs::path full_path(fs::system_complete(fs::path(pszFile)));
        m_vecExtraPath.push_back(full_path.string());
    }

}



static std::string s_strFilepath;
static std::vector<std::string> s_vecStrExtraPath;

static std::vector<DaeFileInfo> s_vecDaeFilepath;
static std::string s_strWinding;
static float3      s_f3DaeTranslation = make_float3(0, 0, 0);
static float3      s_f3DaeRotation = make_float3(0, 0, 0);
static float       s_fDaeScale = 1.f;
static float       s_fDaeMaterialScale = 0.f;
static float       s_fDaeAOScale = 0.f;
static bool        s_bDaeOverlapTolerant = false;

static std::vector<std::string> s_vecStrParam;


static int files_parse(int argc, const char *argv[])
{
    if (argc > 0 && argv[0] != nullptr && *argv[0] != 0 )
	{
        if (s_strFilepath.empty() == true)
            s_strFilepath = argv[0];
        else
            s_vecStrExtraPath.push_back(argv[0]);
	}

	return 0;
}

static int dae_parse(int argc, const char *argv[])
{
    if (argc >= 2 && argv[1] != nullptr && *argv[1] != 0)
    {
        DaeFileInfo info;
        info.m_strFilepath = std::string(argv[1]);
        info.m_bClockwise = string_iequals(s_strWinding, "clockwise");
        info.m_f3Translation = s_f3DaeTranslation;
        info.m_f3Rotation = s_f3DaeRotation * (M_PI_F / 180.f);
        info.m_fScale = s_fDaeScale;
        info.m_fMaterialScale = (s_fDaeMaterialScale > 0.f) ? s_fDaeMaterialScale : s_fDaeScale;
        info.m_fAOScale = (s_fDaeAOScale > 0.f) ? s_fDaeAOScale : info.m_fMaterialScale;
        info.m_bOverlapTolerant = s_bDaeOverlapTolerant;
        s_vecDaeFilepath.push_back(info);
        s_strWinding.clear();
        s_f3DaeTranslation = make_float3(0, 0, 0);
        s_f3DaeRotation = make_float3(0, 0, 0);
        s_fDaeScale = 1.f;
        s_fDaeMaterialScale = 0.f;
        s_fDaeAOScale = 0.f;
        s_bDaeOverlapTolerant = false;
    }
    return 0;
}

static int param_parse(int argc, const char *argv[])
{
    if (argc >= 3 && argv[1] != nullptr && *argv[1] != 0 && argv[2] != nullptr && *argv[2] != 0 )
    {
        int iParam = atoi(argv[1]);
        if (iParam >= 0)
        {
            if (iParam >= s_vecStrParam.size())
            {
                s_vecStrParam.resize(iParam + 1);
            }
            s_vecStrParam[iParam].assign(argv[2]);
            boost::algorithm::trim(s_vecStrParam[iParam]);
        }
    }
    return 0;
}





bool	Cycles_Standalone::ParseOptions(int argc, const char **argv)
{

    m_buffer_params.width = m_buffer_params.full_width = 0;
    m_buffer_params.height = m_buffer_params.full_height = 0;

    m_session_params.tile_size.x = 0;
    m_session_params.tile_size.y = 0;

    m_session_params.samples = 0;
    m_strFilepath = "";
    //{{ robobeg
    m_vecDaeFilepath.clear();
    s_vecDaeFilepath.clear();
    s_strWinding.clear();
    s_f3DaeTranslation = make_float3(0, 0, 0);
    s_f3DaeRotation = make_float3(0, 0, 0);
    s_fDaeScale = 1.f;
    s_fDaeMaterialScale = 0.f;
    s_fDaeAOScale = 0.f;
    s_bDaeOverlapTolerant = false;
    //m_bDaeClockwiseWinding = false;
    m_strOutputFilepath = "";
    m_imageFormat = ImageFormat();
    //m_uImageSubformat = 0;
    //}} robobeg
    m_pSession = NULL;
    m_bQuiet = false;

    /* device names */
    string device_names = "";
    string devicename = "";
    bool list = false;

    vector<DeviceType>& types = Device::available_types();

    /* TODO(sergey): Here's a feedback loop happens: on the one hand we want
     * the device list to be printed in help message, on the other hand logging
     * is not initialized yet so we wouldn't have debug log happening in the
     * device initialization.
     */
    foreach(DeviceType type, types)
    {
        //{{ robobeg : 2017-12-21
        if (type != DEVICE_CPU && type != DEVICE_CUDA)
            continue;
        //}} robobeg : 2017-12-21
        if (device_names != "")
            device_names += ", ";

        device_names += Device::string_from_type(type);
    }

    /* shading system */
    //string ssname = "svm";
    //string strColladalevel = "scene";
    unsigned uResourceFlags = RESOURCE_IMPORT_COLLADA_OBJECT | RESOURCE_IMPORT_COLLADA_CAMERA | RESOURCE_IMPORT_COLLADA_LIGHT;

    bool bUseDefaultCamera = false;
    bool bUseDefaultLight = false;
    bool bUseDefaultLightCamera = false;
    bool bAddDefaultLight = false;

    /* parse options */
    ArgParse ap;
    bool help = false, debug = false, version = false;
    int verbosity = 1;
    int multi = 0;
    int device_index = 0;
    bool bHideConsole = false;

    bool bViewAll = false;
    bool bViewAsIs = false;

    bool bGround = false;
    bool bShadowCatcher = false;

    std::string strEnvProjection;
    float3 vEnvEuler = make_float3(0, 0, 0);
    float3 vLightEuler = make_float3(0, 0, 0);
    float3 vLightColor = make_float3(-1.f, -1.f, -1.f);
    float fGroundIntensity = 1.f;
    float fEnvIntensity = 1.f;
    float fEnvEffect = 1.f;
    float fLightIntensity = 1.f;
    int random_seed = -1;

    float fGroundHeight = 0.f;
    float fAbsGroundElevation = -FLT_MAX;

    float3 vGroundColor = make_float3(0.8f, 0.8f, 0.8f);
    float3 vEnvColor = make_float3(-1.f, -1.f, -1.f);

    s_vecStrExtraPath.push_back(std::string("lib/extra.khm"));

    std::string str;
    int iTemp;

    ap.options("Usage: eyesight [options] [settings.xml] [inc_settings.xml] ...",
        "%*", files_parse, "",

        "--param %@ %d %s", param_parse, &iTemp, &str, "Shader parameter",

        "--device %s", &devicename, ("Devices to use: " + device_names).c_str(),
        "--device-count %d", &multi, "# of devices in a multidevice mode",
        "--device-index %d", &device_index, "index of device to be used",
        //#ifdef WITH_OSL
        //		"--shadingsys %s", &ssname, "Shading system to use: svm, osl",
        //#endif
        //{{ robobeg
        "--daefile %@ %s", dae_parse, &str, "Collada .dae file path",
        "--daewindingorder %s", &s_strWinding, "Collada vertex winding order ( 'clockwise' / 'counterclockwise' )",
        "--dae-transx %f", &s_f3DaeTranslation.x, "Translate the following collada scene along x-axis (in centimeters.)",
        "--dae-transy %f", &s_f3DaeTranslation.y, "Translate the following collada scene along y-axis (in centimeters.)",
        "--dae-transz %f", &s_f3DaeTranslation.z, "Translate the following collada scene along z-axis (in centimeters.)",
        "--dae-rotx %f", &s_f3DaeRotation.x, "Rotate the following collada scene about x-axis (in degrees.)",
        "--dae-roty %f", &s_f3DaeRotation.y, "Rotate the following collada scene about y-axis (in degrees.)",
        "--dae-rotz %f", &s_f3DaeRotation.z, "Rotate the following collada scene about z-axis (in degrees.)",
        "--dae-scale %f", &s_fDaeScale, "Scale the following collada scene.",
        "--dae-material-scale %f", &s_fDaeMaterialScale, "Inform the material scale of the following collada scene. If omitted, --dae-scale is used instead.",
        "--dae-ao-scale %f", &s_fDaeAOScale, "Inform the ambient occlusion distance scale of the following collada scene. If omitted, --dae-material-scale or --dae-scale is used instead.",
        "--dae-overlap-tolerant", &s_bDaeOverlapTolerant, "Allow mesh triangles overlap in the following collada scene.",
        "--defaultlightcamera", &bUseDefaultLightCamera, "Use default light/camera settings",

        "--defaultlight", &bUseDefaultLight, "Use default light settings",
        "--adddefaultlight", &bAddDefaultLight, "Add default light settings",
        "--preset %s", &m_strPreset, "Active preset config used for rendering",
        "--defaultlight-rotx %f", &vLightEuler.x, "Rotate default light settings about x-axis (in degrees, deprecated.)",
        "--defaultlight-roty %f", &vLightEuler.y, "Rotate default light settings y-axis (in degrees, deprecated.)",
        "--defaultlight-rotz %f", &vLightEuler.z, "Rotate default light settings z-axis (in degrees, deprecated.)",
        "--light-rotx %f", &vLightEuler.x, "Rotate default light settings about x-axis (in degrees.)",
        "--light-roty %f", &vLightEuler.y, "Rotate default light settings about y-axis (in degrees.)",
        "--light-rotz %f", &vLightEuler.z, "Rotate default light settings about z-axis (in degrees.)",
        "--light-red %f", &vLightColor.x, "Modulate red channel of default light",
        "--light-green %f", &vLightColor.y, "Modulate green channel of default light",
        "--light-blue %f", &vLightColor.z, "Modulate blue channel of default light",
        "--light-intensity %f", &fLightIntensity, "Modulate intensity for default light",

        "--showlight", &m_bShowLight, "Make lights visible",

        "--defaultcamera", &bUseDefaultCamera, "Use default camera settings",
        "--camera %s", &m_strCamera, "Active camera used for rendering",
        "--viewall", &bViewAll, "View all objects in the scene",
        "--viewasis", &bViewAsIs, "Use the camera settings as is",

        "--postprocess %s", &m_strPostprocess, "Active postprocess effect",

        "--ground", &bGround, "Place a ground plane under the scene",
        "--shadow-ground", &bShadowCatcher, "Place an invisible plane under the scene as a shadow catcher",
        "--ground-red %f", &vGroundColor.x, "Ground color (red)",
        "--ground-green %f", &vGroundColor.y, "Ground color (green)",
        "--ground-blue %f", &vGroundColor.z, "Ground color (blue)",
        "--ground-intensity %f", &fGroundIntensity, "Ground color intensity",
        "--ground-height %f", &fGroundHeight, "Ground height (in centimeters.)",
        "--ground-elevation %f", &fAbsGroundElevation, "Ground elevation (in centimeters.)",
        "--ground-material %s", &m_strGroundMaterial, "Ground material name",

        "--env-map %s", &m_strEnvironmentMap, "Environment texture",
        "--env-red %f", &vEnvColor.x, "EnvirfEnvEffectonment color (red)",
        "--env-green %f", &vEnvColor.y, "Environment color (green)",
        "--env-blue %f", &vEnvColor.z, "Environment color (blue)",
        "--env-intensity %f", &fEnvIntensity, "Environment color intensity",
        "--env-projection %s", &strEnvProjection, "Environment projection ( equirectangular / mirrorball / lightprobe )",
        "--env-rotx %f", &vEnvEuler.x, "Environment rotation about x-axis (in degrees.)",
        "--env-roty %f", &vEnvEuler.y, "Environment rotation about y-axis (in degrees.)",
        "--env-rotz %f", &vEnvEuler.z, "Environment rotation about z-axis (in degrees.)",
        "--env-effect %f", &fEnvEffect, "Lighting effect of environment",

        "--transparent", &m_bTransparent, "Make the scene background transparent",
        "--alpha-adjust", &m_bAlphaAdjust, "Adjust the alpha channel to mix with background better",
        //}} robobeg
        //{{ robobeg : 2017-12-21
        "--background", &m_bBackground, "Render in background, without user interface",
        "--progress", &m_bProgressLine, "Dump progress info at separate lines",
        "--menu", &m_bMenuUI, "Use a basic menu-based UI",
        "--quiet", &m_bQuiet, "In background mode, don't print progress messages",
        "--autoexit", &m_bAutoExit, "Exit the application after finishing rendering & saving",
        //}} robobeg: 2017 - 12 - 21
        "--samples %d", &m_session_params.samples, "Number of samples to render",
        "--output %s", &m_strOutputFilepath, "File path to write out the rendered result",
        "--threads %d", &m_session_params.threads, "CPU Rendering Threads. 0:utilizing all threads, -#:utilizing all threads minus #",
        "--width  %d", &m_buffer_params.width, "Window width in pixels",
        "--height %d", &m_buffer_params.height, "m_vecDaeFilepathWindow height in pixels",
        "--list-devices", &list, "List information about all available devices",
        "--animation", &m_bAnimation, "Animation",
        "--cyclic", &m_bCyclic, "Cyclic Animation",
        "--anim-format %s", &m_strMovieFormat, "Force animation file format",
        "--img-format %s", &m_strImageFormat, "Force image file format",
        "--fps %d", &m_iFps, "Animation frames per sec",
        "--fps-base %f", &m_fFpsBase, "Animation frames per sec base",
        "--time-start %f", &m_fTimeStart, "Animation start time in sec",
        "--time-end %f", &m_fTimeEnd, "Animation end time in sec",
        "--frame-start %d", &m_iFrameStart, "Start frame",
        "--frame-end %d", &m_iFrameEnd, "End frame",
        "--frame-current %d", &m_iFrameCurrent, "Current frame",
        "--frame-sub %f", &m_fSubFrame, "Subframe (0.0~1.0)",
#ifdef WITH_CYCLES_LOGGING
        "--logpath %s", &m_strLogFile, "Log file path",
        "--debug", &debug, "Enable debug logging",
        "--verbose %d", &verbosity, "Set verbosity of the logger",
#endif
        "--hide", &bHideConsole, "Hide console",
        "--help", &help, "Print help message",
        "--version", &version, "Print version number",
        "--benchmark", &m_bBenchmark, "Minimize non-simulation overhead for precise benchmark test",
        "--random-seed %d", &random_seed, "Seed the random generator with the given number",
        "--device-occupation %d", &m_session_params.device_occupation_level, "Device occupation level ( 0:interactive <-> 8:performance)",
        //"--extra %@ %s", &Cycles_Standalone::_extra_path_parse, "Extra setting files",
        "--tmp-dir %s", &m_strTmpDirectory, "Temporary directory",
        //{{ azureheaven: 20190228, spot control
        "--spotname %s", &m_strNodeIdToHide, "A spot name to use",
        //}} azureheaven: 20190228, spot control
        NULL);

    if (ap.parse(argc, argv) < 0)
    {
        fprintf(stderr, "%s\n", ap.geterror().c_str());
        ap.usage();
        Exit(EXIT_FAILURE);
    }

    if (list)
    {
        vector<DeviceInfo>& devices = Device::available_devices();
        printf("Devices:\n");

        foreach(DeviceInfo& info, devices) {
            printf("    %-10s%s%s\n",
                Device::string_from_type(info.type).c_str(),
                info.description.c_str(),
                (info.display_device) ? " (display)" : "");
        }
        //if (devices.size() > 1)
        //{
        //    printf("    %-10s%s%s\n",
        //        "MULTI",
        //        "Utilize all available computing resources ( CPU cores + heterogeneous GPUs )",
        //        "");
        //}

        Exit(EXIT_SUCCESS, false);
    }
    else if (version)
    {
        printf("Eyesight version %s\n", CYCLES_MAKE_VERSION_STRING(EYESIGHT_VERSION_MAJOR, EYESIGHT_VERSION_MINOR, EYESIGHT_VERSION_PATCH));
        Exit(EXIT_SUCCESS, false);
    }
    else if (help)
    {
        ap.usage();
        Exit(EXIT_SUCCESS, false);
    }

#ifdef WITH_CYCLES_LOGGING
    if (m_strLogFile.empty() == true)
    {
        m_strLogFile = path_standardize(path_join(m_strExecutingPath, "logs/log"));
    }
    else
    {
        fs::path full_path(fs::system_complete(fs::path(m_strLogFile)));
        m_strLogFile = path_standardize(full_path.string());
    }
    {
        path_create_directories(m_strLogFile);
        CYCLES_GFLAGS_NAMESPACE::SetCommandLineOption("logtostderr", "0");
        CYCLES_GFLAGS_NAMESPACE::SetCommandLineOption("alsologtostderr", "1");
        CYCLES_GFLAGS_NAMESPACE::SetCommandLineOption("minloglevel", "0");
        //google::SetLogTimestamp(google::GLOG_INFO, false);
        //google::SetLogTimestamp(google::GLOG_WARNING, false);
        //google::SetLogTimestamp(google::GLOG_ERROR, false);
        //google::SetLogTimestamp(google::GLOG_FATAL, false);
        google::SetLogDestination(google::GLOG_INFO, m_strLogFile.c_str());
        google::SetLogDestination(google::GLOG_WARNING, m_strLogFile.c_str());
        google::SetLogDestination(google::GLOG_ERROR, m_strLogFile.c_str());
        google::SetLogDestination(google::GLOG_FATAL, m_strLogFile.c_str());

        LOG(INFO) << "START LOGGING TO " << m_strLogFile.c_str();

        LOG(INFO) << "Commandline Parameters";
        for (int i = 0; i < argc; i++)
            LOG(INFO) << "\t" << argv[i];
        LOG(INFO) << "Current Working Directory: " << m_strWorkingpath.c_str();
    }
#endif WITH_CYCLES_LOGGING

    if (debug)
    {
        util_logging_start();
        util_logging_verbosity_set(verbosity);
    }

    if (s_strFilepath.empty() == false)
    {
        std::string strSettings = path_standardized_join(g_upCyclesStandalone->GetExecutingpath(), s_strFilepath.c_str(), true);
        if (strSettings.empty() == true)
        {
            LOG(ERROR) << "cannot locate the specfieid settings file '" << s_strFilepath.c_str() << "'";
            Exit(EXIT_FAILURE);
        }
        _SetFilepath(strSettings.c_str());
    }
    else
    {
        //std::string strSettings = path_standardized_join(g_upCyclesStandalone->GetExecutingpath(), "settings.xml", true);
        //if (strSettings.empty() == true )
        //{
        std::string strSettings = path_standardized_join(g_upCyclesStandalone->GetExecutingpath(), "settings.xml", true);
        if (strSettings.empty() == true)
        {
            LOG(ERROR) << "cannot locate a default settings file";
            Exit(EXIT_FAILURE);
        }
        //}
        _SetFilepath(strSettings.c_str());
    }
    foreach(const std::string& strPath, s_vecStrExtraPath)
    {
        if (strPath.empty() == true)
            continue;
        std::string strSettings = path_standardized_join(g_upCyclesStandalone->GetExecutingpath(), strPath.c_str(), true);
        if (strSettings.empty() == true)
        {
            LOG(ERROR) << "cannot locate the specfieid settings file '" << strPath.c_str() << "'";
            Exit(EXIT_FAILURE);
        }
        _AppendExtraPath(strSettings.c_str());
    }


    if (m_strTmpDirectory.empty() == false)
    {
        fs::path full_path(fs::system_complete(fs::path(m_strTmpDirectory)));
        m_strTmpDirectory = path_standardize(full_path.string());
    }

    if (s_vecDaeFilepath.empty() == true)
    {
        m_vecDaeFilepath.clear();
        uResourceFlags &= ~(RESOURCE_IMPORT_COLLADA_OBJECT | RESOURCE_IMPORT_COLLADA_CAMERA | RESOURCE_IMPORT_COLLADA_LIGHT);
    }
    else
    {
        m_vecDaeFilepath.swap(s_vecDaeFilepath);
        foreach(auto& info, m_vecDaeFilepath)
        {
            fs::path full_path(fs::system_complete(fs::path(info.m_strFilepath)));
            info.m_strFilepath = path_standardize(full_path.string());
        }

        if (bUseDefaultLightCamera == true)
        {
            uResourceFlags &= ~(RESOURCE_IMPORT_COLLADA_CAMERA | RESOURCE_IMPORT_COLLADA_LIGHT);
        }
        else
        {
            if (bUseDefaultCamera == true)
                uResourceFlags &= ~(RESOURCE_IMPORT_COLLADA_CAMERA);

            if (bUseDefaultLight == true)
                uResourceFlags &= ~(RESOURCE_IMPORT_COLLADA_LIGHT);

            if (bAddDefaultLight == true)
                uResourceFlags |= RESOURCE_IMPORT_COLLADA_LIGHT | RESOURCE_IMPORT_XML_LIGHT;
        }

        if (m_vecDaeFilepath.empty() == false && string_iequals(s_strWinding, "clockwise") == true)
        {
            m_vecDaeFilepath.back().m_bClockwise = true;
        }
    }
    m_uResourceImportFlags = uResourceFlags;


    m_vecStrParam.swap(s_vecStrParam);


    if (fAbsGroundElevation != -FLT_MAX)
    {
        m_fGroundHeight = fAbsGroundElevation;
        m_bAbsoluteGroundHeight = true;
    }
    else
    {
        m_fGroundHeight = fGroundHeight;
        m_bAbsoluteGroundHeight = false;
    }

    {
        fGroundIntensity = max(0.f, fGroundIntensity);
        m_vGroundColor = max(vGroundColor * fGroundIntensity, make_float3(0, 0, 0));
        if (m_vGroundColor.x > 1.f || m_vGroundColor.y > 1.f || m_vGroundColor.z > 1.f)
        {
            float fMax = max(max(m_vGroundColor.x, m_vGroundColor.y), m_vGroundColor.z);
            m_vGroundColor *= 1.f / fMax;
        }
    }

    fEnvIntensity = max(fEnvIntensity, 0.f);
    if (fEnvIntensity == 0.f)
    {
        m_vEnvironmentColor = make_float3(0, 0, 0);
        m_strEnvironmentMap.clear();
    }
    else
    {
        vEnvColor = vEnvColor * fEnvIntensity;
        bool bEnvColorAnyValid = vEnvColor.x >= 0.f || vEnvColor.y >= 0.f || vEnvColor.z >= 0.f;
        if (bEnvColorAnyValid)
            vEnvColor = max(vEnvColor, make_float3(0, 0, 0));
        else
            vEnvColor = make_float3(0, 0, 0);
        if (m_strEnvironmentMap.empty() == false)
        {
            std::string strJoined;
            bool bExist = false;
            if (m_vecDaeFilepath.empty() == false)
            {
                foreach(const auto& info, m_vecDaeFilepath)
                {
                    strJoined = path_standardized_join(path_dirname(info.m_strFilepath), m_strEnvironmentMap);
                    if (strJoined.empty() == false)
                    {
                        m_strEnvironmentMap = strJoined;
                        bExist = true;
                        break;
                    }
                }
            }
            if (bExist == false)
            {
                strJoined = path_standardized_join(m_strExecutingPath, m_strEnvironmentMap);
                if (strJoined.empty() == false)
                {
                    m_strEnvironmentMap = strJoined;
                    bExist = true;
                }
            }
            if (bExist == true)
            {
                if (bEnvColorAnyValid == false)
                    m_vEnvironmentColor = make_float3(fEnvIntensity, fEnvIntensity, fEnvIntensity);
                else
                    m_vEnvironmentColor = vEnvColor;
            }
            else
            {
                m_vEnvironmentColor = make_float3(0, 0, 0);
            }
        }
        else
        {
            m_vEnvironmentColor = vEnvColor;
        }
    }
    m_fEnvironmentEffect = max(0.f, fEnvEffect);

    fLightIntensity = max(fLightIntensity, 0.f);
    if (fLightIntensity == 0.f)
    {
        m_vLightColor = make_float3(0, 0, 0);
        m_fLightIntensity = 0.f;
    }
    else
    {
        bool bLightColorAnyValid = vLightColor.x >= 0.f || vLightColor.y >= 0.f || vLightColor.z >= 0.f;
        if (bLightColorAnyValid)
            vLightColor = max(vLightColor, make_float3(0, 0, 0));
        else
            vLightColor = make_float3(1, 1, 1);
        m_vLightColor = vLightColor;
        m_fLightIntensity = fLightIntensity;
    }




    if (strEnvProjection == "equirectangular")
        m_eEnvironmentProjection = NODE_ENVIRONMENT_EQUIRECTANGULAR;
    else if (strEnvProjection == "mirrorball")
        m_eEnvironmentProjection = NODE_ENVIRONMENT_MIRROR_BALL;
    else if (strEnvProjection == "lightprobe")
        m_eEnvironmentProjection = NODE_ENVIRONMENT_LIGHT_PROBE;
    m_vEnvironmentEuler = vEnvEuler * (M_PI_F / 180.f);

    m_vPresetEuler = vLightEuler * (M_PI_F / 180.f);

    if (bViewAll == true)
        m_eCameraModType = CAMERA_MOD_VIEWALL;
    else if (bViewAsIs == true)
        m_eCameraModType = CAMERA_MOD_NONE;
    else
        m_eCameraModType = CAMERA_MOD_NEARFAR;

    if (bGround == true)
        m_eGroundType = GROUND_VISIBLE;
    else if (bShadowCatcher == true)
        m_eGroundType = GROUND_SHADOW_CATCHER;
    else
        m_eGroundType = GROUND_NONE;



    if (m_session_params.threads < 0)
    {
        int max_threads = system_cpu_thread_count();
        m_session_params.threads = max(max_threads + m_session_params.threads, 1);
    }


    m_buffer_params.full_width = m_buffer_params.width;
    m_buffer_params.full_height = m_buffer_params.height;

    //if(ssname == "osl")
    //	m_scene_params.shadingsystem = SHADINGSYSTEM_OSL;
    //else if(ssname == "svm")
    m_scene_params.shadingsystem = SHADINGSYSTEM_SVM;

    //#ifndef WITH_CYCLES_STANDALONE_GUI
    //	m_session_params.background = true;
    //#endif
    m_session_params.background = true;
    /* Use progressive rendering */
    m_session_params.progressive = false;
    m_session_params.progressive_refine = false;
    m_session_params.tile_order = TILE_BOTTOM_TO_TOP;
    m_session_params.start_resolution = 64;
    //m_session_params.keep_tile_buffers = true;
    m_session_params.benchmark_mode = m_bBenchmark;

    //{{ robobeg : 2017-10-25
    // scene parameter 들은 현재는 xml 에서 읽을 방법이 없다.
    m_scene_params.bvh_type = SceneParams::BVH_STATIC;
    m_scene_params.use_bvh_spatial_split = false;
    m_scene_params.use_bvh_unaligned_nodes = false;
    m_scene_params.num_bvh_time_steps = 0;
    m_scene_params.persistent_data = false;

    //}} robobeg : 2017-10-25


    /* find matching device */
    DeviceType device_type = DEVICE_NONE;
    vector<DeviceInfo>& devices = Device::available_devices();
    if (devicename.empty() == false)
    {
        device_type = Device::type_from_string(devicename.c_str());
    }
    else
    {
        foreach(DeviceInfo& device, devices)
        {
            if (device.type == DEVICE_CUDA)
            {
                device_type = DEVICE_CUDA;
                break;
            }
        }
        if (device_type == DEVICE_NONE)
        {
            foreach(DeviceInfo& device, devices)
            {
                if (device.type == DEVICE_CPU)
                {
                    device_type = DEVICE_CPU;
                    break;
                }
            }
        }
    }
    if (device_type == DEVICE_NONE)
    {
        LOG(ERROR) << "Unknown device: " << devicename.c_str();
        Exit(EXIT_FAILURE);
    }

    DeviceInfo device_info;
    bool device_available = false;

    if (device_type == DEVICE_CUDA || device_type == DEVICE_OPENCL)
    {
        vector<DeviceInfo> subdevices;
        int iCount = 0;
        foreach(DeviceInfo& device, devices)
        {
            if (device.type == device_type)
            {
                iCount++;
            }
        }
        if (device_index >= iCount)
            device_index = 0;


        if (multi == 0 || multi > 1)
        {
            iCount = 0;
            foreach(DeviceInfo& device, devices)
            {
                if (device.type == device_type)
                {
                    if (device_type == DEVICE_CUDA)
                    {
#ifdef WITH_CYCLES_DEVICE_CUDA
                        CUDAArchDriverVersion archFound;
                        std::string strWarning;
                        if (cuda_supported_architecture(device.num, strWarning, archFound) == true)
#endif WITH_CYCLES_DEVICE_CUDA
                        {
                            subdevices.push_back(device);
                            iCount++;
                        }
                        if (multi >= 1 && iCount >= multi)
                            break;
                    }
                }
            }
            if (subdevices.size() > 1)
            {
                devices.push_back(Device::get_multi_device(subdevices, m_session_params.threads, m_session_params.background));
                device_type = DEVICE_MULTI;
                device_index = 0;
            }
        }
    }
    //else if (device_type == DEVICE_MULTI )
    //{
    //    if (devices.size() == 1)
    //    {
    //        device_type = devices.front().type;
    //    }
    //    else
    //    {
    //        vector<DeviceInfo> subdevices;
    //        int iCount = 0;
    //        foreach(DeviceInfo& device, devices)
    //        {
    //            if (device.type == DEVICE_CUDA || device.type == DEVICE_OPENCL )
    //            {
    //                if (multi >= 1 && iCount >= multi)
    //                    continue;
    //                subdevices.push_back(device);
    //                iCount++;
    //            }
    //            else if (device.type == DEVICE_CPU)
    //            {
    //                subdevices.push_back(device);
    //            }
    //        }
    //        if (subdevices.size() > 1)
    //        {
    //            devices.push_back(Device::get_multi_device(subdevices, m_session_params.threads, m_session_params.background));
    //            device_type = DEVICE_MULTI;
    //        }
    //        else
    //        {
    //            device_type = subdevices.front().type;
    //        }
    //    }
    //}


#ifdef WITH_CYCLES_DEVICE_CUDA
    CUDAArchDriverVersion archFound;
    std::string strWarning;
#endif WITH_CYCLES_DEVICE_CUDA

    foreach(DeviceInfo& device, devices)
    {
        if (device_type == device.type)
        {
            if (device_index > 0)
                device_index--;
            else
            {
#ifdef WITH_CYCLES_DEVICE_CUDA
                if (device_type == DEVICE_CUDA)
                {
                    std::string strTmpWarning;
                    if (cuda_supported_architecture(device.num, strTmpWarning, archFound) == false)
                    {
                        if (strWarning.empty() == true)
                            strWarning = strTmpWarning;
                        continue;
                    }
                }
#endif WITH_CYCLES_DEVICE_CUDA

                m_session_params.device = device;
                device_available = true;
                break;
            }
        }
    }

#ifdef WITH_CYCLES_DEVICE_CUDA
    if (device_type == DEVICE_CUDA && ( m_session_params.device.type == DEVICE_NONE || !device_available ) )
    {
        if (strWarning.empty() == true)
        {
            strWarning = "No compatible CUDA driver is found.";
        }
        strWarning += " CPU is used for rendering.";
        device_type = DEVICE_CPU;
        foreach(DeviceInfo& device, devices)
        {
            if (device_type == DEVICE_CPU)
            {
                m_session_params.device = device;
                device_available = true;
                break;
            }
        }
        m_session_params.device_warnings = strWarning;
    }
#endif WITH_CYCLES_DEVICE_CUDA

	/* handle invalid configurations */
	if(m_session_params.device.type == DEVICE_NONE || !device_available)
	{
        LOG(ERROR) << "Unknown device: " << devicename.c_str();
        Exit(EXIT_FAILURE);
	}
//#ifdef WITH_OSL
//	else if(!(ssname == "osl" || ssname == "svm"))
//	{
//		fprintf(stderr, "Unknown shading system: %s\n", ssname.c_str());
//        Exit(EXIT_FAILURE);
//	}
//	else if (m_scene_params.shadingsystem == SHADINGSYSTEM_OSL &&m_session_params.device.type != DEVICE_CPU)
//	{
//		fprintf(stderr, "OSL shading system only works with CPU device\n");
//        Exit(EXIT_FAILURE);
//	}
//#endif
	else if(m_session_params.samples < 0)
	{
        LOG(ERROR) << "Invalid number of samples:  " << m_session_params.samples;
        Exit(EXIT_FAILURE);
	}
    else if (m_strFilepath == "")
    {
        LOG(ERROR) << "No settings file specified";
        Exit(EXIT_FAILURE);
    }


#ifdef _WIN32
    if (bHideConsole)
    {
        SetConsoleVisible(false);
    }
#endif 

    if (random_seed >= 0)
    {
        srand(random_seed);
        m_iRandomSeed = random_seed;
    }
    else
    {
        unsigned seed = time(NULL);
        srand(seed);
        m_iRandomSeed = (int)seed;
    }


	/* load scene */
	return _InitCyclesScene();
}


void    Cycles_Standalone::Exit(int exitcode, bool bWait)
{
    if ( exitcode != EXIT_SUCCESS )
    {
        LOG(ERROR) << "The simulation terminates abnormally.";
    }
    google::FlushLogFiles(google::GLOG_INFO);
    google::FlushLogFiles(google::GLOG_WARNING);
    google::FlushLogFiles(google::GLOG_ERROR);
    google::FlushLogFiles(google::GLOG_FATAL);


#ifdef WIN32
    if (bWait == true && GetConsoleVisible() == true )
    {
        fprintf(stderr, "Press any button to terminate.");
        /* Read console events until there is a key event.  Also returns on any error. */
        {
            HANDLE hConsoleInput = GetStdHandle(STD_INPUT_HANDLE);

            if (!ELEM(hConsoleInput, NULL, INVALID_HANDLE_VALUE) && FlushConsoleInputBuffer(hConsoleInput)) {
                for (;;) {
                    INPUT_RECORD buffer;
                    DWORD ignored;

                    if (!ReadConsoleInput(hConsoleInput, &buffer, 1, &ignored)) {
                        break;
                    }

                    if (buffer.EventType == KEY_EVENT) {
                        break;
                    }
                }
            }
        }
    }
#endif
    exit(exitcode);
}


bool    Cycles_Standalone::SaveMovie(PassType eLayer, int iCurrentSaveFrame)
{
    if (m_pMovieContext == nullptr)
    {
        m_movieConfig.strPath.clear();
        if (m_strMovieTmpDir.empty() == true)
        {
            if (m_strMovieTmpFile.empty() == false)
            {
                path_remove(path_join(m_strMovieCommonDir, m_strMovieTmpFile));
            }
        }
        else
        {
            path_remove_all(path_join(m_strMovieCommonDir, m_strMovieTmpDir));
        }
        m_strMovieCommonDir.clear();
        m_strMovieTmpDir.clear();
        m_strMovieTmpFile.clear();

        if (m_movieConfig.format.Is2ndPassRequired() == true )
        {
            std::string strffmpeg;
#ifdef _WIN32
            strffmpeg = path_standardized_join(GetExecutingpath(), "ffmpeg.exe");
#else  
            strffmpeg = path_standardized_join(GetExecutingpath(), "ffmpeg");
#endif //
            if (strffmpeg.empty() == true)
            {
                LOG(ERROR) << "Cannot locate the customized ffmpeg executable";
                return false;
            }
        }
    }

    std::string strOutputFilepath = g_upCyclesStandalone->GetOutputFilepath();

    if (strOutputFilepath.empty() == true
        || HavePassIDBuffer(eLayer) == false
        || m_movieConfig.format.container.empty() == true
        || m_movieConfig.format.encoder.empty() == true )
        return false;

    const BufferParams& buffer_params = m_buffer_params;
    int iDBWidth = buffer_params.width;
    int iDBHeight = buffer_params.height;

    std::vector<unsigned char>  vecbDisplayBuffer;
    const int channels = 4;
    vecbDisplayBuffer.resize(iDBWidth * iDBHeight * channels);
    {
        BoundBox2Di box;
        std::vector<float>	        vecfCopiedBuffer;
        vecfCopiedBuffer.resize(iDBWidth * iDBHeight * 4);
        if (GetModifiedBuffer(eLayer, box, vecfCopiedBuffer, true, false) == false)
        {
            return false;
        }

        int bwidth = box.width();
        const float* pf = vecfCopiedBuffer.data();
        //unsigned char * pb = vecbDisplayBuffer.data() + (iDBHeight - 1) * iDBWidth * channels;
        unsigned char * pb = vecbDisplayBuffer.data();
        int stride = iDBWidth * channels;

        int x, y;
        for (y = 0; y < iDBHeight; y++)
        {
            for (x = 0; x < iDBWidth; x++, pb += channels, pf += 4)
            {
                pb[0] = _ftochar(color_scene_linear_to_srgb(pf[0]));
                pb[1] = _ftochar(color_scene_linear_to_srgb(pf[1]));
                pb[2] = _ftochar(color_scene_linear_to_srgb(pf[2]));
                pb[3] = 255;
            }
        }
    }

    if (m_pMovieContext == nullptr)
    {
        m_movieConfig.rectx = iDBWidth;
        m_movieConfig.recty = iDBHeight;
        m_movieConfig.xasp = 1.f;
        m_movieConfig.yasp = 1.f;
        m_movieConfig.num_frames = m_iFramesToRender;
        m_movieConfig.frs_sec = m_iFps;
        m_movieConfig.frs_sec_base = m_fFpsBase;

        m_strMovieTmpDir = _CreateTempPath(strOutputFilepath, m_strMovieCommonDir);
        m_strMovieTmpFile = _CreateTempFile();
        m_movieConfig.strPath = path_join(path_join(m_strMovieCommonDir, m_strMovieTmpDir), m_strMovieTmpFile);

        //m_movieConfig.extension = false;

        m_pMovieHandle = BKE_movie_handle_get(m_movieConfig);
        if (m_pMovieHandle == nullptr)
            return false;

        m_pMovieContext = m_pMovieHandle->context_create(m_movieConfig);
        if (m_pMovieContext == nullptr )
            return false;

        if (m_pMovieHandle->start_movie(m_pMovieContext) == false )
        {
            return false;
        }
    }
    m_pMovieHandle->append_movie(m_pMovieContext, iCurrentSaveFrame, (int*)vecbDisplayBuffer.data());

    return true;
}


std::string Cycles_Standalone::_CreateTempFile(const std::string& strExt)
{
    std::string strTmpFile;
    int iCount = (m_iTmpFileCount__atomic++);
    return string_printf("_f%06d", iCount) + strExt;
}

std::string Cycles_Standalone::_CreateTempPath(const std::string& strFilepath_, std::string& strDirOut)
{
    if ( m_strTmpDirectory.empty() == false )
    {
        std::string strDir = m_strTmpDirectory;
        std::string strWorkingTmpDir = path_join(strDir, "_dXXXXXX");
        size_t szTmpDirSize = strWorkingTmpDir.size();
        std::vector<char> vecTmpDir;
        vecTmpDir.assign(strWorkingTmpDir.begin(), strWorkingTmpDir.end());
        vecTmpDir.push_back('\0');

#ifdef _WIN32
        if (_mktemp_s(vecTmpDir.data(), vecTmpDir.size()) == 0)
        {
            strWorkingTmpDir.assign(vecTmpDir.begin(), vecTmpDir.begin() + szTmpDirSize);
            create_directories_recursively(strWorkingTmpDir);
        }
#else  
        mkdtemp(vecTmpDir.data());
        strWorkingTmpDir.assign(vecTmpDir.begin(), vecTmpDir.begin() + szTmpDirSize);
#endif 

        if (path_is_directory(strWorkingTmpDir))
        {
            strDirOut = strDir;
            std::string strTmpDir;
            strTmpDir.assign(vecTmpDir.begin() + szTmpDirSize - 8, vecTmpDir.begin() + szTmpDirSize);
            return strTmpDir;
        }
    }

    {
        fs::path full_path(fs::system_complete(fs::path(strFilepath_)));
        std::string strFilepath = path_standardize(full_path.string());
        std::string strFile;
        std::string strDir;
        path_split(strFilepath, strDir, strFile);

        std::string strWorkingTmpDir = path_join(strDir, "_dXXXXXX");
        size_t szTmpDirSize = strWorkingTmpDir.size();
        std::vector<char> vecTmpDir;
        vecTmpDir.assign(strWorkingTmpDir.begin(), strWorkingTmpDir.end());
        vecTmpDir.push_back('\0');

#ifdef _WIN32
        if (_mktemp_s(vecTmpDir.data(), vecTmpDir.size()) == 0)
        {
            strWorkingTmpDir.assign(vecTmpDir.begin(), vecTmpDir.begin() + szTmpDirSize);
            create_directories_recursively(strWorkingTmpDir);
        }
#else  
        mkdtemp(vecTmpDir.data());
        strWorkingTmpDir.assign(vecTmpDir.begin(), vecTmpDir.begin() + szTmpDirSize);
#endif 

        if (path_is_directory(strWorkingTmpDir))
        {
            strDirOut = strDir;
            std::string strTmpDir;
            strTmpDir.assign(vecTmpDir.begin() + szTmpDirSize - 8, vecTmpDir.begin() + szTmpDirSize);
            return strTmpDir;
        }

        strDirOut = strDir;
        return std::string();
    }

}




bool     Cycles_Standalone::SaveImage(const char* pszFilepath, PassType eLayer, ImageFormat format)
{
    if (pszFilepath == nullptr || pszFilepath[0] == 0 || HavePassIDBuffer(eLayer) == false)
        return false;

    std::string strExt = boost::algorithm::to_lower_copy(path_ext(pszFilepath));
    unsigned uSub = 0;
    EImageFormat eformat = util_image_format_from_ext(strExt.c_str(), uSub);
    if (eformat == IMAGE_FORMAT_UNDEFINED )
        return false;

    if (format.format == IMAGE_FORMAT_UNDEFINED)
    {
        bool bImageSet = false;
        foreach(const ImageFormat& format_, m_vecImageFormat)
        {
            if (format_.format == eformat
                && (format_.nchannels == 3 && !m_bTransparent || format_.nchannels == 4 && m_bTransparent))
            {
                format = format_;
                bImageSet = true;
                break;
            }
        }
        if (bImageSet == false)
        {
            foreach(const ImageFormat& format_, m_vecImageFormat)
            {
                if (format_.format == eformat)
                {
                    format = format_;
                    bImageSet = true;
                    break;
                }
            }
        }
        if (bImageSet == false)
            return false;
    }
    else if ( format.format != eformat )
    {
        return false;
    }

    int channels = format.nchannels;
    if (false == (channels == 1 || channels == 3 || channels == 4))
        return false;

    size_t elmsize = 1;
    switch (format.channel_type)
    {
    case TypeDesc::UINT8:
        elmsize = 1;
        break;
    case TypeDesc::UINT16:
        elmsize = 2;
        break;
    case TypeDesc::UINT32:
        elmsize = 4;
        break;
    case TypeDesc::FLOAT:
        elmsize = 4;
        break;
    default:
        return false;
    }

    const BufferParams& buffer_params = m_buffer_params;
    int iDBWidth = buffer_params.width;
    int iDBHeight = buffer_params.height;


    std::vector<unsigned char>  vecbDisplayBuffer;
    vecbDisplayBuffer.resize(iDBWidth * iDBHeight * (elmsize * channels ));

    {
        BoundBox2Di box;
        std::vector<float>	        vecfCopiedBuffer;
        vecfCopiedBuffer.resize(iDBWidth * iDBHeight * 4);
        if (GetModifiedBuffer(eLayer, box, vecfCopiedBuffer, true, false) == false)
        {
            return false;
        }

        int bwidth = box.width();
        const float* pf = vecfCopiedBuffer.data();

        int stride = iDBWidth * channels;
        int x, y;
        float from_straight[4];
        float from_max[4];

        switch (format.channel_type)
        {
        case TypeDesc::UINT8:
            {
                unsigned char * pb = vecbDisplayBuffer.data() + (iDBHeight - 1) * iDBWidth * (elmsize * channels);
                switch (channels)
                {
                case 1:
                    for (y = 0; y < iDBHeight; y++, pb -= stride * 2)
                    {
                        for (x = 0; x < iDBWidth; x++, pb += channels, pf += 4)
                        {
                            pb[0] = _ftochar(color_scene_linear_to_srgb(linear_rgb_to_gray(make_float3(pf[0], pf[1], pf[2]))));
                        }
                    }
                    break;
                case 3:
                    for (y = 0; y < iDBHeight; y++, pb -= stride * 2)
                    {
                        for (x = 0; x < iDBWidth; x++, pb += channels, pf += 4)
                        {
                            pb[0] = _ftochar(color_scene_linear_to_srgb(pf[0]));
                            pb[1] = _ftochar(color_scene_linear_to_srgb(pf[1]));
                            pb[2] = _ftochar(color_scene_linear_to_srgb(pf[2]));
                        }
                    }
                    break;
                default: // case 4:
                    for (y = 0; y < iDBHeight; y++, pb -= stride * 2)
                    {
                        for (x = 0; x < iDBWidth; x++, pb += channels, pf += 4)
                        {
                            from_straight[0] = color_scene_linear_to_srgb(pf[0]);
                            from_straight[1] = color_scene_linear_to_srgb(pf[1]);
                            from_straight[2] = color_scene_linear_to_srgb(pf[2]);
                            from_straight[3] = clamp(pf[3], 0.f, 1.f);
                            unsigned char cAlpha = _ftochar(from_straight[3]);
                            if (m_bAlphaAdjust == false || cAlpha == 0 || cAlpha == 255)
                            {
                                pb[0] = _ftochar(from_straight[0]);
                                pb[1] = _ftochar(from_straight[1]);
                                pb[2] = _ftochar(from_straight[2]);
                                pb[3] = cAlpha;
                            }
                            else
                            {
                                float fNegAlpha = clamp(1.f - from_straight[3], 0.f, 1.f);
                                from_max[0] = color_scene_linear_to_srgb(pf[0] + fNegAlpha);
                                from_max[1] = color_scene_linear_to_srgb(pf[1] + fNegAlpha);
                                from_max[2] = color_scene_linear_to_srgb(pf[2] + fNegAlpha);
                                from_max[3] = from_straight[3];

                                float fLumDif = clamp(1.f - ((from_max[0] - from_straight[0])*0.30f + (from_max[1] - from_straight[1])*0.59f + (from_max[2] - from_straight[2]) * 0.11f), 0.f, 1.f);
                                float fAlpha = clamp(max(from_straight[3], fLumDif), 0.f, 1.f);
                                pb[0] = _ftochar(from_straight[0]);
                                pb[1] = _ftochar(from_straight[1]);
                                pb[2] = _ftochar(from_straight[2]);
                                pb[3] = _ftochar(fAlpha);
                            }
                        }
                    }
                    break;
                }
            }
            break;
        case TypeDesc::UINT16:
            {
                unsigned short * pw = (unsigned short *)(vecbDisplayBuffer.data() + (iDBHeight - 1) * iDBWidth * (elmsize * channels));
                switch (channels)
                {
                case 1:
                    for (y = 0; y < iDBHeight; y++, pw -= stride * 2)
                    {
                        for (x = 0; x < iDBWidth; x++, pw += channels, pf += 4)
                        {
                            pw[0] = _ftoshort(color_scene_linear_to_srgb(linear_rgb_to_gray(make_float3(pf[0], pf[1], pf[2]))));
                        }
                    }
                    break;
                case 3:
                    for (y = 0; y < iDBHeight; y++, pw -= stride * 2)
                    {
                        for (x = 0; x < iDBWidth; x++, pw += channels, pf += 4)
                        {
                            pw[0] = _ftoshort(color_scene_linear_to_srgb(pf[0]));
                            pw[1] = _ftoshort(color_scene_linear_to_srgb(pf[1]));
                            pw[2] = _ftoshort(color_scene_linear_to_srgb(pf[2]));
                        }
                    }
                    break;
                default: // case 4:
                    for (y = 0; y < iDBHeight; y++, pw -= stride * 2)
                    {
                        for (x = 0; x < iDBWidth; x++, pw += channels, pf += 4)
                        {
                            from_straight[0] = color_scene_linear_to_srgb(pf[0]);
                            from_straight[1] = color_scene_linear_to_srgb(pf[1]);
                            from_straight[2] = color_scene_linear_to_srgb(pf[2]);
                            from_straight[3] = clamp(pf[3], 0.f, 1.f);
                            unsigned short cAlpha = _ftoshort(from_straight[3]);
                            if (m_bAlphaAdjust == false || cAlpha == 0 || cAlpha == 65535)
                            {
                                pw[0] = _ftoshort(from_straight[0]);
                                pw[1] = _ftoshort(from_straight[1]);
                                pw[2] = _ftoshort(from_straight[2]);
                                pw[3] = cAlpha;
                            }
                            else
                            {
                                float fNegAlpha = clamp(1.f - from_straight[3], 0.f, 1.f);
                                from_max[0] = color_scene_linear_to_srgb(pf[0] + fNegAlpha);
                                from_max[1] = color_scene_linear_to_srgb(pf[1] + fNegAlpha);
                                from_max[2] = color_scene_linear_to_srgb(pf[2] + fNegAlpha);
                                from_max[3] = from_straight[3];

                                float fLumDif = clamp(1.f - ((from_max[0] - from_straight[0])*0.30f + (from_max[1] - from_straight[1])*0.59f + (from_max[2] - from_straight[2]) * 0.11f), 0.f, 1.f);
                                float fAlpha = clamp(max(from_straight[3], fLumDif), 0.f, 1.f);
                                pw[0] = _ftoshort(from_straight[0]);
                                pw[1] = _ftoshort(from_straight[1]);
                                pw[2] = _ftoshort(from_straight[2]);
                                pw[3] = _ftoshort(fAlpha);
                            }
                        }
                    }
                    break;
                }
            }
            break;
        case TypeDesc::UINT32:
            {
                unsigned int * pu = (unsigned int *)(vecbDisplayBuffer.data() + (iDBHeight - 1) * iDBWidth * (elmsize * channels));
                switch (channels)
                {
                case 1:
                    for (y = 0; y < iDBHeight; y++, pu -= stride * 2)
                    {
                        for (x = 0; x < iDBWidth; x++, pu += channels, pf += 4)
                        {
                            pu[0] = _ftoint(color_scene_linear_to_srgb(linear_rgb_to_gray(make_float3(pf[0], pf[1], pf[2]))));
                        }
                    }
                    break;
                case 3:
                    for (y = 0; y < iDBHeight; y++, pu -= stride * 2)
                    {
                        for (x = 0; x < iDBWidth; x++, pu += channels, pf += 4)
                        {
                            pu[0] = _ftoint(color_scene_linear_to_srgb(pf[0]));
                            pu[1] = _ftoint(color_scene_linear_to_srgb(pf[1]));
                            pu[2] = _ftoint(color_scene_linear_to_srgb(pf[2]));
                        }
                    }
                    break;
                default: // case 4:
                    for (y = 0; y < iDBHeight; y++, pu -= stride * 2)
                    {
                        for (x = 0; x < iDBWidth; x++, pu += channels, pf += 4)
                        {
                            from_straight[0] = color_scene_linear_to_srgb(pf[0]);
                            from_straight[1] = color_scene_linear_to_srgb(pf[1]);
                            from_straight[2] = color_scene_linear_to_srgb(pf[2]);
                            from_straight[3] = clamp(pf[3], 0.f, 1.f);
                            unsigned int cAlpha = _ftoint(from_straight[3]);
                            if (m_bAlphaAdjust == false || cAlpha == 0 || cAlpha == 4294967295u)
                            {
                                pu[0] = _ftoint(from_straight[0]);
                                pu[1] = _ftoint(from_straight[1]);
                                pu[2] = _ftoint(from_straight[2]);
                                pu[3] = cAlpha;
                            }
                            else
                            {
                                float fNegAlpha = clamp(1.f - from_straight[3], 0.f, 1.f);
                                from_max[0] = color_scene_linear_to_srgb(pf[0] + fNegAlpha);
                                from_max[1] = color_scene_linear_to_srgb(pf[1] + fNegAlpha);
                                from_max[2] = color_scene_linear_to_srgb(pf[2] + fNegAlpha);
                                from_max[3] = from_straight[3];

                                float fLumDif = clamp(1.f - ((from_max[0] - from_straight[0])*0.30f + (from_max[1] - from_straight[1])*0.59f + (from_max[2] - from_straight[2]) * 0.11f), 0.f, 1.f);
                                float fAlpha = clamp(max(from_straight[3], fLumDif), 0.f, 1.f);
                                pu[0] = _ftoint(from_straight[0]);
                                pu[1] = _ftoint(from_straight[1]);
                                pu[2] = _ftoint(from_straight[2]);
                                pu[3] = _ftoint(fAlpha);
                            }
                        }
                    }
                    break;
                }
            }
            break;
        default://case TypeDesc::FLOAT:
            {
                float * pdf = (float *)(vecbDisplayBuffer.data() + (iDBHeight - 1) * iDBWidth * (elmsize * channels));
                switch (channels)
                {
                case 1:
                    for (y = 0; y < iDBHeight; y++, pdf -= stride * 2)
                    {
                        for (x = 0; x < iDBWidth; x++, pdf += channels, pf += 4)
                        {
                            pdf[0] = linear_rgb_to_gray(make_float3(pf[0], pf[1], pf[2]));
                        }
                    }
                    break;
                case 3:
                    for (y = 0; y < iDBHeight; y++, pdf -= stride * 2)
                    {
                        for (x = 0; x < iDBWidth; x++, pdf += channels, pf += 4)
                        {
                            pdf[0] = clamp(pf[0], 0.f, 1.f);
                            pdf[1] = clamp(pf[1], 0.f, 1.f);
                            pdf[2] = clamp(pf[2], 0.f, 1.f);
                        }
                    }
                    break;
                default: // case 4:
                    for (y = 0; y < iDBHeight; y++, pdf -= stride * 2)
                    {
                        for (x = 0; x < iDBWidth; x++, pdf += channels, pf += 4)
                        {
                            from_straight[0] = clamp(pf[0], 0.f, 1.f);
                            from_straight[1] = clamp(pf[1], 0.f, 1.f);
                            from_straight[2] = clamp(pf[2], 0.f, 1.f);
                            from_straight[3] = clamp(pf[3], 0.f, 1.f);
                            float cAlpha = from_straight[3];
                            if (m_bAlphaAdjust == false || cAlpha == 0.f || cAlpha == 1.f)
                            {
                                pdf[0] = from_straight[0];
                                pdf[1] = from_straight[1];
                                pdf[2] = from_straight[2];
                                pdf[3] = cAlpha;
                            }
                            else
                            {
                                float fNegAlpha = clamp(1.f - from_straight[3], 0.f, 1.f);
                                from_max[0] = color_scene_linear_to_srgb(pf[0] + fNegAlpha);
                                from_max[1] = color_scene_linear_to_srgb(pf[1] + fNegAlpha);
                                from_max[2] = color_scene_linear_to_srgb(pf[2] + fNegAlpha);
                                from_max[3] = from_straight[3];

                                float fLumDif = clamp(1.f - ((from_max[0] - color_scene_linear_to_srgb(from_straight[0]))*0.30f 
                                    + (from_max[1] - color_scene_linear_to_srgb(from_straight[1]))*0.59f 
                                    + (from_max[2] - color_scene_linear_to_srgb(from_straight[2])) * 0.11f), 0.f, 1.f);
                                float fAlpha = clamp(max(from_straight[3], fLumDif), 0.f, 1.f);
                                pdf[0] = from_straight[0];
                                pdf[1] = from_straight[1];
                                pdf[2] = from_straight[2];
                                pdf[3] = fAlpha;
                            }
                        }
                    }
                    break;
                }
            }
            break;
        }//switch
    }

    std::string strFilePath(pszFilepath);
    std::string strCommonDir;
    std::string strTmpDir = _CreateTempPath(strFilePath, strCommonDir);
    std::string strTmpFile = _CreateTempFile(path_ext(strFilePath));
    bool bRet = false;

    std::string strTmpPath = path_join(path_join(strCommonDir, strTmpDir), strTmpFile);
    ImageOutput *out = ImageOutput::create(strTmpPath.c_str());
    if (out != nullptr)
    {
        int specchannels = channels;
        if (specchannels == 4 && !out->supports("alpha"))
            specchannels = 3;

        ImageSpec spec(iDBWidth, iDBHeight, specchannels, format.channel_type);
        if (format.attributes.empty() == false)
        {
            foreach(const ImageAttribute& attribute, format.attributes)
            {
                spec.attribute(attribute.name, attribute.type, attribute.value);
            }
        }

        if (out->open(strTmpPath.c_str(), spec) == false)
        {
            ImageOutput::destroy(out);
            goto out;
        }

        bool bWriteImage = out->write_image(format.channel_type, (char*)vecbDisplayBuffer.data()
            , channels*elmsize, AutoStride, AutoStride);
        ImageOutput::destroy(out);

        if (bWriteImage == false)
        {
            goto out;
        }

        {
            path_remove(strFilePath);
            fs::path tmp_path = fs::path(strTmpPath);
            fs::path to_path = fs::path(strFilePath);

            boost::system::error_code er;
            fs::rename(tmp_path, to_path, er);
            if (er)
            {
                goto out;
            }
            bRet = true;
        }
    }
out:

    if (strTmpDir.empty() == true )
    {
        path_remove(strTmpPath);
    }
    else
    {
        path_remove_all(path_join(strCommonDir, strTmpDir));
    }

    return bRet;
}

#ifdef _WIN32
bool    Cycles_Standalone::GetConsoleVisible()
{
    HWND hwnd = ::GetConsoleWindow();
    if (hwnd != NULL)
    {
        return ::IsWindowVisible(hwnd);
    }
    return false;
}

void    Cycles_Standalone::SetConsoleVisible(bool bVisible)
{
    HWND hwnd = ::GetConsoleWindow();
    if (hwnd != NULL)
    {
        ::ShowWindow(hwnd, (bVisible == true) ? SW_RESTORE : SW_HIDE);
    }
}
#endif 



CCL_NAMESPACE_END

using namespace ccl;



int main(int argc, const char **argv)
{
    g_upCyclesStandalone.reset(new Cycles_Standalone);


	//{
	//	SetThreadLocaleEx(MAKELANGID(LANG_ENGLISH, SUBLANG_ENGLISH_US));
	//	boost::locale::generator gen;
	//	std::locale::global(gen("en_US.UTF-8"));
	//}
#ifdef _WIN32
    char myPath[_MAX_PATH + 1];
    ::GetModuleFileName(NULL, myPath, _MAX_PATH);
    g_upCyclesStandalone->SetExecutingpath(path_standardize(path_dirname(myPath)));
#elif defined (__APPLE__)
    {
        //char myPath[1024];
        //uint32_t size = sizeof(myPath);
        //_NSGetExecutablePath(myPath, &size);
        fs::path full_path(fs::current_path());
        g_upCyclesStandalone->SetExecutingpath(path_standardize(full_path.string()));
    }
#else 
    char myPath[1024] = { 0 };
    readlink("/proc/self/exe", myPath, 1024);
    g_upCyclesStandalone->SetExecutingpath(path_standardize(path_dirname(myPath)));
#endif

    util_logging_init(argv[0]);

    movie_init();

    {
        fs::path full_path(fs::current_path());
        g_upCyclesStandalone->SetWorkingpath( path_standardize(full_path.string()) );
    }

    {
        std::string str = path_join(g_upCyclesStandalone->GetExecutingpath(), "lib");
#ifdef WITH_CYCLES_DEVICE_CUDA
        if (path_exists(str) && path_is_directory(str))
        {
            str = g_upCyclesStandalone->GetExecutingpath();
        }
        else
        {
            str = path_join(g_upCyclesStandalone->GetExecutingpath() , "2.79/scripts/addons/cycles/lib");
            if (path_exists(str) && path_is_directory(str))
            {
                str = path_join(g_upCyclesStandalone->GetExecutingpath(), "2.79/scripts/addons/cycles");
            }
            else
            {
                fprintf(stderr, "Cannot locate CUDA binaries.");
                return EXIT_FAILURE;
            }
        }
#endif /* WITH_CYCLES_DEVICE_CUDA */
        path_init(str, g_upCyclesStandalone->GetWorkingpath());
    }


    int ret = EXIT_SUCCESS;

	bool bRet = g_upCyclesStandalone->ParseOptions(argc, argv);
	if (bRet == false)
	{
		fprintf(stderr, "parse failed\n");
		ret = 1;
	}
	else
	{
#ifdef _WIN32
        ::DisableProcessWindowsGhosting();
#endif _WIN32

#ifdef WITH_CYCLES_STANDALONE_GUI
		if (g_upCyclesStandalone->IsBackground() == true)
		{
#endif
			printf("background : true\n");
			g_upCyclesStandalone->InitCyclesSession();
			g_upCyclesStandalone->WaitCyclesSession( false );
			ret = (g_upCyclesStandalone->GetCyclesStatus() == Cycles_Standalone::CYCLES_STATUS_FINISHED_OK) ? EXIT_SUCCESS: EXIT_FAILURE;
			g_upCyclesStandalone->ExitCyclesSession();
#ifdef WITH_CYCLES_STANDALONE_GUI
		}
		else 
		{
			printf("background : false\n");

			//string title = "Cycles: " + path_filename(options.m_strFilepath);

	//		/* init/exit are callback so they run while GL is initialized */
	//		view_main_loop(title.c_str(), options.m_iWidth, options.m_iHeight,
	//			session_init, session_exit, resize, display, keyboard, 
	////{{ robobeg : 2017-10-16
	//			mouse,
	////}} robobeg : 2017-10-16
	//			motion,
	////{{ robobeg : 2017-10-16
	//			idle,
	//			nullptr
	////}} robobeg : 2017-10-16
	//			);

            g_cyclesUI.EnterMainLoop(g_upCyclesStandalone->IsMenuUI());

		}
#endif
	}

	google::FlushLogFiles(google::GLOG_INFO);

	return ret;
}


