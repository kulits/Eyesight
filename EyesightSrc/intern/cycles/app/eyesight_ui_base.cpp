#include "eyesight_ui_base.h"

#include <boost/static_assert.hpp>
#include <boost/algorithm/string.hpp>

//#include "util_opengl.h"
#include "util/util_path.h"

//#ifdef WITH_CYCLES_STANDALONE_GUI
#include "util/util_view.h"
//#endif
#include "tinyfiledialogs.h"
#ifdef __APPLE__
#include <GLUT/glut.h>
#else
#include <GL/glut.h>
#endif
#include "util/util_windows.h"
#include "util/util_logging.h"
#include "util/util_time.h"
#include "util/util_math.h"
#include "util/util_args.h"
#include "util/util_foreach.h"
#ifdef WITH_ANTTWEAKBAR
#include "TwGraph.h"
#endif WITH_ANTTWEAKBAR


CCL_NAMESPACE_BEGIN

#ifdef WITH_ANTTWEAKBAR

void	Cycles_UIBase::TwBarInfo::DeleteClientData(void* pClientData)
{
	for (auto iter = m_listClientData.begin(); iter != m_listClientData.end();)
	{
		if (iter->get() == pClientData)
		{
			iter = m_listClientData.erase(iter);
		}
		else
		{
			iter++;
		}
	}
}

#endif WITH_ANTTWEAKBAR


#ifdef WITH_ANTTWEAKBAR
Cycles_UIBase::Cycles_UIBase(const TwBarIdLabel aMenu[], const TwBarIdLabel aDialog[])
#else  WITH_ANTTWEAKBAR
Cycles_UIBase::Cycles_UIBase()
#endif WITH_ANTTWEAKBAR
{
#ifdef WITH_ANTTWEAKBAR

	size_t szNumMenu = 0;
	size_t szNumDialog = 0;
	if (aMenu != nullptr)
		while (aMenu[szNumMenu].m_pszBarId != nullptr && aMenu[szNumMenu].m_pszBarId[0] != 0 && aMenu[szNumMenu].m_pfnUpdateTwBarCB != nullptr)
		{
			assert(aMenu[szNumMenu].m_etwBarType == szNumMenu);
			szNumMenu++;
		}
	if (aDialog != nullptr)
		while (aDialog[szNumDialog].m_pszBarId != nullptr && aDialog[szNumDialog].m_pszBarId[0] != 0 && aDialog[szNumDialog].m_pfnUpdateTwBarCB != nullptr)
		{
			assert(aDialog[szNumDialog].m_etwBarType == szNumDialog);
			szNumDialog++;
		}
	m_vecTwBarMenuInfo.resize(szNumMenu);
	for (size_t sz = 0; sz < szNumMenu; sz++)
	{
		m_vecTwBarMenuInfo[sz].m_strId = aMenu[sz].m_pszBarId;
		if (aMenu[sz].m_pszBarLabel )
			m_vecTwBarMenuInfo[sz].m_strLabel = aMenu[sz].m_pszBarLabel;
		m_vecTwBarMenuInfo[sz].m_pfnUpdateTwBarCB = aMenu[sz].m_pfnUpdateTwBarCB;
	}
	m_vecTwBarDialogInfo.resize(szNumDialog);
	for (size_t sz = 0; sz < szNumDialog; sz++)
	{
		m_vecTwBarDialogInfo[sz].m_strId = aDialog[sz].m_pszBarId;
		if (aDialog[sz].m_pszBarLabel)
			m_vecTwBarDialogInfo[sz].m_strLabel = aDialog[sz].m_pszBarLabel;
		m_vecTwBarDialogInfo[sz].m_pfnUpdateTwBarCB = aDialog[sz].m_pfnUpdateTwBarCB;
	}

#endif WITH_ANTTWEAKBAR

	//m_bShowHelp = false;
	m_iWindowWidth = 1280;
	m_iWindowHeight = 960;

	m_iMenuHeight = 32;
	m_iMenuWidth = 100;

	//m_simpleIni
	m_dLastUpdateTime = time_dt();
#ifdef WITH_ANTTWEAKBAR
	m_wstrDefaultIniFile = L"vfls_ui_base.ini";
#endif  WITH_ANTTWEAKBAR
	m_strTitle = CYCLES_UI_BASE_TITLE;
	m_bInMainLoop = false;
    m_bMenuUI = false;
}

#ifdef WITH_ANTTWEAKBAR

void	Cycles_UIBase::_CreateTwBars()
{
	for (size_t sz = 0; sz < m_vecTwBarDialogInfo.size(); sz++)
	{
		const TwBarInfo& info = m_vecTwBarDialogInfo[sz];
		if (info.m_pfnUpdateTwBarCB)
			info.m_pfnUpdateTwBarCB(this, sz);
	}

	int x = 1;
	int y = 1;

	for (size_t sz = 0; sz < m_vecTwBarMenuInfo.size(); sz++)
	{
		const TwBarMenuInfo& info = m_vecTwBarMenuInfo[sz];
		if (info.m_pfnUpdateTwBarCB)
			info.m_pfnUpdateTwBarCB(this, sz);
		_SetPosition_TwBar_MENU(sz, x, y);
		x += m_iMenuWidth + 1;
	}
}


void				Cycles_UIBase::_Delete_TwBar_DIALOG(int iBarIndex)
{
	if (iBarIndex  < 0 || iBarIndex >= m_vecTwBarDialogInfo.size())
		return;
	TwBarInfo& info = m_vecTwBarDialogInfo[iBarIndex];
	if (info.m_vecpTwBar.empty() == false )
	{
		for (TwBar* pTwBar : info.m_vecpTwBar)
			TwDeleteBar(pTwBar);
		info.m_vecpTwBar.clear();
	}
	info.m_listClientData.clear();
}


void				Cycles_UIBase::_Update_TwBar_DIALOG(int iBarIndex)
{
	if (iBarIndex  < 0 || iBarIndex >= m_vecTwBarDialogInfo.size())
		return;
	TwBarInfo& info = m_vecTwBarDialogInfo[iBarIndex];
	if (info.m_pfnUpdateTwBarCB != nullptr)
		(*info.m_pfnUpdateTwBarCB)(this, iBarIndex);
}


void				Cycles_UIBase::_TwUpdate_TwBar_DIALOG(int iBarIndex)
{
	if (iBarIndex  < 0 || iBarIndex >= m_vecTwBarDialogInfo.size())
		return;
	TwBarInfo& info = m_vecTwBarDialogInfo[iBarIndex];
	for (TwBar* pTwBar : info.m_vecpTwBar)
	{
		if (pTwBar != nullptr)
		{
			int iDisable = 1;
			TwSetParam(pTwBar, nullptr, "update", TW_PARAM_INT32, 0, nullptr);
		}
	}
}


TwBar*				Cycles_UIBase::_Prepare_TwBar_DIALOG(int eBarType, TwEventCallback cbEvent, bool bRemoveAllVars, int iNumSubs )
{
	if (eBarType  < 0 || eBarType >= m_vecTwBarDialogInfo.size())
		return nullptr;
	if (iNumSubs <= 0)
		return nullptr;
	TwBarInfo& info = m_vecTwBarDialogInfo[eBarType];

	if (bRemoveAllVars == true)
	{
		info.m_listClientData.clear();
		for (TwBar* pTwBar : info.m_vecpTwBar)
		{
			TwRemoveAllVars(pTwBar);
		}
	}
	int iNumCur = info.m_vecpTwBar.size();

	if (iNumCur < iNumSubs)
	{
		info.m_vecpTwBar.resize(iNumSubs);
		for (int iSub = iNumCur; iSub < iNumSubs; iSub++)
		{
			TwBar* pTwBar = TwNewBar((iSub == 0) ? info.m_strId.c_str() : string_printf("%s$%d$", info.m_strId.c_str(), iSub).c_str());
			assert(pTwBar != nullptr);
			info.m_vecpTwBar[iSub] = pTwBar;

			int iDisable = 0;
			int iEnable = 1;

			TwSetParam(pTwBar, nullptr, "label", TW_PARAM_CSTRING, 1, info.m_strLabel.c_str());

			TwSetParam(pTwBar, nullptr, "titled", TW_PARAM_INT32, 1, &iDisable);
			TwSetParam(pTwBar, nullptr, "iconifiable", TW_PARAM_INT32, 1, &iDisable);
			TwSetParam(pTwBar, nullptr, "hideable", TW_PARAM_INT32, 1, (iSub == 0) ? &iEnable : &iDisable);

			TwSetParam(pTwBar, nullptr, "movable", TW_PARAM_INT32, 1, &iEnable);
			TwSetParam(pTwBar, nullptr, "contained", TW_PARAM_INT32, 1, &iEnable);
			TwSetParam(pTwBar, nullptr, "resizable", TW_PARAM_INT32, 1, &iEnable);

			int  aiColors[4] = { 230, 231, 232, 255 };

			TwSetParam(pTwBar, nullptr, "color", TW_PARAM_INT32, 3, &aiColors);
			TwSetParam(pTwBar, nullptr, "alpha", TW_PARAM_INT32, 1, &aiColors[3]);
			TwSetParam(pTwBar, nullptr, "text", TW_PARAM_CSTRING, 1, "dark");
			TwSetParam(pTwBar, nullptr, "visible", TW_PARAM_INT32, 1, &iDisable);
			info.m_bVisible = false;

			int iZeroWidth = 0;
			if ( iSub > 0 )
				TwSetParam(pTwBar, nullptr, "titlewidth", TW_PARAM_INT32, 1, &iZeroWidth);

			if (bRemoveAllVars == false )
			{
				const TwBarClientData* pClientData = _RegisterClientData_TwBar_DIALOG(eBarType, iSub, (void*)(int)(eBarType));
				TwSetEventCB(pTwBar, (cbEvent != nullptr) ? cbEvent : _TwBar_DIALOG_EventCB, (void*)pClientData);
			}
		}
		iNumCur = iNumSubs;
	}
	else if (iNumCur == iNumSubs)
	{
	}
	else // ( iNumCur > iNumSubs )
	{
		for (int iSub = iNumSubs; iSub < iNumCur; iSub++)
		{
			TwBar* pTwBar = info.m_vecpTwBar[iSub];
			if (bRemoveAllVars == false)
				info.DeleteClientData(TwGetEventClientData(pTwBar));
			TwDeleteBar(pTwBar);
		}
		iNumCur = iNumSubs;
		info.m_vecpTwBar.resize(iNumCur);
	}
	if (bRemoveAllVars == true)
	{
		for (int iSub = 0; iSub < iNumCur; iSub++)
		{
            const TwBarClientData* pClientData = _RegisterClientData_TwBar_DIALOG(eBarType, iSub, (void*)(int)(eBarType));
			TwSetEventCB(info.m_vecpTwBar[iSub], (cbEvent != nullptr) ? cbEvent : _TwBar_DIALOG_EventCB, (void*)pClientData);
		}
	}

	int iTotalWidth = 0;
	for (int iSub = 0; iSub < iNumCur; iSub++)
	{
		TwBar* pTwBar = info.m_vecpTwBar[iSub];
		int size[2] = { 0, 0 };
		TwGetParam(pTwBar, nullptr, "size", TW_PARAM_INT32, 2, size);
		iTotalWidth += size[0];
	}
	{
		TwBar* pTwBar = info.m_vecpTwBar.front();
		int iWidth = (iNumCur == 1) ? -1 : iTotalWidth;
		TwSetParam(pTwBar, nullptr, "titlewidth", TW_PARAM_INT32, 1, &iWidth);
	}

	return info.m_vecpTwBar.front();
}


TwBar*				Cycles_UIBase::_Prepare_TwBar_MENU(int eBarType, bool bRemoveAllVars )
{
	if (eBarType  < 0 || eBarType >= m_vecTwBarMenuInfo.size() )
		return nullptr;
	TwBarMenuInfo& info = m_vecTwBarMenuInfo[eBarType];
	TwBar* pTwBar = info.m_pTwBar;
	if (pTwBar != nullptr)
	{
		if (bRemoveAllVars == true )
		{
			TwRemoveAllVars(pTwBar);
			info.m_listClientData.resize(1);
		}
		return pTwBar;
	}
	info.m_listClientData.clear();
	pTwBar = info.m_pTwBar = TwNewBar(info.m_strId.c_str());

	TwSetParam(pTwBar, nullptr, "label", TW_PARAM_CSTRING, 1, info.m_strLabel.c_str());

	TwSetParam(pTwBar, nullptr, "titlewidth", TW_PARAM_INT32, 1, &m_iMenuWidth);
	int iDisable = 0;
	TwSetParam(pTwBar, nullptr, "iconifiable", TW_PARAM_INT32, 1, &iDisable);
	TwSetParam(pTwBar, nullptr, "hideable", TW_PARAM_INT32, 1, &iDisable);
	TwSetParam(pTwBar, nullptr, "movable", TW_PARAM_INT32, 1, &iDisable);
	TwSetParam(pTwBar, nullptr, "contained", TW_PARAM_INT32, 1, &iDisable);
	//TwSetParam(pTwBar, nullptr, "resizable", TW_PARAM_INT32, 1, &iDisable);
	
	int iEnable = 1;
	TwSetParam(pTwBar, nullptr, "titled", TW_PARAM_INT32, 1, &iEnable);
	info.m_bVisible = false;
	TwSetParam(pTwBar, nullptr, "resizable", TW_PARAM_INT32, 1, &iEnable);
	TwSetParam(pTwBar, nullptr, "visible", TW_PARAM_INT32, 1, &iEnable);

	int  aiColors[4] = { 234, 240, 255, 255 };
	TwSetParam(pTwBar, nullptr, "color", TW_PARAM_INT32, 3, &aiColors);
	TwSetParam(pTwBar, nullptr, "alpha", TW_PARAM_INT32, 1, &aiColors[3] );
	TwSetParam(pTwBar, nullptr, "text", TW_PARAM_CSTRING, 1, "dark");


    const TwBarClientData* pClientData = _RegisterClientData_TwBar_MENU(eBarType, (void*)(int)(eBarType));
	TwSetEventCB(pTwBar, _TwBar_MENU_EventCB, (void*)pClientData);

	return pTwBar;
}


void	Cycles_UIBase::_SetPosition_TwBar_MENU(int iMenu, int x, int y)
{
	if (iMenu  < 0 || iMenu >= m_vecTwBarMenuInfo.size())
		return;
	if (TwBar* pTwBar = m_vecTwBarMenuInfo[iMenu].m_pTwBar)
	{
		int aPos[2] = { x, y };
		TwSetParam(pTwBar, nullptr, "position", TW_PARAM_INT32, 2, aPos);
	}
}


void	Cycles_UIBase::_Show_TwBar_MENU(int eMenu)
{
	int i = 0;
	for (TwBarMenuInfo& info : m_vecTwBarMenuInfo)
	{
		TwBar* pTwBar = info.m_pTwBar;
		if (pTwBar != nullptr)
		{
			if (i == eMenu)
			{
				if (info.m_bVisible == false)
				{
					int iOff = 0;
					TwSetParam(pTwBar, nullptr, "titled", TW_PARAM_INT32, 1, &iOff);
					info.m_bVisible = true;
				}
			}
			else
			{
				if (info.m_bVisible == true)
				{
					int iOn = 1;
					TwSetParam(pTwBar, nullptr, "titled", TW_PARAM_INT32, 1, &iOn);
					info.m_bVisible = false;
				}
			}
		}
		i++;
	}
}

void	Cycles_UIBase::_Hide_TwBar_MENU()
{
	_Show_TwBar_MENU(m_vecTwBarMenuInfo.size());
}


const Cycles_UIBase::TwBarClientData*	Cycles_UIBase::_RegisterClientData_TwBar_MENU(int iBarIndex, void* pClientData)
{
	if (iBarIndex < 0 || iBarIndex >= m_vecTwBarMenuInfo.size())
		return nullptr;
	TwBarMenuInfo& info = m_vecTwBarMenuInfo[iBarIndex];
	TwBarClientData* pData = new TwBarClientData(this, info.m_pTwBar, iBarIndex, 0, pClientData);
	info.m_listClientData.push_back(std::unique_ptr<TwBarClientData>(pData));
	return pData;
}



size_t	Cycles_UIBase::_GetNum_TwBarInfo_DIALOG() const
{
	return m_vecTwBarDialogInfo.size();
}


void	Cycles_UIBase::_SetVisible_TwBar_DIALOG(int eBarType, bool bOnOff)
{
	if (eBarType >= 0 && eBarType < m_vecTwBarDialogInfo.size())
	{
		m_vecTwBarDialogInfo[eBarType].m_bVisible = bOnOff;
		for( TwBar* pTwBar : m_vecTwBarDialogInfo[eBarType].m_vecpTwBar )
		{
			int iOnOff = (bOnOff) ? 1 : 0;
			if (pTwBar != nullptr )
				TwSetParam(pTwBar, nullptr, "visible", TW_PARAM_INT32, 1, &iOnOff);
		}
	}
}

bool	Cycles_UIBase::_GetVisible_TwBar_DIALOG(int eBarType)
{
	if (eBarType >= 0 && eBarType < m_vecTwBarDialogInfo.size())
	{
		return m_vecTwBarDialogInfo[eBarType].m_bVisible;
	}
	return false;
}


size_t	Cycles_UIBase::_GetNumSubBars_TwBar_DIALOG(int iBarIndex)
{
	if (iBarIndex >= 0 && iBarIndex < m_vecTwBarDialogInfo.size())
	{
		const TwBarInfo& info = m_vecTwBarDialogInfo[iBarIndex];
		return info.m_vecpTwBar.size();
	}
	return 0;
}

TwBar*	Cycles_UIBase::_Get_TwBar_DIALOG(int iBarIndex, int iSubIndex )
{
	if (iBarIndex >= 0 && iBarIndex < m_vecTwBarDialogInfo.size())
	{
		const TwBarInfo& info = m_vecTwBarDialogInfo[iBarIndex];
		if (iSubIndex >= 0 && iSubIndex < info.m_vecpTwBar.size())
			return info.m_vecpTwBar[iSubIndex];
	}
	return nullptr;
}


const std::string&	Cycles_UIBase::_GetLabel_TwBar_DIALOG(int iBarIndex) const
{
	static std::string s_strEmpty;
	if (iBarIndex >= 0 && iBarIndex < m_vecTwBarDialogInfo.size())
	{
		return m_vecTwBarDialogInfo[iBarIndex].m_strLabel;
	}
	return s_strEmpty;
}


const Cycles_UIBase::TwBarClientData*	Cycles_UIBase::_RegisterClientData_TwBar_DIALOG(int iBarIndex, int iSubIndex, void* pClientData)
{
	if (iBarIndex < 0 || iBarIndex >= m_vecTwBarDialogInfo.size())
		return nullptr;
	TwBarInfo& info = m_vecTwBarDialogInfo[iBarIndex];
	if (iSubIndex < 0 || iSubIndex >= info.m_vecpTwBar.size())
		return nullptr;
	TwBarClientData* pData = new TwBarClientData(this, info.m_vecpTwBar[iSubIndex], iBarIndex, iSubIndex, pClientData);
	info.m_listClientData.push_back(std::unique_ptr<TwBarClientData>(pData));
	return pData;
}


void	Cycles_UIBase::_AdjustConfig_TwBar_DIALOG(int iBarIndex, int iSubIndex)
{
	if (iBarIndex < 0 || iSubIndex < 0 || iBarIndex >= m_vecTwBarDialogInfo.size() )
		return;
	TwBarInfo& info = m_vecTwBarDialogInfo[iBarIndex];
	int iNumSubs = info.m_vecpTwBar.size();
	if (iSubIndex >= iNumSubs)
		return;

	struct Config
	{
		int pos[2];
		int size[2];
		int iVisible;
		bool bPosMod;
		bool bSizeMod;

		Config()
		{
			pos[0] = pos[1] = 0;
			size[0] = size[1] = 0;
			iVisible = 0;
			bPosMod = false;
			bSizeMod = false;
		}
	};

	if (iNumSubs == 1 )
	{
		TwBar* pTwBar = info.m_vecpTwBar.front();
		if (pTwBar == nullptr)
			return;
		Config config;
		TwGetParam(pTwBar, nullptr, "position", TW_PARAM_INT32, 2, config.pos);
		TwGetParam(pTwBar, nullptr, "size", TW_PARAM_INT32, 2, config.size);

		if (config.pos[0] + config.size[0] > m_iWindowWidth)
		{
			config.pos[0] = m_iWindowWidth - config.size[0];
			config.bPosMod = true;
		}
		if (config.pos[1] + config.size[1] > m_iWindowHeight)
		{
			config.pos[1] = m_iWindowHeight - config.size[1];
			config.bPosMod = true;
		}
		if (config.pos[0] < 0)
		{
			config.pos[0] = 0;
			config.bPosMod = true;
		}
		if (config.pos[1] < 0)
		{
			config.pos[1] = 0;
			config.bPosMod = true;
		}
		if (config.bPosMod == true)
		{
			TwSetParam(pTwBar, nullptr, "position", TW_PARAM_INT32, 2, config.pos);
		}
	}
	else
	{
		std::vector<Config> vecConfig;
		vecConfig.resize(iNumSubs);
		int iTitleWidth = 0;

		for (int i = 0; i < iNumSubs; i++)
		{
			Config& config = vecConfig[i];
			TwBar* pTwBar = info.m_vecpTwBar[i];
			if (pTwBar == nullptr)
			{
				if (i == iSubIndex)
					return;
				continue;
			}
			TwGetParam(pTwBar, nullptr, "position", TW_PARAM_INT32, 2, config.pos);
			TwGetParam(pTwBar, nullptr, "size", TW_PARAM_INT32, 2, config.size);
			TwGetParam(pTwBar, nullptr, "visible", TW_PARAM_INT32, 1, &config.iVisible);
			if (config.size[0] < 0)
			{
				config.size[0] = 0;
				config.bSizeMod = true;
			}
			if (config.size[1] < 0)
			{
				config.size[1] = 0;
				config.bSizeMod = true;
			}
			if ( i == 0 )
				TwGetParam(pTwBar, nullptr, "titlewidth", TW_PARAM_INT32, 1, &iTitleWidth);
		}
		Config& refConfig = vecConfig[iSubIndex];

		// y pos
		if (refConfig.pos[1] + refConfig.size[1] > m_iWindowHeight)
		{
			refConfig.pos[1] = m_iWindowHeight - refConfig.size[1];
			refConfig.bPosMod = true;
		}
		if (refConfig.pos[1] < 0)
		{
			refConfig.pos[1] = 0;
			refConfig.bPosMod = true;
		}

		int iPrevWidth = 0;
		int iPostWidth = 0;
		for (int i = 0; i < iNumSubs; i++)
		{
			Config& config = vecConfig[i];
			if (i == iSubIndex)
				continue;
			if (config.pos[1] != refConfig.pos[1])
			{
				config.pos[1] = refConfig.pos[1];
				config.bPosMod = true;
			}
			if (config.size[1] != refConfig.size[1])
			{
				config.size[1] = refConfig.size[1];
				config.bSizeMod = true;
			}
			if (i < iSubIndex)
				iPrevWidth += config.size[0];
			else
				iPostWidth += config.size[0];
		}

		if (refConfig.pos[0] + refConfig.size[0] + iPostWidth > m_iWindowWidth)
		{
			refConfig.pos[0] = m_iWindowWidth - iPostWidth - refConfig.size[0];
			refConfig.bPosMod = true;
		}
		if (refConfig.pos[0] < iPrevWidth )
		{
			refConfig.pos[0] = iPrevWidth;
			refConfig.bPosMod = true;
		}

		{
			int iPosX = refConfig.pos[0] + refConfig.size[0];
			for (int i = iSubIndex + 1; i < iNumSubs; i++)
			{
				Config& config = vecConfig[i];
				if (config.pos[0] != iPosX)
				{
					config.pos[0] = iPosX;
					config.bPosMod = true;
				}
				iPosX += config.size[0];
			}
			iPosX = refConfig.pos[0];
			for (int i = iSubIndex - 1; i >= 0; i--)
			{
				Config& config = vecConfig[i];
				iPosX -= config.size[0];
				if (config.pos[0] != iPosX)
				{
					config.pos[0] = iPosX;
					config.bPosMod = true;
				}
			}
		}

		int iNewTitleWidth = iPrevWidth + refConfig.size[0] + iPostWidth;
		for (int i = 0; i < iNumSubs; i++)
		{
			TwBar* pTwBar = info.m_vecpTwBar[i];
			if (pTwBar == nullptr)
				continue;
			Config& config = vecConfig[i];
			if ( config.bPosMod == true )
				TwSetParam(pTwBar, nullptr, "position", TW_PARAM_INT32, 2, config.pos);
			if (config.bSizeMod == true)
				TwSetParam(pTwBar, nullptr, "size", TW_PARAM_INT32, 2, config.size);
			if (config.iVisible != refConfig.iVisible)
				TwSetParam(pTwBar, nullptr, "visible", TW_PARAM_INT32, 1, &refConfig.iVisible);
			if (i == 0 && iTitleWidth != iNewTitleWidth)
				TwSetParam(pTwBar, nullptr, "titlewidth", TW_PARAM_INT32, 1, &iNewTitleWidth);
		}
	}
}


void	Cycles_UIBase::_AdjustOrderChange_TwBar_DIALOG(int iBarIndex, int iSubIndex)
{
	if (iBarIndex < 0 || iSubIndex < 0 || iBarIndex >= m_vecTwBarDialogInfo.size())
		return;
	TwBarInfo& info = m_vecTwBarDialogInfo[iBarIndex];
	int iNumSubs = info.m_vecpTwBar.size();
	if (iSubIndex >= iNumSubs)
		return;

	for (int i = 0; i < iNumSubs; i++)
	{
		if (i != iSubIndex)
		{
			if (TwBar* pTwBar = info.m_vecpTwBar[i])
				TwSetTopBar(pTwBar);
		}
	}
}


/*static*/
int	TW_CALL Cycles_UIBase::_TwBar_DIALOG_EventCB(void *clientData, int Event, void*)
{
	if (clientData == nullptr)
		return 0;
	const TwBarClientData* pClientData = static_cast<const TwBarClientData*>(clientData);
	if (pClientData->m_pUI == nullptr)
		return 0;

	int iDialogIndex = pClientData->m_iTwBarIndex;
	int iSubIndex = pClientData->m_iSubBarIndex;
	int iNumDialogs = pClientData->m_pUI->_GetNum_TwBarInfo_DIALOG();

	if (iDialogIndex < 0 || iDialogIndex >= iNumDialogs)
		return 0;

	switch(Event)
	{
	case TW_EVENT_CONFIG_CHANGE:
		pClientData->m_pUI->_AdjustConfig_TwBar_DIALOG(iDialogIndex, iSubIndex);
		return 1;
	case TW_EVENT_ORDER_CHANGE:
		pClientData->m_pUI->_Hide_TwBar_MENU();
		pClientData->m_pUI->_AdjustOrderChange_TwBar_DIALOG(iDialogIndex, iSubIndex);
		return 1;
	default:
		break;
	}
	return 0;
}



/*static*/
int	TW_CALL Cycles_UIBase::_TwBar_MENU_EventCB(void *clientData, int Event, void*)
{
	if (clientData == nullptr)
		return 0;
	const TwBarClientData* pClientData = static_cast<const TwBarClientData*>(clientData);
	if (pClientData->m_pUI == nullptr)
		return 0;

	switch (Event)
	{
	case TW_EVENT_TITLE_CLICK:
		pClientData->m_pUI->_Show_TwBar_MENU((int)(size_t)(pClientData->m_pData));
		return 1;
	default:
		break;
	}
	return 0;
}


/*static*/
void	Cycles_UIBase::_UpdateTwBar_MENU_WINDOW(Cycles_UIBase *pBase, int iBarIndex)
{
	if (pBase == nullptr)
		return;

	TwBar* pTwBar = pBase->_Prepare_TwBar_MENU(iBarIndex);

	size_t szNumDialogs = pBase->_GetNum_TwBarInfo_DIALOG();
	for (int i = 0; i < szNumDialogs; i++)
	{
		char aszFunc[1024];
		sprintf(aszFunc, "$MENU_WINDOW_ShowDialog$%d$", i);
		TwBar* pTwBarDialog = pBase->_Get_TwBar_DIALOG(i);
		const std::string& strLabel = pBase->_GetLabel_TwBar_DIALOG(i);
		if (pTwBarDialog == nullptr )
			continue;
		const TwBarClientData* pData = pBase->_RegisterClientData_TwBar_MENU(iBarIndex, (void*)(i));
		TwAddVarCB(pTwBar, aszFunc, TW_TYPE_BOOLCPP, _TwBar_MENU_WINDOW_SetShowBarCB, _TwBar_MENU_WINDOW_GetShowBarCB, (void*) pData, nullptr);
		TwSetParam(pTwBar, aszFunc, "label", TW_PARAM_CSTRING, 1, strLabel.c_str());
		TwSetParam(pTwBar, aszFunc, "group", TW_PARAM_CSTRING, 1, "Dialog");
	}

#ifdef _WIN32
	TwAddSeparator(pTwBar, "$MENU_WINDOW_ShowSep$", "group='Dialog'");
	TwAddVarCB(pTwBar, "$MENU_WINDOW_ShowConsole$", TW_TYPE_BOOLCPP, _TwBar_MENU_WINDOW_SetShowConsoleCB, _TwBar_MENU_WINDOW_GetShowConsoleCB, pBase, "label='Console' group='Dialog'");
#endif //_WIN32

	TwAddButton(pTwBar, "Show/Hide All", _TwBar_MENU_WINDOW_ShowHideUICB, pBase, "label='Show/Hide All' group='Layout'");
	TwAddButton(pTwBar, "Default Default", _TwBar_MENU_WINDOW_LoadDefaultTwLayoutCB, pBase, "label='Default Layout' group='Layout'");
	TwAddButton(pTwBar, "Load Layout", _TwBar_MENU_WINDOW_LoadUserTwLayoutCB, pBase, "label='Load Layout...' group='Layout'");
	TwAddButton(pTwBar, "Save Layout", _TwBar_MENU_WINDOW_SaveUserTwLayoutCB, pBase, "label='Save Layout...' group='Layout'");
}



void TW_CALL Cycles_UIBase::_TwBar_MENU_WINDOW_ShowHideUICB(void *clientData)
{
	if (clientData == nullptr)
		return;
	Cycles_UIBase* pUI = static_cast<Cycles_UIBase*>(clientData);
	pUI->_Hide_TwBar_MENU();
	bool bIsVisibleAll = pUI->IsVisibleAllTwBar_DIALOGs();
	size_t szNumDialogs = pUI->_GetNum_TwBarInfo_DIALOG();
	for (int i = 0; i < szNumDialogs; ++i)
	{
		pUI->_SetVisible_TwBar_DIALOG(i, !bIsVisibleAll);
	}
}

void TW_CALL Cycles_UIBase::_TwBar_MENU_WINDOW_GetShowBarCB(void *value, void *clientData)
{
	if (value == nullptr || clientData == nullptr)
		return;
	const TwBarClientData* pClientData = static_cast<const TwBarClientData*>(clientData);
	if (pClientData->m_pUI == nullptr)
		return;
	bool* pbValue = static_cast<bool*>(value);
	int iTwBarType = (int)(size_t)(pClientData->m_pData);
	*pbValue = pClientData->m_pUI->_GetVisible_TwBar_DIALOG(iTwBarType);
}


void TW_CALL Cycles_UIBase::_TwBar_MENU_WINDOW_SetShowBarCB(const void *value, void *clientData)
{
	if (value == nullptr || clientData == nullptr)
		return;
	const TwBarClientData* pClientData = static_cast<const TwBarClientData*>(clientData);
	if (pClientData->m_pUI == nullptr)
		return;
	bool bValue = *static_cast<const bool*>(value);
	int iTwBarType = (int)(size_t)(pClientData->m_pData);
	pClientData->m_pUI->_SetVisible_TwBar_DIALOG(iTwBarType, bValue);

	pClientData->m_pUI->_Hide_TwBar_MENU();
}


#ifdef _WIN32
/*static*/
void	Cycles_UIBase::_TwBar_MENU_WINDOW_GetShowConsoleCB(void *value, void *clientData)
{
	if (value == nullptr || clientData == nullptr)
		return;
	Cycles_UIBase* pUI = static_cast<Cycles_UIBase*>(clientData);
	bool* pbValue = static_cast<bool*>(value);
    *pbValue = pUI->GetConsoleVisible();
}


/*static*/
void	Cycles_UIBase::_TwBar_MENU_WINDOW_SetShowConsoleCB(const void *value, void *clientData)
{
	if (value == nullptr || clientData == nullptr)
		return;
	Cycles_UIBase* pUI = static_cast<Cycles_UIBase*>(clientData);
	bool bValue = *static_cast<const bool*>(value);

    pUI->SetConsoleVisible(bValue);
	pUI->_Hide_TwBar_MENU();
}

#endif //_WIN32

#endif WITH_ANTTWEAKBAR

#ifdef _WIN32
bool    Cycles_UIBase::GetConsoleVisible() const
{
    return _GetConsoleVisible();
}

void	Cycles_UIBase::SetConsoleVisible(bool bVisible)
{
    _SetConsoleVisible(bVisible);
}



#endif //_WIN32


#ifdef WITH_ANTTWEAKBAR
/*static*/
void TW_CALL Cycles_UIBase::_TwBar_MENU_WINDOW_SaveUserTwLayoutCB(void *clientData)
{
	if (clientData == nullptr)
		return;
	Cycles_UIBase* pUI = static_cast<Cycles_UIBase*>(clientData);

	pUI->_Hide_TwBar_MENU();
	pUI->_SaveUserTwLayout();

}

/*static*/
void TW_CALL Cycles_UIBase::_TwBar_MENU_WINDOW_LoadUserTwLayoutCB(void *clientData)
{
	if (clientData == nullptr)
		return;
	Cycles_UIBase* pUI = static_cast<Cycles_UIBase*>(clientData);

	pUI->_Hide_TwBar_MENU();
	pUI->_LoadUserTwLayout();

}

/*static*/
void TW_CALL Cycles_UIBase::_TwBar_MENU_WINDOW_LoadDefaultTwLayoutCB(void *clientData)
{
	if (clientData == nullptr)
		return;
	Cycles_UIBase* pUI = static_cast<Cycles_UIBase*>(clientData);

	pUI->_Hide_TwBar_MENU();
	pUI->_LoadDefaultTwLayout();
}

#endif WITH_ANTTWEAKBAR


static void InitUICB(void* clientData)
{
	if (clientData == nullptr)
		return;
	Cycles_UIBase* pUI = static_cast<Cycles_UIBase*>(clientData);
	pUI->InitUI();
}

static void  ExitUICB(void* clientData)
{
	if (clientData == nullptr)
		return;
	Cycles_UIBase* pUI = static_cast<Cycles_UIBase*>(clientData);
	pUI->ExitUI();
}

static void CloseUICB(void* clientData)
{
    if (clientData == nullptr)
        return;
    Cycles_UIBase* pUI = static_cast<Cycles_UIBase*>(clientData);
    pUI->CloseUI();
}


static void CreateDeviceCB(void* clientData)
{
	if (clientData == nullptr)
		return;
	Cycles_UIBase* pUI = static_cast<Cycles_UIBase*>(clientData);
	pUI->CreateDevice();
}

static void DestroyDeviceCB(void* clientData)
{
	if (clientData == nullptr)
		return;
	Cycles_UIBase* pUI = static_cast<Cycles_UIBase*>(clientData);
	pUI->DestroyDevice();
}


static void  ResizeCB(void* clientData, int width, int height)
{
	if (clientData == nullptr)
		return;
	Cycles_UIBase* pUI = static_cast<Cycles_UIBase*>(clientData);
	pUI->Resize(width, height);
}

static void DisplayCB(void* clientData)
{
	if (clientData == nullptr)
		return;
	Cycles_UIBase* pUI = static_cast<Cycles_UIBase*>(clientData);
	pUI->Display();
}

static void KeyboardCB(void* clientData, unsigned char key)
{
	if (clientData == nullptr)
		return;
	Cycles_UIBase* pUI = static_cast<Cycles_UIBase*>(clientData);
	pUI->Keyboard(key);
}

static void SpecialCB(void* clientData, int glutKey, int x, int y)
{
    if (clientData == nullptr)
        return;
    Cycles_UIBase* pUI = static_cast<Cycles_UIBase*>(clientData);
    pUI->Special(glutKey, x, y);
}



static void MouseCB(void* clientData, int x, int y, int button, bool bDown)
{
	if (clientData == nullptr)
		return;
	Cycles_UIBase* pUI = static_cast<Cycles_UIBase*>(clientData);
	pUI->Mouse(x, y, button, bDown);
}


static void MotionCB(void* clientData, int x, int y, int button)
{
	if (clientData == nullptr)
		return;
	Cycles_UIBase* pUI = static_cast<Cycles_UIBase*>(clientData);
	pUI->Motion(x, y, button);
}

static void IdleCB(void* clientData)
{
	if (clientData == nullptr)
		return;
	Cycles_UIBase* pUI = static_cast<Cycles_UIBase*>(clientData);
	pUI->Idle();
}



void Cycles_UIBase::EnterMainLoop( bool bMenuUI)
{
	assert(m_bInMainLoop == false);
	if (m_bInMainLoop == true)
		return;

#ifdef WITH_ANTTWEAKBAR
    m_bMenuUI = bMenuUI;
#endif WITH_ANTTWEAKBAR

	//wstring title = "Cycles: " + path_filename(g_vflsStandalone.filepath);

	//m_iDisplayWidth = g_vflsStandalone.buffer_params.width;
	//m_iDisplayHeight = g_vflsStandalone.buffer_params.height;

	/* init/exit are callback so they run while GL is initialized */

	m_bInMainLoop = true;
	view_main_loop(m_strTitle.c_str(), m_iWindowWidth, m_iWindowHeight,
		InitUICB, ExitUICB, CloseUICB, ResizeCB, DisplayCB, KeyboardCB,
//{{ robobeg : 2017-04-21
        SpecialCB,
       MouseCB, 
//}} robobeg : 2017-04-21
MotionCB, IdleCB, bMenuUI
		, this);
	m_bInMainLoop = false;
}


void	Cycles_UIBase::InitUI()
{
	view_set_clear_color(Color32FromARGBf(1.0f, 0.1568f, 0.1568f, 0.1568f));

	_OnPreInit();

	int iFontHeight = 31;
	iFontHeight = view_get_font_height();
    if (m_bMenuUI == true)
        m_iMenuHeight = iFontHeight + 3;
    else
        m_iMenuHeight = 0;

#ifdef WITH_ANTTWEAKBAR

    if (m_bMenuUI == true)
    { 

	    TwSetParam(nullptr, nullptr, "buttonalign", TW_PARAM_CSTRING, 1, "left");
	    int iDisable = 0;
	    TwSetParam(nullptr, nullptr, "fontresizable", TW_PARAM_INT32, 1, &iDisable);
	    int iEnable = 1;
	    TwSetParam(nullptr, nullptr, "overlap", TW_PARAM_INT32, 1, &iEnable);

	    TwDefine("TW_HELP visible='false'");

	    _CreateTwBars();
	    _LoadDefaultTwLayout();
    }

#endif WITH_ANTTWEAKBAR

	_OnInit();
    _OnResize();

#ifdef WITH_ANTTWEAKBAR

    _AdjustTwBarsLayout();

#endif WITH_ANTTWEAKBAR
    
}


void	Cycles_UIBase::ExitUI()
{
	_OnExit();

	///
#ifdef WITH_ANTTWEAKBAR
	m_simpleIni.Reset();
#endif WITH_ANTTWEAKBAR
}


void    Cycles_UIBase::CloseUI()
{
    _OnClose();
}


void	Cycles_UIBase::CreateDevice()
{
	_OnCreateDevice();
}


void	Cycles_UIBase::DestroyDevice()
{
	_OnDestroyDevice();
}


void	Cycles_UIBase::ReshapeWindow(int width, int height)
{
	view_reshape_window(max(1, width), max(1, height));
}





void Cycles_UIBase::Keyboard(unsigned char key)
{
	_OnKeyboard(key);
}


void Cycles_UIBase::Special( int glutKey, int x, int y)
{
    _OnSpecial(glutKey, x, y);
}




void Cycles_UIBase::Display()
{
	//static DeviceDrawParams draw_params = DeviceDrawParams();

	//g_vflsStandalone.GetSession()->draw(g_vflsStandalone.buffer_params, draw_params);

	//bool bOld = view_set_blend(false);
	//view_draw_rect(0, 0, m_iWindowWidth, m_iWindowHeight, Color32FromARGBf(1.0f, 0.1568f, 0.1568f, 0.1568f));
	_OnDisplay();
	//view_set_blend(bOld);
}


void	Cycles_UIBase::Mouse(int x, int y, int button, bool bDown)
{
#ifdef WITH_ANTTWEAKBAR

    if (IsMenuUI() && button == GLUT_LEFT_BUTTON && bDown == true)
	{
		_Hide_TwBar_MENU();
	}
#endif WITH_ANTTWEAKBAR


	_OnMouse(x, y, button, bDown);
}


void Cycles_UIBase::Motion(int x, int y, int button)
{
	_OnMotion(x, y, button);
}


void Cycles_UIBase::Resize(int width, int height)
{
	if (m_iWindowWidth != width || m_iWindowHeight != height)
	{
		m_iWindowWidth = max(1, width);
		m_iWindowHeight = max(1, height);

		_OnResize();

#ifdef WITH_ANTTWEAKBAR
        if (IsMenuUI())
		    _AdjustTwBarsLayout();
#endif WITH_ANTTWEAKBAR
	}
}


void	Cycles_UIBase::Idle()
{
	bool bRet = false;
	double dCurrentTime = time_dt();
	if (dCurrentTime > m_dLastUpdateTime + 0.25f)
	{
		bRet = true;
	}

#ifdef WITH_ANTTWEAKBAR

    if (IsMenuUI() )
	{
		size_t szNumDialogs = m_vecTwBarDialogInfo.size();
		for (int i = 0; i < szNumDialogs; i++)
		{
			TwBarInfo& info = m_vecTwBarDialogInfo[i];
			int iNumSubs = info.m_vecpTwBar.size();
			if (iNumSubs == 0 )
				continue;
			TwBar* pTwBar = info.m_vecpTwBar.front();
			if (pTwBar == nullptr)
				continue;
			int iOldVisible = info.m_bVisible ? 1 : 0;
			int iVisible = iOldVisible;
			TwGetParam(pTwBar, nullptr, "visible", TW_PARAM_INT32, 1, &iVisible);
			if (iOldVisible != iVisible)
			{
				info.m_bVisible = iVisible != 0 ? true : false;
				bRet = true;
			}
			for (int iSub = 1; iSub < iNumSubs; iSub++)
			{
				TwBar* pSubBar = info.m_vecpTwBar[iSub];
				int iOldVisible = 0;
				TwGetParam(pSubBar, nullptr, "visible", TW_PARAM_INT32, 1, &iOldVisible);
				if (iOldVisible != iVisible)
				{
					TwSetParam(pSubBar, nullptr, "visible", TW_PARAM_INT32, 1, &iVisible);
					bRet = true;
				}
			}
		}
	}

#endif WITH_ANTTWEAKBAR

	if (_OnIdle())
	{
		bRet = true;
	}

	if (bRet == true)
	{
		dCurrentTime = time_dt();
		m_dLastUpdateTime = dCurrentTime;
		view_redraw();
	}
}

#ifdef WITH_ANTTWEAKBAR


bool Cycles_UIBase::IsVisibleAllTwBar_DIALOGs() const
{
	for (const TwBarInfo& info : m_vecTwBarDialogInfo )
	{
		if (info.m_bVisible == false)
			return false;
	}
	return true;
}


bool Cycles_UIBase::_LoadDefaultTwLayout()
{
    if (IsMenuUI() == true)
    {
        std::string path = path_get(string_from_wstring(m_wstrDefaultIniFile));

        return _LoadTwLayout(path.c_str());
    }

    return false;
}


void Cycles_UIBase::_AdjustTwBarsLayout()
{
	if (m_iWindowWidth <= 0 || m_iWindowHeight <= 0)
		return;

    if (IsMenuUI() == true )
    {

	    size_t szNumDialogs = _GetNum_TwBarInfo_DIALOG();
	    std::pair<int, int>	group;
	    for (int i = 0; i < szNumDialogs; i++)
	    {
		    _AdjustConfig_TwBar_DIALOG(i, 0);
	    }

    }
}


bool Cycles_UIBase::_LoadTwLayout(const char* pszPath_)
{
    if (pszPath_ == nullptr || pszPath_[0] == 0)
		return false;

	m_simpleIni.Reset();

    bool bReturnVal = m_simpleIni.LoadFile(pszPath_) == SI_OK;
	if (bReturnVal == false)
		return false;

	int iWidth = m_iWindowWidth;
	int iHeight = m_iWindowHeight;
	{
		const char* pszMainWindow = "MAIN_WINDOW";
		iWidth = m_simpleIni.GetLongValue(pszMainWindow, "w", m_iWindowWidth);
		iHeight = m_simpleIni.GetLongValue(pszMainWindow, "h", m_iWindowHeight);
	}
	for (int i = 0; i < m_vecTwBarDialogInfo.size(); i++)
	{
		int pos[2];
		int size[2];
		int valueswidth;
		//int color[3];
		TwBarInfo& info = m_vecTwBarDialogInfo[i];

		int iNumSubs = info.m_vecpTwBar.size();
		int lvVisible = 0;
		std::string strId;
		for (int iSub = 0; iSub < iNumSubs; iSub++ )
		{
			strId = (iSub == 0) ? info.m_strId : string_printf("%s$%d$", info.m_strId.c_str(), iSub);
			const char* pszBarId = strId.c_str();
			pos[0] = max(0,m_simpleIni.GetLongValue(pszBarId, "x", 0));
			pos[1] = max(0,m_simpleIni.GetLongValue(pszBarId, "y", 0));
			size[0] = max(0, m_simpleIni.GetLongValue(pszBarId, "w", 0));
			size[1] = max(0, m_simpleIni.GetLongValue(pszBarId, "h", 0));
			valueswidth = max(0, m_simpleIni.GetLongValue(pszBarId, "valueswidth", 0));
			//color[0] = max(0, m_simpleIni.GetLongValue(pszBarId, "color_r", 0));
			//color[1] = max(0, m_simpleIni.GetLongValue(pszBarId, "color_g", 0));
			//color[2] = max(0, m_simpleIni.GetLongValue(pszBarId, "color_b", 0));

			if (pos[0] + size[0] > m_iWindowWidth)
				pos[0] = max(0, m_iWindowWidth - size[0]);
			if (pos[1] + size[1] > m_iWindowHeight)
				pos[1] = max(0, m_iWindowHeight - size[1]);

			if ( iSub == 0 )
				lvVisible = m_simpleIni.GetLongValue(pszBarId, "visible", 1) != 0;

			if (TwBar* pTwBar = info.m_vecpTwBar[iSub] )
			{
				TwSetParam(pTwBar, nullptr, "position", TW_PARAM_INT32, 2, pos);
				TwSetParam(pTwBar, nullptr, "size", TW_PARAM_INT32, 2, size);
				TwSetParam(pTwBar, nullptr, "valueswidth", TW_PARAM_INT32, 1, &valueswidth);
				//TwSetParam(m_aTwBarInfo[i].m_pTwBar, nullptr, "color", TW_PARAM_INT32, 3, &color);
				TwSetParam(pTwBar, nullptr, "visible", TW_PARAM_INT32, 1, &lvVisible);
			}
		}
		info.m_bVisible = lvVisible != 0;
	}
	for (int i = 0; i < m_vecTwBarMenuInfo.size(); i++)
	{
		int size[2];
		int valueswidth;
		//int color[3];

		TwBarMenuInfo& info = m_vecTwBarMenuInfo[i];
		const char* pszBarId = info.m_strId.c_str();

		size[0] = max(0, m_simpleIni.GetLongValue(pszBarId, "w", 0));
		size[1] = max(0, m_simpleIni.GetLongValue(pszBarId, "h", 0));
		valueswidth = max(0, m_simpleIni.GetLongValue(pszBarId, "valueswidth", 0));
		//color[0] = max(0, m_simpleIni.GetLongValue(pszBarId, "color_r", 0));
		//color[1] = max(0, m_simpleIni.GetLongValue(pszBarId, "color_g", 0));
		//color[2] = max(0, m_simpleIni.GetLongValue(pszBarId, "color_b", 0));

		if (TwBar* pTwBar = info.m_pTwBar )
		{
			TwSetParam(pTwBar, nullptr, "size", TW_PARAM_INT32, 2, size);
			TwSetParam(pTwBar, nullptr, "valueswidth", TW_PARAM_INT32, 1, &valueswidth);
			//TwSetParam(m_aTwBarInfo[i].m_pTwBar, nullptr, "color", TW_PARAM_INT32, 3, &color);
			int iOn = 1;
			TwSetParam(pTwBar, nullptr, "visible", TW_PARAM_INT32, 1, &iOn);
			TwSetParam(pTwBar, nullptr, "titled", TW_PARAM_INT32, 1, &iOn);
		}
		info.m_bVisible = false;
	}

	_OnLoadTwLayout(m_simpleIni);

	_AdjustTwBarsLayout();

	ReshapeWindow(iWidth, iHeight);

	return true;
}


bool	Cycles_UIBase::_SaveTwLayout(const char* pszPath_)
{
	if (pszPath_ == nullptr || pszPath_[0] == 0)
		return false;

	std::string strPath(pszPath_);
    string strExt = boost::algorithm::to_lower_copy(path_ext(strPath));

	if (strcmp(strExt.c_str(), ".ini") != 0)
		strPath += ".ini";

	int barPos[2];
	int barSize[2];
	int valueswidth;

	{
		const char* pszMainWindow = "MAIN_WINDOW";
		m_simpleIni.SetLongValue(pszMainWindow, "w", m_iWindowWidth);
		m_simpleIni.SetLongValue(pszMainWindow, "h", m_iWindowHeight);
	}

	for (int i = 0; i < m_vecTwBarDialogInfo.size(); i++)
	{
		TwBarInfo& info = m_vecTwBarDialogInfo[i];
		if (info.m_vecpTwBar.empty() == true)
			continue;
		int iNumSubs = info.m_vecpTwBar.size();
		for ( int iSub = 0; iSub < iNumSubs; iSub++ )
		{
			TwBar* bar = info.m_vecpTwBar[iSub];
			if (bar == nullptr)
				continue;
			TwGetParam(bar, NULL, "position", TW_PARAM_INT32, 2, barPos);
			TwGetParam(bar, NULL, "size", TW_PARAM_INT32, 2, barSize);
			TwGetParam(bar, NULL, "valueswidth", TW_PARAM_INT32, 1, &valueswidth);
			if ( iSub == 0 )
				m_simpleIni.SetLongValue(TwGetBarName(bar), "visible", info.m_bVisible);
			m_simpleIni.SetLongValue(TwGetBarName(bar), "x", barPos[0]);
			m_simpleIni.SetLongValue(TwGetBarName(bar), "y", barPos[1]);
			m_simpleIni.SetLongValue(TwGetBarName(bar), "w", barSize[0]);
			m_simpleIni.SetLongValue(TwGetBarName(bar), "h", barSize[1]);
			m_simpleIni.SetLongValue(TwGetBarName(bar), "valueswidth", valueswidth);
		}
	}
	for (int i = 0; i < m_vecTwBarMenuInfo.size(); i++)
	{
		TwBarMenuInfo& info = m_vecTwBarMenuInfo[i];
		TwBar* bar = info.m_pTwBar;
		if (bar == nullptr)
			continue;
		TwGetParam(bar, NULL, "size", TW_PARAM_INT32, 2, barSize);
		TwGetParam(bar, NULL, "valueswidth", TW_PARAM_INT32, 1, &valueswidth);
		m_simpleIni.SetLongValue(TwGetBarName(bar), "w", barSize[0]);
		m_simpleIni.SetLongValue(TwGetBarName(bar), "h", barSize[1]);
		m_simpleIni.SetLongValue(TwGetBarName(bar), "valueswidth", valueswidth);
	}

	_OnSaveTwLayout(m_simpleIni);

	return m_simpleIni.SaveFile(strPath.c_str()) == SI_OK;
}


bool	Cycles_UIBase::_LoadUserTwLayout()
{
	const char* descriptions = ".ini file";
	const char* patterns[] = { ".ini" };
	char const * pszPath = ::tinyfd_openFileDialog("Loading a UI layout", "", 1, patterns, descriptions, 0);

    if (pszPath != nullptr && pszPath[0] != 0)
	{
        bool bOK = _LoadTwLayout(pszPath);
		if (bOK == false)
		{
			::tinyfd_messageBox("Load failed:", "Problem loading a UI layout", "ok", "error", 1);
			return false;
		}
		return true;
	}
	return false;
}

bool	Cycles_UIBase::_SaveUserTwLayout()
{
	const char* descriptions = ".ini file";
	const char* patterns[] = { ".ini" };
	char const * pszPath = ::tinyfd_saveFileDialog("Save the current UI layout", "", 1, patterns, descriptions );

    if (pszPath != nullptr && pszPath[0] != 0)
	{
        bool bOK = _SaveTwLayout(pszPath);
		if (bOK == false)
		{
			::tinyfd_messageBox("Save failed:", "Problem saving the current UI layout", "ok", "error", 1);
			return false;
		}
		return true;
	}
	return false;
}


void	Cycles_UIBase::_SetDefaultTwLayoutFileName(const wchar_t* pszName)
{
	if (pszName == nullptr || pszName[0] == 0)
		return;

	m_wstrDefaultIniFile = pszName;
}

#endif WITH_ANTTWEAKBAR


void	Cycles_UIBase::_SetTitle(const std::string& strTitle)
{
	if (strTitle != m_strTitle)
	{
		m_strTitle = strTitle;
		if (m_bInMainLoop == true)
		{
			view_set_window_title(m_strTitle.c_str());
		}
	}
}



CCL_NAMESPACE_END

using namespace ccl;