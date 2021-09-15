#ifndef __EYESIGHT_STANDALONE_H__
#define __EYESIGHT_STANDALONE_H__


#include <string>
#include <vector>
#include <atomic>
#include <memory>
#include <boost/optional.hpp>

#include "kernel/kernel_types.h"

#include "render/session.h"
#include "render/scene.h"
#include "render/buffers.h"

#include "util/util_color.h"
#include "util/util_thread.h"
#include "util/util_boundbox.h"
#include "util/util_time.h"
#include "app/eyesight_standalone_defines.h"

#include "movie/movie_writeavi.h"
#include "movie/movie_format.h"
#include "movie/image_format.h"


CCL_NAMESPACE_BEGIN

class RenderTile;
class Postprocess;

std::string				timecode_string_from_time_simple(const double time_seconds);

class Cycles_Standalone
{
public:

    enum ECyclesStatus
    {
        CYCLES_STATUS_ERROR = 0,
        CYCLES_STATUS_IN_PROGRESS = 1,
        CYCLES_STATUS_FINISHED_OK = 2,
        CYCLES_STATUS_FINISHED_ERROR = 3,
        CYCLES_STATUS_CANCELED = 4,
    };


	/*CONSTRUCTOR*/		Cycles_Standalone();
	/*DESTRUCTOR*/		~Cycles_Standalone();

	bool				ParseOptions(int argc, const char **argv);

    ECyclesStatus       GetCyclesStatus() const { return m_eCyclesStatus; }

	void				InitCyclesSession();

    void                WaitCyclesSession(bool bAsync);
	void				ExitCyclesSession();

	//Scene*				GetScene();
    Session*			GetSession() { return m_pSession; }
	const std::string&	GetFilepath() const;
    const std::string&  GetOutputFilepath() const;
	void				_SetFilepath(const char* pszFile);
    void                _AppendExtraPath(const char* pszFile);
#ifdef WITH_CYCLES_STANDALONE_GUI
    bool				IsBackground() const { return m_bBackground;  }
#else   WITH_CYCLES_STANDALONE_GUI
    bool                IsBackground() const { return true; }
#endif  WITH_CYCLES_STANDALONE_GUI
    bool                IsProgress() const { return m_bProgressLine; }
    bool                IsAutoExit() const { return m_bAutoExit; }
    bool				IsSimulationInProgress();
    const BufferParams& GetBufferParams() const { return m_buffer_params; }

    bool                GetModifiedBuffer( PassType eIDType, BoundBox2Di& box, std::vector<float>& vecBuffer_, bool bForce_ = false, bool bChangeState = false );

    const float*        _GetPassBuffer_Exclusive(PassType passID);
    bool                _SetPostprocessBuffer(int width, int height, const float* data, const float* depth);

    static PassType     _get_pass_type(const char* pName);
    static const char*  _get_pass_name(PassType type);

    bool                HavePassIDBuffer(PassType type);

    enum EResultFlag
    {
        RESULT_NONE = 0,
        RESULT_READY = 1,
        RESULT_ONCE_READY = 2,
    };
    unsigned            GetSimultionResultReady() const { return m_uSimulationResultReady; }
    bool                HasPostprocess() const;
    unsigned            GetPostprocessResultReady() const { return m_uPostprocessResultReady;  }
    bool                IsMenuUI() const { return m_bMenuUI; }
    bool                IsAnimation() const { return m_bAnimation; }
    bool                IsCyclic() const { return m_bAnimation && m_bCyclic; }
    int                 GetFrameStart() const { return m_iFrameStart; }
    int                 GetFrameEnd() const { return m_iFrameEnd; }
    int                 GetFrameCurrent() const { return m_iFrameCurrent; }
    int                 GetFramesToRender() const { return m_iFramesToRender; }
    int                 GetFrameCount() const { return m_iFrameCount; }
    double              GetFrameTime() const 
    { 
        if (m_dAnimationFrameTime != 0.0)
        {
            return (m_dAnimationPreFrameTime != 0.0) ? m_dAnimationFrameTime - m_dAnimationPreFrameTime : m_dAnimationFrameTime - m_dAnimationStartTime;
        }
        return 0.0;
    }
    double              GetPreFrameTime() const { return (m_dAnimationPreFrameTime != 0.0) ? m_dAnimationPreFrameTime - m_dAnimationStartTime : 0.0; }

    bool                IsUsingDenoising() const { return m_session_params.use_denoising; }
    int                 GetFrameRadius() const;
    int                 GetFinalFrameRadius() const;

    void                Exit(int exitcode, bool bWait = true);

    void                SetWorkingpath(const std::string& str) { m_strWorkingpath = str; }
    const std::string& GetWorkingpath() const { return m_strWorkingpath;  }
    void                SetExecutingpath(const std::string& str) { m_strExecutingPath = str; }
    const std::string& GetExecutingpath() const { return m_strExecutingPath; }

    bool                SaveImage(const char* pszFilepath, PassType eLayer, ImageFormat format = ImageFormat());
    bool                SaveMovie(PassType eLayer, int iCurrentSaveFrame);

#ifdef  _WIN32
    bool                GetConsoleVisible();
    void                SetConsoleVisible(bool bVisible);
#endif  _WIN32

private:

	bool				_InitCyclesScene();
    void                _ResetVecBuffers();
    void                _UpdateAnimation();

	void				_WriteRenderTileCB__devicetask(RenderTile& rtile, bool bUpdate, bool bHeightlight);

    void                _session_print_status();

    void                _SetDefaultMovieFormat();
    static  int         _extra_path_parse(int argc, const char *argv[]);

    std::string         _CreateTempPath( const std::string& strFilepath, std::string& strBaseDir );
    std::string         _CreateTempFile( const std::string& strExt = std::string());

private:

    Device*             m_pDevice;
	Session*			m_pSession;
	Scene*				m_pScene;

    std::string         m_strWorkingpath;
    std::string         m_strExecutingPath;

	std::string			m_strFilepath;
    std::vector<std::string>
                        m_vecExtraPath;
    std::vector<DaeFileInfo>
                        m_vecDaeFilepath;
    std::vector<std::string>
                        m_vecStrParam;
    std::string         m_strOutputFilepath;
    std::string         m_strPostprocess;
    std::string         m_strCamera;
    std::string         m_strPreset;
    float3              m_vPresetEuler;
//{{ azureheaven: 20190228, spot control
	std::string			m_strNodeIdToHide;
//}} azureheaven: 20190228, spot control

    std::string         m_strEnvironmentMap;
    float3              m_vEnvironmentColor;
    float               m_fEnvironmentEffect;
    NodeEnvironmentProjection
                        m_eEnvironmentProjection;
    float3              m_vEnvironmentEuler;

    float3              m_vLightColor;
    float               m_fLightIntensity;

    bool                m_bShowLight;
    ECameraModType      m_eCameraModType;
    //bool                m_bDaeClockwiseWinding;
    uint                m_uResourceImportFlags;
	std::string			m_strLogFile;
	SceneParams			m_scene_params;
	BufferParams		m_buffer_params;
	SessionParams		m_session_params;
	bool				m_bBackground;
    bool                m_bProgressLine;
    bool                m_bAutoExit;
	bool				m_bQuiet;
    bool                m_bDestructor;
    bool                m_bMenuUI;
	//bool show_help, interactive, pause;
	bool				m_bInteractive, m_bPause;
    EGroundType         m_eGroundType;
    float3              m_vGroundColor;
    std::string         m_strGroundMaterial;
    float               m_fGroundHeight;
    bool                m_bAbsoluteGroundHeight;
   
    bool                m_bTransparent;
    bool                m_bAlphaAdjust;
    int                 m_iRandomSeed;
    bool                m_bUseAnimatedSeed;

    bool                m_bInSimulation;
    Postprocess*        m_pPostprocess;
    unsigned            m_uSimulationResultReady;
    unsigned            m_uPostprocessResultReady;

	thread_mutex		m_mutexVecBuffer__mutex;
    int                 m_aiBufferComponents[PASS_POSTPROCESS_END];
    std::vector<float>	m_avecBuffer__mutex[PASS_POSTPROCESS_END];
    PassType            m_eBufferPassID__mutex;
    BoundBox2Di         m_BufferModifiedBox__mutex;

    bool                m_bBenchmark;
    scoped_timer        m_scopedTimer;
    double              m_dLastStatusTime;
    ECyclesStatus       m_eCyclesStatus;	
    bool                m_bAnimation;
    bool                m_bCyclic;
    float               m_fTimeStart;
    float               m_fTimeEnd;
    int                 m_iFrameStart;
    int                 m_iFrameEnd;
    int                 m_iFrameCurrent;
    float               m_fSubFrame;
    int                 m_iFramesToRender;
    int                 m_iFps;
    float               m_fFpsBase;
    int                 m_iFrameCount;

    double              m_dAnimationStartTime;
    double              m_dAnimationPreFrameTime;
    double              m_dAnimationFrameTime;

    ImageFormat         m_imageFormat;
    //unsigned            m_uImageSubformat;
    std::string         m_strMovieFormat;
    std::string         m_strImageFormat;
    MovieConfig         m_movieConfig;
    std::string         m_strMovieCommonDir;
    std::string         m_strMovieTmpDir;
    std::string         m_strMovieTmpFile;
    bMovieHandle*       m_pMovieHandle;
    void*               m_pMovieContext;

    vector<MovieFormat> m_vecMovieFormat;
    vector<ImageFormat> m_vecImageFormat;

    std::string         m_strTmpDirectory;
    std::atomic<int>    m_iTmpFileCount__atomic;
};


class RenderTile;
//class VFLS_Standalone
//{
//public:
//
//	Scene				*scene;
//	wstring				filepath;
//	wstring				daefilepath;
//
//	SceneParams			scene_params;
//	SessionParams		session_params;
//	BufferParams		buffer_params;
//
//	int					multimax;
//	bool				quiet;
//	bool				background;
//	std::string         m_strLogFile;
//	std::wstring		m_wstrResultFile;
//
//	int					m_iNextSaveTargetSamples;
//	int					m_iNumSaveSamples;
//
//	std::atomic<int>	m_iNumProcessedSamples__atomic;
//
//
//private:
//
//	Session				*session;
//	
//	thread_mutex		m_mutexCamera__mutex;
//	int					m_iCurrentCamera__mutex;
//	KCamera				m_currentCamera;
//	std::vector<KCamera>
//						m_vecCamera__mutex;
//	int					m_iCameraUpdateStamp__mutex;
//
//	std::vector<KLightGroup>
//						m_vecLightGroup;
//
//	bool				m_bResultViewMode;
//
//	//{{
//	TraceMode			m_eInitalTraceMode;
//	//}}
//
//public:
//
//	CONSTRUCTOR			VFLS_Standalone();
//	DESTRUCTOR			~VFLS_Standalone();
//
//	bool				ParseOptions(int argc, const char **argv);
//
//	Session*			GetSession() { return session; }
//
//	void				InitCyclesSession();
//	bool				WaitCyclesSession( bool bAsync );
//	void				ExitCyclesSession();
//
//	bool				IsSimulationInProgress();
//	int					GetNumProcessedSamples() const { return m_iNumProcessedSamples__atomic.load(); }
//
//	bool				GetResultViewMode() const { return m_bResultViewMode;  }
//
//	int					GetNumCamera();
//	int					GetCameraUpdateStamp();
//	void				GetVecCamera(std::vector<KCamera>& vec);
//	bool				GetCamera(KCamera& kOutCamera_, int iIndex_);
//	int					GetCurrentCameraIndex();
//	void				GetCurrentCamera(KCamera& kOutCamera_);
//	void				SetCurrentCameraLens(float fLens);
//	bool				MoveCameraUp(int iCamera);
//	bool				MoveCameraDown(int iCamera);
//	bool				CancelCurrentCamera();
//	bool				SetCancelCamera(int iCamera, bool bCancel);
//
//
//	const std::vector<KLightGroup>&
//						GetVecLightGroup() const { return m_vecLightGroup;  }
//
//
//
//
//private:
//
//	bool				_InitCyclesScene();
//
//	bool				_UpdateCamera(const KCamera& kCamera);
//
//	void				_DoWriteUpdateRenderResult__sessionthread(RenderTile& rtile, int iTile, int iNumTiles, int samples, int iNewStart, const BufferParams& buffer_params);
//	void				_NotifyUpdateScene__sessionthread(Scene* pScene);
//};

extern std::unique_ptr<Cycles_Standalone>	g_upCyclesStandalone;

CCL_NAMESPACE_END

#endif	__EYESIGHT_STANDALONE_H__