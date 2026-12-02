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
// window (same as exercise 2: we draw directly into the window, 1 point = 1 screen pixel)
//

int g_WinWidth = 800;
int g_WinHeight = 800;

// scene units -> screen pixels (the cuboids are only ~40 units big)
float g_fScale = 10.0f;

void initGL()
{
	glViewport(0, 0, g_WinWidth, g_WinHeight);
	glMatrixMode(GL_PROJECTION);
	glLoadIdentity();
	glOrtho(-g_WinWidth / 2, g_WinWidth / 2, -g_WinHeight / 2, g_WinHeight / 2, 0, 1);
	glDrawBuffer(GL_BACK);
	glClearColor(0.5f, 0.5f, 0.5f, 1.0f); // grey background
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

// Plots one screen pixel at p (origin in the middle of the window).
// Must be called between glBegin(GL_POINTS) and glEnd(), like in exercise 2.
void setPoint(Point p, Color c = Color(0, 0, 0))
{
	glColor3f(c.r, c.g, c.b);
	glVertex2i(p.x, p.y);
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
int edges[12][2] = {{0, 1}, {1, 2}, {2, 3}, {3, 0}, {4, 5}, {5, 6}, {6, 7}, {7, 4}, {0, 4}, {1, 5}, {2, 6}, {3, 7}};

void drawProjektedZ(CVec3f Points[8], Color c)
{
	for (int i = 0; i < 12; i++)
	{
		int a = edges[i][0]; // first corner of edge i
		int b = edges[i][1]; // second corner of edge i
		int x1 = round(Points[a][0] * g_fScale);
		int y1 = round(Points[a][1] * g_fScale);
		int x2 = round(Points[b][0] * g_fScale);
		int y2 = round(Points[b][1] * g_fScale);
		plotLine(Point(x1, y1), Point(x2, y2), c);
	}
}
// (c) three cuboids, 8 corners each.

float g_fFocus = 40.0f;

// near cuboid, left of the centre: x -20..-10, y -5..5, z 0..10
CVec3f g_CuboidNear[8] = {
	CVec3f(-20, -5, 10), CVec3f(-10, -5, 10), CVec3f(-10, -5, 0), CVec3f(-20, -5, 0),
	CVec3f(-20, 5, 10), CVec3f(-10, 5, 10), CVec3f(-10, 5, 0), CVec3f(-20, 5, 0)};

// far cuboid, centred: x -5..5, y -5..5, z -30..-20
CVec3f g_CuboidFar[8] = {
	CVec3f(-10, -10, -20), CVec3f(0, -10, -20), CVec3f(0, -10, -30), CVec3f(-10, -10, -30),
	CVec3f(-10, 0, -20), CVec3f(0, 0, -20), CVec3f(0, 0, -30), CVec3f(-10, 0, -30)};

// cuboid to the right, lower: x 10..20, y -10..0, z -10..0
CVec3f g_CuboidSide[8] = {
	CVec3f(10, -10, 0), CVec3f(20, -10, 0), CVec3f(20, -10, -10), CVec3f(10, -10, -10),
	CVec3f(10, 0, 0), CVec3f(20, 0, 0), CVec3f(20, 0, -10), CVec3f(10, 0, -10)};

void drawQuader(CVec3f Cuboid[8], float fFocus, Color c)
{
	CVec3f projected[8];

	for (int i = 0; i < 8; i++)
	{
		CVec4f p = projectZ(fFocus, CVec4f(Cuboid[i], 1));
		projected[i] = CVec3f(p[0], p[1], 0);
	}

	drawProjektedZ(projected, c);
}

void display(void)
{
	glClear(GL_COLOR_BUFFER_BIT);

	glBegin(GL_POINTS);
	drawQuader(g_CuboidNear, g_fFocus, Color(1, 0, 0));
	drawQuader(g_CuboidFar, g_fFocus, Color(0, 1, 0));
	drawQuader(g_CuboidSide, g_fFocus, Color(0, 0, 1));
	glEnd();

	// double buffer: same as exercise 2
	glFlush();
	glutSwapBuffers();
}

int main(int argc, char **argv)
{
	glutInit(&argc, argv);
	//////////////////////////////////
	CVec4f origin(0, 0, 0); // Punkt
	origin[3] = 1;			// w = 1
	CVec4f dir(0, 0, -1);	// Richtung, w ist automatisch 0
	CVec4f up(0, 1, 0);		// Richtung, w ist automatisch 0

	// CMat4f T = getTransform(origin, dir, up);
	// for (int i = 0; i < 4; i++)
	// 	cout << "Spalte " << i << ": " << T.getCol(i) << endl;
	//////////////////////////////////
	glutInitDisplayMode(GLUT_DOUBLE | GLUT_RGB);
	glutInitWindowSize(g_WinWidth, g_WinHeight);
	glutCreateWindow("Computer graphics exercise 5: central projection (WS25/26)");

	initGL();

	glutReshapeFunc(reshape);
	glutDisplayFunc(display);

	glutMainLoop();

	return 0;
}
