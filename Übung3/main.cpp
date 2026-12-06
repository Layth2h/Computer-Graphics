/////////////////////////////////////////////////////////////////////////////
//                                                                         //
// Code framework for lecture computer graphics WS 2025/26 assignment 3    //
//                                                                         //
// Exercise 5-7: central projection, general view, keyboard interaction    //
//                                                                         //
// (c) Georg Umlauf                                                        //
//                                                                         //
/////////////////////////////////////////////////////////////////////////////

#include <cctype>
#include <cmath>
#include <cstdlib>
#include <iostream>
using namespace std;

#include "Point.h"
#include "Color.h"
#include "Vector.h"
#include "Matrix.h"
#include "glut.h"

//////////////////////////////////////////////////////////////////////////
//
// Einstellungen
//

int g_WinWidth = 800;
int g_WinHeight = 800;

const float SCALE = 10.0f;		  // Szenen-Einheiten -> Bildschirm-Pixel
const float FOCUS_START = 40.0f;  // Start-Brennweite
const float FOCUS_STEP = 5.0f;	  // F / f
const float FOCUS_MIN = 5.0f;	  // Brennweite nie <= 0 (Division durch 0)
const float ANGLE_STEP = 5.0f;	  // Grad pro Tastendruck (X/Y/Z, A/B/C)
const float MOVE_STEP = 1.0f;	  // Einheiten pro Tastendruck (U/V/W)
const float DEG2RAD = 3.14159265f / 180.0f;

//////////////////////////////////////////////////////////////////////////
//
// Kamera (View-Koordinatensystem) in homogenen Welt-Koordinaten
//

float g_fFocus = FOCUS_START;
CVec4f g_ViewOrigin(CVec3f(0, 0, 0), 1); // Punkt    -> w = 1
CVec4f g_ViewDir(0, 0, -1);				 // Richtung -> w = 0
CVec4f g_ViewUp(0, 1, 0);				 // Richtung -> w = 0

void resetView()
{
	g_ViewOrigin = CVec4f(CVec3f(0, 0, 0), 1);
	g_ViewDir = CVec4f(0, 0, -1);
	g_ViewUp = CVec4f(0, 1, 0);
	g_fFocus = FOCUS_START;
}

//////////////////////////////////////////////////////////////////////////
//
// Szene: drei Quader mit je 8 Ecken (Aufgabe 5c)
//
// Eckenreihenfolge: 0-3 unten, 4-7 oben (4 liegt ueber 0, 5 ueber 1, ...)
//

CVec3f g_CuboidNear[8] = {
	CVec3f(-20, -5, 10), CVec3f(-10, -5, 10), CVec3f(-10, -5, 0), CVec3f(-20, -5, 0),
	CVec3f(-20, 5, 10), CVec3f(-10, 5, 10), CVec3f(-10, 5, 0), CVec3f(-20, 5, 0)};

CVec3f g_CuboidFar[8] = {
	CVec3f(-10, -10, -20), CVec3f(0, -10, -20), CVec3f(0, -10, -30), CVec3f(-10, -10, -30),
	CVec3f(-10, 0, -20), CVec3f(0, 0, -20), CVec3f(0, 0, -30), CVec3f(-10, 0, -30)};

CVec3f g_CuboidSide[8] = {
	CVec3f(10, -10, 0), CVec3f(20, -10, 0), CVec3f(20, -10, -10), CVec3f(10, -10, -10),
	CVec3f(10, 0, 0), CVec3f(20, 0, 0), CVec3f(20, 0, -10), CVec3f(10, 0, -10)};

// die 12 Kanten eines Quaders als Paare von Eckenindizes
const int EDGES[12][2] = {
	{0, 1}, {1, 2}, {2, 3}, {3, 0}, // unten
	{4, 5}, {5, 6}, {6, 7}, {7, 4}, // oben
	{0, 4}, {1, 5}, {2, 6}, {3, 7}	// senkrecht
};

//////////////////////////////////////////////////////////////////////////
//
// OpenGL / Fenster (wie Uebung 2: direkt ins Fenster, 1 Punkt = 1 Pixel)
//

void initGL()
{
	glDrawBuffer(GL_BACK);
	glClearColor(0.5f, 0.5f, 0.5f, 1.0f); // grauer Hintergrund
}

// wird von GLUT auch beim Oeffnen des Fensters aufgerufen
void reshape(int w, int h)
{
	g_WinWidth = w;
	g_WinHeight = h;
	glViewport(0, 0, w, h);

	glMatrixMode(GL_PROJECTION);
	glLoadIdentity();
	glOrtho(-w / 2, w / 2, -h / 2, h / 2, 0, 1); // Ursprung in der Fenstermitte

	glutPostRedisplay();
}

//////////////////////////////////////////////////////////////////////////
//
// Zeichnen
//

// Ein Pixel setzen. Muss zwischen glBegin(GL_POINTS) und glEnd() stehen.
void setPoint(Point p, Color c)
{
	glColor3f(c.r, c.g, c.b);
	glVertex2i(p.x, p.y);
}

// Bresenham-Linie fuer alle Oktanten (Fehlerterm-Variante)
void plotLine(Point p1, Point p2, Color c)
{
	int x = p1.x;
	int y = p1.y;
	int dx = abs(p2.x - p1.x);
	int dy = abs(p2.y - p1.y);
	int sx = (p1.x < p2.x) ? 1 : -1;
	int sy = (p1.y < p2.y) ? 1 : -1;
	int err = dx - dy;

	while (true)
	{
		setPoint(Point(x, y), c);
		if (x == p2.x && y == p2.y)
			break;

		int e2 = 2 * err;
		if (e2 > -dy) // Schritt in x
		{
			err -= dy;
			x += sx;
		}
		if (e2 < dx) // Schritt in y
		{
			err += dx;
			y += sy;
		}
	}
}

//////////////////////////////////////////////////////////////////////////
//
// Aufgabe 5: Zentralprojektion
//

// (a) Projektion eines Punktes in View-Koordinaten auf die x_v/y_v-Ebene,
//     Auge bei (0, 0, fFocus)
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

// (b) Drahtgitter eines projizierten Quaders zeichnen
void drawProjektedZ(CVec3f Points[8], Color c)
{
	for (int i = 0; i < 12; i++)
	{
		const CVec3f &a = Points[EDGES[i][0]];
		const CVec3f &b = Points[EDGES[i][1]];

		Point p1(int(round(a[0] * SCALE)), int(round(a[1] * SCALE)));
		Point p2(int(round(b[0] * SCALE)), int(round(b[1] * SCALE)));
		plotLine(p1, p2, c);
	}
}

//////////////////////////////////////////////////////////////////////////
//
// Aufgabe 6: allgemeine Ansicht
//

// (a) Matrix View -> Welt. Spalten: x_v, y_v, z_v, ViewOrigin
CMat4f getTransform(CVec4f ViewOrigin, CVec4f ViewDir, CVec4f ViewUp)
{
	CVec4f zv = (-ViewDir).normalized();
	CVec4f yv = ViewUp.normalized();
	CVec4f xv = yv.crossH(zv).normalized(); // x_v = y_v x z_v
	yv = zv.crossH(xv).normalized();		// y_v senkrecht zu x_v und z_v machen

	xv[3] = 0;
	yv[3] = 0;
	zv[3] = 0;
	ViewOrigin[3] = 1;

	CMat4f M = CMat4f::Identity();
	M.setCol(xv, 0);
	M.setCol(yv, 1);
	M.setCol(zv, 2);
	M.setCol(ViewOrigin, 3);
	return M;
}

// (b) Welt -> View mit matTransf, dann projizieren.
//     matTransf ist die Inverse von getTransform(...).
CVec4f projectZallg(CMat4f matTransf, float fFocus, CVec4f pWorld)
{
	CVec4f pView = matTransf * pWorld;
	return projectZ(fFocus, pView);
}

//////////////////////////////////////////////////////////////////////////
//
// Aufgabe 5d + 7: Quader aus Sicht der aktuellen Kamera zeichnen
//

void drawQuader(CVec3f Cuboid[8], float fFocus, Color c)
{
	CMat4f worldToView = affineInverse(getTransform(g_ViewOrigin, g_ViewDir, g_ViewUp));

	CVec3f projected[8];
	for (int i = 0; i < 8; i++)
	{
		CVec4f p = projectZallg(worldToView, fFocus, CVec4f(Cuboid[i], 1));
		projected[i] = CVec3f(p[0], p[1], 0);
	}

	drawProjektedZ(projected, c);
}

void display()
{
	glClear(GL_COLOR_BUFFER_BIT);

	glBegin(GL_POINTS);
	drawQuader(g_CuboidNear, g_fFocus, Color(1, 0, 0));
	drawQuader(g_CuboidFar, g_fFocus, Color(0, 1, 0));
	drawQuader(g_CuboidSide, g_fFocus, Color(0, 0, 1));
	glEnd();

	glFlush();
	glutSwapBuffers();
}

//////////////////////////////////////////////////////////////////////////
//
// Aufgabe 7: Tastatursteuerung
//

// Rotation um eine Achse durch den Ursprung (Rodrigues-Formel), Winkel in Grad
CMat4f rotAxis(CVec4f a, float deg)
{
	a[3] = 0;
	a = a.normalized();
	float x = a[0], y = a[1], z = a[2];
	float c = cos(deg * DEG2RAD);
	float s = sin(deg * DEG2RAD);
	float t = 1 - c;

	CMat4f R = CMat4f::Identity();
	R(0, 0) = c + x * x * t;
	R(0, 1) = x * y * t - z * s;
	R(0, 2) = x * z * t + y * s;
	R(1, 0) = y * x * t + z * s;
	R(1, 1) = c + y * y * t;
	R(1, 2) = y * z * t - x * s;
	R(2, 0) = z * x * t - y * s;
	R(2, 1) = z * y * t + x * s;
	R(2, 2) = c + z * z * t;
	return R;
}

// Kamera um 'axis' drehen.
//   moveOrigin = true : Welt-Achse  (b) -> Kamera kreist um den Weltursprung
//   moveOrigin = false: Kamera-Achse (c) -> Kamera dreht sich auf der Stelle
void rotateView(CVec4f axis, float deg, bool moveOrigin)
{
	CMat4f R = rotAxis(axis, deg);
	if (moveOrigin)
		g_ViewOrigin = R * g_ViewOrigin;
	g_ViewDir = R * g_ViewDir;
	g_ViewUp = R * g_ViewUp;
}

// Grossbuchstabe = positive Richtung, Kleinbuchstabe = negative Richtung
void keyboard(unsigned char key, int /*x*/, int /*y*/)
{
	float sign = isupper(key) ? 1.0f : -1.0f;
	float angle = ANGLE_STEP * sign;
	float step = MOVE_STEP * sign;

	switch (tolower(key))
	{
	// (a) Brennweite
	case 'f':
		g_fFocus = fmax(g_fFocus + FOCUS_STEP * sign, FOCUS_MIN);
		break;

	// (b) Rotation um die Welt-Achsen
	case 'x': rotateView(CVec4f(1, 0, 0), angle, true); break;
	case 'y': rotateView(CVec4f(0, 1, 0), angle, true); break;
	case 'z': rotateView(CVec4f(0, 0, 1), angle, true); break;

	// (c) Rotation um die Kamera-Achsen
	case 'a': rotateView(g_ViewDir, angle, false); break;
	case 'b': rotateView(g_ViewUp, angle, false); break;
	case 'c': rotateView(g_ViewUp.crossH(-g_ViewDir), angle, false); break; // ViewLeft = y_v x z_v

	// (d) Verschiebung entlang der Welt-Achsen
	case 'u': g_ViewOrigin[0] += step; break;
	case 'v': g_ViewOrigin[1] += step; break;
	case 'w': g_ViewOrigin[2] += step; break;

	// (e) Reset
	case 'r': resetView(); break;

	case 'q': exit(0);
	}

	glutPostRedisplay();
}

//////////////////////////////////////////////////////////////////////////

int main(int argc, char **argv)
{
	glutInit(&argc, argv);
	glutInitDisplayMode(GLUT_DOUBLE | GLUT_RGB);
	glutInitWindowSize(g_WinWidth, g_WinHeight);
	glutCreateWindow("Computer graphics assignment 3: central projection (WS25/26)");

	initGL();

	glutReshapeFunc(reshape);
	glutDisplayFunc(display);
	glutKeyboardFunc(keyboard);

	glutMainLoop();
	return 0;
}
