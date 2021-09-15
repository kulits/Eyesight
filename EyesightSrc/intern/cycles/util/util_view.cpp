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

#ifdef WITH_CYCLES_STANDALONE_GUI

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "util/util_opengl.h"
#include "util/util_string.h"
#include "util/util_time.h"
#include "util/util_version.h"
#include "util/util_view.h"

#ifdef __APPLE__
#include <GLUT/glut.h>
#else
#include <GL/glut.h>
#endif

//{{ robobeg : 2017, VFLS, CYCLES STANDALONE
#ifdef WITH_ANTTWEAKBAR
#include "AntTweakBar.h"
#include "TwColors.h"
#endif WITH_ANTTWEAKBAR
//}} robobeg : 2017, VFLS, CYCLES STANDALONE

CCL_NAMESPACE_BEGIN

/* structs */

struct View {
	ViewInitFunc initf;
	ViewExitFunc exitf;
    ViewCloseFunc closef;
	ViewResizeFunc resize;
	ViewDisplayFunc display;
	ViewKeyboardFunc keyboard;
//{{ robobobeg: 2018-04-12
	ViewMouseFunc mouse;
    ViewSpecialFunc special;
//}} robobobeg: 2018-04-12
	ViewMotionFunc motion;
	ViewIdleFunc idle;

//{{ robobeg : 2017-08-03
	void*		clientData;
//}} robobeg : 2017-08-03
    bool bAntTweakBar;
	bool first_display;
	bool redraw;
    bool bExit;

	int mouseX, mouseY;
	int mouseBut0, mouseBut1, mouseBut2;

	int width, height;

    float4			v4ClearColor;
    int				fontHeight;

} V;

/* public */

static void view_display_text(int x, int y, const char *text)
{
	const char *c;

	glRasterPos3f(x, y, 0);

	for(c = text; *c != '\0'; c++)
		//glutBitmapCharacter(GLUT_BITMAP_HELVETICA_10, *c);
        glutBitmapCharacter(GLUT_BITMAP_8_BY_13, *c);
}

void view_display_info(const std::string& strInfo,  int iCanvasWidth, int iLine, int y)
{
	const int height = UTIL_VIEW_TEXT_HEIGHT;

	glEnable(GL_BLEND);
	glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
	glColor4f(0.1f, 0.1f, 0.1f, 0.8f);
    glRectf(0.0f, V.height - y - height * (iLine + 1), iCanvasWidth, V.height - y - height * iLine);
	glDisable(GL_BLEND);

	glColor3f(0.5f, 0.5f, 0.5f);

    view_display_text(10, 7 + V.height - y - height * (iLine + 1), strInfo.c_str());

	glColor3f(1.0f, 1.0f, 1.0f);
}

//void view_display_help()
//{
//	const int w = (int)((float)V.width  / 1.15f);
//	const int h = (int)((float)V.height / 1.15f);
//
//	const int x1 = (V.width - w) / 2;
//	const int x2 = x1 + w;
//
//	const int y1 = (V.height - h) / 2;
//	const int y2 = y1 + h;
//
//	glEnable(GL_BLEND);
//	glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
//	glColor4f(0.5f, 0.5f, 0.5f, 0.8f);
//	glRectf(x1, y1, x2, y2);
//	glDisable(GL_BLEND);
//
//	glColor3f(0.8f, 0.8f, 0.8f);
//
//	string info = string("Cycles Renderer ") + CYCLES_VERSION_STRING;
//
//	view_display_text(x1+20, y2-20, info.c_str());
//	view_display_text(x1+20, y2-40, "(C) 2011-2016 Blender Foundation");
//	view_display_text(x1+20, y2-80, "Controls:");
//	view_display_text(x1+20, y2-100, "h:  Info/Help");
//	view_display_text(x1+20, y2-120, "r:  Reset");
//	view_display_text(x1+20, y2-140, "p:  Pause");
//	view_display_text(x1+20, y2-160, "esc:  Cancel");
//	view_display_text(x1+20, y2-180, "q:  Quit program");
//
//	view_display_text(x1+20, y2-210, "i:  Interactive mode");
//	view_display_text(x1+20, y2-230, "Left mouse:  Move camera");
//	view_display_text(x1+20, y2-250, "Right mouse:  Rotate camera");
//	view_display_text(x1+20, y2-270, "W/A/S/D:  Move camera");
//	view_display_text(x1+20, y2-290, "0/1/2/3:  Set max bounces");
//
//	glColor3f(1.0f, 1.0f, 1.0f);
//}


bool view_in_exit()
{
    return V.bExit;
}


static void view_exitcb()
{
    V.bExit = true;

	if (V.exitf)
		V.exitf(V.clientData);

#ifdef WITH_ANTTWEAKBAR
    if ( V.bAntTweakBar)
    {
        TwTerminate();
    }
#endif WITH_ANTTWEAKBAR
}

static void view_close()
{
    if (V.closef)
        V.closef(V.clientData);
}

static void view_display()
{
	if(V.first_display)
	{
		if(V.initf) V.initf(V.clientData);
		//if(V.exitf) atexit(V.exitf);
		if (V.exitf) atexit(view_exitcb);

		V.first_display = false;
	}

    glClearColor(V.v4ClearColor.x, V.v4ClearColor.y, V.v4ClearColor.z, V.v4ClearColor.w);
	glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

	glMatrixMode(GL_PROJECTION);
	glLoadIdentity();
	gluOrtho2D(0, V.width, 0, V.height);

	glMatrixMode(GL_MODELVIEW);
	glLoadIdentity();

	glRasterPos3f(0, 0, 0);

	if(V.display)
		V.display(V.clientData);
#ifdef WITH_ANTTWEAKBAR
//{{ robobeg : 2017, VFLS, CYCLES STANDALONE
    if ( V.bAntTweakBar )
	    TwDraw();
//}} robobeg : 2017, VFLS, CYCLES STANDALONE
#endif WITH_ANTTWEAKBAR
	glutSwapBuffers();
}

static void view_reshape(int width, int height)
{
	if(width <= 0 || height <= 0)
		return;

#ifdef __APPLE__
    glutWMCloseFunc(view_close);
#endif 

	V.width = width;
	V.height = height;

	glViewport(0, 0, width, height);

	glMatrixMode(GL_PROJECTION);
	glLoadIdentity();

	glMatrixMode(GL_MODELVIEW);
	glLoadIdentity();

#ifdef WITH_ANTTWEAKBAR
	//{{ robobeg : 2017, VFLS, CYCLES STANDALONE
    if ( V.bAntTweakBar )
	    TwWindowSize(width, height);
	//}} robobeg : 2017, VFLS, CYCLES STANDALONE
#endif WITH_ANTTWEAKBAR

	if (V.resize)
		V.resize(V.clientData, width, height);


}

static void view_keyboard(unsigned char key, int x, int y)
{
#ifdef WITH_ANTTWEAKBAR
	//{{ robobeg : 2017, VFLS, CYCLES STANDALONE
    if ( V.bAntTweakBar )
    {
	if (TwEventKeyboardGLUT(key, x, y))
		return;
    }
	//}} robobeg : 2017, VFLS, CYCLES STANDALONE
#endif WITH_ANTTWEAKBAR

	if (V.keyboard)
		V.keyboard(V.clientData, key);

	//if (key == 'm')
	//	printf("mouse %d %d\n", x, y);
	//if (key == 'q')
	//{
	//	if (V.exitf) 
	//		V.exitf(V.clientData);
	//	exit(0);
	//}
}


static void view_special(int glutKey, int x, int y)
{
#ifdef WITH_ANTTWEAKBAR
    if ( V.bAntTweakBar )
    {
        if (TwEventSpecialGLUT(glutKey, x, y))
            return;
    }
#endif WITH_ANTTWEAKBAR

    if (V.special)
        V.special(V.clientData, glutKey, x, y);
}

static void view_mouse(int button, int state, int x, int y)
{
	int oldButton = 0;
	int newButton = 0;

	if (button == GLUT_LEFT_BUTTON)
	{
		if (state == GLUT_DOWN) {
			V.mouseX = x;
			V.mouseY = y;
			//{{ robobeg; 2017-04-21
			oldButton = V.mouseBut0;
			//}} robobeg; 2017-04-21
			newButton = V.mouseBut0 = 1;
		}
		else if (state == GLUT_UP)
		{
			//{{ robobeg; 2017-04-21
			oldButton = V.mouseBut0;
			//}} robobeg; 2017-04-21
			newButton = V.mouseBut0 = 0;
		}
	}
	else if (button == GLUT_MIDDLE_BUTTON)
	{
		if (state == GLUT_DOWN) {
			V.mouseX = x;
			V.mouseY = y;
			//{{ robobeg; 2017-04-21
			oldButton = V.mouseBut1;
			//}} robobeg; 2017-04-21
			newButton = V.mouseBut1 = 1;
		}
		else if (state == GLUT_UP)
		{
			//{{ robobeg; 2017-04-21
			oldButton = V.mouseBut1;
			//}} robobeg; 2017-04-21
			newButton = V.mouseBut1 = 0;
		}
	}
	else if (button == GLUT_RIGHT_BUTTON)
	{
		if (state == GLUT_DOWN)
		{
			V.mouseX = x;
			V.mouseY = y;
			//{{ robobeg; 2017-04-21
			oldButton = V.mouseBut2;
			//}} robobeg; 2017-04-21
			newButton = V.mouseBut2 = 1;
		}
		else if (state == GLUT_UP)
		{
			//{{ robobeg; 2017-04-21
			oldButton = V.mouseBut2;
			//}} robobeg; 2017-04-21
			newButton = V.mouseBut2 = 0;
		}
	}


	//{{ robobeg : 2017, VFLS, CYCLES STANDALONE
#ifdef WITH_ANTTWEAKBAR
	if ( oldButton != newButton && V.bAntTweakBar && TwEventMouseButtonGLUT(button, state, x, y))
		return;
#endif WITH_ANTTWEAKBAR
	//}} robobeg : 2017, VFLS, CYCLES STANDALONE

	if (button == GLUT_LEFT_BUTTON)
	{
		if (state == GLUT_DOWN) 
		{
//{{ robobeg; 2017-04-21
			if (V.mouse && oldButton == 0)
				V.mouse(V.clientData, x, y, 0, true);
//}} robobeg; 2017-04-21
		}
		else if (state == GLUT_UP) 
		{
			if (V.mouse && oldButton != 0)
				V.mouse(V.clientData, x, y, GLUT_LEFT_BUTTON, false);
//}} robobeg; 2017-04-21
		}
	}
	else if (button == GLUT_MIDDLE_BUTTON)
	{
		if (state == GLUT_DOWN) 
		{
//{{ robobeg; 2017-04-21
			if (V.mouse && oldButton == 0)
				V.mouse(V.clientData, x, y, GLUT_MIDDLE_BUTTON, true);
//}} robobeg; 2017-04-21
		}
		else if (state == GLUT_UP)
		{
//{{ robobeg; 2017-04-21
			if (V.mouse && oldButton != 0)
				V.mouse(V.clientData, x, y, GLUT_MIDDLE_BUTTON, false);
//}} robobeg; 2017-04-21
		}
	}
	else if (button == GLUT_RIGHT_BUTTON)
	{
		if (state == GLUT_DOWN) 
		{
//{{ robobeg; 2017-04-21
			if (V.mouse && oldButton == 0)
				V.mouse(V.clientData, x, y, GLUT_RIGHT_BUTTON, true);
//}} robobeg; 2017-04-21
		}
		else if (state == GLUT_UP)
		{
//{{ robobeg; 2017-04-21
			if (V.mouse && oldButton != 0)
				V.mouse(V.clientData, x, y, GLUT_RIGHT_BUTTON, false);
//}} robobeg; 2017-04-21
		}
	}
    else if (button == 3 || button == 4)
    {
        if (V.mouse)
            V.mouse(V.clientData, x, y, button, state == GLUT_DOWN);
    }

}

static void view_motion(int x, int y)
{
	//{{ robobeg : 2017, VFLS, CYCLES STANDALONE
#ifdef WITH_ANTTWEAKBAR
    if ( V.bAntTweakBar )
    {
	    if (TwEventMouseMotionGLUT(x, y))
		    return;
    }
#endif WITH_ANTTWEAKBAR
	//}} robobeg : 2017, VFLS, CYCLES STANDALONE

	int but = 0;

	if (V.mouseBut0)
		but = GLUT_LEFT_BUTTON;
	else if ( V.mouseBut1)
		but = GLUT_MIDDLE_BUTTON;
	else 
		but = GLUT_RIGHT_BUTTON;
	const int distX = x - V.mouseX;
	const int distY = y - V.mouseY;

	if (V.motion)
		V.motion(V.clientData, distX, distY, but);

	V.mouseX = x;
	V.mouseY = y;
}





static void view_idle(void)
{
	if (V.idle)
		V.idle(V.clientData);

	if (V.redraw) {
		V.redraw = false;
		glutPostRedisplay();
	}

	time_sleep(0.1f);
}

void view_main_loop(const char *title, int width, int height,
	ViewInitFunc initf, ViewExitFunc exitf,
    ViewCloseFunc closef,
	ViewResizeFunc resize, ViewDisplayFunc display,
	ViewKeyboardFunc keyboard, 
//{{ robobeg : 2017-04-21
ViewSpecialFunc special,
	ViewMouseFunc mouse,

//}} robobeg : 2017-04-21
	ViewMotionFunc motion, 
	ViewIdleFunc idle,
    bool bAntTweakBar,
//{{ robobeg : 2017-08-03
	void*		clientData
//}} robobeg : 2017-08-03	
	)
{
	const char *name = "app";
	char *argv = (char*)name;
	int argc = 1;

	memset(&V, 0, sizeof(V));
	V.width = width;
	V.height = height;
	V.first_display = true;
	V.redraw = false;
	V.initf = initf;
	V.exitf = exitf;
    V.closef = closef;
	V.resize = resize;
	V.display = display;
	V.keyboard = keyboard;
//{{ robobeg : 2017-04-21
    V.special = special;
	V.mouse = mouse;
//}} robobeg : 2017-04-21
	V.motion = motion;
	V.idle = idle;
//{{ robobeg : 2017-08-03
    V.bAntTweakBar = bAntTweakBar;
	V.clientData = clientData;
    V.bExit = false;
//}} robobeg : 2017-08-03

    V.v4ClearColor = make_float4(0.05f, 0.05f, 0.05f, 0.f);
    V.fontHeight = UTIL_VIEW_TEXT_HEIGHT;

	glutInit(&argc, &argv);
	glutInitWindowSize(width, height);
	glutInitWindowPosition(0, 0);
	glutInitDisplayMode(GLUT_RGB | GLUT_DOUBLE | GLUT_DEPTH);
	glutCreateWindow(title);

	mxMakeCurrentContext(mxCreateContext());

	view_reshape(width, height);



	glutDisplayFunc(view_display);
	glutIdleFunc(view_idle);
	glutReshapeFunc(view_reshape);
	glutKeyboardFunc(view_keyboard);
	glutMouseFunc(view_mouse);
	glutMotionFunc(view_motion);
#ifdef WITH_ANTTWEAKBAR
    if (bAntTweakBar)
	    glutPassiveMotionFunc((GLUTmousemotionfun) TwEventMouseMotionGLUT);
#endif WITH_ANTTWEAKBAR

//{{ robobeg : 2017, VFLS, CYCLES STANDALONE
	glutSpecialFunc(view_special);
#ifdef WITH_ANTTWEAKBAR
    if (bAntTweakBar)
	    TwGLUTModifiersFunc(glutGetModifiers);
#endif WITH_ANTTWEAKBAR
//}} robobeg : 2017, VFLS, CYCLES STANDALONE

#ifdef __APPLE__
    glutWMCloseFunc(view_close);
#endif 

//{{ robobeg : 2017, VFLS, CYCLES STANDALONE
#ifdef WITH_ANTTWEAKBAR
    if (bAntTweakBar)
    {
        TwInit(TW_OPENGL, NULL);
        TwWindowSize(width, height);
    }
#endif WITH_ANTTWEAKBAR
//}} robobeg : 2017, VFLS, CYCLES STANDALONE


	glutMainLoop();
}

void view_redraw()
{
	V.redraw = true;
}


void view_set_window_title(const char* strTitle)
{
    glutSetWindowTitle(strTitle);
}

void view_set_clear_color(uint32_t color)
{
    Color32ToARGBf(color, &V.v4ClearColor.w, &V.v4ClearColor.x, &V.v4ClearColor.y, &V.v4ClearColor.z);
}

int  view_get_font_height()
{
    return V.fontHeight;
}

void view_reshape_window(int width, int height)
{
    glutReshapeWindow(width, height);
}



CCL_NAMESPACE_END

#endif /* WITH_CYCLES_STANDALONE_GUI */