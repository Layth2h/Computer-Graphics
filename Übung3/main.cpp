/////////////////////////////////////////////////////////////////////////////
//                                                                         //
// Code framework for lecture computer graphics WS 2025/26 assignment 3    //
//                                                                         //
// Exercise 5: central projection                                          //
//                                                                         //
// (c) Georg Umlauf                                                        //
//                                                                         //
/////////////////////////////////////////////////////////////////////////////

#include <iostream>
#include <cstdlib>
using namespace std;
#include <cmath>

#include "Point.h"
#include "Color.h"
#include "Vector.h"
#include "Matrix.h"

// Include-File for GLUT-Library
#include "glut.h"

//////////////////////////////////////////////////////////////////////////
//
// texture / pixel buffer (same as exercise 1)
//

#define TEX_RES_X 60
#define TEX_RES_Y 60
#define TEX_RES TEX_RES_X *TEX_RES_Y
#define TEX_HALF_X TEX_RES_X / 2
#define TEX_HALF_Y TEX_RES_Y / 2
#define TO_LINEAR(x, y) (((x)) + TEX_RES_X * ((y)))

char g_Buffer[3 * TEX_RES];
GLuint g_TexID = 0;

int g_WinWidth = 800;
int g_WinHeight = 800;

void manageTexture()
{
	glEnable(GL_TEXTURE_2D);
	if (g_TexID == 0)
		glGenTextures(1, &g_TexID);
	glBindTexture(GL_TEXTURE_2D, g_TexID);
	glTexEnvf(GL_TEXTURE_ENV, GL_TEXTURE_ENV_MODE, GL_REPLACE);
	glTexParameterf(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
	glTexParameterf(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
	glTexParameterf(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP);
	glTexParameterf(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP);
	glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB, TEX_RES_X, TEX_RES_Y, 0, GL_RGB, GL_UNSIGNED_BYTE, g_Buffer);
	glBindTexture(GL_TEXTURE_2D, 0);
	glDisable(GL_TEXTURE_2D);
}

void reshape(int w, int h)
{
	g_WinWidth = w;
	g_WinHeight = h;
	glViewport(0, 0, w, h);

	glMatrixMode(GL_PROJECTION);
	glLoadIdentity();
	glOrtho(-w / 2, w / 2, -h / 2, h / 2, 0, 1);

	glutPostRedisplay();
}

//////////////////////////////////////////////////////////////////////////
//
// drawing primitives
//

void clearDisplay(Color c = Color())
{
	for (int i = 0; i < TEX_RES; i++)
	{
		g_Buffer[3 * i] = int(255.0 * c.r);
		g_Buffer[3 * i + 1] = int(255.0 * c.g);
		g_Buffer[3 * i + 2] = int(255.0 * c.b);
	}
}

// Plots a pixel at p (origin in the middle of the texture: -30..29).
void setPoint(Point p, Color c = Color(0, 0, 0))
{
	int x = p.x + TEX_HALF_X;
	int y = p.y + TEX_HALF_Y;
	if (x < 0 || y < 0 || x >= TEX_RES_X || y >= TEX_RES_Y)
	{
		cerr << "Illegal point co-ordinates (" << p.x << ", " << p.y << ")\n"
			 << flush;
		return;
	}

	g_Buffer[3 * TO_LINEAR(x, y)] = int(255.0 * c.r);
	g_Buffer[3 * TO_LINEAR(x, y) + 1] = int(255.0 * c.g);
	g_Buffer[3 * TO_LINEAR(x, y) + 2] = int(255.0 * c.b);
}

// Bresenham line for all octants in one function (error-term version).
void plotLine(Point p1, Point p2, Color c)
{
	int x = p1.x;
	int y = p1.y;
	int dx = abs(p2.x - p1.x);
	int dy = abs(p2.y - p1.y);
	int sx = (p1.x < p2.x) ? 1 : -1; // step direction in x
	int sy = (p1.y < p2.y) ? 1 : -1; // step direction in y
	int err = dx - dy;

	while (true)
	{
		setPoint(Point(x, y), c);
		if (x == p2.x && y == p2.y)
			break;

		int e2 = 2 * err;
		if (e2 > -dy) // step in x
		{
			err -= dy;
			x += sx;
		}
		if (e2 < dx) // step in y
		{
			err += dx;
			y += sy;
		}
	}
}

//////////////////////////////////////////////////////////////////////////
//
// Exercise 5: central projection
//
// TODO (a) CVec4f projectZ(float fFocus, CVec4f pView)

CVec4f projectZ(float fFocus, CVec4f pView)
{
	float factor = fFocus / (fFocus - pView[2]);
	CVec4f projected;
	projected[0] = pView[0] * factor;
	projected[1] = pView[1] * factor;
	projected[2] = 0.0f;
	projected[3] = 1.0f;
	return projected;
}
// TODO (b) void   drawProjektedZ(CVec3f Points[8])
int edges[12][2] = {{0, 1}, {1, 2}, {2, 3}, {3, 0}, {4, 5}, {5, 6}, {6, 7}, {7, 4}, {0, 4}, {1, 5}, {2, 6}, {3, 7}};

void drawProjektedZ(CVec3f Points[8], Color c)
{
	for (int i = 0; i < 12; i++)
	{
		int a = edges[i][0]; // first corner of edge i
		int b = edges[i][1]; // second corner of edge i
		// convert Points[a] and Points[b] to Point (int pixels)
		int x1 = round(Points[a][0]);
		int y1 = round(Points[a][1]);
		int x2 = round(Points[b][0]);
		int y2 = round(Points[b][1]);
		// call plotLine(...)
		plotLine(Point(x1, y1), Point(x2, y2), c);
	}
}
// (c) three cuboids, 8 corners each.
// Order: corners 0-3 = bottom square (ymin), 4-7 = top square (ymax),
// corner i+4 lies directly above corner i. This matches the edges table.
// All z values are smaller than fFocus (the eye is at z = fFocus).
float g_fFocus = 40.0f;

// near cuboid, left of the centre: x -20..-10, y -5..5, z 0..10
CVec3f g_CuboidNear[8] = {
	CVec3f(-20, -5, 10), CVec3f(-10, -5, 10), CVec3f(-10, -5, 0), CVec3f(-20, -5, 0),
	CVec3f(-20, 5, 10), CVec3f(-10, 5, 10), CVec3f(-10, 5, 0), CVec3f(-20, 5, 0)};

// far cuboid, centred: x -5..5, y -5..5, z -30..-20
CVec3f g_CuboidFar[8] = {
	CVec3f(-5, -5, -20), CVec3f(5, -5, -20), CVec3f(5, -5, -30), CVec3f(-5, -5, -30),
	CVec3f(-5, 5, -20), CVec3f(5, 5, -20), CVec3f(5, 5, -30), CVec3f(-5, 5, -30)};

// cuboid to the right, lower: x 10..20, y -10..0, z -10..0
CVec3f g_CuboidSide[8] = {
	CVec3f(10, -10, 0), CVec3f(20, -10, 0), CVec3f(20, -10, -10), CVec3f(10, -10, -10),
	CVec3f(10, 0, 0), CVec3f(20, 0, 0), CVec3f(20, 0, -10), CVec3f(10, 0, -10)};

// TODO (d) void   drawQuader(CVec3f Cuboid[8], float fFocus, Color c)
void drawQuader(CVec3f Cuboid[8], float fFocus, Color c)
{
	CVec3f projected[8];

	for (int i = 0; i < 8; i++)
	{
		// 1. CVec4f aus Cuboid[i] bauen, mit w = 1
		CVec4f p = projectZ(fFocus, CVec4f(Cuboid[i], 1));
		// 2. projectZ(fFocus, ...) aufrufen
		// 3. x und y des Ergebnisses in projected[i] speichern
		projected[i] = CVec3f(p[0], p[1], 0);
	}

	// 4. drawProjektedZ(projected, c) aufrufen
	drawProjektedZ(projected, c);
}
//

void display(void)
{
	Color background(0.5, 0.5, 0.5);
	clearDisplay(background);

	//////////////////////////////////////////////////////////////////
	//
	// Draw the scene here.
	//

	// temporary test for (b), remove once drawQuader works
	drawQuader(g_CuboidNear, g_fFocus, Color(1, 0, 0));
	drawQuader(g_CuboidFar, g_fFocus, Color(0, 1, 0));
	drawQuader(g_CuboidSide, g_fFocus, Color(0, 0, 1));

	//
	// Please, do not change below this point!
	//
	//////////////////////////////////////////////////////////////////

	manageTexture();

	glClear(GL_COLOR_BUFFER_BIT);
	glBindTexture(GL_TEXTURE_2D, g_TexID);
	glEnable(GL_TEXTURE_2D);

	glBegin(GL_QUADS);
	glColor3f(1, 0, 0);
	glTexCoord2f(0, 0);
	glVertex2f(-g_WinWidth / 2.0f, -g_WinHeight / 2.0f);
	glTexCoord2f(1, 0);
	glVertex2f(g_WinWidth / 2.0f, -g_WinHeight / 2.0f);
	glTexCoord2f(1, 1);
	glVertex2f(g_WinWidth / 2.0f, g_WinHeight / 2.0f);
	glTexCoord2f(0, 1);
	glVertex2f(-g_WinWidth / 2.0f, g_WinHeight / 2.0f);
	glEnd();

	glBindTexture(GL_TEXTURE_2D, 0);
	glDisable(GL_TEXTURE_2D);

	glFlush();
}

int main(int argc, char **argv)
{
	glutInit(&argc, argv);
	glutInitWindowSize(g_WinWidth, g_WinHeight);
	glutCreateWindow("Computer graphics exercise 5: central projection (WS25/26)");

	glutReshapeFunc(reshape);
	glutDisplayFunc(display);

	glutMainLoop();

	glDeleteTextures(1, &g_TexID);

	return 0;
}
