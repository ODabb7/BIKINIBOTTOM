#include <windows.h>
#include <gl/GL.h>
#include <gl/GLU.h>
#include <math.h>
#include <cstdlib>
#include <stdio.h>
#include <vector>

#pragma comment(lib, "opengl32.lib")
#pragma comment(lib, "glu32.lib")

HDC hDC = NULL;
HGLRC hRC = NULL;
HWND hWnd = NULL;
bool running = true;
bool mouseDragging = false;
int lastMouseX = 0;
int lastMouseY = 0;

const float PI = 3.14159265358979323846f;
const float WATER_SURFACE_Y = 43.0f;

float cameraAngleX = 38.0f;
float cameraAngleY = 0.0f;
float cameraDistance = 96.0f;
float cameraTargetX = 0.0f;
float cameraTargetY = -2.4f;
float cameraTargetZ = 0.0f;
float animationTime = 0.0f;

// Static parts of the world are stored once in OpenGL display lists.
GLuint staticWorldList = 0;
GLuint waterBackdropList = 0;
GLuint bubbleSphereList = 0;
GLuint sandTexture = 0;
GLuint grassTexture = 0;
GLuint asphaltTexture = 0;
GLuint sandGroundList = 0;
GLuint asphaltRoadList = 0;
GLuint grassGroundList = 0;

bool LoadBMPTexture(const char* fileName, GLuint& textureID)
{
    FILE* file = NULL;
    if (fopen_s(&file, fileName, "rb") != 0)
        return false;
    if (!file)
        return false;

    BITMAPFILEHEADER fileHeader = {};
    BITMAPINFOHEADER infoHeader = {};

    if (fread(&fileHeader, sizeof(BITMAPFILEHEADER), 1, file) != 1 ||
        fread(&infoHeader, sizeof(BITMAPINFOHEADER), 1, file) != 1)
    {
        fclose(file);
        return false;
    }

    if (fileHeader.bfType != 0x4D42 || infoHeader.biBitCount != 24 ||
        infoHeader.biCompression != BI_RGB || infoHeader.biWidth <= 0 ||
        infoHeader.biHeight == 0)
    {
        fclose(file);
        return false;
    }

    const int width = infoHeader.biWidth;
    const int height = (infoHeader.biHeight < 0) ? -infoHeader.biHeight : infoHeader.biHeight;
    const int rowSize = (width * 3 + 3) & ~3;

    std::vector<unsigned char> row((size_t)rowSize);
    std::vector<unsigned char> pixels((size_t)width * (size_t)height * 3);

    if (fseek(file, (long)fileHeader.bfOffBits, SEEK_SET) != 0)
    {
        fclose(file);
        return false;
    }

    for (int sourceY = 0; sourceY < height; ++sourceY)
    {
        if (fread(&row[0], 1, (size_t)rowSize, file) != (size_t)rowSize)
        {
            fclose(file);
            return false;
        }

        int destinationY = (infoHeader.biHeight > 0) ? sourceY : (height - 1 - sourceY);
        for (int x = 0; x < width; ++x)
        {
            size_t sourceIndex = (size_t)x * 3;
            size_t destinationIndex = ((size_t)destinationY * (size_t)width + (size_t)x) * 3;
            pixels[destinationIndex + 0] = row[sourceIndex + 2];
            pixels[destinationIndex + 1] = row[sourceIndex + 1];
            pixels[destinationIndex + 2] = row[sourceIndex + 0];
        }
    }

    fclose(file);

    if (textureID == 0)
        glGenTextures(1, &textureID);

    glBindTexture(GL_TEXTURE_2D, textureID);
    glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
    glTexEnvi(GL_TEXTURE_ENV, GL_TEXTURE_ENV_MODE, GL_MODULATE);

    gluBuild2DMipmaps(GL_TEXTURE_2D, GL_RGB, width, height,
        GL_RGB, GL_UNSIGNED_BYTE, &pixels[0]);

    glBindTexture(GL_TEXTURE_2D, 0);
    return true;
}

void LoadWorldTextures()
{
    bool sandOK = LoadBMPTexture("Textures/sand_texture.bmp", sandTexture);
    bool grassOK = LoadBMPTexture("Textures/grass_texture.bmp", grassTexture);
    bool asphaltOK = LoadBMPTexture("Textures/asphalt_texture.bmp", asphaltTexture);

    if (!sandOK || !grassOK || !asphaltOK)
    {
        MessageBoxA(NULL,
            "Could not load one or more textures. Make sure these files exist inside the Textures folder:\n"
            "sand_texture.bmp\ngrass_texture.bmp\nasphalt_texture.bmp",
            "Texture Loading", MB_OK | MB_ICONWARNING);
    }
}

float Clamp(float v, float low, float high)
{
    if (v < low) return low;
    if (v > high) return high;
    return v;
}

float SmoothStep(float a, float b, float x)
{
    float t = Clamp((x - a) / (b - a), 0.0f, 1.0f);
    return t * t * (3.0f - 2.0f * t);
}

float RectMask(float x, float z, float cx, float cz, float hx, float hz, float edge)
{
    float mx = 1.0f - SmoothStep(hx - edge, hx, fabsf(x - cx));
    float mz = 1.0f - SmoothStep(hz - edge, hz, fabsf(z - cz));
    return mx * mz;
}

float EllipseMask(float x, float z, float cx, float cz, float rx, float rz, float edge)
{
    float dx = (x - cx) / rx;
    float dz = (z - cz) / rz;
    float d = sqrtf(dx * dx + dz * dz);
    return 1.0f - SmoothStep(1.0f - edge, 1.0f, d);
}

float IslandEdgeFactor(float angle)
{
    return 1.0f
        + 0.025f * sinf(angle * 3.0f + 0.4f)
        + 0.018f * sinf(angle * 7.0f - 0.8f)
        + 0.010f * cosf(angle * 11.0f + 0.3f);
}

void IslandPoint(float t, float angle, float& x, float& z)
{
    float edge = IslandEdgeFactor(angle);
    x = 42.0f * t * edge * cosf(angle);
    z = 37.0f * t * edge * sinf(angle);
}


float GaussianHill(float x, float z, float cx, float cz, float rx, float rz)
{
    float dx = (x - cx) / rx;
    float dz = (z - cz) / rz;
    return expf(-(dx * dx + dz * dz));
}

float TerrainHeight(float x, float z)
{
    float h = -4.15f;
    h += 0.14f * sinf(x * 0.31f) * cosf(z * 0.27f);
    h += 0.08f * sinf(x * 0.73f + z * 0.41f);
    h += 0.04f * cosf(z * 1.15f - x * 0.22f);

    float homes = RectMask(x, z, -21.0f, -20.0f, 15.0f, 14.0f, 3.0f);
    float restaurant = RectMask(x, z, 17.0f, -16.0f, 13.5f, 12.5f, 3.0f);
    float meadow = EllipseMask(x, z, -16.5f, 14.0f, 14.0f, 11.0f, 0.28f);

    float flatHeight = -3.82f + 0.035f * sinf(x * 0.4f) * cosf(z * 0.35f);
    float flatMask = fmaxf(homes, restaurant);
    h = h * (1.0f - flatMask) + flatHeight * flatMask;

    // The coral meadow is a gently raised grassy plateau, not a flat patch.
    float meadowHeight = flatHeight + 1.05f
        + 0.07f * sinf(x * 0.24f) * cosf(z * 0.28f);
    h = h * (1.0f - meadow) + meadowHeight * meadow;

    // Smoothly lower the seabed to form the harbor basin.
    float harborBasin = EllipseMask(x, z, 18.5f, 15.5f, 13.6f, 10.5f, 0.26f);
    h -= 3.0f * harborBasin;

    // A few broad, low sandy rises add visible terrain inside the island.
    // They stay away from the four districts and from the two main roads.
    float horizontalRoad = RectMask(x, z, 0.0f, 0.0f, 42.0f, 2.5f, 2.0f);
    float verticalRoad = RectMask(x, z, 0.0f, 0.0f, 2.5f, 34.0f, 2.0f);
    float roads = fmaxf(horizontalRoad, verticalRoad);
    float protectedAreas = fmaxf(fmaxf(homes, restaurant), fmaxf(meadow, harborBasin));
    float openSand = 1.0f - fmaxf(protectedAreas, roads);

    float innerDunes =
        2.15f * GaussianHill(x, z, -4.0f, 28.5f, 8.0f, 6.5f) +
        1.85f * GaussianHill(x, z, 32.0f, -29.0f, 7.0f, 7.0f) +
        1.65f * GaussianHill(x, z, -35.0f, 15.0f, 6.0f, 8.0f);

    h += innerDunes * openSand;

    return h;
}

void SetTerrainColor(float x, float z)
{
    float variation = 0.018f * sinf(x * 0.85f) * cosf(z * 0.71f);
    float rise = Clamp((TerrainHeight(x, z) + 3.9f) / 2.7f, 0.0f, 1.0f);
    float sandR = 0.76f + variation + 0.045f * rise;
    float sandG = 0.65f + variation + 0.035f * rise;
    float sandB = 0.44f + 0.018f * rise;

    // Blend the grass meadow softly into the surrounding sand.
    float meadow = EllipseMask(x, z, -16.5f, 14.0f, 14.0f, 11.0f, 0.28f);
    float greenR = 0.27f + 0.025f * sinf(x * 0.4f);
    float greenG = 0.43f + 0.025f * cosf(z * 0.35f);
    float greenB = 0.22f;

    glColor3f(
        sandR * (1.0f - meadow) + greenR * meadow,
        sandG * (1.0f - meadow) + greenG * meadow,
        sandB * (1.0f - meadow) + greenB * meadow
    );
}

void DrawWaterBackdrop()
{
    glDisable(GL_FOG);
    glDisable(GL_DEPTH_TEST);
    glDisable(GL_CULL_FACE);

    const float radius = 125.0f;
    const int stacks = 16;
    const int slices = 32;

    for (int i = 0; i < stacks; ++i)
    {
        float lat1 = -PI * 0.5f + PI * (float)i / (float)stacks;
        float lat2 = -PI * 0.5f + PI * (float)(i + 1) / (float)stacks;

        glBegin(GL_QUAD_STRIP);
        for (int j = 0; j <= slices; ++j)
        {
            float lon = 2.0f * PI * (float)j / (float)slices;
            float y1 = sinf(lat1);
            float y2 = sinf(lat2);
            float c1 = Clamp((y1 + 1.0f) * 0.5f, 0.0f, 1.0f);
            float c2 = Clamp((y2 + 1.0f) * 0.5f, 0.0f, 1.0f);

            glColor3f(0.015f + 0.035f * c1, 0.055f + 0.42f * c1, 0.13f + 0.48f * c1);
            glVertex3f(radius * cosf(lat1) * cosf(lon), radius * y1, radius * cosf(lat1) * sinf(lon));

            glColor3f(0.015f + 0.035f * c2, 0.055f + 0.42f * c2, 0.13f + 0.48f * c2);
            glVertex3f(radius * cosf(lat2) * cosf(lon), radius * y2, radius * cosf(lat2) * sinf(lon));
        }
        glEnd();
    }

    glEnable(GL_DEPTH_TEST);
}

void DrawWaterSurface()
{
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glDepthMask(GL_FALSE);
    glDisable(GL_CULL_FACE);

    const float extent = 100.0f;
    const int divisions = 14;
    const float step = (extent * 2.0f) / divisions;

    glBegin(GL_QUADS);
    for (int i = 0; i < divisions; ++i)
    {
        for (int j = 0; j < divisions; ++j)
        {
            float x1 = -extent + i * step;
            float x2 = x1 + step;
            float z1 = -extent + j * step;
            float z2 = z1 + step;

            float wave1 = WATER_SURFACE_Y + 0.10f * sinf(x1 * 0.16f + animationTime * 0.7f) * cosf(z1 * 0.14f);
            float wave2 = WATER_SURFACE_Y + 0.10f * sinf(x2 * 0.16f + animationTime * 0.7f) * cosf(z1 * 0.14f);
            float wave3 = WATER_SURFACE_Y + 0.10f * sinf(x2 * 0.16f + animationTime * 0.7f) * cosf(z2 * 0.14f);
            float wave4 = WATER_SURFACE_Y + 0.10f * sinf(x1 * 0.16f + animationTime * 0.7f) * cosf(z2 * 0.14f);

            float alpha = 0.08f + 0.035f * (0.5f + 0.5f * sinf((x1 + z1) * 0.08f));
            glColor4f(0.12f, 0.66f, 0.82f, alpha);
            glVertex3f(x1, wave1, z1);
            glVertex3f(x2, wave2, z1);
            glVertex3f(x2, wave3, z2);
            glVertex3f(x1, wave4, z2);
        }
    }
    glEnd();

    glDepthMask(GL_TRUE);
    glDisable(GL_BLEND);
}

float SurroundingRidgeFactor(float angle, float distance)
{
    const float ridgeAngles[7] = { 0.30f, 1.12f, 2.02f, 2.92f, 3.82f, 4.72f, 5.62f };
    const float ridgeStrength[7] = { 0.88f, 0.72f, 0.95f, 0.78f, 0.90f, 0.70f, 0.84f };
    float ridge = 0.0f;

    for (int i = 0; i < 7; ++i)
    {
        float difference = fabsf(angle - ridgeAngles[i]);
        if (difference > PI) difference = 2.0f * PI - difference;
        float angular = expf(-(difference * difference) / (0.34f * 0.34f));
        ridge = fmaxf(ridge, angular * ridgeStrength[i]);
    }

    float radial = expf(-((distance - 39.0f) * (distance - 39.0f)) / (19.0f * 19.0f));
    return ridge * radial;
}

void SurroundingTerrainPoint(float distance, float angle, float& x, float& z)
{
    float edgeX, edgeZ;
    IslandPoint(1.0f, angle, edgeX, edgeZ);

    // Match the outer bottom edge of the island sides, then continue outward.
    x = edgeX + cosf(angle) * (2.4f + distance);
    z = edgeZ + sinf(angle) * (2.4f + distance);
}

float SurroundingTerrainHeight(float distance, float angle)
{
    float transition = SmoothStep(0.0f, 13.0f, distance);
    float base = -16.5f * (1.0f - transition) - 25.0f * transition;
    float ridges = SurroundingRidgeFactor(angle, distance);
    float smallerRidges = 0.7f * (0.5f + 0.5f * sinf(angle * 5.0f + 0.8f))
        * expf(-((distance - 53.0f) * (distance - 53.0f)) / (15.0f * 15.0f));
    return base + 12.0f * ridges + 1.0f * smallerRidges;
}

void SetSurroundingTerrainColor(float y, float angle, float distance)
{
    float elevation = Clamp((y + 25.0f) / 12.0f, 0.0f, 1.0f);
    float distanceBlend = SmoothStep(0.0f, 16.0f, distance);
    float variation = 0.015f * sinf(angle * 17.0f + distance * 0.18f) * distanceBlend;

    float red = 0.20f + 0.19f * elevation * distanceBlend + variation;
    float green = 0.24f + 0.17f * elevation * distanceBlend + variation;
    float blue = 0.25f + 0.10f * elevation * distanceBlend;
    glColor3f(red, green, blue);
}

void DrawSurroundingTerrain()
{
    // Wide undersea ridges surround the island and connect directly to its rocky base.
    glDisable(GL_FOG);
    const int rings = 32;
    const int segments = 128;
    const float maxDistance = 78.0f;

    glBegin(GL_QUADS);
    for (int ring = 0; ring < rings; ++ring)
    {
        float d0 = maxDistance * (float)ring / (float)rings;
        float d1 = maxDistance * (float)(ring + 1) / (float)rings;

        for (int seg = 0; seg < segments; ++seg)
        {
            float a0 = 2.0f * PI * (float)seg / (float)segments;
            float a1 = 2.0f * PI * (float)(seg + 1) / (float)segments;

            float x00, z00, x10, z10, x11, z11, x01, z01;
            SurroundingTerrainPoint(d0, a0, x00, z00);
            SurroundingTerrainPoint(d1, a0, x10, z10);
            SurroundingTerrainPoint(d1, a1, x11, z11);
            SurroundingTerrainPoint(d0, a1, x01, z01);

            float y00 = SurroundingTerrainHeight(d0, a0);
            float y10 = SurroundingTerrainHeight(d1, a0);
            float y11 = SurroundingTerrainHeight(d1, a1);
            float y01 = SurroundingTerrainHeight(d0, a1);

            SetSurroundingTerrainColor((y00 + y10 + y11 + y01) * 0.25f,
                (a0 + a1) * 0.5f, (d0 + d1) * 0.5f);

            glVertex3f(x00, y00, z00);
            glVertex3f(x10, y10, z10);
            glVertex3f(x11, y11, z11);
            glVertex3f(x01, y01, z01);
        }
    }
    glEnd();
    glEnable(GL_FOG);
}

void DrawTerrainTop()
{
    const int rings = 38;
    const int segments = 112;

    glBegin(GL_QUADS);
    for (int ring = 0; ring < rings; ++ring)
    {
        float t0 = (float)ring / (float)rings;
        float t1 = (float)(ring + 1) / (float)rings;

        for (int seg = 0; seg < segments; ++seg)
        {
            float a0 = 2.0f * PI * (float)seg / (float)segments;
            float a1 = 2.0f * PI * (float)(seg + 1) / (float)segments;
            float xm, zm;
            IslandPoint((t0 + t1) * 0.5f, (a0 + a1) * 0.5f, xm, zm);

            if (sandTexture != 0)
                glColor3f(1.0f, 1.0f, 1.0f);
            else
                SetTerrainColor(xm, zm);

            float x1, z1, x2, z2, x3, z3, x4, z4;
            IslandPoint(t0, a0, x1, z1);
            IslandPoint(t1, a0, x2, z2);
            IslandPoint(t1, a1, x3, z3);
            IslandPoint(t0, a1, x4, z4);

            glTexCoord2f((x1 + 42.0f) / 9.5f, (z1 + 37.0f) / 9.5f);
            glVertex3f(x1, TerrainHeight(x1, z1), z1);
            glTexCoord2f((x2 + 42.0f) / 9.5f, (z2 + 37.0f) / 9.5f);
            glVertex3f(x2, TerrainHeight(x2, z2), z2);
            glTexCoord2f((x3 + 42.0f) / 9.5f, (z3 + 37.0f) / 9.5f);
            glVertex3f(x3, TerrainHeight(x3, z3), z3);
            glTexCoord2f((x4 + 42.0f) / 9.5f, (z4 + 37.0f) / 9.5f);
            glVertex3f(x4, TerrainHeight(x4, z4), z4);
        }
    }
    glEnd();
}

void DrawTerrainSides()
{
    const int segments = 112;
    const float bottomY = -16.5f;

    for (int band = 0; band < 3; ++band)
    {
        float f0 = (float)band / 3.0f;
        float f1 = (float)(band + 1) / 3.0f;

        if (band == 0) glColor3f(0.43f, 0.36f, 0.27f);
        if (band == 1) glColor3f(0.31f, 0.29f, 0.25f);
        if (band == 2) glColor3f(0.20f, 0.24f, 0.25f);

        glBegin(GL_QUADS);
        for (int seg = 0; seg < segments; ++seg)
        {
            float a0 = 2.0f * PI * (float)seg / (float)segments;
            float a1 = 2.0f * PI * (float)(seg + 1) / (float)segments;
            float tx0, tz0, tx1, tz1;
            IslandPoint(1.0f, a0, tx0, tz0);
            IslandPoint(1.0f, a1, tx1, tz1);
            float topY0 = TerrainHeight(tx0, tz0);
            float topY1 = TerrainHeight(tx1, tz1);

            float expand0 = 2.4f * f0;
            float expand1 = 2.4f * f1;
            float bottomX0 = tx0 + cosf(a0) * expand0;
            float bottomZ0 = tz0 + sinf(a0) * expand0;
            float bottomX1 = tx1 + cosf(a1) * expand0;
            float bottomZ1 = tz1 + sinf(a1) * expand0;
            float lowerX0 = tx0 + cosf(a0) * expand1;
            float lowerZ0 = tz0 + sinf(a0) * expand1;
            float lowerX1 = tx1 + cosf(a1) * expand1;
            float lowerZ1 = tz1 + sinf(a1) * expand1;

            float yTop0 = topY0 + (bottomY - topY0) * f0;
            float yTop1 = topY1 + (bottomY - topY1) * f0;
            float yBottom0 = topY0 + (bottomY - topY0) * f1;
            float yBottom1 = topY1 + (bottomY - topY1) * f1;

            glVertex3f(bottomX0, yTop0, bottomZ0);
            glVertex3f(bottomX1, yTop1, bottomZ1);
            glVertex3f(lowerX1, yBottom1, lowerZ1);
            glVertex3f(lowerX0, yBottom0, lowerZ0);
        }
        glEnd();
    }
}

void DrawBox(float x1, float y1, float z1, float x2, float y2, float z2,
    float r, float g, float b)
{
    glColor3f(r, g, b);
    glBegin(GL_QUADS);

    glVertex3f(x1, y2, z1); glVertex3f(x2, y2, z1); glVertex3f(x2, y2, z2); glVertex3f(x1, y2, z2);
    glVertex3f(x1, y1, z2); glVertex3f(x2, y1, z2); glVertex3f(x2, y2, z2); glVertex3f(x1, y2, z2);
    glVertex3f(x1, y1, z1); glVertex3f(x1, y2, z1); glVertex3f(x2, y2, z1); glVertex3f(x2, y1, z1);
    glVertex3f(x1, y1, z1); glVertex3f(x1, y1, z2); glVertex3f(x1, y2, z2); glVertex3f(x1, y2, z1);
    glVertex3f(x2, y1, z1); glVertex3f(x2, y2, z1); glVertex3f(x2, y2, z2); glVertex3f(x2, y1, z2);
    glVertex3f(x1, y1, z1); glVertex3f(x2, y1, z1); glVertex3f(x2, y1, z2); glVertex3f(x1, y1, z2);

    glEnd();
}

void DrawSphere(float x, float y, float z, float sx, float sy, float sz,
    float r, float g, float b, int slices = 12, int stacks = 8)
{
    glPushMatrix();
    glTranslatef(x, y, z);
    glScalef(sx, sy, sz);
    glColor3f(r, g, b);

    for (int i = 0; i < stacks; ++i)
    {
        float lat1 = -PI * 0.5f + PI * (float)i / (float)stacks;
        float lat2 = -PI * 0.5f + PI * (float)(i + 1) / (float)stacks;
        glBegin(GL_QUAD_STRIP);
        for (int j = 0; j <= slices; ++j)
        {
            float lon = 2.0f * PI * (float)j / (float)slices;
            glVertex3f(cosf(lat1) * cosf(lon), sinf(lat1), cosf(lat1) * sinf(lon));
            glVertex3f(cosf(lat2) * cosf(lon), sinf(lat2), cosf(lat2) * sinf(lon));
        }
        glEnd();
    }
    glPopMatrix();
}

void DrawCylinder(float x, float y, float z, float radius, float height,
    float r, float g, float b, int sides = 10)
{
    glPushMatrix();
    glTranslatef(x, y, z);
    glColor3f(r, g, b);

    glBegin(GL_QUAD_STRIP);
    for (int i = 0; i <= sides; ++i)
    {
        float a = 2.0f * PI * (float)i / (float)sides;
        float px = cosf(a) * radius;
        float pz = sinf(a) * radius;
        glVertex3f(px, 0.0f, pz);
        glVertex3f(px, height, pz);
    }
    glEnd();

    glBegin(GL_TRIANGLE_FAN);
    glVertex3f(0.0f, height, 0.0f);
    for (int i = 0; i <= sides; ++i)
    {
        float a = 2.0f * PI * (float)i / (float)sides;
        glVertex3f(cosf(a) * radius, height, sinf(a) * radius);
    }
    glEnd();

    glPopMatrix();
}

void DrawRoad(float x1, float z1, float x2, float z2, float width)
{
    float dx = x2 - x1;
    float dz = z2 - z1;
    float len = sqrtf(dx * dx + dz * dz);
    if (len < 0.001f) return;

    float px = -dz / len * width * 0.5f;
    float pz = dx / len * width * 0.5f;

    if (asphaltTexture != 0)
        glColor3f(1.0f, 1.0f, 1.0f);
    else
        glColor3f(0.28f, 0.31f, 0.34f);

    // Use enough points to follow the terrain smoothly. The old coarse strip
    // allowed tiny patches of the sand mesh to show through the asphalt.
    const int roadSteps = 120;
    const float roadLift = 0.28f;

    glEnable(GL_POLYGON_OFFSET_FILL);
    glPolygonOffset(-1.0f, -1.0f);

    glBegin(GL_QUAD_STRIP);
    for (int i = 0; i <= roadSteps; ++i)
    {
        float t = (float)i / (float)roadSteps;
        float x = x1 + dx * t;
        float z = z1 + dz * t;
        float leftX = x + px;
        float leftZ = z + pz;
        float rightX = x - px;
        float rightZ = z - pz;
        float u = (len * t) / width;

        glTexCoord2f(u, 0.0f);
        glVertex3f(leftX, TerrainHeight(leftX, leftZ) + roadLift, leftZ);
        glTexCoord2f(u, 1.0f);
        glVertex3f(rightX, TerrainHeight(rightX, rightZ) + roadLift, rightZ);
    }
    glEnd();

    glDisable(GL_POLYGON_OFFSET_FILL);
}

void DrawMainPaths()
{
    // Two straight main roads meet at the center of the island.
    DrawRoad(-35.0f, 0.0f, 35.0f, 0.0f, 3.2f);
    DrawRoad(0.0f, -31.0f, 0.0f, 31.0f, 3.2f);
}

void DrawHomePlots()
{
    const float plots[3][3] = {
        {-31.0f, -10.0f, 3.2f},
        {-21.0f, -10.0f, 3.2f},
        {-11.0f, -10.0f, 3.2f}
    };

    for (int i = 0; i < 3; ++i)
    {
        float x = plots[i][0];
        float z = plots[i][1];
        float radius = plots[i][2];
        float y = TerrainHeight(x, z) + 0.04f;

        if (sandTexture != 0)
            glColor3f(1.0f, 1.0f, 1.0f);
        else
            glColor3f(0.86f, 0.75f, 0.55f);
        glBegin(GL_TRIANGLE_FAN);
        glTexCoord2f((x + 42.0f) / 9.5f, (z + 37.0f) / 9.5f);
        glVertex3f(x, y, z);
        for (int j = 0; j <= 28; ++j)
        {
            float a = 2.0f * PI * (float)j / 28.0f;
            float px = x + cosf(a) * radius;
            float pz = z + sinf(a) * radius;
            glTexCoord2f((px + 42.0f) / 9.5f, (pz + 37.0f) / 9.5f);
            glVertex3f(px, y, pz);
        }
        glEnd();

        glColor3f(0.58f, 0.43f, 0.27f);
        glLineWidth(2.0f);
        glBegin(GL_LINE_LOOP);
        for (int j = 0; j < 28; ++j)
        {
            float a = 2.0f * PI * (float)j / 28.0f;
            glVertex3f(x + cosf(a) * radius, y + 0.025f, z + sinf(a) * radius);
        }
        glEnd();
    }
}

void DrawRestaurantPlaza()
{
    float cx = 17.0f;
    float cz = -16.0f;
    float y = TerrainHeight(cx, cz) + 0.05f;
    const int segments = 40;

    if (sandTexture != 0)
        glColor3f(1.0f, 1.0f, 1.0f);
    else
        glColor3f(0.75f, 0.62f, 0.44f);
    glBegin(GL_TRIANGLE_FAN);
    glTexCoord2f((cx + 42.0f) / 9.5f, (cz + 37.0f) / 9.5f);
    glVertex3f(cx, y, cz);
    for (int i = 0; i <= segments; ++i)
    {
        float a = 2.0f * PI * (float)i / (float)segments;
        float px = cx + cosf(a) * 8.5f;
        float pz = cz + sinf(a) * 7.8f;
        glTexCoord2f((px + 42.0f) / 9.5f, (pz + 37.0f) / 9.5f);
        glVertex3f(px, y, pz);
    }
    glEnd();

    glColor3f(0.57f, 0.43f, 0.29f);
    glLineWidth(2.0f);
    glBegin(GL_LINE_LOOP);
    for (int i = 0; i < segments; ++i)
    {
        float a = 2.0f * PI * (float)i / (float)segments;
        glVertex3f(cx + cosf(a) * 8.5f, y + 0.03f, cz + sinf(a) * 7.8f);
    }
    glEnd();
}

void DrawRock(float x, float z, float sx, float sy, float sz, float shade)
{
    float y = TerrainHeight(x, z) + sy * 0.42f;
    DrawSphere(x, y, z, sx, sy, sz,
        0.28f + shade * 0.16f,
        0.27f + shade * 0.13f,
        0.24f + shade * 0.10f, 10, 7);
}


void DrawIslandRocks()
{
    // Eight scattered rocks placed in open sand, away from the four districts.
    DrawRock(-34.0f, 0.0f, 1.35f, 0.95f, 1.20f, 0.22f);
    DrawRock(34.0f, 0.0f, 1.45f, 1.00f, 1.25f, 0.28f);
    DrawRock(-6.0f, 29.0f, 1.20f, 0.82f, 1.05f, 0.20f);
    DrawRock(8.0f, 29.0f, 1.35f, 0.90f, 1.15f, 0.24f);
    DrawRock(-6.0f, -29.0f, 1.30f, 0.92f, 1.10f, 0.26f);
    DrawRock(6.0f, -31.0f, 1.20f, 0.84f, 1.00f, 0.18f);
    DrawRock(-3.0f, 10.0f, 1.10f, 0.78f, 0.95f, 0.24f);
    DrawRock(-4.0f, -25.5f, 1.20f, 0.86f, 1.05f, 0.22f);
}

void DrawGrassTuft(float x, float z, float scale)
{
    float y = TerrainHeight(x, z) + 0.29f;
    float sway = 0.10f * sinf(animationTime * 1.8f + x * 0.7f + z);

    glColor3f(0.10f, 0.43f, 0.19f);
    glVertex3f(x, y, z);
    glVertex3f(x - 0.20f * scale, y + 0.75f * scale, z + sway);
    glVertex3f(x + 0.06f * scale, y + 0.18f * scale, z + 0.04f);

    glColor3f(0.18f, 0.58f, 0.24f);
    glVertex3f(x, y, z);
    glVertex3f(x + 0.27f * scale, y + 0.95f * scale, z - sway);
    glVertex3f(x + 0.08f * scale, y + 0.16f * scale, z - 0.04f);

    glColor3f(0.25f, 0.66f, 0.29f);
    glVertex3f(x, y, z);
    glVertex3f(x - 0.03f * scale, y + 0.82f * scale, z - 0.24f * scale);
    glVertex3f(x - 0.06f * scale, y + 0.15f * scale, z);
}

void DrawSeaweed(float x, float z, float height, float r, float g, float b)
{
    float y = TerrainHeight(x, z) + 0.27f;
    float bend = 0.22f * sinf(animationTime * 1.4f + x + z);

    glLineWidth(5.0f);
    glColor3f(r, g, b);
    glBegin(GL_LINE_STRIP);
    glVertex3f(x, y, z);
    glVertex3f(x + bend * 0.25f, y + height * 0.35f, z);
    glVertex3f(x + bend * 0.65f, y + height * 0.70f, z + 0.05f);
    glVertex3f(x + bend, y + height, z + 0.08f);
    glEnd();
}


void DrawGrassMeadowGround()
{
    const float cx = -16.5f;
    const float cz = 14.0f;
    const float rx = 14.0f;
    const float rz = 11.0f;
    const float surfaceLift = 0.18f;
    const int rings = 34;
    const int segments = 128;

    const bool hasGrassTexture = (grassTexture != 0);

    // The grass surface follows the actual raised terrain at every vertex.
    // This prevents the sand mesh from showing through the middle of the mound.
    glDisable(GL_FOG);
    glDisable(GL_LIGHTING);
    glDisable(GL_BLEND);
    glEnable(GL_DEPTH_TEST);
    glDepthMask(GL_TRUE);
    glEnable(GL_TEXTURE_2D);

    if (hasGrassTexture)
    {
        glBindTexture(GL_TEXTURE_2D, grassTexture);
        glTexEnvi(GL_TEXTURE_ENV, GL_TEXTURE_ENV_MODE, GL_REPLACE);
        glColor3f(1.0f, 1.0f, 1.0f);
    }
    else
    {
        glDisable(GL_TEXTURE_2D);
        glColor3f(0.24f, 0.56f, 0.20f);
    }

    for (int ring = 0; ring < rings; ++ring)
    {
        float t0 = (float)ring / (float)rings;
        float t1 = (float)(ring + 1) / (float)rings;

        glBegin(GL_QUAD_STRIP);
        for (int i = 0; i <= segments; ++i)
        {
            float a = 2.0f * PI * (float)i / (float)segments;
            float ca = cosf(a);
            float sa = sinf(a);

            float x0 = cx + rx * t0 * ca;
            float z0 = cz + rz * t0 * sa;
            float x1 = cx + rx * t1 * ca;
            float z1 = cz + rz * t1 * sa;

            float y0 = TerrainHeight(x0, z0) + surfaceLift;
            float y1 = TerrainHeight(x1, z1) + surfaceLift;

            if (hasGrassTexture)
            {
                // About three texture repeats across the full meadow.
                glTexCoord2f((x0 - (cx - rx)) / 9.0f,
                    (z0 - (cz - rz)) / 9.0f);
            }
            glVertex3f(x0, y0, z0);

            if (hasGrassTexture)
            {
                glTexCoord2f((x1 - (cx - rx)) / 9.0f,
                    (z1 - (cz - rz)) / 9.0f);
            }
            glVertex3f(x1, y1, z1);
        }
        glEnd();
    }

    glBindTexture(GL_TEXTURE_2D, 0);
    glDisable(GL_TEXTURE_2D);
    glTexEnvi(GL_TEXTURE_ENV, GL_TEXTURE_ENV_MODE, GL_MODULATE);
    glEnable(GL_FOG);
}

void DrawCoralMeadow()
{
    // The meadow is larger and sits on a raised natural grassy plateau.
    // No outline is drawn; the raised slope blends directly into the surrounding sand.
    glBegin(GL_TRIANGLES);
    for (int ix = 0; ix < 29; ++ix)
    {
        for (int iz = 0; iz < 23; ++iz)
        {
            float x = -32.5f + ix * 1.12f + 0.10f * sinf((float)iz * 2.1f + ix);
            float z = 1.6f + iz * 1.12f + 0.10f * cosf((float)ix * 1.7f + iz);
            float dx = (x + 16.5f) / 13.9f;
            float dz = (z - 14.0f) / 10.9f;
            if (dx * dx + dz * dz < 0.90f)
                DrawGrassTuft(x, z, 0.62f + 0.38f * (0.5f + 0.5f * sinf(x * z)));
        }
    }
    glEnd();

    DrawSeaweed(-28.0f, 13.0f, 1.9f, 0.08f, 0.38f, 0.18f);
    DrawSeaweed(-22.0f, 22.0f, 2.1f, 0.08f, 0.45f, 0.20f);
    DrawSeaweed(-7.0f, 19.0f, 1.9f, 0.08f, 0.42f, 0.18f);
    DrawSeaweed(-7.0f, 9.0f, 1.7f, 0.10f, 0.48f, 0.22f);
}

void DrawHomeAreaDetails()
{
    DrawHomePlots();
}

void DrawRestaurantAreaDetails()
{
    DrawRestaurantPlaza();
}

void DrawHarborWaterSurface()
{
    const float cx = 18.5f;
    const float cz = 15.5f;
    const float rx = 12.8f;
    const float rz = 9.6f;
    const float waterY = -4.48f;
    const int segments = 72;

    glDisable(GL_FOG);
    // Deep blue basin under the surface.
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glDepthMask(GL_FALSE);

    glBegin(GL_TRIANGLE_FAN);
    glColor4f(0.015f, 0.13f, 0.25f, 0.98f);
    glVertex3f(cx, waterY - 0.07f, cz);
    for (int i = 0; i <= segments; ++i)
    {
        float a = 2.0f * PI * (float)i / (float)segments;
        float wave = 0.035f * sinf(a * 5.0f + animationTime * 1.0f)
            + 0.018f * cosf(a * 3.0f - animationTime * 0.7f);
        glColor4f(0.025f, 0.34f, 0.52f, 0.96f);
        glVertex3f(cx + rx * 0.985f * cosf(a), waterY + wave, cz + rz * 0.985f * sinf(a));
    }
    glEnd();

    // Transparent turquoise layer gives the water depth and a soft moving sheen.
    glColor4f(0.18f, 0.70f, 0.82f, 0.20f);
    glBegin(GL_TRIANGLE_FAN);
    glVertex3f(cx - 0.7f, waterY + 0.045f, cz + 0.3f);
    for (int i = 0; i <= segments; ++i)
    {
        float a = 2.0f * PI * (float)i / (float)segments;
        float wave = 0.028f * sinf(a * 4.0f + animationTime * 1.25f);
        glVertex3f(cx - 0.7f + rx * 0.88f * cosf(a),
            waterY + 0.045f + wave,
            cz + 0.3f + rz * 0.86f * sinf(a));
    }
    glEnd();

    glDepthMask(GL_TRUE);
    glDisable(GL_BLEND);
    glEnable(GL_FOG);
}

void DrawDock()
{
    const float dockY = -4.12f;
    const float startX = 7.0f;
    const float centerZ = 15.5f;
    const float width = 2.6f;

    // A short wooden entry ramp joins the sandy shore to the pier.
    for (int i = 0; i < 4; ++i)
    {
        float x = 4.1f + i * 0.78f;
        float y = -3.88f - i * 0.055f;
        DrawBox(x, y - 0.08f, centerZ - width * 0.5f,
            x + 0.74f, y + 0.05f, centerZ + width * 0.5f,
            0.50f, 0.31f, 0.16f);
    }

    const float endX = 26.0f;

    DrawBox(startX, dockY - 0.28f, centerZ - width * 0.5f,
        endX, dockY - 0.10f, centerZ - width * 0.5f + 0.28f, 0.30f, 0.18f, 0.09f);
    DrawBox(startX, dockY - 0.28f, centerZ + width * 0.5f - 0.28f,
        endX, dockY - 0.10f, centerZ + width * 0.5f, 0.30f, 0.18f, 0.09f);

    // Planks extend farther into the enlarged harbor pool.
    for (int i = 0; i < 24; ++i)
    {
        float x = startX + i * 0.80f;
        float variation = 0.018f * (float)(i % 3);
        DrawBox(x, dockY - 0.10f, centerZ - width * 0.5f,
            x + 0.74f, dockY + 0.04f, centerZ + width * 0.5f,
            0.48f + variation, 0.29f + variation, 0.14f);
    }

    // Support piles under the longer pier.
    for (int i = 0; i <= 6; ++i)
    {
        float x = startX + 1.4f + i * 2.75f;
        DrawCylinder(x, -7.3f, centerZ - 1.05f, 0.16f, 3.25f, 0.27f, 0.16f, 0.08f, 8);
        DrawCylinder(x, -7.3f, centerZ + 1.05f, 0.16f, 3.25f, 0.27f, 0.16f, 0.08f, 8);
    }

    for (int i = 0; i < 4; ++i)
    {
        float x = startX + 1.4f + i * 5.0f;
        DrawCylinder(x, dockY + 0.04f, centerZ - 1.12f, 0.13f, 0.78f, 0.38f, 0.23f, 0.11f, 8);
        DrawCylinder(x, dockY + 0.04f, centerZ + 1.12f, 0.13f, 0.78f, 0.38f, 0.23f, 0.11f, 8);
    }
}

void DrawBoat(float x, float z, float scale, float phase)
{
    float bob = 0.10f * sinf(animationTime * 1.7f + phase);
    float y = -3.55f + bob;

    glPushMatrix();
    glTranslatef(x, y, z);
    glScalef(scale, scale, scale);

    // Hull: long rectangular top with tapered ends and a lower keel.
    glColor3f(0.34f, 0.18f, 0.10f);
    glBegin(GL_QUADS);
    glVertex3f(-2.6f, 0.0f, -0.85f); glVertex3f(2.1f, 0.0f, -0.85f); glVertex3f(1.55f, -0.75f, -0.55f); glVertex3f(-2.0f, -0.75f, -0.55f);
    glVertex3f(-2.6f, 0.0f, 0.85f); glVertex3f(-2.0f, -0.75f, 0.55f); glVertex3f(1.55f, -0.75f, 0.55f); glVertex3f(2.1f, 0.0f, 0.85f);
    glVertex3f(-2.6f, 0.0f, -0.85f); glVertex3f(-2.0f, -0.75f, -0.55f); glVertex3f(-2.0f, -0.75f, 0.55f); glVertex3f(-2.6f, 0.0f, 0.85f);
    glVertex3f(2.1f, 0.0f, -0.85f); glVertex3f(2.1f, 0.0f, 0.85f); glVertex3f(1.55f, -0.75f, 0.55f); glVertex3f(1.55f, -0.75f, -0.55f);
    glEnd();

    glColor3f(0.66f, 0.43f, 0.22f);
    glBegin(GL_QUADS);
    glVertex3f(-2.6f, 0.0f, -0.85f); glVertex3f(2.1f, 0.0f, -0.85f); glVertex3f(2.1f, 0.0f, 0.85f); glVertex3f(-2.6f, 0.0f, 0.85f);
    glEnd();

    // Small cabin.
    DrawBox(-0.65f, 0.0f, -0.55f, 0.85f, 0.95f, 0.55f, 0.82f, 0.72f, 0.47f);
    DrawBox(-0.42f, 0.35f, -0.565f, 0.20f, 0.70f, -0.57f, 0.18f, 0.55f, 0.70f);
    DrawBox(0.35f, 0.35f, -0.565f, 0.72f, 0.70f, -0.57f, 0.18f, 0.55f, 0.70f);

    glPopMatrix();
}

void DrawHarborArea()
{
    DrawHarborWaterSurface();

    DrawBoat(17.0f, 10.8f, 0.62f, 0.0f);
    DrawBoat(25.0f, 19.0f, 0.48f, 2.0f);
}

void DrawRocketPlatform()
{
    float x = 0.0f;
    float z = 0.0f;
    float y = TerrainHeight(x, z);

    DrawCylinder(x, y, z, 3.2f, 0.45f, 0.42f, 0.44f, 0.43f, 32);
    DrawCylinder(x, y + 0.45f, z, 2.7f, 0.12f, 0.63f, 0.64f, 0.58f, 32);

    glColor3f(0.24f, 0.25f, 0.24f);
    glBegin(GL_LINE_LOOP);
    for (int i = 0; i < 32; ++i)
    {
        float a = 2.0f * PI * (float)i / 32.0f;
        glVertex3f(x + cosf(a) * 2.35f, y + 0.60f, z + sinf(a) * 2.35f);
    }
    glEnd();
}


void DrawLightRay(float x, float z, float width, float phase)
{
    float sway = 0.45f * sinf(animationTime * 0.22f + phase);
    float top = WATER_SURFACE_Y - 1.0f;
    float bottom = -3.2f;

    glColor4f(0.48f, 0.83f, 0.92f, 0.075f);
    glBegin(GL_QUADS);
    glVertex3f(x - width, top, z);
    glVertex3f(x + width, top, z);
    glVertex3f(x + width * 2.3f + sway, bottom, z + 1.8f);
    glVertex3f(x - width * 1.8f + sway, bottom, z + 1.8f);
    glEnd();
}

void DrawUnderwaterRays()
{
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glDepthMask(GL_FALSE);

    DrawLightRay(-30.0f, -15.0f, 1.0f, 0.0f);
    DrawLightRay(-19.0f, -5.0f, 1.3f, 1.0f);
    DrawLightRay(-5.0f, -18.0f, 1.1f, 2.0f);
    DrawLightRay(9.0f, -9.0f, 1.4f, 3.0f);
    DrawLightRay(24.0f, -2.0f, 1.0f, 4.0f);
    DrawLightRay(33.0f, 15.0f, 1.2f, 5.0f);
    DrawLightRay(-28.0f, 16.0f, 1.4f, 6.0f);
    DrawLightRay(-8.0f, 25.0f, 1.0f, 7.0f);

    glDepthMask(GL_TRUE);
    glDisable(GL_BLEND);
}

void DrawBubble(float x, float y, float z, float radius)
{
    glColor4f(0.63f, 0.88f, 0.96f, 0.42f);

    glPushMatrix();
    glTranslatef(x, y, z);
    glScalef(radius, radius, radius);

    if (bubbleSphereList != 0)
        glCallList(bubbleSphereList);

    glPopMatrix();
}

void DrawBubbles()
{
    const float positions[12][4] = {
        {-34.0f, -1.0f, -12.0f, 0.28f}, {-27.0f, 2.0f, 8.0f, 0.22f},
        {-14.0f, 1.0f, 27.0f, 0.30f}, {-5.0f, 3.0f, -25.0f, 0.24f},
        {7.0f, 0.0f, -12.0f, 0.20f}, {17.0f, 2.0f, 5.0f, 0.27f},
        {28.0f, -0.5f, 29.0f, 0.24f}, {35.0f, 2.5f, -5.0f, 0.30f},
        {-38.0f, 3.0f, 25.0f, 0.23f}, {2.0f, 1.5f, 31.0f, 0.20f},
        {31.0f, 0.0f, -28.0f, 0.22f}, {-18.0f, 2.5f, -34.0f, 0.25f}
    };

    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

    for (int i = 0; i < 12; ++i)
    {
        float y = positions[i][1] + fmodf(animationTime * (0.65f + 0.08f * (i % 4)) + i * 2.8f, 13.0f);
        DrawBubble(positions[i][0], y, positions[i][2], positions[i][3]);
    }

    glDisable(GL_BLEND);
}

void DrawStaticWorldDirect()
{
    DrawSurroundingTerrain();
    DrawTerrainSides();
    DrawDock();
    DrawIslandRocks();
    DrawRocketPlatform();
}

void DrawSandGroundDirect()
{
    DrawTerrainTop();
    DrawHomeAreaDetails();
    DrawRestaurantAreaDetails();
}

void DrawGrassGroundDirect()
{
    DrawGrassMeadowGround();
}

void DrawRoadsDirect()
{
    DrawMainPaths();
}

void BuildSceneLists()
{
    waterBackdropList = glGenLists(1);
    if (waterBackdropList != 0)
    {
        glNewList(waterBackdropList, GL_COMPILE);
        DrawWaterBackdrop();
        glEndList();
    }

    staticWorldList = glGenLists(1);
    if (staticWorldList != 0)
    {
        glNewList(staticWorldList, GL_COMPILE);
        DrawStaticWorldDirect();
        glEndList();
    }

    sandGroundList = glGenLists(1);
    if (sandGroundList != 0)
    {
        glNewList(sandGroundList, GL_COMPILE);
        DrawSandGroundDirect();
        glEndList();
    }

    asphaltRoadList = glGenLists(1);
    if (asphaltRoadList != 0)
    {
        glNewList(asphaltRoadList, GL_COMPILE);
        DrawRoadsDirect();
        glEndList();
    }

    bubbleSphereList = glGenLists(1);
    if (bubbleSphereList != 0)
    {
        glNewList(bubbleSphereList, GL_COMPILE);
        const int stacks = 5;
        const int slices = 8;
        for (int i = 0; i < stacks; ++i)
        {
            float lat1 = -PI * 0.5f + PI * (float)i / (float)stacks;
            float lat2 = -PI * 0.5f + PI * (float)(i + 1) / (float)stacks;
            glBegin(GL_QUAD_STRIP);
            for (int j = 0; j <= slices; ++j)
            {
                float lon = 2.0f * PI * (float)j / (float)slices;
                glVertex3f(cosf(lat1) * cosf(lon), sinf(lat1), cosf(lat1) * sinf(lon));
                glVertex3f(cosf(lat2) * cosf(lon), sinf(lat2), cosf(lat2) * sinf(lon));
            }
            glEnd();
        }
        glEndList();
    }
}

void DrawEnvironment()
{
    DrawWaterSurface();

    glEnable(GL_TEXTURE_2D);
    if (sandTexture != 0)
        glBindTexture(GL_TEXTURE_2D, sandTexture);
    else
        glDisable(GL_TEXTURE_2D);

    if (sandGroundList != 0)
        glCallList(sandGroundList);
    else
        DrawSandGroundDirect();

    // Draw the meadow directly instead of from a display list. This guarantees
    // that the currently bound grass texture is applied to every meadow vertex.
    DrawGrassMeadowGround();

    if (staticWorldList != 0)
        glCallList(staticWorldList);
    else
        DrawStaticWorldDirect();

    if (asphaltTexture != 0)
    {
        glEnable(GL_TEXTURE_2D);
        glBindTexture(GL_TEXTURE_2D, asphaltTexture);
        if (asphaltRoadList != 0)
            glCallList(asphaltRoadList);
        else
            DrawRoadsDirect();
        glDisable(GL_TEXTURE_2D);
    }
    else
    {
        DrawRoadsDirect();
    }

    glDisable(GL_TEXTURE_2D);
    DrawCoralMeadow();
    DrawHarborArea();
    DrawUnderwaterRays();
    DrawBubbles();
}

void Camera()
{
    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();

    float pitch = cameraAngleX * PI / 180.0f;
    float yaw = cameraAngleY * PI / 180.0f;

    float eyeX = cameraTargetX + cameraDistance * sinf(yaw) * cosf(pitch);
    float eyeY = cameraTargetY + cameraDistance * sinf(pitch);
    float eyeZ = cameraTargetZ + cameraDistance * cosf(yaw) * cosf(pitch);

    gluLookAt(
        eyeX, eyeY, eyeZ,
        cameraTargetX, cameraTargetY, cameraTargetZ,
        0.0f, 1.0f, 0.0f
    );
}

void InitGL()
{
    glClearColor(0.015f, 0.07f, 0.15f, 1.0f);
    glEnable(GL_DEPTH_TEST);
    glDepthFunc(GL_LEQUAL);
    glShadeModel(GL_SMOOTH);
    glDisable(GL_LIGHTING);
    glDisable(GL_TEXTURE_2D);
    glEnable(GL_FOG);

    GLfloat fogColor[4] = { 0.025f, 0.16f, 0.25f, 1.0f };
    glFogi(GL_FOG_MODE, GL_EXP2);
    glFogfv(GL_FOG_COLOR, fogColor);
    glFogf(GL_FOG_DENSITY, 0.0060f);
    glHint(GL_FOG_HINT, GL_FASTEST);

    LoadWorldTextures();
    BuildSceneLists();
}

void ResizeGLScene(int width, int height)
{
    if (height == 0) height = 1;
    if (width == 0) width = 1;

    glViewport(0, 0, width, height);
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    gluPerspective(48.0f, (float)width / (float)height, 0.1f, 260.0f);
    glMatrixMode(GL_MODELVIEW);
}

void MoveCamera(float forward, float side)
{
    float yaw = cameraAngleY * PI / 180.0f;
    cameraTargetX += sinf(yaw) * forward + cosf(yaw) * side;
    cameraTargetZ += cosf(yaw) * forward - sinf(yaw) * side;
}

void ResetCamera()
{
    cameraAngleX = 38.0f;
    cameraAngleY = 0.0f;
    cameraDistance = 96.0f;
    cameraTargetX = 0.0f;
    cameraTargetY = -2.4f;
    cameraTargetZ = 0.0f;
}

void DrawScene()
{
    animationTime += 0.015f;

    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

    Camera();
    if (waterBackdropList != 0)
        glCallList(waterBackdropList);
    else
        DrawWaterBackdrop();

    glEnable(GL_DEPTH_TEST);
    glEnable(GL_FOG);
    DrawEnvironment();

    SwapBuffers(hDC);
}

LRESULT CALLBACK WndProc(HWND hwnd, UINT message, WPARAM wParam, LPARAM lParam)
{
    switch (message)
    {
    case WM_SIZE:
        ResizeGLScene(LOWORD(lParam), HIWORD(lParam));
        return 0;

    case WM_LBUTTONDOWN:
        mouseDragging = true;
        lastMouseX = LOWORD(lParam);
        lastMouseY = HIWORD(lParam);
        SetCapture(hwnd);
        return 0;

    case WM_LBUTTONUP:
        mouseDragging = false;
        ReleaseCapture();
        return 0;

    case WM_MOUSEMOVE:
        if (mouseDragging)
        {
            int x = LOWORD(lParam);
            int y = HIWORD(lParam);
            cameraAngleY += (x - lastMouseX) * 0.35f;
            cameraAngleX += (y - lastMouseY) * 0.35f;
            cameraAngleX = Clamp(cameraAngleX, 8.0f, 82.0f);
            lastMouseX = x;
            lastMouseY = y;
        }
        return 0;

    case WM_MOUSEWHEEL:
        cameraDistance -= (float)(short)HIWORD(wParam) / 120.0f * 3.0f;
        cameraDistance = Clamp(cameraDistance, 32.0f, 130.0f);
        return 0;

    case WM_KEYDOWN:
        if (wParam == VK_LEFT) cameraAngleY -= 4.0f;
        if (wParam == VK_RIGHT) cameraAngleY += 4.0f;
        if (wParam == VK_UP) cameraAngleX = Clamp(cameraAngleX - 3.0f, 8.0f, 82.0f);
        if (wParam == VK_DOWN) cameraAngleX = Clamp(cameraAngleX + 3.0f, 8.0f, 82.0f);
        if (wParam == 'W') MoveCamera(2.0f, 0.0f);
        if (wParam == 'S') MoveCamera(-2.0f, 0.0f);
        if (wParam == 'A') MoveCamera(0.0f, -2.0f);
        if (wParam == 'D') MoveCamera(0.0f, 2.0f);
        if (wParam == 'R') ResetCamera();
        if (wParam == VK_ADD || wParam == VK_OEM_PLUS) cameraDistance = Clamp(cameraDistance - 3.0f, 32.0f, 130.0f);
        if (wParam == VK_SUBTRACT || wParam == VK_OEM_MINUS) cameraDistance = Clamp(cameraDistance + 3.0f, 32.0f, 130.0f);
        if (wParam == VK_ESCAPE) PostQuitMessage(0);
        return 0;

    case WM_CLOSE:
        PostQuitMessage(0);
        return 0;
    }

    return DefWindowProc(hwnd, message, wParam, lParam);
}

int WINAPI WinMain(HINSTANCE hInstance, HINSTANCE, LPSTR, int nCmdShow)
{
    WNDCLASS wc = {};
    wc.style = CS_HREDRAW | CS_VREDRAW | CS_OWNDC;
    wc.lpfnWndProc = WndProc;
    wc.hInstance = hInstance;
    wc.hCursor = LoadCursor(NULL, IDC_ARROW);
    wc.lpszClassName = "BikiniBottomProjectWindow";

    if (!RegisterClass(&wc))
    {
        MessageBox(NULL, "Could not register the window class.", "OpenGL Error", MB_ICONERROR | MB_OK);
        return 0;
    }

    hWnd = CreateWindow(
        "BikiniBottomProjectWindow",
        "Bikini Bottom - Underwater Environment",
        WS_OVERLAPPEDWINDOW,
        80, 60, 1280, 850,
        NULL, NULL, hInstance, NULL
    );

    if (!hWnd)
    {
        MessageBox(NULL, "Could not create the OpenGL window.", "OpenGL Error", MB_ICONERROR | MB_OK);
        return 0;
    }

    hDC = GetDC(hWnd);

    PIXELFORMATDESCRIPTOR pfd = {};
    pfd.nSize = sizeof(PIXELFORMATDESCRIPTOR);
    pfd.nVersion = 1;
    pfd.dwFlags = PFD_DRAW_TO_WINDOW | PFD_SUPPORT_OPENGL | PFD_DOUBLEBUFFER;
    pfd.iPixelType = PFD_TYPE_RGBA;
    pfd.cColorBits = 32;
    pfd.cDepthBits = 24;
    pfd.iLayerType = PFD_MAIN_PLANE;

    int pixelFormat = ChoosePixelFormat(hDC, &pfd);
    if (pixelFormat == 0 || !SetPixelFormat(hDC, pixelFormat, &pfd))
    {
        MessageBox(NULL, "Could not set the pixel format.", "OpenGL Error", MB_ICONERROR | MB_OK);
        ReleaseDC(hWnd, hDC);
        DestroyWindow(hWnd);
        return 0;
    }

    hRC = wglCreateContext(hDC);
    if (!hRC || !wglMakeCurrent(hDC, hRC))
    {
        MessageBox(NULL, "Could not create the OpenGL rendering context.", "OpenGL Error", MB_ICONERROR | MB_OK);
        if (hRC) wglDeleteContext(hRC);
        ReleaseDC(hWnd, hDC);
        DestroyWindow(hWnd);
        return 0;
    }

    InitGL();
    RECT rect;
    GetClientRect(hWnd, &rect);
    ResizeGLScene(rect.right - rect.left, rect.bottom - rect.top);

    ShowWindow(hWnd, nCmdShow);
    UpdateWindow(hWnd);

    MSG msg = {};
    while (running)
    {
        if (PeekMessage(&msg, NULL, 0, 0, PM_REMOVE))
        {
            if (msg.message == WM_QUIT)
                running = false;
            else
            {
                TranslateMessage(&msg);
                DispatchMessage(&msg);
            }
        }
        else
        {
            DWORD frameStart = GetTickCount();
            DrawScene();
            DWORD frameTime = GetTickCount() - frameStart;
            if (frameTime < 16)
                Sleep(16 - frameTime);
        }
    }

    if (staticWorldList != 0) glDeleteLists(staticWorldList, 1);
    if (waterBackdropList != 0) glDeleteLists(waterBackdropList, 1);
    if (bubbleSphereList != 0) glDeleteLists(bubbleSphereList, 1);

    wglMakeCurrent(NULL, NULL);
    if (hRC) wglDeleteContext(hRC);
    if (hDC) ReleaseDC(hWnd, hDC);
    if (hWnd) DestroyWindow(hWnd);
    UnregisterClass("BikiniBottomProjectWindow", hInstance);

    return (int)msg.wParam;
}
