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

#ifndef __UTIL_VIEW_H__
#define __UTIL_VIEW_H__

#ifdef WITH_CYCLES_STANDALONE_GUI

#ifndef WITH_ANTTWEAKBAR

typedef unsigned int color32;

inline const float TClamp(const float _X, const float _Limit1, const float _Limit2)
{
    if (_Limit1<_Limit2)
        return (_X <= _Limit1) ? _Limit1 : ((_X >= _Limit2) ? _Limit2 : _X);
    else
        return (_X <= _Limit2) ? _Limit2 : ((_X >= _Limit1) ? _Limit1 : _X);
}

inline void Color32ToARGBf(color32 _Color, float *_A, float *_R, float *_G, float *_B)
{
    if (_A) *_A = (1.0f / 255.0f)*float((_Color >> 24) & 0xff);
    if (_R) *_R = (1.0f / 255.0f)*float((_Color >> 16) & 0xff);
    if (_G) *_G = (1.0f / 255.0f)*float((_Color >> 8) & 0xff);
    if (_B) *_B = (1.0f / 255.0f)*float(_Color & 0xff);
}

inline color32 Color32FromARGBf(float _A, float _R, float _G, float _B)
{
    return (((color32)TClamp(_A*256.0f, 0.0f, 255.0f)) << 24) | (((color32)TClamp(_R*256.0f, 0.0f, 255.0f)) << 16) | (((color32)TClamp(_G*256.0f, 0.0f, 255.0f)) << 8) | ((color32)TClamp(_B*256.0f, 0.0f, 255.0f));
}

#endif  WITH_ANTTWEAKBAR

/* Functions to display a simple OpenGL window using GLUT, simplified to the
 * bare minimum we need to reduce boilerplate code in tests apps. */

CCL_NAMESPACE_BEGIN

static const int UTIL_VIEW_TEXT_HEIGHT = 20;

typedef void (*ViewInitFunc)(void* clientData);
typedef void(*ViewExitFunc)(void* clientData);
typedef void(*ViewCloseFunc)(void* clientData);
typedef void(*ViewResizeFunc)(void* clientData, int width, int height);
typedef void(*ViewDisplayFunc)(void* clientData);
typedef void(*ViewKeyboardFunc)(void* clientData, unsigned char key);
typedef void(*ViewMotionFunc)(void* clientData, int x, int y, int button);
//{{ robobeg : 2017-04-21
typedef void(*ViewMouseFunc)(void* clientData, int x, int y, int button, bool down);
typedef void(*ViewSpecialFunc)(void* clientData, int glutKey, int x, int y);
//}} robobeg : 2017-04-21


typedef void(*ViewIdleFunc)(void* clientData);

bool view_in_exit();

void view_main_loop(const char *title, int width, int height,

	ViewInitFunc initf, 
    ViewExitFunc exitf,
    ViewCloseFunc closef,
	ViewResizeFunc resize, ViewDisplayFunc display,
	ViewKeyboardFunc keyboard, 
//{{ robobeg : 2017-04-21
ViewSpecialFunc special,
	ViewMouseFunc mouse,

//}} robobeg : 2017-04-21
	ViewMotionFunc motion, ViewIdleFunc idle,
    bool bAntTweakBar,
//{{ robobeg : 2017-08-03
	void* clientData
//}} robobeg : 2017-08-03	
	);

//{{ robobeg: 2018-07-12
//void view_display_info(const char *info, int iLine, int y = 0);
void view_display_info(const std::string& strInfo, int iCanvasWidth, int iLine, int y = 0);
//}} robobeg: 2018-07-12
//void view_display_help();
void view_redraw();

void view_set_window_title(const char* strTitle);
void view_set_clear_color(uint32_t color);
int  view_get_font_height();
void view_reshape_window(int width, int height);



CCL_NAMESPACE_END

#endif // WITH_CYCLES_STANDALONE_GUI

#endif /*__UTIL_VIEW_H__*/

