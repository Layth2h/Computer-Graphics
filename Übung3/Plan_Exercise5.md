# Exercise 5 (central projection): plan and context

## How I want you to work (paste this first in the new chat)
Be my **tutor**. Do **not** write the solution for me. Ask guiding questions, check my reasoning, and explain concepts. I write the code. Show every change to my files as a diff for me to accept or reject.

## The task (sheet: Übung3/ComputergrafikUebung03.pdf, Exercise 5, 2+1+1+2 points)
Implement an application that computes the central projection along the z_v-axis of a simple 3D scene with several cuboids.

**Rule:** do NOT use OpenGL, GLUT, GLAUX or other library functions for the projection or rotations. The provided vector and matrix classes may be used. (GLUT is only used to show the pixel buffer in a window.)

Setting: view-origin = origin of the view system; view direction anti-parallel to z_v; view-up = y_v; eye point on positive z_v axis at (0, 0, fFocus); image plane = x_v y_v plane; fFocus is a parameter. Initially the world and view systems coincide.

a. `CVec4f projectZ(float fFocus, CVec4f pView)`: central projection of a point in homogeneous view coordinates onto the image plane.
b. `void drawProjektedZ(CVec3f Points[8])`: takes 8 projected 2D points and draws the wireframe of the cuboid with Bresenham lines.
c. Define the 3D points of at least three cuboids (8 points each, in an array, struct or class).
d. `void drawQuader(CVec3f Cuboid[8], float fFocus, Color c)`: projects the 8 points with `projectZ` and draws the lines. Call it from `display()`.

Exercises 6 (general view transformation) and 7 (keyboard control) build on this, so keep the code easy to extend.

## Plan
### Step 0: Setup (done)
Project in `Übung3/`: `main.cpp` (texture, `setPoint`, one `plotLine`), `Point.h`, `Color.h/.cpp`, `cg_math.h/.cpp`, `Vector.h`, `Matrix.h`. Shared freeglut in `common/freeglut/` (folder is on the user PATH). Build with VS Code task "C/C++: cl.exe build all .cpp in folder" (Ctrl+Shift+B). Check that a grey window with a red test line appears, then delete the test line.

### Step 1: Geometry on paper (before coding)
1. Where are the eye, the image plane and the point relative to each other (Figure 1)?
2. Side view (y-z plane), eye at (0,0,fFocus): the ray from the eye through p hits z=0. Which similar triangles give y' from y, z and fFocus? Same for x.
3. What happens when z = fFocus, or z > fFocus (point behind the eye)?
4. Since the input is homogeneous, what is the last step to get normal coordinates? (`homogenize()` exists in Vector.h.)

### Step 2: Exercise a, `projectZ`
Input CVec4f in view coordinates, output CVec4f on the plane z=0. Two approaches to compare: compute x', y' directly, or build a 4x4 matrix whose last row gives the division and let homogenization do it. Test by hand with simple points, for example (0,0,0), a point at z=0, and a point at z=fFocus/2. Predict the result, then print it.

### Step 3: Exercise b, `drawProjektedZ`
- Fix a corner order (for example bottom four, then top four) and write the 12 edges as index pairs on paper.
- Mapping to screen: projected coordinates are around 0, the texture runs from -30 to 29. Do you need to scale?
- Convert floats to integer pixels (rounding). Points outside the texture print an error in `setPoint`, so think about clipping or choosing small coordinates.

### Step 4: Exercise c, cuboids
Choose a representation. Use at least 3 cuboids at different positions (near, far, to the side), all at z < fFocus (in front of the eye).

### Step 5: Exercise d, `drawQuader`
For each of the 8 points: make a homogeneous point (4th component?), call `projectZ`, pass the results to `drawProjektedZ`. Call it from `display()` with a different color per cuboid.

### Step 6: Verify
- Small and large fFocus: does it behave like zoom?
- Edges parallel to the z-axis should converge toward a vanishing point; edges in the image plane stay parallel.
- A cuboid farther back should look smaller.

### Pitfalls
- Sign of z: view direction is -z, the eye is on +z.
- Forgetting to divide by w after projection.
- Points with z >= fFocus.
- Using OpenGL for projection or rotation (forbidden).

## Current state
Steps 0 and setup are done. Next: Step 1 (paper), then `projectZ`. When I have a formula, I will paste it and ask you to check my reasoning without giving me the answer.
