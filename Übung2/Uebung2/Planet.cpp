/////////////////////////////////////////////////////////////////////////////
//																									//
// Code framework for lecture computer graphics WS 2025/26 assignment 2  	//
//																									//
// (c) Georg Umlauf																			//
//																									//
/////////////////////////////////////////////////////////////////////////////

#include "Planet.h"
#include "glut.h"

//
// Implement HERE your Bresenham algorithm for circles
//
// draws the 8 symmetric points of the circle (must be called between glBegin/glEnd)
static void plot8(int xm, int ym, int x, int y)
{
	glVertex2i(xm + x, ym + y);
	glVertex2i(xm - x, ym + y);
	glVertex2i(xm + x, ym - y);
	glVertex2i(xm - x, ym - y);
	glVertex2i(xm + y, ym + x);
	glVertex2i(xm - y, ym + x);
	glVertex2i(xm + y, ym - x);
	glVertex2i(xm - y, ym - x);
}

void Planet::transform(const CMat2f &matrix)
{
	position = matrix * position;
}

void Planet::transform(const CMat2f &matrix, const CVec2f &pivot)
{
	position = pivot + matrix * (position - pivot);
}

void Planet::transform(const CMat3f &matrix)
{
	const CVec3f homogeneousPosition(position, 1.0f);
	position = CVec2f(matrix * homogeneousPosition);
}

void Planet::draw() const
{
	int xm = int(position[0]);
	int ym = int(position[1]);

	glBegin(GL_POINTS);
	glColor3d(color.r, color.g, color.b);

	// mid-point
	glVertex2i(xm, ym);

	int x = 0;
	int y = radius;
	int d = 5 - 4 * radius;

	plot8(xm, ym, x, y);

	while (y > x)
	{
		if (d >= 0)
		{
			d += 4 * (2 * (x - y) + 5); // SE
			x++;
			y--;
		}
		else
		{
			d += 4 * (2 * x + 3); // E
			x++;
		}
		plot8(xm, ym, x, y);
	}

	glEnd();
}
