#ifndef __EYESIGHT_UI_BASE_H__
#define __EYESIGHT_UI_BASE_H__

#include <vector>
#include <list>
#include <memory>
#include <string>

#include "util/util_view.h"
#ifdef WITH_ANTTWEAKBAR
#include "app/SimpleIni.h"
#include "AntTweakBar.h"
#endif WITH_ANTTWEAKBAR

struct TwDrawBarInfo;

CCL_NAMESPACE_BEGIN

class Progress;


#define	CYCLES_UI_BASE_TITLE	"CYCLES UI BASE"



class Cycles_UIBase
{
public:

#ifdef WITH_ANTTWEAKBAR
	struct TwBarIdLabel
	{
		int				m_etwBarType;
		const char*		m_pszBarId;
		const char*		m_pszBarLabel;
		void(*m_pfnUpdateTwBarCB)(Cycles_UIBase *pBase, int iBarIndex);
	};
#endif WITH_ANTTWEAKBAR

public:

#ifdef WITH_ANTTWEAKBAR
	/*CONSTRUCTOR*/		Cycles_UIBase(const TwBarIdLabel aMenu[], const TwBarIdLabel aDialog[]);
#else WITH_ANTTWEAKBAR
    /*CONSTRUCTOR*/		Cycles_UIBase();
#endif WITH_ANTTWEAKBAR
	/*DESTRUCTOR*/ virtual
						~Cycles_UIBase() {}

	void				InitUI();
	void				ExitUI();

    void                CloseUI();

	void				CreateDevice();
	void				DestroyDevice();

	void				Display();
	void				Keyboard(unsigned char key);
    void                Special(int glutKey, int x, int y);
	void				Mouse(int x, int y, int button, bool bDown);
	void				Motion(int x, int y, int button);
	void				Resize(int width, int height);
	void				Idle();

	void				EnterMainLoop( bool bMinimalUI );
	bool				IsVisibleAllTwBar_DIALOGs() const;

	static void			ReshapeWindow(int width, int height);

	int					GetWindowWidth() const { return m_iWindowWidth; }
	int					GetWindowHeight() const { return m_iWindowHeight; }
	int					GetMenuWidth() const { return m_iMenuWidth; }
	int					GetMenuHeight() const { return m_iMenuHeight; }
    bool                IsMenuUI() const { return m_bMenuUI; }
#ifdef _WIN32
    bool                GetConsoleVisible() const;
    void                SetConsoleVisible(bool bVisible);
#endif _WIN32

protected:

#ifdef WITH_ANTTWEAKBAR
    void				_CreateTwBars();
	void				_AdjustTwBarsLayout();
#endif WITH_ANTTWEAKBAR

#ifdef _WIN32
    virtual bool        _GetConsoleVisible() const { return false; }
    virtual void        _SetConsoleVisible(bool bVisible) {}
#endif _WIN32

	virtual void		_OnPreInit() {}
	virtual void		_OnInit() {}
	virtual void		_OnExit() {}
    virtual void        _OnClose() {}
	virtual void		_OnCreateDevice() {}
	virtual void		_OnDestroyDevice() {}
	virtual void		_OnDisplay() {}
	virtual void		_OnKeyboard(unsigned char key) {}
    virtual void        _OnSpecial(int glutKey, int x, int y) {}
	virtual void		_OnMouse(int x, int y, int button, bool bDown) {}
	virtual void		_OnMotion(int x, int y, int button) {}
	virtual void		_OnResize() {}
	virtual	bool		_OnIdle() { return false; }

#ifdef WITH_ANTTWEAKBAR

	virtual void		_OnLoadTwLayout(CSimpleIniA&) {}
	virtual void		_OnSaveTwLayout(CSimpleIniA&) {}

	TwBar*				_Prepare_TwBar_DIALOG(int eBarType, TwEventCallback cbEvent = nullptr, bool bRemoveAllVars = true, int iNumSubs=1);
	TwBar*				_Prepare_TwBar_MENU(int eBarType, bool bRemoveAllVars = true);
	void				_Delete_TwBar_DIALOG(int iBarIndex);
	void				_Update_TwBar_DIALOG(int iBarIndex);
	void				_TwUpdate_TwBar_DIALOG(int iBarIndex);

	size_t				_GetNum_TwBarInfo_DIALOG() const;
	size_t				_GetNumSubBars_TwBar_DIALOG(int iBarIndex);
	TwBar*				_Get_TwBar_DIALOG(int iBarIndex, int iSubIndex = 0);
	const std::string&	_GetLabel_TwBar_DIALOG(int iBarIndex) const;
	struct TwBarClientData;
	const TwBarClientData*
						_RegisterClientData_TwBar_DIALOG(int iBarIndex, int iSubIndex, void* pClientData);
	void				_SetVisible_TwBar_DIALOG(int eBarType, bool bOnOff);
	bool				_GetVisible_TwBar_DIALOG(int eBarType);

	void				_AdjustConfig_TwBar_DIALOG(int iBarIndex, int iSubIndex);
	void				_AdjustOrderChange_TwBar_DIALOG(int iBarIndex, int iSubIndex);
	static int TW_CALL	_TwBar_DIALOG_EventCB(void *clientData, int, void*);

	void				_Show_TwBar_MENU(int eMenu);
	void				_Hide_TwBar_MENU();
	void				_SetPosition_TwBar_MENU(int iMenu, int x, int y);
	const TwBarClientData*
						_RegisterClientData_TwBar_MENU(int iBarIndex, void* pClientData);
	static int TW_CALL	_TwBar_MENU_EventCB(void *clientData, int, void*);

	bool				_LoadDefaultTwLayout();
	bool				_LoadUserTwLayout();
	bool				_SaveUserTwLayout();
	bool				_LoadTwLayout(const char* pszPath_);
	bool				_SaveTwLayout(const char* pszPath_);

	void				_SetDefaultTwLayoutFileName(const wchar_t* pszName);

#endif WITH_ANTTWEAKBAR

	const std::string&	_GetTitle() const { return m_strTitle; }
	void				_SetTitle(const std::string& strTitle);

public:

#ifdef WITH_ANTTWEAKBAR

	static void			_UpdateTwBar_MENU_WINDOW(Cycles_UIBase *pBase, int iBarIndex);

protected:

	static void TW_CALL _TwBar_MENU_WINDOW_ShowHideUICB(void *clientData);
	static void TW_CALL _TwBar_MENU_WINDOW_GetShowBarCB(void *value, void *clientData);
	static void TW_CALL _TwBar_MENU_WINDOW_SetShowBarCB(const void *value, void *clientData);
#ifdef _WIN32
	static void TW_CALL _TwBar_MENU_WINDOW_GetShowConsoleCB(void *value, void *clientData);
	static void TW_CALL _TwBar_MENU_WINDOW_SetShowConsoleCB(const void *value, void *clientData);
#endif //_WND32
	static void TW_CALL _TwBar_MENU_WINDOW_SaveUserTwLayoutCB(void *clientData);
	static void TW_CALL _TwBar_MENU_WINDOW_LoadUserTwLayoutCB(void *clientData);
	static void TW_CALL _TwBar_MENU_WINDOW_LoadDefaultTwLayoutCB(void *clientData);

#endif WITH_ANTTWEAKBAR

protected:

#ifdef WITH_ANTTWEAKBAR

	struct TwBarClientData
	{
		Cycles_UIBase*	m_pUI;
		TwBar*			m_pTwBar;
		int				m_iTwBarIndex;
		int				m_iSubBarIndex;
		void*			m_pData;
		/*CONSTRUCTOR*/ TwBarClientData()
			: m_pUI(nullptr)
			, m_pTwBar(nullptr)
			, m_iTwBarIndex(-1)
			, m_iSubBarIndex(0)
			, m_pData(nullptr)
		{
		}
		/*CONSTRUCTOR*/	TwBarClientData(Cycles_UIBase* pUI, TwBar* pTwBar, int iBarIndex, int iSubBarIndex, void* pData)
			: m_pUI(pUI)
			, m_pTwBar(pTwBar)
			, m_iTwBarIndex(iBarIndex)
			, m_iSubBarIndex(iSubBarIndex)
			, m_pData(pData)
		{
		}
		/*CONSTRUCTOR*/ TwBarClientData(TwBarClientData&& rhs_)
			: m_pUI(rhs_.m_pUI)
			, m_pTwBar(rhs_.m_pTwBar)
			, m_iTwBarIndex(rhs_.m_iTwBarIndex)
			, m_iSubBarIndex(rhs_.m_iSubBarIndex)
			, m_pData(rhs_.m_pData)
		{
			rhs_.m_pUI = nullptr;
			rhs_.m_pTwBar = nullptr;
			rhs_.m_iTwBarIndex = -1;
			rhs_.m_iSubBarIndex = 0;
			rhs_.m_pData = nullptr;
		}
		virtual			~TwBarClientData() {}
		TwBarClientData&
			operator==(TwBarClientData&& rhs_)
		{
			if (this != &rhs_)
			{
				m_pUI = rhs_.m_pUI;	rhs_.m_pUI = nullptr;
				m_pTwBar = rhs_.m_pTwBar;	rhs_.m_pTwBar = nullptr;
				m_iTwBarIndex = rhs_.m_iTwBarIndex;	rhs_.m_iTwBarIndex = -1;
				m_iSubBarIndex = rhs_.m_iSubBarIndex; rhs_.m_iSubBarIndex = 0;
				m_pData = rhs_.m_pData;	rhs_.m_pData = nullptr;
			}
			return *this;
		}

	};

#endif WITH_ANTTWEAKBAR

private:

	//common

#ifdef WITH_ANTTWEAKBAR

	struct TwBarInfo
	{
		std::vector<TwBar*>
						m_vecpTwBar;
		bool			m_bVisible;
		std::string		m_strId;
		std::string		m_strLabel;
		void			(*m_pfnUpdateTwBarCB)(Cycles_UIBase *pBase, int iBarIndex);
		std::list<std::unique_ptr<TwBarClientData>>
						m_listClientData;

		/*CONSTRUCTOR*/	TwBarInfo()
							: m_vecpTwBar()
							, m_bVisible(false)
							, m_strId()
							, m_strLabel()
							, m_pfnUpdateTwBarCB(nullptr)
							, m_listClientData()
						{
						}
		/*CONSTRUCTOR*/ TwBarInfo(const TwBarInfo&) = delete;
		/*CONSTRUCTOR*/ TwBarInfo(TwBarInfo&& rhs_)
							: m_vecpTwBar(std::move(rhs_.m_vecpTwBar))
							, m_bVisible(rhs_.m_bVisible)
							, m_strId(std::move(rhs_.m_strId))
							, m_strLabel(std::move(rhs_.m_strLabel))
							, m_pfnUpdateTwBarCB(rhs_.m_pfnUpdateTwBarCB)
							, m_listClientData(std::move(rhs_.m_listClientData))
						{
							rhs_.m_pfnUpdateTwBarCB = nullptr;
						}
		TwBarInfo&		operator = (const TwBarInfo&) = delete;
		TwBarInfo&		operator = (TwBarInfo&& rhs_)
						{
							if (this != &rhs_)
							{
								m_vecpTwBar.swap(rhs_.m_vecpTwBar);
								m_bVisible = rhs_.m_bVisible;
								m_strId.swap(rhs_.m_strId);
								m_strLabel.swap(rhs_.m_strLabel);
								m_pfnUpdateTwBarCB = rhs_.m_pfnUpdateTwBarCB; rhs_.m_pfnUpdateTwBarCB = nullptr;
								m_listClientData.swap(rhs_.m_listClientData);
							}
							return *this;
						}

		void			DeleteClientData(void* pClientData);
	};

	struct TwBarMenuInfo
	{
		TwBar*			m_pTwBar;
		bool			m_bVisible;
		std::string		m_strId;
		std::string		m_strLabel;
		void			(*m_pfnUpdateTwBarCB)(Cycles_UIBase *pBase, int iBarIndex);
		std::list<std::unique_ptr<TwBarClientData>>
						m_listClientData;

		/*CONSTRUCTOR*/	TwBarMenuInfo()
			: m_pTwBar(nullptr)
			, m_bVisible(false)
			, m_strId()
			, m_strLabel()
			, m_pfnUpdateTwBarCB(nullptr)
			, m_listClientData()
		{
		}
		/*CONSTRUCTOR*/ TwBarMenuInfo(const TwBarMenuInfo&) = delete;
		/*CONSTRUCTOR*/ TwBarMenuInfo(TwBarMenuInfo&& rhs_)
			: m_pTwBar(rhs_.m_pTwBar)
			, m_bVisible(rhs_.m_bVisible)
			, m_strId(std::move(rhs_.m_strId))
			, m_strLabel(std::move(rhs_.m_strLabel))
			, m_pfnUpdateTwBarCB(rhs_.m_pfnUpdateTwBarCB)
			, m_listClientData(std::move(rhs_.m_listClientData))
		{
			rhs_.m_pTwBar = nullptr;
			rhs_.m_pfnUpdateTwBarCB = nullptr;
		}
		TwBarMenuInfo&		operator = (const TwBarMenuInfo&) = delete;
		TwBarMenuInfo&		operator = (TwBarMenuInfo&& rhs_)
		{
			if (this != &rhs_)
			{
				m_pTwBar = rhs_.m_pTwBar; rhs_.m_pTwBar = nullptr;
				m_bVisible = rhs_.m_bVisible;
				m_strId.swap(rhs_.m_strId);
				m_strLabel.swap(rhs_.m_strLabel);
				m_pfnUpdateTwBarCB = rhs_.m_pfnUpdateTwBarCB; rhs_.m_pfnUpdateTwBarCB = nullptr;
				m_listClientData.swap(rhs_.m_listClientData);
			}
			return *this;
		}
	};

	std::vector<TwBarMenuInfo>
						m_vecTwBarMenuInfo;
	std::vector<TwBarInfo>
						m_vecTwBarDialogInfo;

#endif WITH_ANTTWEAKBAR

	int					m_iWindowWidth;
	int					m_iWindowHeight;
	int					m_iMenuHeight;
	int					m_iMenuWidth;

#ifdef WITH_ANTTWEAKBAR
	std::wstring		m_wstrDefaultIniFile;
	CSimpleIniA			m_simpleIni;
#endif WITH_ANTTWEAKBAR

	std::string		    m_strTitle;

	double				m_dLastUpdateTime;
	bool				m_bInMainLoop;
    bool                m_bMenuUI;

};

CCL_NAMESPACE_END

#endif	__EYESIGHT_UI_BASE_H__