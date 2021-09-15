#include "eyesight_ui.h"

#include "eyesight_standalone.h"

#include <fstream>
#include <iomanip>
#include <boost/static_assert.hpp>
#include <boost/algorithm/string.hpp>

#include "util/util_defines.h"
#include "util/util_path.h"

//#ifdef WITH_CYCLES_STANDALONE_GUI
#include "util/util_view.h"
//#endif
#include "app/tinyfiledialogs.h"
#include "util/util_opengl.h"
#ifdef __APPLE__
#include <GLUT/glut.h>
#else
#include <GL/glut.h>
#endif
#include "util/util_windows.h"
#include "util/util_logging.h"
#include "util/util_time.h"
#include "util/util_boundbox.h"

#include "app/jpeglib_stub_api.h"
#include "app/eyesight_version.h"



CCL_NAMESPACE_BEGIN

#ifdef WITH_ANTTWEAKBAR
static Cycles_UI::TwBarIdLabel s_aBarMenuInfo[] =
{
	{ Cycles_UI::TWBAR_MENU_FILE, "Menu_File", "File", Cycles_UI::_UpdateTwBar_MENU_FILE },
	{ Cycles_UI::TWBAR_MENU_VIEW, "Menu_View", "View", Cycles_UI::_UpdateTwBar_MENU_VIEW },
	{ Cycles_UI::TWBAR_MENU_WINDOW, "Menu_Window", "Window", Cycles_UIBase::_UpdateTwBar_MENU_WINDOW },
	{ Cycles_UI::TWBAR_MENU_HELP, "Menu_Help", "Help", Cycles_UI::_UpdateTwBar_MENU_HELP },
	{ Cycles_UI::TWBAR_MENU_NUMS, nullptr, nullptr, nullptr },
};
BOOST_STATIC_ASSERT(_countof(s_aBarMenuInfo) == Cycles_UI::TWBAR_MENU_NUMS + 1);

Cycles_UI	g_cyclesUI(s_aBarMenuInfo);
#else WITH_ANTTWEAKBAR
Cycles_UI	g_cyclesUI;
#endif WITH_ANTTWEAKBAR

#ifdef WITH_ANTTWEAKBAR
Cycles_UI::Cycles_UI(const TwBarIdLabel aMenu[])
    : Cycles_UIBase(aMenu, nullptr)
#else WITH_ANTTWEAKBAR
Cycles_UI::Cycles_UI() : Cycles_UIBase()
#endif WITH_ANTTWEAKBAR
{
	//m_bShowHelp = false;
	//m_bInteractive = false;
	//m_bPause = false;

	m_iDisplayWidth = GetWindowWidth();
    if (IsMenuUI())
        m_iDisplayHeight = max(0,GetWindowHeight() - GetMenuHeight() - view_get_font_height());
    else
        m_iDisplayHeight = max(0,GetWindowHeight() - view_get_font_height());
	m_iDisplayOffsetX = 0;
	m_iDisplayOffsetY = 0;
	m_fDisplayRatio = 1.f;

    //m_vecbDisplayBuffer;
    //m_vecfCopiedBuffer;
    m_iDBStamp = 0;
	m_iDBWidth = 0;
	m_iDBHeight = 0;

    m_iWheelUp = 0;
    m_iWheelDown = 0;
    m_bDisplayAnimInfo = false;

#ifdef WITH_ANTTWEAKBAR
    m_twLayerEnum = TW_TYPE_UNDEF;
#endif WITH_ANTTWEAKBAR

    m_eLayer = PASS_COMBINED;
    m_bChangedToPostprocess = false;

#ifdef WITH_ANTTWEAKBAR
	_SetDefaultTwLayoutFileName(L"cycles.ini");
#endif WITH_ANTTWEAKBAR
	_SetTitle("Eyesight renderer");

    m_dLastWarningTime = time_dt();
}

#ifdef WITH_ANTTWEAKBAR

/*static*/
void	Cycles_UI::_UpdateTwBar_MENU_HELP(Cycles_UIBase *pBase, int iBarIndex)
{
	if (pBase == nullptr)
		return;
	Cycles_UI* pThis = static_cast<Cycles_UI*>(pBase);

	TwBar* pTwBar = pThis->_Prepare_TwBar_MENU(iBarIndex);

    TwAddButton(pTwBar, "About...", _TwBar_MENU_HELP_AboutCB, pThis, "label='About...'");
}


/*static*/
void    Cycles_UI::_TwBar_MENU_HELP_AboutCB(void *clientData)
{
    if (clientData == nullptr)
        return;
    Cycles_UI* pThis = static_cast<Cycles_UI*>(clientData);

    pThis->_Hide_TwBar_MENU();

    std::string str = string_printf("Eyesight renderer\nVersion %d.%d.%d\n(c) 2018 KOG\nAll rights reserved."
        , EYESIGHT_VERSION_MAJOR, EYESIGHT_VERSION_MINOR, EYESIGHT_VERSION_PATCH);

    ::tinyfd_messageBox("About", str.c_str(), "ok", "info", 1);
}


/*static*/
void	Cycles_UI::_UpdateTwBar_MENU_FILE(Cycles_UIBase *pBase, int iBarIndex)
{
	if (pBase == nullptr)
		return;
	Cycles_UI* pThis = static_cast<Cycles_UI*>(pBase);

	TwBar* pTwBar = pThis->_Prepare_TwBar_MENU(iBarIndex);

	//TwAddButton(pTwBar, "Save", _TwBar_MENU_FILE_SaveCB, pThis, "label='Save' group='File'");
	//TwAddButton(pTwBar, "Save As...", _TwBar_MENU_FILE_SaveAsCB, pThis, "label='Save As...' group='File'");
	TwAddButton(pTwBar, "Save...", _TwBar_MENU_FILE_ExportCB, pThis, "label='Save...' group='File'");

	TwAddButton(pTwBar, "Exit", _TwBar_MENU_FILE_ExitCB, pThis, "label='Exit' group='Exit'");
}

void	Cycles_UI::_TwBar_MENU_FILE_ExitCB(void* clientData)
{
	if (clientData == nullptr)
		return;
	Cycles_UI* pThis = static_cast<Cycles_UI*>(clientData);

	pThis->_Hide_TwBar_MENU();
	if (g_upCyclesStandalone->IsSimulationInProgress() == true)
	{
		int result = ::tinyfd_messageBox("Exit:", "Simulation in progress. Do you want to exit?", "okcancel", "warning", 1);

		if (result == 0)
			return;
	}

    int iExitCode = (g_upCyclesStandalone->GetCyclesStatus() == Cycles_Standalone::CYCLES_STATUS_FINISHED_OK) 
        ? EXIT_SUCCESS : EXIT_FAILURE;
    g_upCyclesStandalone->Exit(iExitCode, false);
}


/*static*/
//void	Cycles_UI::_TwBar_MENU_FILE_SaveCB(void *clientData)
//{
//	if (clientData == nullptr)
//		return;
//	Cycles_UI* pThis = static_cast<Cycles_UI*>(clientData);
//
//	pThis->_Hide_TwBar_MENU();
//	if (g_upCyclesStandalone->IsSimulationInProgress() == true)
//	{
//		/* windows only - utf-16 version */
//		::tinyfd_messageBoxW(L"저장 불가", L"시뮬레이션 중에는 결과 저장 안 됩니다.", L"ok", L"warning", 1);
//		return;
//	}
//
//	KCamera kCamera;
//	g_upCyclesStandalone->GetCurrentCamera(kCamera);
//	if (kCamera.m_wstrPath.empty() == true)
//	{
//		::tinyfd_messageBoxW(L"저장 불가", L"파일명이 지정되어 있지 않습니다.", L"ok", L"error", 1);
//		return;
//	}
//	kCamera.m_wstrPath = path_replace_ext(kCamera.m_wstrPath, L".exr");
//	bool bOK = g_upCyclesStandalone->SaveImageAsExr(kCamera.m_wstrPath);
//	if (bOK == false)
//	{
//		::tinyfd_messageBoxW(L"저장 불가", L"파일 저장에 실패했습니다.", L"ok", L"error", 1);
//		return;
//	}
//}
//
//
///*static*/
//void	Cycles_UI::_TwBar_MENU_FILE_SaveAsCB(void *clientData)
//{
//	if (clientData == nullptr)
//		return;
//	Cycles_UI* pThis = static_cast<Cycles_UI*>(clientData);
//
//	pThis->_Hide_TwBar_MENU();
//	if (g_upCyclesStandalone->IsSimulationInProgress() == true)
//	{
//		/* windows only - utf-16 version */
//		::tinyfd_messageBoxW(L"저장 불가", L"시뮬레이션 중에는 결과 저장 안 됩니다.", L"ok", L"warning", 1);
//		return;
//	}
//
//	KCamera kCamera;
//	g_upCyclesStandalone->GetCurrentCamera(kCamera);
//	if (kCamera.m_wstrPath.empty() == false)
//		kCamera.m_wstrPath = path_replace_ext(kCamera.m_wstrPath, L".exr");
//
//	const wchar_t* descriptions[] = { L"Simulation result (*.exr)" };
//	const wchar_t* patterns[] = { L".exr" };
//	int iFileIndex = 0;
//	wchar_t const * wpszPath = ::tinyfd_saveFileDialogW(L".exr 파일로 저장", kCamera.m_wstrPath.c_str(), 1, patterns, descriptions );
//
//	if (wpszPath != nullptr && wpszPath[0] != 0)
//	{
//		bool bOK = g_upCyclesStandalone->SaveImageAsExr(wpszPath);
//		if (bOK == false)
//		{
//			::tinyfd_messageBoxW(L"저장 불가", L"파일 저장에 실패했습니다.", L"ok", L"error", 1);
//		}
//	}
//}

/*static*/
void	Cycles_UI::_TwBar_MENU_FILE_ExportCB(void *clientData)
{
	if (clientData == nullptr)
		return;
	Cycles_UI* pThis = static_cast<Cycles_UI*>(clientData);


	pThis->_Hide_TwBar_MENU();
	if (g_upCyclesStandalone->IsSimulationInProgress() == true)
	{
		/* windows only - utf-16 version */
		::tinyfd_messageBox("Save failed:", "Cannot save a simulation result during simulation", "ok", "warning", 1);
		return;
	}

    //const wchar_t* descriptions[] = { L"Simulation result as a JPEG image (*.jpg)"
    //    , L"Simulation result as a PNG image (*.png)"
    //    , L"Simulation result as a BMP image (*.bmp)" 
    //    , L"Simulation result as a TIFF image (*.tif)"
    //    , L"Simulation result as a Targa image (*.tga)"
    //};
	const char* patterns[] = { ".jpg", ".png", ".bmp", ".hdr", ".tif", ".tga" };
	int iFileFormat = 0;
	//char const * pszPath = ::tinyfd_saveFileDialog("Save the simulation result", "", 5, patterns, descriptions, &iFileFormat);
    char const * pszPath = ::tinyfd_saveFileDialog("Save the simulation result", "", 5, patterns, "image files");

    if (pszPath != nullptr && pszPath[0] != 0)
    {
        std::string strPath(pszPath);

        bool bRet = g_upCyclesStandalone->SaveImage(pszPath, pThis->m_eLayer);
        if (bRet == true)
        {
        }
        else
        {
            std::string strMessage = string_printf("Problem saving the simulation result in '%s'", strPath.c_str());
            ::tinyfd_messageBox("Save failed:", strMessage.c_str(), "ok", "error", 1);
        }
    }//if

	//	switch (iFileFormat)
	//	{
 //       case 1:
 //           {
 //               const int xres = pThis->m_iDBWidth;
 //               const int yres = pThis->m_iDBHeight;
 //               const int channels = 4;
 //               const int channelsize = sizeof(unsigned char); //               bool bFailed = false; //               ImageOutput *out = ImageOutput::create(string_from_wstring(wpszPath).c_str());
 //               if (out == nullptr)
 //               {
 //                   bFailed = true;
 //                   break;
 //               }
 //               ImageSpec spec(xres, yres, 3, TypeDesc::UINT8);
 //               if (out->open(string_from_wstring(wpszPath).c_str(), spec) == false)
 //               {
 //                   bFailed = true;
 //                   break;
 //               }
 //               if ( out->write_image(TypeDesc::UINT8, (char*)pThis->m_vecbDisplayBuffer.data()
 //                   , channels*channelsize, AutoStride, AutoStride);
 //           }
 //           break;
 //       case 2:
 //           {
 //               const int xres = pThis->m_iDBWidth;
 //               const int yres = pThis->m_iDBHeight;
 //               const int channels = 4;
 //               const int channelsize = sizeof(unsigned char); //               ImageOutput *out = ImageOutput::create(string_from_wstring(wpszPath).c_str());
 //               ImageSpec spec(xres, yres, 4, TypeDesc::UINT8);
 //               out->open(string_from_wstring(wpszPath).c_str(), spec);
 //               out->write_image(TypeDesc::UINT8, (char*)pThis->m_vecbDisplayBuffer.data()
 //                   , channels*channelsize, AutoStride, AutoStride);
 //           }
 //           break;
 //       case 3:
 //           {
 //               const int xres = pThis->m_iDBWidth;
 //               const int yres = pThis->m_iDBHeight;
 //               const int channels = 3;
 //               const int channelsize = sizeof(unsigned char); //               ImageOutput *out = ImageOutput::create(string_from_wstring(wpszPath).c_str());
 //               ImageSpec spec(xres, yres, 4, TypeDesc::UINT8);
 //               out->open(string_from_wstring(wpszPath).c_str(), spec);
 //               out->write_image(TypeDesc::UINT8, (char*)pThis->m_vecbDisplayBuffer.data()
 //                   , channels*channelsize, AutoStride, AutoStride);
 //           }
 //           break;

	//		{

	//			bool bOK = save_stdjpeg(wpszPath, pThis->m_iDBWidth, pThis->m_iDBHeight, 92, pThis->m_vecbDisplayBuffer.data());
	//			if (bOK == false)
	//			{
	//				::tinyfd_messageBoxW(L"저장 불가", L"파일 저장에 실패했습니다.", L"ok", L"error", 1);
	//			}
	//		}
	//		break;

	//	default:
	//		{
	//			::tinyfd_messageBoxW(L"저장 불가", L"지원되지 않는 export 포맷입니다.", L"ok", L"warning", 1);
	//		}
	//	}
	//}
}


///*static*/
//void	Cycles_UI::_LoadXmpTxtCB(void *clientData, int, void*)
//{
//	if (g_upCyclesStandalone->IsSimulationInProgress() == true)
//	{
//		/* windows only - utf-16 version */
//		::tinyfd_messageBoxW(L"저장 불가", L"시뮬레이션 중에는 결과 로딩 안 됩니다.", L"ok", L"warning", 1);
//		return;
//	}
//
//	wchar_t* patterns[] = { L"*.txt" };
//	wchar_t const * wpszPath = ::tinyfd_openFileDialogW(L".txt(.xmp 변환가능) 파일 읽기", L"", 1, patterns, L"text file", 0);
//
//	if (wpszPath != nullptr && wpszPath[0] != 0)
//	{
//		bool bOK = g_upCyclesStandalone->LoadImageAsXmpTxt(wpszPath);
//		if (bOK == false)
//		{
//			::tinyfd_messageBoxW(L"저장 불가", L"파일 로딩에 실패했습니다.", L"ok", L"error", 1);
//		}
//	}
//}

/*static*/
//void	Cycles_UI::_SaveTileIntensityTxtCB(void *clientData, int, void*)
//{
//	if (g_upCyclesStandalone->IsSimulationInProgress() == true)
//	{
//		/* windows only - utf-16 version */
//		::tinyfd_messageBoxW(L"저장 불가", L"시뮬레이션 중에는 결과 저장 안 됩니다.", L"ok", L"warning", 1);
//		return;
//	}
//
//	wchar_t* patterns[] = { L"*.txt" };
//	wchar_t const * wpszPath = ::tinyfd_saveFileDialogW(L".txt(Tile Intensity) 파일로 저장", L"", 1, patterns, L"text file");
//
//	if (wpszPath != nullptr && wpszPath[0] != 0)
//	{
//		bool bOK = pThis->SaveImageAsTileIntensityTxt(wpszPath);
//		if (bOK == false)
//		{
//			::tinyfd_messageBoxW(L"저장 불가", L"파일 저장에 실패했습니다.", L"ok", L"error", 1);
//		}
//	}
//}



/*static*/
void	Cycles_UI::_UpdateTwBar_MENU_VIEW(Cycles_UIBase *pBase, int iBarIndex)
{
    if (pBase == nullptr)
        return;
    Cycles_UI* pThis = static_cast<Cycles_UI*>(pBase);

    if (pThis->m_twLayerEnum == TW_TYPE_UNDEF)
    {
        std::vector<TwEnumVal> vecLayer;
        for (int i = 0; i < PASS_POSTPROCESS_END; i++)
        {
            if (g_upCyclesStandalone->HavePassIDBuffer(PassType(i)))
            {
                TwEnumVal val;
                val.Label = g_upCyclesStandalone->_get_pass_name(PassType(i));
                val.Value = i;
                vecLayer.push_back(val);
            }
            pThis->m_twLayerEnum = TwDefineEnum("LayerEnum", vecLayer.data(), vecLayer.size());
        }
        const BufferParams& bufferParam = g_upCyclesStandalone->GetBufferParams();
    }


    TwBar* pTwBar = pThis->_Prepare_TwBar_MENU(iBarIndex);

    TwAddButton(pTwBar, "Zoom In", _TwBar_MENU_VIEW_ZoomInCB, pThis, "label='Zoom In' key='CTRL++' group='View'");
    TwAddButton(pTwBar, "Zoom Out", _TwBar_MENU_VIEW_ZoomOutCB, pThis, "label='Zoom Out' key='CTRL+-' group='View'");
    TwAddButton(pTwBar, "Fit on Screen", _TwBar_MENU_VIEW_FitOnScreenCB, pThis, "label='Fit on Screen' key='CTRL+0' group='View'");
    TwAddButton(pTwBar, "Actual Pixels", _TwBar_MENU_VIEW_ActualPixelsCB, pThis, "label='Actual Pixels' key='CTRL+1' group='View'");
    TwAddVarCB(pTwBar, "Zoom", TW_TYPE_FLOAT, _TwBar_MENU_VIEW_SetZoomCB, _TwBar_MENU_VIEW_GetZoomCB, pThis, "label='Zoom (%)' group='View'");

    TwAddVarCB( pTwBar, "Layer", pThis->m_twLayerEnum, _TwBar_MENU_VIEW_SetLayerCB, _TwBar_MENU_VIEW_GetLayerCB, pThis, "label='Layer' group='Layer'");

}

/*static*/
void			Cycles_UI::_TwBar_MENU_VIEW_GetLayerCB(void* value, void* clientData)
{
    if (value == nullptr || clientData == nullptr)
        return;
    Cycles_UI* pThis = static_cast<Cycles_UI*>(clientData);

    int* piValue = static_cast<int*>(value);
    *piValue = (int)pThis->m_eLayer;
}


/*static*/
void			Cycles_UI::_TwBar_MENU_VIEW_SetLayerCB(const void* value, void* clientData)
{
    if (value == nullptr || clientData == nullptr)
        return;
    Cycles_UI* pThis = static_cast<Cycles_UI*>(clientData);
    int iValue = *static_cast<const int*>(value);
    pThis->m_eLayer = (PassType)iValue;
}


#endif WITH_ANTTWEAKBAR


static const float s_afZoomPresets[] =
{ 0.00198f, 0.002f, 0.003f, 0.004f, 0.005f, 0.007f, 0.01f, 0.015f, 0.02f, 0.03f, 0.04f, 0.05f, 0.0625f, 0.08333333f, 0.125f
, 0.16666667f, 0.25f, 0.33333333f, 0.5f, 0.66666667f, 1.f, 1.5f, 2.f, 3.f, 4.f, 5.f, 6.f, 7.f, 8.f, 12.f, 16.f, 32.f
};


void			Cycles_UI::_ChangeDisplayRatio(float fRatio)
{
	fRatio = clamp(fRatio, s_afZoomPresets[0], s_afZoomPresets[sizeof(s_afZoomPresets) / sizeof(float) - 1]);

	float fDisplayRatio = m_fDisplayRatio;
	float fImgCenterX = (m_iDisplayWidth / 2 - m_iDisplayOffsetX) / fDisplayRatio;
	float fImgCenterY = (m_iDisplayHeight / 2 - m_iDisplayOffsetY) / fDisplayRatio;
	fDisplayRatio = m_fDisplayRatio = fRatio;
	m_iDisplayOffsetX = m_iDisplayWidth / 2 - fImgCenterX * fDisplayRatio;
	m_iDisplayOffsetY = m_iDisplayHeight / 2 - fImgCenterY * fDisplayRatio;
	_AdjustDisplayParams();

}

void			Cycles_UI::_AdjustDisplayParams()
{
	if (m_iDisplayWidth <= 0 || m_iDisplayHeight <= 0)
		return;

	int iImgWidth = (int)ceilf(g_upCyclesStandalone->GetBufferParams().width * m_fDisplayRatio);
    int iImgHeight = (int)ceilf(g_upCyclesStandalone->GetBufferParams().height * m_fDisplayRatio);

	if (iImgWidth <= m_iDisplayWidth)
		m_iDisplayOffsetX = (m_iDisplayWidth - iImgWidth) / 2;
	else
	{
		if (m_iDisplayOffsetX < 0)
		{
			m_iDisplayOffsetX = max(m_iDisplayOffsetX, m_iDisplayWidth - iImgWidth);
		}
		else 
			m_iDisplayOffsetX = 0;
	}

	if (iImgHeight <= m_iDisplayHeight)
		m_iDisplayOffsetY = (m_iDisplayHeight - iImgHeight) / 2;
	else
	{
		if (m_iDisplayOffsetY < 0)
		{
			m_iDisplayOffsetY = max(m_iDisplayOffsetY, m_iDisplayHeight - iImgHeight);
		}
		else
			m_iDisplayOffsetY = 0;
	}

}


void    Cycles_UI::_ZoomIn()
{
    const float* fStart = &s_afZoomPresets[0];
    const float* fEnd = &s_afZoomPresets[sizeof(s_afZoomPresets) / sizeof(float)];

    float fRatio = m_fDisplayRatio;
    const float* fIter = std::upper_bound(fStart, fEnd, fRatio);
    if (fIter == fEnd)
        return;
    _ChangeDisplayRatio(*fIter);
}

void    Cycles_UI::_ZoomOut()
{
    const float* fStart = &s_afZoomPresets[0];
    const float* fEnd = &s_afZoomPresets[sizeof(s_afZoomPresets) / sizeof(float)];

    float fRatio = m_fDisplayRatio;
    const float* fIter = std::lower_bound(fStart, fEnd, fRatio);
    if (fIter == fEnd || fIter == fStart)
        return;
    _ChangeDisplayRatio(*(--fIter));
}

#ifdef WITH_ANTTWEAKBAR

/*static*/
void TW_CALL	Cycles_UI::_TwBar_MENU_VIEW_ZoomInCB(void *clientData)
{
	if (clientData == nullptr)
		return;
	Cycles_UI* pThis = static_cast<Cycles_UI*>(clientData);
    pThis->_ZoomIn();
    pThis->_Hide_TwBar_MENU();
}

/*static*/
void TW_CALL	Cycles_UI::_TwBar_MENU_VIEW_ZoomOutCB(void *clientData)
{
	if (clientData == nullptr)
		return;
	Cycles_UI* pThis = static_cast<Cycles_UI*>(clientData);
    pThis->_ZoomOut();
    pThis->_Hide_TwBar_MENU();
}

#endif WITH_ANTTWEAKBAR

void    Cycles_UI::_FitOnScreen()
{
    float fXRatio = (float)max(m_iDisplayWidth, 1) / (float)g_upCyclesStandalone->GetBufferParams().width;
    float fYRatio = (float)max(m_iDisplayHeight, 1) / (float)g_upCyclesStandalone->GetBufferParams().height;
    _ChangeDisplayRatio(min(fXRatio, fYRatio));
}

void    Cycles_UI::_ActualPixel()
{
    _ChangeDisplayRatio(1.f);
}

#ifdef WITH_ANTTWEAKBAR

/*static*/
void TW_CALL	Cycles_UI::_TwBar_MENU_VIEW_FitOnScreenCB(void *clientData)
{
	if (clientData == nullptr)
		return;
	Cycles_UI* pThis = static_cast<Cycles_UI*>(clientData);
    pThis->_FitOnScreen();
	pThis->_Hide_TwBar_MENU();
}

/*static*/
void TW_CALL	Cycles_UI::_TwBar_MENU_VIEW_ActualPixelsCB(void *clientData)
{
	if (clientData == nullptr)
		return;
	Cycles_UI* pThis = static_cast<Cycles_UI*>(clientData);
    pThis->_ActualPixel();
	pThis->_Hide_TwBar_MENU();
}


/*static*/ 
void	TW_CALL Cycles_UI::_TwBar_MENU_VIEW_GetZoomCB(void* value, void* clientData)
{
	if (value == nullptr || clientData == nullptr)
		return;
	Cycles_UI* pThis = static_cast<Cycles_UI*>(clientData);

	*(static_cast<float*>(value)) = pThis->m_fDisplayRatio * 100.f;
}
/*static*/ 
void	TW_CALL Cycles_UI::_TwBar_MENU_VIEW_SetZoomCB(const void* value, void* clientData)
{
	if (value == nullptr || clientData == nullptr)
		return;
	Cycles_UI* pThis = static_cast<Cycles_UI*>(clientData);

	float fRatio = *(static_cast<const float*>(value)) * 0.01f;
	pThis->_ChangeDisplayRatio(fRatio);
	pThis->_Hide_TwBar_MENU();
}

#endif WITH_ANTTWEAKBAR


#ifdef _WIN32
/*virtual*/
bool        Cycles_UI::_GetConsoleVisible() const
{
	if ( g_upCyclesStandalone )
	{
    	return g_upCyclesStandalone->GetConsoleVisible();
	}
	return false;
}

/*virtual*/
void        Cycles_UI::_SetConsoleVisible(bool bVisible)
{
	if ( g_upCyclesStandalone )
	{
    	g_upCyclesStandalone->SetConsoleVisible(bVisible);
	}
}
#endif _WIN32


/*virtual*/
void		Cycles_UI::_OnPreInit()
{
    g_upCyclesStandalone->InitCyclesSession();
}

/*virtual*/
void		Cycles_UI::_OnExit()
{
    g_upCyclesStandalone->ExitCyclesSession();
}

/*virtual*/
void        Cycles_UI::_OnClose()
{
    if (view_in_exit() == false)
    {
        if (g_upCyclesStandalone)
		{
            int iExitCode = (g_upCyclesStandalone->GetCyclesStatus() == Cycles_Standalone::CYCLES_STATUS_FINISHED_OK)
	            ? EXIT_SUCCESS : EXIT_FAILURE;
	        g_upCyclesStandalone->Exit(iExitCode, false);
			return;
		}
		exit(EXIT_FAILURE);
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

//#ifdef WITH_CYCLES_STANDALONE_GUI
void Cycles_UI::_DisplayInfo()
{
    if (g_upCyclesStandalone->GetSession() != nullptr )
	{
		string str;

        double total_time, render_time, denoise_time;
		double remaining_time = 0;
		string status, substatus;
        int iProgress = 0;

        float progress = g_upCyclesStandalone->GetSession()->get_progress_progress();
        float denoise_progress = g_upCyclesStandalone->GetSession()->get_progress_denoise_progress();
        uint64_t pixel_samples = g_upCyclesStandalone->GetSession()->get_progress_total_pixel_samples();
        uint64_t denoise_samples = g_upCyclesStandalone->GetSession()->get_progress_total_denoise_samples();

		g_upCyclesStandalone->GetSession()->get_progress_time(total_time, render_time, denoise_time);
		g_upCyclesStandalone->GetSession()->get_progress_status(status, substatus);

        float estimated_progress = 0.f;

        if (denoise_samples == 0)
        {
            estimated_progress = clamp(progress, 0.f, 1.f);
            if (progress > 0 )
                remaining_time = (1.0 - (double)progress) * (render_time / (double)progress);
        }
        else
        {
            estimated_progress = clamp((progress + denoise_progress) * 0.5f, 0.f, 1.f);
            
            if ( progress > 0.f )
                remaining_time = (1.0 - (double)progress) * (render_time / (double)progress);
            if (denoise_progress > 0.f )
                remaining_time += (1.0 - (double)denoise_progress) * (denoise_time / (double)denoise_progress);
        }

        if (g_upCyclesStandalone->IsAnimation() == true && m_bDisplayAnimInfo == true )
        {
            int iFrameStart = g_upCyclesStandalone->GetFrameStart();
            int iFrameEnd = g_upCyclesStandalone->GetFrameEnd();
            int iFrameCurrent = g_upCyclesStandalone->GetFrameCurrent();
            int iFramesToRender = g_upCyclesStandalone->GetFramesToRender();
            int iFrameCount = g_upCyclesStandalone->GetFrameCount();
            double dFrameTime = g_upCyclesStandalone->GetFrameTime();
            double dPreFrameTime = g_upCyclesStandalone->GetPreFrameTime();
            int iFrameRadius = g_upCyclesStandalone->GetFrameRadius();
            int iFinalFrameRadius = g_upCyclesStandalone->GetFinalFrameRadius();

            int iActualFrame = iFrameCurrent;
            if (g_upCyclesStandalone->IsUsingDenoising())
            {
                RenderTile::Task eRenderTask = g_upCyclesStandalone->GetSession()->get_render_state();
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
                total_time += dFrameTime + dPreFrameTime;
                render_time += dFrameTime + dPreFrameTime;

                float frame_progress = clamp((float)iFrameCount / (float)iFramesToRender, 0.f, 1.f);
                if (frame_progress > 0.f)
                {
                    remaining_time += (1.0 - (double)frame_progress) * (dFrameTime / (double)frame_progress);
                }
                frame_progress += (max(min(iFrameRadius * 2 + iFrameCount, iFrameRadius * 2), 0) + estimated_progress) / (float) (iFramesToRender * (iFrameRadius * 2 + 1));
                iProgress = clamp((int)(frame_progress * 100), 0, 100);
            }
        }
        else
        {
            bool bSimulationResultReady = (g_upCyclesStandalone->GetSimultionResultReady() & Cycles_Standalone::RESULT_READY) != 0;
            if (bSimulationResultReady == true)
            {
                if (g_upCyclesStandalone->HasPostprocess())
                {
                    if ((g_upCyclesStandalone->GetPostprocessResultReady() & Cycles_Standalone::RESULT_READY) == 0)
                        status = "Postproc.";
                    else
                        status = "Finished ";
                }
            }
            iProgress = (bSimulationResultReady == true) ? 100 : clamp((int)(estimated_progress * 100), 0, 100);
        }

		if (substatus != "")
			status += "    " + substatus;

		str = string_printf(
			"Zoom:%.02f%%,"
			"%s,"
			"    Time Total %s/Render %s/Estimated %s,"
            "    Progress %2d%%",
			m_fDisplayRatio * 100.f,
			status.c_str(), 
			timecode_string_from_time_simple(total_time).c_str(),
            timecode_string_from_time_simple(render_time + denoise_time).c_str(),
			timecode_string_from_time_simple(total_time + remaining_time).c_str(),
            iProgress
            );

        view_display_info(str, GetWindowWidth(), 0, GetMenuHeight());

        double dCurrentTime = time_dt();
        if (dCurrentTime >= m_dLastWarningTime + 10.f)
        {
            m_dLastWarningTime = dCurrentTime;
        }
        else if (dCurrentTime >= m_dLastWarningTime + 5.f)
        {
            str = g_upCyclesStandalone->GetSession()->get_warning();
            if (str.empty() == false)
            {
                view_display_info(str, GetWindowWidth(), 1, GetMenuHeight());
            }
        }
	}
	//if (m_bShowHelp)
	//	view_display_help();
}


//
//
//static inline int _find_key(float fKey, const float* pKeyData, int iNumKeys)
//{
//	int iIndex = 0;
//
//	int len = iNumKeys;
//	int half_len;
//	int middle;
//	while (len != 0)
//	{
//		half_len = len >> 1;
//		middle = iIndex + half_len;
//		float fQuery = pKeyData[middle];
//		if (fKey < fQuery)
//		{
//			len = half_len;
//		}
//		else
//		{
//			iIndex = middle + 1;
//			len -= half_len + 1;
//		}
//	}
//	iIndex = iIndex - 1;
//	if (iIndex < 0)
//	{
//		iIndex = 0;
//	}
//	else
//	{
//		if (iIndex > iNumKeys - 1)
//			iIndex = iNumKeys - 1;
//	}
//
//	return iIndex;
//}

void	Cycles_UI::_UpdateDisplayBuffer()
{
    const BufferParams& buffer_params = g_upCyclesStandalone->GetBufferParams();

	if (m_iDBWidth != buffer_params.width
		|| m_iDBHeight != buffer_params.height)
	{
		m_iDBWidth = buffer_params.width;
		m_iDBHeight = buffer_params.height;
		m_vecfCopiedBuffer.resize(m_iDBWidth * m_iDBHeight * 4);
		m_vecbDisplayBuffer.resize(m_iDBWidth * m_iDBHeight * 4);
		_AdjustDisplayParams();
	}

    bool bForce = false;
    if (m_bChangedToPostprocess == false
        && (g_upCyclesStandalone->GetPostprocessResultReady() & (Cycles_Standalone::RESULT_READY | Cycles_Standalone::RESULT_ONCE_READY )) != 0 )
    {
        m_eLayer = PASS_POSTPROCESS_IMAGE;
        m_bChangedToPostprocess = true;
        m_bDisplayAnimInfo = true;
        bForce = true;
    }

    BoundBox2Di box;

    static int s_iCount = 0;
    if (g_upCyclesStandalone->GetModifiedBuffer(m_eLayer, box, m_vecfCopiedBuffer, bForce, true) == true)
	{
        int bwidth = box.width();
        const float* pf = m_vecfCopiedBuffer.data();
        unsigned char * pb = m_vecbDisplayBuffer.data() + ( box.bottom * m_iDBWidth + box.left ) * 4;
        int stride = (m_iDBWidth - bwidth) * 4;

        int x, y;
        for (y = box.bottom; y < box.top; y++, pb += stride )
        {
            for (x = box.left; x < box.right; x++, pb += 4, pf += 4 )
		    {
			    pb[0] = (unsigned char)( clamp( color_scene_linear_to_srgb(pf[0]), 0.f, 1.f ) * 255 );
			    pb[1] = (unsigned char)(clamp(color_scene_linear_to_srgb(pf[1]), 0.f, 1.f) * 255);
			    pb[2] = (unsigned char)(clamp(color_scene_linear_to_srgb(pf[2]), 0.f, 1.f) * 255);
                pb[3] = (unsigned char)(clamp(pf[3], 0.f, 1.f) * 255);
		    }
        }
	}
}


void	Cycles_UI::_DisplayBuffer()
{
	_UpdateDisplayBuffer();

	if (m_iDBWidth > 0 && m_iDBHeight > 0 && m_iDisplayWidth > 0 && m_iDisplayHeight > 0 && m_vecbDisplayBuffer.empty() == false )
	{
		glScissor(0, 0, m_iDisplayWidth, m_iDisplayHeight);
		glPixelZoom(m_fDisplayRatio, m_fDisplayRatio);
		glaDrawPixelsSafe(m_iDisplayOffsetX, m_iDisplayOffsetY, m_iDBWidth, m_iDBHeight, m_iDBWidth, GL_RGBA, GL_UNSIGNED_BYTE, &m_vecbDisplayBuffer.front());
	}
}



/*virtual*/
void	Cycles_UI::_OnDisplay()
{
	//static DeviceDrawParams draw_params = DeviceDrawParams();

	//g_upCyclesStandalone->GetSession()->draw(g_upCyclesStandalone->buffer_params, draw_params);

	_DisplayBuffer();

	_DisplayInfo();
}



/*virtual*/
void    Cycles_UI::_OnKeyboard(unsigned char key)
{
    if (key == '+')
    {
        _ZoomIn();
    }
    else if (key == '-')
    {
        _ZoomOut();
    }
    else if (key == '\x1b' || key == 'q' || key == 'Q' )
    {
        if (g_upCyclesStandalone->IsSimulationInProgress() == true)
        {
            int result = ::tinyfd_messageBox("Exit:", "Simulation in progress. Do you want to exit?", "okcancel", "warning", 1);

            if (result == 0)
                return;
        }
        int iExitCode = (g_upCyclesStandalone->GetCyclesStatus() == Cycles_Standalone::CYCLES_STATUS_FINISHED_OK)
            ? EXIT_SUCCESS : EXIT_FAILURE;
        g_upCyclesStandalone->Exit(iExitCode, false);

    }
    else if (key == ' ')
    {
        m_bDisplayAnimInfo = !m_bDisplayAnimInfo;
    }
}


/*virtual*/
void    Cycles_UI::_OnSpecial(int glutKey, int x, int y)
{
    switch (glutKey)
    {
    case GLUT_KEY_LEFT:
        m_iDisplayOffsetX += 64;
        _AdjustDisplayParams();
        break;
    case GLUT_KEY_UP:
        m_iDisplayOffsetY -= 64;
        _AdjustDisplayParams();
        break;
    case GLUT_KEY_RIGHT:
        m_iDisplayOffsetX -= 64;
        _AdjustDisplayParams();
        break;
    case GLUT_KEY_DOWN:
        m_iDisplayOffsetY += 64;
        _AdjustDisplayParams();
        break;
    case GLUT_KEY_PAGE_UP:
        m_iDisplayOffsetY -= m_iDisplayHeight;
        _AdjustDisplayParams();
        break;
    case GLUT_KEY_PAGE_DOWN:
        m_iDisplayOffsetY += m_iDisplayHeight;
        _AdjustDisplayParams();
        break;
    case GLUT_KEY_HOME:
        m_iDisplayOffsetX += m_iDisplayWidth;
        _AdjustDisplayParams();
        break;
    case GLUT_KEY_END:
        m_iDisplayOffsetX -= m_iDisplayWidth;
        _AdjustDisplayParams();
        break;
    default:
        ;
    }
}



/*virtual*/
void	Cycles_UI::_OnMouse(int x, int y, int button, bool bDown)
{
    if (button == GLUT_RIGHT_BUTTON && bDown == true)
    {
        _ActualPixel();
    }
    else if (button == 3 && bDown == true )
    {
        m_iWheelDown = 0;
        m_iWheelUp++;
        if (m_iWheelUp >= 2)
        {
            m_iWheelUp = 0;
            _ZoomIn();
        }
    }
    else if (button == 4 && bDown == true)
    {
        m_iWheelUp = 0;
        m_iWheelDown++;
        if ( m_iWheelDown >= 2 )
        {
            m_iWheelDown = 0;
            _ZoomOut();
        }
    }
}


/*virtual*/
void Cycles_UI::_OnMotion(int x, int y, int button)
{
    if (button == GLUT_LEFT_BUTTON || button == GLUT_MIDDLE_BUTTON)
	{
        m_iWheelUp = 0;
        m_iWheelDown = 0;
		m_iDisplayOffsetX += x;
		m_iDisplayOffsetY -= y;
		_AdjustDisplayParams();
	}


	//if (m_bInteractive)
	//{
	//	Transform matrix = g_upCyclesStandalone->GetSession()->scene->camera->matrix;

	//	/* Translate */
	//	if (button == 0) {
	//		float3 translate = make_float3(x * 0.01f, -(y * 0.01f), 0.0f);
	//		matrix = matrix * transform_translate(translate);
	//	}

	//	/* Rotate */
	//	else if (button == 2) {
	//		float4 r1 = make_float4((float)x * 0.1f, 0.0f, 1.0f, 0.0f);
	//		matrix = matrix * transform_rotate(DEG2RADF(r1.x), make_float3(r1.y, r1.z, r1.w));

	//		float4 r2 = make_float4(y * 0.1f, 1.0f, 0.0f, 0.0f);
	//		matrix = matrix * transform_rotate(DEG2RADF(r2.x), make_float3(r2.y, r2.z, r2.w));
	//	}

	//	/* Update and Reset */
	//	g_upCyclesStandalone->GetSession()->scene->camera->matrix = matrix;
	//	g_upCyclesStandalone->GetSession()->scene->camera->need_update = true;
	//	g_upCyclesStandalone->GetSession()->scene->camera->need_device_update = true;


	//	g_upCyclesStandalone->GetSession()->reset(g_upCyclesStandalone->buffer_params, g_upCyclesStandalone->GetSession()_params.samples);
	//}
}


/*virtual*/
void Cycles_UI::_OnResize()
{
	float fDisplayRatio = m_fDisplayRatio;
	float fImgCenterX = (m_iDisplayWidth / 2 - m_iDisplayOffsetX) / fDisplayRatio;
	float fImgCenterY = (m_iDisplayHeight / 2 - m_iDisplayOffsetY) / fDisplayRatio;

	m_iDisplayWidth = GetWindowWidth();
    if (IsMenuUI())
        m_iDisplayHeight = max(0, GetWindowHeight() - GetMenuHeight() - view_get_font_height());
    else
        m_iDisplayHeight = max(0, GetWindowHeight() - view_get_font_height());

	m_iDisplayOffsetX = m_iDisplayWidth / 2 - fImgCenterX * fDisplayRatio;
	m_iDisplayOffsetY = m_iDisplayHeight / 2 - fImgCenterY * fDisplayRatio;

	_AdjustDisplayParams();

}


/*virtual*/
bool Cycles_UI::_OnIdle()
{
	g_upCyclesStandalone->WaitCyclesSession(true);

    if (g_upCyclesStandalone->IsAutoExit() == true)
    {
        switch (g_upCyclesStandalone->GetCyclesStatus())
        {
        case Cycles_Standalone::CYCLES_STATUS_IN_PROGRESS:
            break;
        case Cycles_Standalone::CYCLES_STATUS_FINISHED_OK:
            g_upCyclesStandalone->Exit(EXIT_SUCCESS, false);
            break;
        default:
        //case Cycles_Standalone::CYCLES_STATUS_ERROR:       
        //case Cycles_Standalone::CYCLES_STATUS_FINISHED_ERROR:
        //case Cycles_Standalone::CYCLES_STATUS_CANCELED:
            g_upCyclesStandalone->Exit(EXIT_FAILURE, true);
            break;
        }
    }

    return false;
}

#ifdef WITH_ANTTWEAKBAR

/*virtual*/
void	Cycles_UI::_OnLoadTwLayout(CSimpleIniA& simpleIniA)
{
	//EColorConversionType eColorConversion = (EColorConversionType)simpleIniA.GetLongValue(s_pPostProcessing, "colorconversion", (long)m_eColorConversion);
	//if (eColorConversion >= EColorConversionType(0) && eColorConversion < COLOR_CONVERSION_NUM_TYPES)
	//	m_eColorConversion = eColorConversion;
	//m_bGlare = (simpleIniA.GetLongValue(s_pPostProcessing, "glare", (m_bGlare) ? 1L : 0L) != 0 ) ? true : false;
	//EGlareVisionModeEx eGlareVisionMode = (EGlareVisionModeEx)simpleIniA.GetLongValue(s_pPostProcessing, "glarevisionmode", (long)m_eGlareVisionMode);
	//if (eGlareVisionMode >= EGlareVisionModeEx(0) && eGlareVisionMode < GLARE_VISION_MODE_EX_MAX)
	//	m_eGlareVisionMode = eGlareVisionMode;
	//m_iGlareNumFlares = (int)simpleIniA.GetLongValue(s_pPostProcessing, "glarenumflares", (long) m_iGlareNumFlares);

}

/*virtual*/
void		Cycles_UI::_OnSaveTwLayout(CSimpleIniA& simpleIniA)
{
	//const char *pPostProcessing = "Settings_PostProcessing";

	//simpleIniA.SetLongValue(s_pPostProcessing, "colorconversion", (long)m_eColorConversion);
	////simpleIniA.SetLongValue(s_pPostProcessing, "adaptationluminance", m_fAdaptationLuminance);
	//simpleIniA.SetLongValue(s_pPostProcessing, "glare", (m_bGlare) ? 1L : 0L);
	//simpleIniA.SetLongValue(s_pPostProcessing, "glarevisionmode", (long)m_eGlareVisionMode);
	//simpleIniA.SetLongValue(s_pPostProcessing, "glarenumflares", (long)m_iGlareNumFlares);

}

#endif WITH_ANTTWEAKBAR


CCL_NAMESPACE_END