
#include <windows.h>		// Header File For Windows
#include <gl.h>			// Header File For The OpenGL32 Library
#include <glu.h>			// Header File For The GLu32 Library
#include <glaux.h>		// Header File For The Glaux Library
#include <cmath>
#include "gltexture.h"


HDC			hDC = NULL;		// Private GDI Device Context
HGLRC		hRC = NULL;		// Permanent Rendering Cntext
HWND		hWnd = NULL;		// Holds Our Window Handle
HINSTANCE	hInstance;		// Holds The Instance Of The Application

bool	keys[256];			// Array Used For The Keyboard Routine
bool	active = TRUE;		// Window Active Flag Set To TRUE By Default
bool	fullscreen = FALSE;	// Fullscreen Flag Set To Fullscreen Mode By Default

float cameraAngleX = 55.0f;
float cameraAngleY = 0.0f;

int lastMouseX = 0;
int lastMouseY = 0;

bool mouseDragging = false;

float cameraDistance = 15.0f;
float fishMoveTime = 0.0f;

GLTexture sandTexture;
GLTexture asphaltTexture;
GLTexture grassTexture;



LRESULT	CALLBACK WndProc(HWND, UINT, WPARAM, LPARAM);	// Declaration For WndProc

GLvoid ReSizeGLScene(GLsizei width, GLsizei height)		// Resize And Initialize The GL Window
{
	if (height == 0)										// Prevent A Divide By Zero By
	{
		height = 1;										// Making Height Equal One
	}

	glViewport(0, 0, width, height);						// Reset The Current Viewport

	glMatrixMode(GL_PROJECTION);						// Select The Projection Matrix
	glLoadIdentity();									// Reset The Projection Matrix

	// Calculate The Aspect Ratio Of The Window
	gluPerspective(45.0f, (GLfloat)width / (GLfloat)height, 0.1f, 100.0f);

	glMatrixMode(GL_MODELVIEW);							// Select The Modelview Matrix
	glLoadIdentity();									// Reset The Modelview Matrix
}


int InitGL(GLvoid)										// All Setup For OpenGL Goes Here
{
	glShadeModel(GL_SMOOTH);							// Enable Smooth Shading
	glClearColor(0.0f, 0.0f, 0.0f, 0.5f);				// Black Background
	glClearDepth(1.0f);									// Depth Buffer Setup
	glEnable(GL_DEPTH_TEST);							// Enables Depth Testing
	glDepthFunc(GL_LEQUAL);								// The Type Of Depth Testing To Do
	glHint(GL_PERSPECTIVE_CORRECTION_HINT, GL_NICEST);	// Really Nice Perspective Calculations

	char sandPath[] = "Textures/sand_texture.bmp";
	sandTexture.Load(sandPath);

	char asphaltPath[] = "Textures/asphalt_texture.bmp";
	asphaltTexture.Load(asphaltPath);

	char grassPath[] = "Textures/grass_texture.bmp";
	grassTexture.Load(grassPath);
	//هون

	return TRUE;										// Initialization Went OK
}

void HouseHill()
{
	float hillHeight = 1.5f;

	glEnable(GL_TEXTURE_2D);
	sandTexture.Use();

	glTexEnvi(GL_TEXTURE_ENV, GL_TEXTURE_ENV_MODE, GL_MODULATE);
	glColor3f(1.0f, 1.0f, 1.0f);

	// Front sloped surface

	glBegin(GL_QUADS);

	glTexCoord2f(0.0f, 0.0f);
	glVertex3f(-10.0f, hillHeight, -5.0f);

	glTexCoord2f(5.0f, 0.0f);
	glVertex3f(10.0f, hillHeight, -5.0f);

	glTexCoord2f(5.0f, 0.5f);
	glVertex3f(10.0f, 0.0f, -4.0f);

	glTexCoord2f(0.0f, 0.5f);
	glVertex3f(-10.0f, 0.0f, -4.0f);

	glEnd();


	// Elevated flat top

	glBegin(GL_QUADS);

	glTexCoord2f(0.0f, 0.0f);
	glVertex3f(-10.0f, hillHeight, -10.0f);

	glTexCoord2f(5.0f, 0.0f);
	glVertex3f(10.0f, hillHeight, -10.0f);

	glTexCoord2f(5.0f, 1.25f);
	glVertex3f(10.0f, hillHeight, -5.0f);

	glTexCoord2f(0.0f, 1.25f);
	glVertex3f(-10.0f, hillHeight, -5.0f);

	glEnd();


	// Left side

	glBegin(GL_QUADS);

	glTexCoord2f(0.0f, 0.0f);
	glVertex3f(-10.0f, 0.0f, -4.0f);

	glTexCoord2f(0.5f, 0.0f);
	glVertex3f(-10.0f, hillHeight, -5.0f);

	glTexCoord2f(3.0f, 0.0f);
	glVertex3f(-10.0f, hillHeight, -10.0f);

	glTexCoord2f(3.0f, 0.5f);
	glVertex3f(-10.0f, 0.0f, -10.0f);

	glEnd();


	// Right side

	glBegin(GL_QUADS);

	glTexCoord2f(0.0f, 0.0f);
	glVertex3f(10.0f, 0.0f, -4.0f);

	glTexCoord2f(0.5f, 0.0f);
	glVertex3f(10.0f, hillHeight, -5.0f);

	glTexCoord2f(3.0f, 0.0f);
	glVertex3f(10.0f, hillHeight, -10.0f);

	glTexCoord2f(3.0f, 0.5f);
	glVertex3f(10.0f, 0.0f, -10.0f);

	glEnd();

	glDisable(GL_TEXTURE_2D);
}

void DrawBridge()
{
	// Bridge top surface
	glColor3f(0.62f, 0.48f, 0.32f);

	glBegin(GL_QUADS);
	glVertex3f(-1.6f, 1.55f, -5.0f);
	glVertex3f(1.6f, 1.55f, -5.0f);
	glVertex3f(1.6f, 0.08f, -2.85f);
	glVertex3f(-1.6f, 0.08f, -2.85f);
	glEnd();

	// Left side of bridge
	glColor3f(0.38f, 0.32f, 0.26f);

	glBegin(GL_QUADS);
	glVertex3f(-1.6f, 1.55f, -5.0f);
	glVertex3f(-1.6f, 0.08f, -2.85f);
	glVertex3f(-1.6f, -0.18f, -2.85f);
	glVertex3f(-1.6f, 1.29f, -5.0f);
	glEnd();

	// Right side of bridge
	glBegin(GL_QUADS);
	glVertex3f(1.6f, 1.55f, -5.0f);
	glVertex3f(1.6f, 0.08f, -2.85f);
	glVertex3f(1.6f, -0.18f, -2.85f);
	glVertex3f(1.6f, 1.29f, -5.0f);
	glEnd();

	// Left bridge railing
	glColor3f(0.48f, 0.39f, 0.29f);

	glBegin(GL_QUADS);
	glVertex3f(-1.6f, 1.55f, -5.0f);
	glVertex3f(-1.6f, 1.80f, -5.0f);
	glVertex3f(-1.6f, 0.33f, -2.85f);
	glVertex3f(-1.6f, 0.08f, -2.85f);
	glEnd();

	// Right bridge railing
	glBegin(GL_QUADS);
	glVertex3f(1.6f, 1.55f, -5.0f);
	glVertex3f(1.6f, 1.80f, -5.0f);
	glVertex3f(1.6f, 0.33f, -2.85f);
	glVertex3f(1.6f, 0.08f, -2.85f);
	glEnd();
}

void DrawSmallRock(float x, float y, float z,
	float sx, float sy, float sz)
{
	const float PI = 3.14159265f;
	const int slices = 8;
	const int stacks = 5;

	glPushMatrix();

	glTranslatef(x, y, z);
	glScalef(sx, sy, sz);

	for (int i = 0; i < stacks; i++)
	{
		float lat0 = -PI / 2.0f + PI * i / stacks;
		float lat1 = -PI / 2.0f + PI * (i + 1) / stacks;

		glBegin(GL_QUAD_STRIP);

		for (int j = 0; j <= slices; j++)
		{
			float lng = 2.0f * PI * j / slices;

			glVertex3f(
				cos(lat0) * cos(lng),
				sin(lat0),
				cos(lat0) * sin(lng)
			);

			glVertex3f(
				cos(lat1) * cos(lng),
				sin(lat1),
				cos(lat1) * sin(lng)
			);
		}

		glEnd();
	}

	glPopMatrix();
}



void DrawHouseRocks()
{
	glColor3f(0.48f, 0.43f, 0.36f);

	// House 1
	DrawSmallRock(-6.3f, 1.58f, -5.85f, 0.16f, 0.08f, 0.16f);
	DrawSmallRock(-5.13f, 1.58f, -6.33f, 0.16f, 0.08f, 0.16f);
	DrawSmallRock(-4.65f, 1.58f, -7.5f, 0.16f, 0.08f, 0.16f);
	DrawSmallRock(-5.13f, 1.58f, -8.67f, 0.16f, 0.08f, 0.16f);
	DrawSmallRock(-6.3f, 1.58f, -9.15f, 0.16f, 0.08f, 0.16f);
	DrawSmallRock(-7.47f, 1.58f, -8.67f, 0.16f, 0.08f, 0.16f);
	DrawSmallRock(-7.95f, 1.58f, -7.5f, 0.16f, 0.08f, 0.16f);
	DrawSmallRock(-7.47f, 1.58f, -6.33f, 0.16f, 0.08f, 0.16f);

	// House 2
	DrawSmallRock(-2.1f, 1.58f, -5.85f, 0.16f, 0.08f, 0.16f);
	DrawSmallRock(-0.93f, 1.58f, -6.33f, 0.16f, 0.08f, 0.16f);
	DrawSmallRock(-0.45f, 1.58f, -7.5f, 0.16f, 0.08f, 0.16f);
	DrawSmallRock(-0.93f, 1.58f, -8.67f, 0.16f, 0.08f, 0.16f);
	DrawSmallRock(-2.1f, 1.58f, -9.15f, 0.16f, 0.08f, 0.16f);
	DrawSmallRock(-3.27f, 1.58f, -8.67f, 0.16f, 0.08f, 0.16f);
	DrawSmallRock(-3.75f, 1.58f, -7.5f, 0.16f, 0.08f, 0.16f);
	DrawSmallRock(-3.27f, 1.58f, -6.33f, 0.16f, 0.08f, 0.16f);

	// House 3
	DrawSmallRock(2.1f, 1.58f, -5.85f, 0.16f, 0.08f, 0.16f);
	DrawSmallRock(3.27f, 1.58f, -6.33f, 0.16f, 0.08f, 0.16f);
	DrawSmallRock(3.75f, 1.58f, -7.5f, 0.16f, 0.08f, 0.16f);
	DrawSmallRock(3.27f, 1.58f, -8.67f, 0.16f, 0.08f, 0.16f);
	DrawSmallRock(2.1f, 1.58f, -9.15f, 0.16f, 0.08f, 0.16f);
	DrawSmallRock(0.93f, 1.58f, -8.67f, 0.16f, 0.08f, 0.16f);
	DrawSmallRock(0.45f, 1.58f, -7.5f, 0.16f, 0.08f, 0.16f);
	DrawSmallRock(0.93f, 1.58f, -6.33f, 0.16f, 0.08f, 0.16f);

	// House 4
	DrawSmallRock(6.3f, 1.58f, -5.85f, 0.16f, 0.08f, 0.16f);
	DrawSmallRock(7.47f, 1.58f, -6.33f, 0.16f, 0.08f, 0.16f);
	DrawSmallRock(7.95f, 1.58f, -7.5f, 0.16f, 0.08f, 0.16f);
	DrawSmallRock(7.47f, 1.58f, -8.67f, 0.16f, 0.08f, 0.16f);
	DrawSmallRock(6.3f, 1.58f, -9.15f, 0.16f, 0.08f, 0.16f);
	DrawSmallRock(5.13f, 1.58f, -8.67f, 0.16f, 0.08f, 0.16f);
	DrawSmallRock(4.65f, 1.58f, -7.5f, 0.16f, 0.08f, 0.16f);
	DrawSmallRock(5.13f, 1.58f, -6.33f, 0.16f, 0.08f, 0.16f);
}


void Ground()
{
	glEnable(GL_TEXTURE_2D);
	sandTexture.Use();

	glTexEnvi(GL_TEXTURE_ENV, GL_TEXTURE_ENV_MODE, GL_MODULATE);
	glColor3f(1.0f, 1.0f, 1.0f);

	// Sandy ground - upper area

	glBegin(GL_QUADS);

	glTexCoord2f(0.0f, 0.0f);
	glVertex3f(-10.0f, 0.0f, -10.0f);

	glTexCoord2f(5.0f, 0.0f);
	glVertex3f(10.0f, 0.0f, -10.0f);

	glTexCoord2f(5.0f, 2.5f);
	glVertex3f(10.0f, 0.0f, 0.0f);

	glTexCoord2f(0.0f, 2.5f);
	glVertex3f(-10.0f, 0.0f, 0.0f);

	glEnd();


	// Sandy ground - right area

	glBegin(GL_QUADS);

	glTexCoord2f(0.0f, 0.0f);
	glVertex3f(0.0f, 0.0f, 0.0f);

	glTexCoord2f(2.5f, 0.0f);
	glVertex3f(10.0f, 0.0f, 0.0f);

	glTexCoord2f(2.5f, 2.5f);
	glVertex3f(10.0f, 0.0f, 10.0f);

	glTexCoord2f(0.0f, 2.5f);
	glVertex3f(0.0f, 0.0f, 10.0f);

	glEnd();


	// Sandy ground around blue sunken area

	glColor3f(1.0f, 1.0f, 1.0f);

	int sandGrid = 100;

	for (int i = 0; i < sandGrid; i++)
	{
		float x1 = -10.0f + 10.0f * i / sandGrid;
		float x2 = -10.0f + 10.0f * (i + 1) / sandGrid;

		for (int j = 0; j < sandGrid; j++)
		{
			float z1 = 10.0f * j / sandGrid;
			float z2 = 10.0f * (j + 1) / sandGrid;

			float centerX = (x1 + x2) / 2.0f;
			float centerZ = (z1 + z2) / 2.0f;

			float d = sqrt(
				(centerX + 8.0f) * (centerX + 8.0f) +
				(centerZ - 8.0f) * (centerZ - 8.0f));

			if (d >= 7.0f)
			{
				glBegin(GL_QUADS);

				glTexCoord2f(x1 / 4.0f, z1 / 4.0f);
				glVertex3f(x1, 0.0f, z1);

				glTexCoord2f(x2 / 4.0f, z1 / 4.0f);
				glVertex3f(x2, 0.0f, z1);

				glTexCoord2f(x2 / 4.0f, z2 / 4.0f);
				glVertex3f(x2, 0.0f, z2);

				glTexCoord2f(x1 / 4.0f, z2 / 4.0f);
				glVertex3f(x1, 0.0f, z2);

				glEnd();
			}
		}
	}


	// Disable texture for blue and green areas

	glDisable(GL_TEXTURE_2D);


	// Blue sunken area

	float blueDepth = 0.55f;
	float bluePlateauRadius = 4.0f;
	float blueSlopeRadius = 7.0f;

	int blueGrid = 100;

	for (int i = 0; i < blueGrid; i++)
	{
		float x1 = -10.0f * i / blueGrid;
		float x2 = -10.0f * (i + 1) / blueGrid;

		for (int j = 0; j < blueGrid; j++)
		{
			float z1 = 10.0f * j / blueGrid;
			float z2 = 10.0f * (j + 1) / blueGrid;

			float centerX = (x1 + x2) / 2.0f;
			float centerZ = (z1 + z2) / 2.0f;

			float centerD = sqrt(
				(centerX + 8.0f) * (centerX + 8.0f) +
				(centerZ - 8.0f) * (centerZ - 8.0f));

			if (centerD < blueSlopeRadius)
			{
				float d1 = sqrt(
					(x1 + 8.0f) * (x1 + 8.0f) +
					(z1 - 8.0f) * (z1 - 8.0f));

				float d2 = sqrt(
					(x2 + 8.0f) * (x2 + 8.0f) +
					(z1 - 8.0f) * (z1 - 8.0f));

				float d3 = sqrt(
					(x2 + 8.0f) * (x2 + 8.0f) +
					(z2 - 8.0f) * (z2 - 8.0f));

				float d4 = sqrt(
					(x1 + 8.0f) * (x1 + 8.0f) +
					(z2 - 8.0f) * (z2 - 8.0f));

				float y1 = 0.01f;
				float y2 = 0.01f;
				float y3 = 0.01f;
				float y4 = 0.01f;

				if (d1 <= bluePlateauRadius)
					y1 -= blueDepth;
				else if (d1 < blueSlopeRadius)
					y1 -= blueDepth * cos(
						((d1 - bluePlateauRadius) /
							(blueSlopeRadius - bluePlateauRadius)) *
						1.5707963f);

				if (d2 <= bluePlateauRadius)
					y2 -= blueDepth;
				else if (d2 < blueSlopeRadius)
					y2 -= blueDepth * cos(
						((d2 - bluePlateauRadius) /
							(blueSlopeRadius - bluePlateauRadius)) *
						1.5707963f);

				if (d3 <= bluePlateauRadius)
					y3 -= blueDepth;
				else if (d3 < blueSlopeRadius)
					y3 -= blueDepth * cos(
						((d3 - bluePlateauRadius) /
							(blueSlopeRadius - bluePlateauRadius)) *
						1.5707963f);

				if (d4 <= bluePlateauRadius)
					y4 -= blueDepth;
				else if (d4 < blueSlopeRadius)
					y4 -= blueDepth * cos(
						((d4 - bluePlateauRadius) /
							(blueSlopeRadius - bluePlateauRadius)) *
						1.5707963f);

				glColor3f(0.10f, 0.40f, 0.80f);

				glBegin(GL_QUADS);

				glVertex3f(x1, y1, z1);
				glVertex3f(x2, y2, z1);
				glVertex3f(x2, y3, z2);
				glVertex3f(x1, y4, z2);

				glEnd();
			}
		}
	}


	// Green coral hill

	glEnable(GL_TEXTURE_2D);

	grassTexture.Use();

	glTexEnvi(GL_TEXTURE_ENV, GL_TEXTURE_ENV_MODE, GL_MODULATE);

	glColor3f(1.0f, 1.0f, 1.0f);

	float hillHeight = 0.55f;

	float plateauRadius = 4.0f;
	float slopeRadius = 7.0f;

	int grid = 100;

	for (int i = 0; i < grid; i++)
	{
		float x1 = 10.0f * i / grid;
		float x2 = 10.0f * (i + 1) / grid;

		for (int j = 0; j < grid; j++)
		{
			float z1 = 10.0f * j / grid;
			float z2 = 10.0f * (j + 1) / grid;

			float centerX = (x1 + x2) / 2.0f;
			float centerZ = (z1 + z2) / 2.0f;

			float centerD = sqrt(
				(centerX - 8.0f) * (centerX - 8.0f) +
				(centerZ - 8.0f) * (centerZ - 8.0f));

			if (centerD < slopeRadius)
			{
				float d1 = sqrt(
					(x1 - 8.0f) * (x1 - 8.0f) +
					(z1 - 8.0f) * (z1 - 8.0f));

				float d2 = sqrt(
					(x2 - 8.0f) * (x2 - 8.0f) +
					(z1 - 8.0f) * (z1 - 8.0f));

				float d3 = sqrt(
					(x2 - 8.0f) * (x2 - 8.0f) +
					(z2 - 8.0f) * (z2 - 8.0f));

				float d4 = sqrt(
					(x1 - 8.0f) * (x1 - 8.0f) +
					(z2 - 8.0f) * (z2 - 8.0f));

				float y1 = 0.01f;
				float y2 = 0.01f;
				float y3 = 0.01f;
				float y4 = 0.01f;

				if (d1 <= plateauRadius)
					y1 += hillHeight;
				else if (d1 < slopeRadius)
					y1 += hillHeight * cos(
						((d1 - plateauRadius) /
							(slopeRadius - plateauRadius)) *
						1.5707963f);

				if (d2 <= plateauRadius)
					y2 += hillHeight;
				else if (d2 < slopeRadius)
					y2 += hillHeight * cos(
						((d2 - plateauRadius) /
							(slopeRadius - plateauRadius)) *
						1.5707963f);

				if (d3 <= plateauRadius)
					y3 += hillHeight;
				else if (d3 < slopeRadius)
					y3 += hillHeight * cos(
						((d3 - plateauRadius) /
							(slopeRadius - plateauRadius)) *
						1.5707963f);

				if (d4 <= plateauRadius)
					y4 += hillHeight;
				else if (d4 < slopeRadius)
					y4 += hillHeight * cos(
						((d4 - plateauRadius) /
							(slopeRadius - plateauRadius)) *
						1.5707963f);

				glBegin(GL_QUADS);

				glTexCoord2f(x1 / 2.0f, z1 / 2.0f);
				glVertex3f(x1, y1, z1);

				glTexCoord2f(x2 / 2.0f, z1 / 2.0f);
				glVertex3f(x2, y2, z1);

				glTexCoord2f(x2 / 2.0f, z2 / 2.0f);
				glVertex3f(x2, y3, z2);

				glTexCoord2f(x1 / 2.0f, z2 / 2.0f);
				glVertex3f(x1, y4, z2);

				glEnd();
			}
		}
	}

	glDisable(GL_TEXTURE_2D);


	// Back side of coral hill

	glColor3f(0.16f, 0.50f, 0.23f);

	for (int i = 0; i < 50; i++)
	{
		float x1 = 1.0f + 9.0f * i / 50.0f;
		float x2 = 1.0f + 9.0f * (i + 1) / 50.0f;

		float d1 = fabs(x1 - 8.0f);
		float d2 = fabs(x2 - 8.0f);

		float y1 = 0.01f;
		float y2 = 0.01f;

		if (d1 <= 4.0f)
			y1 += 0.55f;
		else if (d1 < 7.0f)
			y1 += 0.55f * cos(
				((d1 - 4.0f) / 3.0f) * 1.5707963f);

		if (d2 <= 4.0f)
			y2 += 0.55f;
		else if (d2 < 7.0f)
			y2 += 0.55f * cos(
				((d2 - 4.0f) / 3.0f) * 1.5707963f);

		glBegin(GL_QUADS);

		glVertex3f(x1, 0.01f, 10.0f);
		glVertex3f(x2, 0.01f, 10.0f);
		glVertex3f(x2, y2, 10.0f);
		glVertex3f(x1, y1, 10.0f);

		glEnd();
	}


	// Right side of coral hill

	glColor3f(0.16f, 0.50f, 0.23f);

	for (int i = 0; i < 50; i++)
	{
		float z1 = 1.0f + 9.0f * i / 50.0f;
		float z2 = 1.0f + 9.0f * (i + 1) / 50.0f;

		float d1 = fabs(z1 - 8.0f);
		float d2 = fabs(z2 - 8.0f);

		float y1 = 0.01f;
		float y2 = 0.01f;

		if (d1 <= 4.0f)
			y1 += 0.55f;
		else if (d1 < 7.0f)
			y1 += 0.55f * cos(
				((d1 - 4.0f) / 3.0f) * 1.5707963f);

		if (d2 <= 4.0f)
			y2 += 0.55f;
		else if (d2 < 7.0f)
			y2 += 0.55f * cos(
				((d2 - 4.0f) / 3.0f) * 1.5707963f);

		glBegin(GL_QUADS);

		glVertex3f(10.0f, 0.01f, z1);
		glVertex3f(10.0f, 0.01f, z2);
		glVertex3f(10.0f, y2, z2);
		glVertex3f(10.0f, y1, z1);

		glEnd();
	}


	// Central gray circular plaza

	glEnable(GL_TEXTURE_2D);

	asphaltTexture.Use();

	glTexEnvi(GL_TEXTURE_ENV, GL_TEXTURE_ENV_MODE, GL_MODULATE);

	glColor3f(1.0f, 1.0f, 1.0f);

	glBegin(GL_TRIANGLE_FAN);

	glTexCoord2f(0.5f, 0.5f);
	glVertex3f(1.0f, 0.03f, 0.0f);

	for (int i = 0; i <= 100; i++)
	{
		float angle = 2.0f * 3.14159265f * i / 100.0f;

		float x = 3.0f * cos(angle);
		float z = 3.0f * sin(angle);

		glTexCoord2f(
			x / 6.0f + 0.5f,
			z / 6.0f + 0.5f
		);

		glVertex3f(x, 0.03f, z);
	}

	glEnd();
	// Sandy island sides and bottom

	glEnable(GL_TEXTURE_2D);
	sandTexture.Use();

	glColor3f(1.0f, 1.0f, 1.0f);

	// Front side
	glBegin(GL_QUADS);
	glTexCoord2f(0.0f, 0.0f); glVertex3f(-10.0f, 0.0f, 10.0f);
	glTexCoord2f(5.0f, 0.0f); glVertex3f(10.0f, 0.0f, 10.0f);
	glTexCoord2f(5.0f, 1.5f); glVertex3f(10.0f, -3.0f, 10.0f);
	glTexCoord2f(0.0f, 1.5f); glVertex3f(-10.0f, -3.0f, 10.0f);
	glEnd();

	// Back side
	glBegin(GL_QUADS);
	glTexCoord2f(0.0f, 0.0f); glVertex3f(10.0f, 0.0f, -10.0f);
	glTexCoord2f(5.0f, 0.0f); glVertex3f(-10.0f, 0.0f, -10.0f);
	glTexCoord2f(5.0f, 1.5f); glVertex3f(-10.0f, -3.0f, -10.0f);
	glTexCoord2f(0.0f, 1.5f); glVertex3f(10.0f, -3.0f, -10.0f);
	glEnd();

	// Right side
	glBegin(GL_QUADS);
	glTexCoord2f(0.0f, 0.0f); glVertex3f(10.0f, 0.0f, 10.0f);
	glTexCoord2f(5.0f, 0.0f); glVertex3f(10.0f, 0.0f, -10.0f);
	glTexCoord2f(5.0f, 1.5f); glVertex3f(10.0f, -3.0f, -10.0f);
	glTexCoord2f(0.0f, 1.5f); glVertex3f(10.0f, -3.0f, 10.0f);
	glEnd();

	// Left side
	glBegin(GL_QUADS);
	glTexCoord2f(0.0f, 0.0f); glVertex3f(-10.0f, 0.0f, -10.0f);
	glTexCoord2f(5.0f, 0.0f); glVertex3f(-10.0f, 0.0f, 10.0f);
	glTexCoord2f(5.0f, 1.5f); glVertex3f(-10.0f, -3.0f, 10.0f);
	glTexCoord2f(0.0f, 1.5f); glVertex3f(-10.0f, -3.0f, -10.0f);
	glEnd();

	// Bottom surface
	glBegin(GL_QUADS);
	glTexCoord2f(0.0f, 0.0f); glVertex3f(-10.0f, -3.0f, -10.0f);
	glTexCoord2f(5.0f, 0.0f); glVertex3f(10.0f, -3.0f, -10.0f);
	glTexCoord2f(5.0f, 5.0f); glVertex3f(10.0f, -3.0f, 10.0f);
	glTexCoord2f(0.0f, 5.0f); glVertex3f(-10.0f, -3.0f, 10.0f);
	glEnd();
	glDisable(GL_TEXTURE_2D);


}



void DrawCircularSidewalk()
{
    float innerRadius = 3.0f;
    float outerRadius = 3.30f;

    float topY = 0.20f;
    float bottomY = 0.03f;

    int segments = 100;

    // Four sidewalk sections with three openings
float startAngles[4] = { 0.0f, 60.0f, 150.0f, 295.0f };
float endAngles[4]   = { 30.0f, 120.0f, 250.0f, 360.0f };

    for (int arc = 0; arc < 4; arc++)
    {
        float start = startAngles[arc];
        float end = endAngles[arc];

        int steps = (int)((end - start) / 2.0f);

        // Top surface
        glColor3f(0.72f, 0.72f, 0.72f);

        glBegin(GL_QUAD_STRIP);

        for (int i = 0; i <= steps; i++)
        {
            float angle = (start + (end - start) * i / steps)
                * 3.14159265f / 180.0f;

            float x1 = innerRadius * cos(angle);
            float z1 = innerRadius * sin(angle);

            float x2 = outerRadius * cos(angle);
            float z2 = outerRadius * sin(angle);

            glVertex3f(x1, topY, z1);
            glVertex3f(x2, topY, z2);
        }

        glEnd();

        // Bottom surface
        glColor3f(0.50f, 0.50f, 0.50f);

        glBegin(GL_QUAD_STRIP);

        for (int i = 0; i <= steps; i++)
        {
            float angle = (start + (end - start) * i / steps)
                * 3.14159265f / 180.0f;

            float x1 = innerRadius * cos(angle);
            float z1 = innerRadius * sin(angle);

            float x2 = outerRadius * cos(angle);
            float z2 = outerRadius * sin(angle);

            glVertex3f(x2, bottomY, z2);
            glVertex3f(x1, bottomY, z1);
        }

        glEnd();

        // Outer wall
        glColor3f(0.42f, 0.42f, 0.42f);

        glBegin(GL_QUAD_STRIP);

        for (int i = 0; i <= steps; i++)
        {
            float angle = (start + (end - start) * i / steps)
                * 3.14159265f / 180.0f;

            float x = outerRadius * cos(angle);
            float z = outerRadius * sin(angle);

            glVertex3f(x, topY, z);
            glVertex3f(x, bottomY, z);
        }

        glEnd();

        // Inner wall
        glBegin(GL_QUAD_STRIP);

        for (int i = 0; i <= steps; i++)
        {
            float angle = (start + (end - start) * i / steps)
                * 3.14159265f / 180.0f;

            float x = innerRadius * cos(angle);
            float z = innerRadius * sin(angle);

            glVertex3f(x, bottomY, z);
            glVertex3f(x, topY, z);
        }

        glEnd();

        // Close exposed ends
        glColor3f(0.50f, 0.50f, 0.50f);

        float angles[2] = { start, end };

        glBegin(GL_QUADS);

        for (int i = 0; i < 2; i++)
        {
            float angle = angles[i] * 3.14159265f / 180.0f;

            float x1 = innerRadius * cos(angle);
            float z1 = innerRadius * sin(angle);

            float x2 = outerRadius * cos(angle);
            float z2 = outerRadius * sin(angle);

            glVertex3f(x1, bottomY, z1);
            glVertex3f(x2, bottomY, z2);
            glVertex3f(x2, topY, z2);
            glVertex3f(x1, topY, z1);
        }

        glEnd();
    }
}

void DrawFishSphere(float x, float y, float z,
	float sx, float sy, float sz)
{
	glPushMatrix();

	glTranslatef(x, y, z);
	glScalef(sx, sy, sz);

	GLUquadric* quad = gluNewQuadric();
	gluSphere(quad, 1.0, 20, 20);
	gluDeleteQuadric(quad);

	glPopMatrix();
}


void DrawFishLeg(float swing)
{
	glPushMatrix();

	glRotatef(swing, 1.0f, 0.0f, 0.0f);

	glColor3f(0.25f, 0.35f, 0.75f);
	DrawFishSphere(0.0f, -0.22f, 0.0f,
		0.09f, 0.25f, 0.09f);

	glColor3f(0.2f, 0.25f, 0.65f);
	DrawFishSphere(0.0f, -0.43f, 0.08f,
		0.13f, 0.07f, 0.18f);

	glPopMatrix();
}


void DrawFish(float x, float z, float angle,
	float direction, float walkPhase, bool blueFish)
{
	glPushMatrix();

	glTranslatef(x, 0.0f, z);

	// Direction of movement
	glRotatef(-angle + (direction < 0.0f ? 180.0f : 0.0f),
		0.0f, 1.0f, 0.0f);

	// Fish body
	if (blueFish)
		glColor3f(0.1f, 0.45f, 0.95f);
	else
		glColor3f(0.95f, 0.55f, 0.12f);
	DrawFishSphere(0.0f, 0.85f, 0.0f,
		0.38f, 0.48f, 0.65f);

	// Tail
	if (blueFish)
		glColor3f(0.05f, 0.25f, 0.7f);
	else
		glColor3f(0.9f, 0.35f, 0.08f);

	glBegin(GL_TRIANGLES);
	glVertex3f(0.0f, 0.9f, -0.55f);
	glVertex3f(-0.3f, 1.1f, -0.95f);
	glVertex3f(0.3f, 1.1f, -0.95f);
	glEnd();

	// Side fins
	glColor3f(1.0f, 0.7f, 0.15f);

	DrawFishSphere(-0.34f, 0.85f, -0.05f,
		0.12f, 0.22f, 0.28f);

	DrawFishSphere(0.34f, 0.85f, -0.05f,
		0.12f, 0.22f, 0.28f);

	// Eyes
	glColor3f(1.0f, 1.0f, 1.0f);

	DrawFishSphere(-0.15f, 1.05f, 0.48f,
		0.12f, 0.13f, 0.08f);

	DrawFishSphere(0.15f, 1.05f, 0.48f,
		0.12f, 0.13f, 0.08f);

	// Pupils
	glColor3f(0.05f, 0.05f, 0.05f);

	DrawFishSphere(-0.15f, 1.05f, 0.55f,
		0.05f, 0.06f, 0.03f);

	DrawFishSphere(0.15f, 1.05f, 0.55f,
		0.05f, 0.06f, 0.03f);

	// Mouth
	glColor3f(0.25f, 0.08f, 0.05f);

	glPushMatrix();
	glTranslatef(0.0f, 0.75f, 0.59f);
	glScalef(0.12f, 0.035f, 0.025f);

	GLUquadric* mouth = gluNewQuadric();
	gluDisk(mouth, 0.0, 1.0, 16, 1);
	gluDeleteQuadric(mouth);

	glPopMatrix();

	// Animated legs
	float legSwing = sin(walkPhase) * 25.0f;

	glPushMatrix();
	glTranslatef(-0.17f, 0.45f, 0.0f);
	DrawFishLeg(legSwing);
	glPopMatrix();

	glPushMatrix();
	glTranslatef(0.17f, 0.45f, 0.0f);
	DrawFishLeg(-legSwing);
	glPopMatrix();

	glPopMatrix();
}


void UnderwaterAtmosphere()
{
	static float bubbleTime = 0.0f;
	bubbleTime += 0.012f;

	GLint viewport[4];
	glGetIntegerv(GL_VIEWPORT, viewport);

	float screenWidth = (float)viewport[2];
	float screenHeight = (float)viewport[3];

	glPushAttrib(GL_ENABLE_BIT | GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT | GL_CURRENT_BIT);

	glMatrixMode(GL_PROJECTION);
	glPushMatrix();
	glLoadIdentity();
	glOrtho(0, screenWidth, 0, screenHeight, -1, 1);

	glMatrixMode(GL_MODELVIEW);
	glPushMatrix();
	glLoadIdentity();

	glDisable(GL_DEPTH_TEST);
	glDisable(GL_LIGHTING);
	glDisable(GL_TEXTURE_2D);

	glEnable(GL_BLEND);
	glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

	// Underwater blue gradient background

	glBegin(GL_QUADS);

	glColor3f(0.12f, 0.65f, 0.85f);
	glVertex2f(0, screenHeight);
	glVertex2f(screenWidth, screenHeight);

	glColor3f(0.015f, 0.12f, 0.32f);
	glVertex2f(screenWidth, 0);
	glVertex2f(0, 0);

	glEnd();



	// Floating bubbles

	float bubbleX[] = {
		0.12f, 0.25f, 0.38f, 0.52f,
		0.68f, 0.78f, 0.88f, 0.94f
	};

	float bubbleSpeed[] = {
		0.7f, 1.0f, 0.8f, 1.2f,
		0.9f, 1.1f, 0.75f, 1.0f
	};

	float bubbleSize[] = {
		5.0f, 8.0f, 4.0f, 7.0f,
		5.0f, 9.0f, 4.0f, 6.0f
	};

	for (int i = 0; i < 8; i++)
	{
		float y = fmod(
			bubbleTime * bubbleSpeed[i] * 45.0f + i * 95.0f,
			screenHeight + 40.0f
		);

		float x = screenWidth * bubbleX[i]
			+ sin(bubbleTime + i) * 12.0f;

		float radius = bubbleSize[i];

		// Bubble body

		glColor4f(0.75f, 0.95f, 1.0f, 0.22f);

		glBegin(GL_TRIANGLE_FAN);

		glVertex2f(x, y);

		for (int j = 0; j <= 24; j++)
		{
			float angle = j * 3.14159265f * 2.0f / 24.0f;

			glVertex2f(
				x + cos(angle) * radius,
				y + sin(angle) * radius
			);
		}

		glEnd();

		// Bubble outline

		glColor4f(0.85f, 1.0f, 1.0f, 0.65f);

		glBegin(GL_LINE_LOOP);

		for (int j = 0; j < 24; j++)
		{
			float angle = j * 3.14159265f * 2.0f / 24.0f;

			glVertex2f(
				x + cos(angle) * radius,
				y + sin(angle) * radius
			);
		}

		glEnd();

		// Small highlight

		glColor4f(1.0f, 1.0f, 1.0f, 0.8f);

		glBegin(GL_TRIANGLES);

		glVertex2f(x - radius * 0.35f, y + radius * 0.35f);
		glVertex2f(x - radius * 0.10f, y + radius * 0.35f);
		glVertex2f(x - radius * 0.25f, y + radius * 0.65f);

		glEnd();
	}

	glPopMatrix();

	glMatrixMode(GL_PROJECTION);
	glPopMatrix();

	glMatrixMode(GL_MODELVIEW);

	glPopAttrib();
}

int DrawGLScene(GLvoid)
{
	glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
	UnderwaterAtmosphere();
	glLoadIdentity();

	glTranslatef(0.0f, -2.0f, -cameraDistance);

	glRotatef(cameraAngleX, 1.0f, 0.0f, 0.0f);
	glRotatef(cameraAngleY, 0.0f, 1.0f, 0.0f);
	
	Ground();
	HouseHill();
	DrawBridge();
	DrawHouseRocks();
	DrawCircularSidewalk();

	// Fish movement around the right side of the circular area

	fishMoveTime += 0.012f;

	float fishAngle = sin(fishMoveTime) * 50.0f;

	float fishRadius = 4.2f;

	float fishX = fishRadius * cos(fishAngle * 3.14159265f / 180.0f);
	float fishZ = fishRadius * sin(fishAngle * 3.14159265f / 180.0f);

	float fishDirection = cos(fishMoveTime);

	// Right orange fish
	DrawFish(
		fishX,
		fishZ,
		fishAngle,
		fishDirection,
		fishMoveTime * 8.0f,
		false
	);

	// Left blue fish
	DrawFish(
		-fishX,
		fishZ,
		-fishAngle,
		fishDirection,
		fishMoveTime * 8.0f,
		true
	);

	return TRUE;
}

GLvoid KillGLWindow(GLvoid)								// Properly Kill The Window
{
	if (fullscreen)										// Are We In Fullscreen Mode?
	{
		ChangeDisplaySettings(NULL, 0);					// If So Switch Back To The Desktop
		ShowCursor(TRUE);								// Show Mouse Pointer
	}

	if (hRC)											// Do We Have A Rendering Context?
	{
		if (!wglMakeCurrent(NULL, NULL))					// Are We Able To Release The DC And RC Contexts?
		{
			MessageBox(NULL, "Release Of DC And RC Failed.", "SHUTDOWN ERROR", MB_OK | MB_ICONINFORMATION);
		}

		if (!wglDeleteContext(hRC))						// Are We Able To Delete The RC?
		{
			MessageBox(NULL, "Release Rendering Context Failed.", "SHUTDOWN ERROR", MB_OK | MB_ICONINFORMATION);
		}
		hRC = NULL;										// Set RC To NULL
	}

	if (hDC && !ReleaseDC(hWnd, hDC))					// Are We Able To Release The DC
	{
		MessageBox(NULL, "Release Device Context Failed.", "SHUTDOWN ERROR", MB_OK | MB_ICONINFORMATION);
		hDC = NULL;										// Set DC To NULL
	}

	if (hWnd && !DestroyWindow(hWnd))					// Are We Able To Destroy The Window?
	{
		MessageBox(NULL, "Could Not Release hWnd.", "SHUTDOWN ERROR", MB_OK | MB_ICONINFORMATION);
		hWnd = NULL;										// Set hWnd To NULL
	}

	if (!UnregisterClass("OpenGL", hInstance))			// Are We Able To Unregister Class
	{
		MessageBox(NULL, "Could Not Unregister Class.", "SHUTDOWN ERROR", MB_OK | MB_ICONINFORMATION);
		hInstance = NULL;									// Set hInstance To NULL
	}
}

/*	This Code Creates Our OpenGL Window.  Parameters Are:					*
*	title			- Title To Appear At The Top Of The Window				*
*	width			- Width Of The GL Window Or Fullscreen Mode				*
*	height			- Height Of The GL Window Or Fullscreen Mode			*
*	bits			- Number Of Bits To Use For Color (8/16/24/32)			*
*	fullscreenflag	- Use Fullscreen Mode (TRUE) Or Windowed Mode (FALSE)	*/

BOOL CreateGLWindow(const char* title, int width, int height, int bits, bool fullscreenflag)
{
	GLuint		PixelFormat;			// Holds The Results After Searching For A Match
	WNDCLASS	wc;						// Windows Class Structure
	DWORD		dwExStyle;				// Window Extended Style
	DWORD		dwStyle;				// Window Style
	RECT		WindowRect;				// Grabs Rectangle Upper Left / Lower Right Values
	WindowRect.left = (long)0;			// Set Left Value To 0
	WindowRect.right = (long)width;		// Set Right Value To Requested Width
	WindowRect.top = (long)0;				// Set Top Value To 0
	WindowRect.bottom = (long)height;		// Set Bottom Value To Requested Height

	fullscreen = fullscreenflag;			// Set The Global Fullscreen Flag

	hInstance = GetModuleHandle(NULL);				// Grab An Instance For Our Window
	wc.style = CS_HREDRAW | CS_VREDRAW | CS_OWNDC;	// Redraw On Size, And Own DC For Window.
	wc.lpfnWndProc = (WNDPROC)WndProc;					// WndProc Handles Messages
	wc.cbClsExtra = 0;									// No Extra Window Data
	wc.cbWndExtra = 0;									// No Extra Window Data
	wc.hInstance = hInstance;							// Set The Instance
	wc.hIcon = LoadIcon(NULL, IDI_WINLOGO);			// Load The Default Icon
	wc.hCursor = LoadCursor(NULL, IDC_ARROW);			// Load The Arrow Pointer
	wc.hbrBackground = NULL;									// No Background Required For GL
	wc.lpszMenuName = NULL;									// We Don't Want A Menu
	wc.lpszClassName = "OpenGL";								// Set The Class Name

	if (!RegisterClass(&wc))									// Attempt To Register The Window Class
	{
		MessageBox(NULL, "Failed To Register The Window Class.", "ERROR", MB_OK | MB_ICONEXCLAMATION);
		return FALSE;											// Return FALSE
	}

	if (fullscreen)												// Attempt Fullscreen Mode?
	{
		DEVMODE dmScreenSettings;								// Device Mode
		memset(&dmScreenSettings, 0, sizeof(dmScreenSettings));	// Makes Sure Memory's Cleared
		dmScreenSettings.dmSize = sizeof(dmScreenSettings);		// Size Of The Devmode Structure
		dmScreenSettings.dmPelsWidth = width;				// Selected Screen Width
		dmScreenSettings.dmPelsHeight = height;				// Selected Screen Height
		dmScreenSettings.dmBitsPerPel = bits;					// Selected Bits Per Pixel
		dmScreenSettings.dmFields = DM_BITSPERPEL | DM_PELSWIDTH | DM_PELSHEIGHT;

		// Try To Set Selected Mode And Get Results.  NOTE: CDS_FULLSCREEN Gets Rid Of Start Bar.
		if (ChangeDisplaySettings(&dmScreenSettings, CDS_FULLSCREEN) != DISP_CHANGE_SUCCESSFUL)
		{
			// If The Mode Fails, Offer Two Options.  Quit Or Use Windowed Mode.
			if (MessageBox(NULL, "The Requested Fullscreen Mode Is Not Supported By\nYour Video Card. Use Windowed Mode Instead?", "GL template", MB_YESNO | MB_ICONEXCLAMATION) == IDYES)
			{
				fullscreen = FALSE;		// Windowed Mode Selected.  Fullscreen = FALSE
			}
			else
			{
				// Pop Up A Message Box Letting User Know The Program Is Closing.
				MessageBox(NULL, "Program Will Now Close.", "ERROR", MB_OK | MB_ICONSTOP);
				return FALSE;									// Return FALSE
			}
		}
	}

	if (fullscreen)												// Are We Still In Fullscreen Mode?
	{
		dwExStyle = WS_EX_APPWINDOW;								// Window Extended Style
		dwStyle = WS_POPUP;										// Windows Style
		ShowCursor(FALSE);										// Hide Mouse Pointer
	}
	else
	{
		dwExStyle = WS_EX_APPWINDOW | WS_EX_WINDOWEDGE;			// Window Extended Style
		dwStyle = WS_OVERLAPPEDWINDOW;							// Windows Style
	}

	AdjustWindowRectEx(&WindowRect, dwStyle, FALSE, dwExStyle);		// Adjust Window To True Requested Size

	// Create The Window
	if (!(hWnd = CreateWindowEx(dwExStyle,							// Extended Style For The Window
		"OpenGL",							// Class Name
		title,								// Window Title
		dwStyle |							// Defined Window Style
		WS_CLIPSIBLINGS |					// Required Window Style
		WS_CLIPCHILDREN,					// Required Window Style
		0, 0,								// Window Position
		WindowRect.right - WindowRect.left,	// Calculate Window Width
		WindowRect.bottom - WindowRect.top,	// Calculate Window Height
		NULL,								// No Parent Window
		NULL,								// No Menu
		hInstance,							// Instance
		NULL)))								// Dont Pass Anything To WM_CREATE
	{
		KillGLWindow();								// Reset The Display
		MessageBox(NULL, "Window Creation Error.", "ERROR", MB_OK | MB_ICONEXCLAMATION);
		return FALSE;								// Return FALSE
	}

	static	PIXELFORMATDESCRIPTOR pfd =				// pfd Tells Windows How We Want Things To Be
	{
		sizeof(PIXELFORMATDESCRIPTOR),				// Size Of This Pixel Format Descriptor
		1,											// Version Number
		PFD_DRAW_TO_WINDOW |						// Format Must Support Window
		PFD_SUPPORT_OPENGL |						// Format Must Support OpenGL
		PFD_DOUBLEBUFFER,							// Must Support Double Buffering
		PFD_TYPE_RGBA,								// Request An RGBA Format
		bits,										// Select Our Color Depth
		0, 0, 0, 0, 0, 0,							// Color Bits Ignored
		0,											// No Alpha Buffer
		0,											// Shift Bit Ignored
		0,											// No Accumulation Buffer
		0, 0, 0, 0,									// Accumulation Bits Ignored
		16,											// 16Bit Z-Buffer (Depth Buffer)  
		0,											// No Stencil Buffer
		0,											// No Auxiliary Buffer
		PFD_MAIN_PLANE,								// Main Drawing Layer
		0,											// Reserved
		0, 0, 0										// Layer Masks Ignored
	};

	if (!(hDC = GetDC(hWnd)))							// Did We Get A Device Context?
	{
		KillGLWindow();								// Reset The Display
		MessageBox(NULL, "Can't Create A GL Device Context.", "ERROR", MB_OK | MB_ICONEXCLAMATION);
		return FALSE;								// Return FALSE
	}

	if (!(PixelFormat = ChoosePixelFormat(hDC, &pfd)))	// Did Windows Find A Matching Pixel Format?
	{
		KillGLWindow();								// Reset The Display
		MessageBox(NULL, "Can't Find A Suitable PixelFormat.", "ERROR", MB_OK | MB_ICONEXCLAMATION);
		return FALSE;								// Return FALSE
	}

	if (!SetPixelFormat(hDC, PixelFormat, &pfd))		// Are We Able To Set The Pixel Format?
	{
		KillGLWindow();								// Reset The Display
		MessageBox(NULL, "Can't Set The PixelFormat.", "ERROR", MB_OK | MB_ICONEXCLAMATION);
		return FALSE;								// Return FALSE
	}

	if (!(hRC = wglCreateContext(hDC)))				// Are We Able To Get A Rendering Context?
	{
		KillGLWindow();								// Reset The Display
		MessageBox(NULL, "Can't Create A GL Rendering Context.", "ERROR", MB_OK | MB_ICONEXCLAMATION);
		return FALSE;								// Return FALSE
	}

	if (!wglMakeCurrent(hDC, hRC))					// Try To Activate The Rendering Context
	{
		KillGLWindow();								// Reset The Display
		MessageBox(NULL, "Can't Activate The GL Rendering Context.", "ERROR", MB_OK | MB_ICONEXCLAMATION);
		return FALSE;								// Return FALSE
	}

	ShowWindow(hWnd, SW_SHOW);						// Show The Window
	SetForegroundWindow(hWnd);						// Slightly Higher Priority
	SetFocus(hWnd);									// Sets Keyboard Focus To The Window
	ReSizeGLScene(width, height);					// Set Up Our Perspective GL Screen

	if (!InitGL())									// Initialize Our Newly Created GL Window
	{
		KillGLWindow();								// Reset The Display
		MessageBox(NULL, "Initialization Failed.", "ERROR", MB_OK | MB_ICONEXCLAMATION);
		return FALSE;								// Return FALSE
	}

	return TRUE;									// Success
}

LRESULT CALLBACK WndProc(HWND	hWnd,			// Handle For This Window
	UINT	uMsg,			// Message For This Window
	WPARAM	wParam,			// Additional Message Information
	LPARAM	lParam)			// Additional Message Information
{
	switch (uMsg)									// Check For Windows Messages
	{
	case WM_MOUSEWHEEL:
	{
		short wheelDelta = GET_WHEEL_DELTA_WPARAM(wParam);

		if (wheelDelta > 0)
			cameraDistance -= 1.0f;  // Zoom In
		else if (wheelDelta < 0)
			cameraDistance += 1.0f;  // Zoom Out

		// Limit zoom
		if (cameraDistance < 5.0f)
			cameraDistance = 5.0f;

		if (cameraDistance > 40.0f)
			cameraDistance = 40.0f;

		return 0;
	}
	case WM_LBUTTONDOWN:
	{
		mouseDragging = true;

		lastMouseX = LOWORD(lParam);
		lastMouseY = HIWORD(lParam);

		SetCapture(hWnd);

		return 0;
	}

	case WM_LBUTTONUP:
	{
		mouseDragging = false;

		ReleaseCapture();

		return 0;
	}

	case WM_MOUSEMOVE:
	{
		if (mouseDragging)
		{
			int mouseX = LOWORD(lParam);
			int mouseY = HIWORD(lParam);

			int deltaX = mouseX - lastMouseX;
			int deltaY = mouseY - lastMouseY;

			cameraAngleY += deltaX * 0.5f;
			cameraAngleX += deltaY * 0.5f;

			if (cameraAngleX > 89.0f)
				cameraAngleX = 89.0f;

			if (cameraAngleX < 10.0f)
				cameraAngleX = 10.0f;

			lastMouseX = mouseX;
			lastMouseY = mouseY;
		}

		return 0;
	}
	case WM_ACTIVATE:							// Watch For Window Activate Message
	{
		if (!HIWORD(wParam))					// Check Minimization State
		{
			active = TRUE;						// Program Is Active
		}
		else
		{
			active = FALSE;						// Program Is No Longer Active
		}

		return 0;								// Return To The Message Loop
	}

	case WM_SYSCOMMAND:							// Intercept System Commands
	{
		switch (wParam)							// Check System Calls
		{
		case SC_SCREENSAVE:					// Screensaver Trying To Start?
		case SC_MONITORPOWER:				// Monitor Trying To Enter Powersave?
			return 0;							// Prevent From Happening
		}
		break;									// Exit
	}

	case WM_CLOSE:								// Did We Receive A Close Message?
	{
		PostQuitMessage(0);						// Send A Quit Message
		return 0;								// Jump Back
	}

	case WM_KEYDOWN:							// Is A Key Being Held Down?
	{
		keys[wParam] = TRUE;					// If So, Mark It As TRUE
		return 0;								// Jump Back
	}

	case WM_KEYUP:								// Has A Key Been Released?
	{
		keys[wParam] = FALSE;					// If So, Mark It As FALSE
		return 0;								// Jump Back
	}

	case WM_SIZE:								// Resize The OpenGL Window
	{
		ReSizeGLScene(LOWORD(lParam), HIWORD(lParam));  // LoWord=Width, HiWord=Height
		return 0;								// Jump Back
	}
	}

	// Pass All Unhandled Messages To DefWindowProc
	return DefWindowProc(hWnd, uMsg, wParam, lParam);
}

int WINAPI WinMain(HINSTANCE	hInstance,			// Instance
	HINSTANCE	hPrevInstance,		// Previous Instance
	LPSTR		lpCmdLine,			// Command Line Parameters
	int			nCmdShow)			// Window Show State
{
	MSG		msg;									// Windows Message Structure
	BOOL	done = FALSE;								// Bool Variable To Exit Loop

	// Ask The User Which Screen Mode They Prefer
	//if (MessageBox(NULL,"Would You Like To Run In Fullscreen Mode?", "Start FullScreen?",MB_YESNO|MB_ICONQUESTION)==IDNO)
	{
		fullscreen = FALSE;							// Windowed Mode
	}

	// Create Our OpenGL Window
	if (!CreateGLWindow("Example", 640, 480, 16, fullscreen))
	{
		return 0;									// Quit If Window Was Not Created
	}

	while (!done)									// Loop That Runs While done=FALSE
	{
		if (PeekMessage(&msg, NULL, 0, 0, PM_REMOVE))	// Is There A Message Waiting?
		{
			if (msg.message == WM_QUIT)				// Have We Received A Quit Message?
			{
				done = TRUE;							// If So done=TRUE
			}
			else									// If Not, Deal With Window Messages
			{
				TranslateMessage(&msg);				// Translate The Message
				DispatchMessage(&msg);				// Dispatch The Message
			}
		}
		else										// If There Are No Messages
		{
			// Draw The Scene.  Watch For ESC Key And Quit Messages From DrawGLScene()
			if (active)								// Program Active?
			{
				if (keys[VK_ESCAPE])				// Was ESC Pressed?
				{
					done = TRUE;						// ESC Signalled A Quit
				}
				else								// Not Time To Quit, Update Screen
				{
					DrawGLScene();					// Draw The Scene
					SwapBuffers(hDC);				// Swap Buffers (Double Buffering)
				}
			}

			if (keys[VK_F1])						// Is F1 Being Pressed?
			{
				keys[VK_F1] = FALSE;					// If So Make Key FALSE
				KillGLWindow();						// Kill Our Current Window
				fullscreen = !fullscreen;				// Toggle Fullscreen / Windowed Mode
				// Recreate Our OpenGL Window
				if (!CreateGLWindow("OpenGL template", 640, 480, 16, fullscreen))
				{
					return 0;						// Quit If Window Was Not Created
				}
			}
		}
	}

	// Shutdown
	KillGLWindow();									// Kill The Window
	return (msg.wParam);							// Exit The Program
}

