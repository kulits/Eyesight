#ifndef __EYESIGHT_UI_H__
#define __EYESIGHT_UI_H__

#include <vector>

#include "app/eyesight_ui_base.h"
#include "kernel/kernel_types.h"


CCL_NAMESPACE_BEGIN

class Progress;

class Cycles_UI : public Cycles_UIBase
{
public:

#ifdef WITH_ANTTWEAKBAR

	enum ETWBarMenuType
	{
		TWBAR_MENU_FILE,
		TWBAR_MENU_VIEW,
		TWBAR_MENU_WINDOW,
		TWBAR_MENU_HELP,
		TWBAR_MENU_NUMS,
	};
#endif WITH_ANTTWEAKBAR

public:

#ifdef WITH_ANTTWEAKBAR
	/*CONSTRUCTOR*/	    Cycles_UI(const TwBarIdLabel aMenu[]);
#else WITH_ANTTWEAKBAR
    /*CONSTRUCTOR*/	    Cycles_UI();
#endif WITH_ANTTWEAKBAR
	virtual /*DESTRUCTOR*/
					    ~Cycles_UI() {}

#ifdef WITH_ANTTWEAKBAR

	static void			_UpdateTwBar_MENU_FILE(Cycles_UIBase *pBase, int iBarIndex);
	static void			_UpdateTwBar_MENU_VIEW(Cycles_UIBase *pBase, int iBarIndex);
	//static void			_UpdateTwBar_MENU_WINDOW(Cycles_UIBase *pBase, int iBarIndex);
	static void			_UpdateTwBar_MENU_HELP(Cycles_UIBase *pBase, int iBarIndex);

#endif WITH_ANTTWEAKBAR

protected:

#ifdef _WIN32
    virtual bool        _GetConsoleVisible() const;
    virtual void        _SetConsoleVisible(bool bVisible);
#endif _WIN32

	virtual void		_OnPreInit();
	virtual void		_OnInit() {}
	virtual void		_OnExit();
    virtual void        _OnClose();
	virtual void		_OnDisplay();
    virtual void		_OnKeyboard(unsigned char key);
    virtual void        _OnSpecial(int glutKey, int x, int y);
	virtual void		_OnMouse(int x, int y, int button, bool bDown);
	virtual void		_OnMotion(int x, int y, int button);
	virtual void		_OnResize();
	virtual	bool		_OnIdle();
#ifdef WITH_ANTTWEAKBAR
	virtual void		_OnLoadTwLayout(CSimpleIniA&);
	virtual void		_OnSaveTwLayout(CSimpleIniA&);
#endif WITH_ANTTWEAKBAR
private:

	void				_DisplayInfo();
	void				_UpdateDisplayBuffer();
	void				_DisplayBuffer();

#ifdef WITH_ANTTWEAKBAR

	//static void	TW_CALL _TwBar_MENU_FILE_SaveCB(void *clientData);
	//static void	TW_CALL _TwBar_MENU_FILE_SaveAsCB(void *clientData);
	static void	TW_CALL _TwBar_MENU_FILE_ExportCB(void *clientData);
	static void TW_CALL _TwBar_MENU_FILE_ExitCB(void* clientData);
	//static void	TW_CALL _LoadXmpTxtCB(void *clientData, int, void*);
	//static void	TW_CALL _SaveTileIntensityTxtCB(void *clientData, int, void*);

	static void TW_CALL	_TwBar_MENU_VIEW_ZoomInCB(void *clientData);
	static void TW_CALL	_TwBar_MENU_VIEW_ZoomOutCB(void *clientData);
	static void TW_CALL	_TwBar_MENU_VIEW_FitOnScreenCB(void *clientData);
	static void TW_CALL	_TwBar_MENU_VIEW_ActualPixelsCB(void *clientData);
	static void	TW_CALL _TwBar_MENU_VIEW_GetZoomCB(void* value, void* clientData);
	static void	TW_CALL _TwBar_MENU_VIEW_SetZoomCB(const void* value, void* clientData);

    static void	TW_CALL _TwBar_MENU_VIEW_SetLayerCB(const void* value, void* clientData);
    static void	TW_CALL _TwBar_MENU_VIEW_GetLayerCB(void* value, void* clientData);

    static void TW_CALL _TwBar_MENU_HELP_AboutCB(void *clientData);

#endif WITH_ANTTWEAKBAR

	void				_AdjustDisplayParams();
	void				_ChangeDisplayRatio(float fRatio);

    void                _ZoomIn();
    void                _ZoomOut();
    void                _FitOnScreen();
    void                _ActualPixel();

private:

	int					m_iDisplayWidth;
	int					m_iDisplayHeight;
	int					m_iDisplayOffsetX;
	int					m_iDisplayOffsetY;
	float				m_fDisplayRatio;

	std::vector<unsigned char>	
						m_vecbDisplayBuffer;
	std::vector<float>	m_vecfCopiedBuffer;

	int					m_iDBWidth;
	int					m_iDBHeight;
    int                 m_iDBStamp;

#ifdef WITH_ANTTWEAKBAR
    TwType				m_twLayerEnum;
#endif WITH_ANTTWEAKBAR
    PassType            m_eLayer;
    bool                m_bChangedToPostprocess;
    int                 m_iWheelUp;
    int                 m_iWheelDown;
    bool                m_bDisplayAnimInfo;

    double              m_dLastWarningTime;
};

extern Cycles_UI	g_cyclesUI;

CCL_NAMESPACE_END

#endif	__EYESIGHT_UI_H__