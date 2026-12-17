#include "stdafx.h"
#include "SkyDome.h"
#include "SkySystem.h"
#include "OGL330Context.h"
#include "ZzzOpenglUtil.h"

#include <vector>
#include <cstdio>
#include <cmath>

namespace
{
    struct DomeConfig
    {
        bool enabled = true;
        bool textureEnabled = true;
        float radius = 12000.0f;
        float textureStrength = 0.28f;
        float rotationSpeed = 0.0015f;
        float starSize = 1.55f;
        int segments = 48;
        int rings = 18;
    } cfg;

    GLuint skyTexture = 0;
    int loadedWorld = -9999;
    bool textureLoadAttempted = false;
    ULONGLONG nextConfigRead = 0;

    float Clamp(float v, float lo, float hi)
    {
        return v < lo ? lo : (v > hi ? hi : v);
    }

    float ReadFloat(const char* key, float def, float lo, float hi)
    {
        char fallback[32] = {};
        char text[64] = {};
        sprintf_s(fallback, "%.3f", def);
        GetPrivateProfileStringA("Sky", key, fallback, text, sizeof(text), ".\\config.ini");

        const float v = static_cast<float>(atof(text));
        if (!std::isfinite(v))
            return def;
        return Clamp(v, lo, hi);
    }

    int ReadInt(const char* key, int def, int lo, int hi)
    {
        const int v = GetPrivateProfileIntA("Sky", key, def, ".\\config.ini");
        return v < lo ? lo : (v > hi ? hi : v);
    }

    void ReadConfig()
    {
        const ULONGLONG now = GetTickCount64();
        if (now < nextConfigRead)
            return;
        nextConfigRead = now + 500;

        cfg.enabled = GetPrivateProfileIntA("Sky", "DomeEnabled", 1, ".\\config.ini") != 0;
        cfg.textureEnabled = GetPrivateProfileIntA("Sky", "TextureEnabled", 1, ".\\config.ini") != 0;
        cfg.radius = ReadFloat("DomeRadius", 12000.0f, 3000.0f, 17000.0f);
        cfg.textureStrength = ReadFloat("TextureStrength", 0.28f, 0.0f, 1.0f);
        cfg.rotationSpeed = ReadFloat("RotationSpeed", 0.0015f, -0.02f, 0.02f);
        cfg.starSize = ReadFloat("StarSize", 1.55f, 0.5f, 4.0f);
        cfg.segments = ReadInt("DomeSegments", 48, 16, 96);
        cfg.rings = ReadInt("DomeRings", 18, 6, 32);
    }

    bool LoadBMPTexture(const char* path, GLuint* outTexture)
    {
        FILE* file = nullptr;
        if (fopen_s(&file, path, "rb") != 0 || file == nullptr)
            return false;

        BITMAPFILEHEADER fileHeader = {};
        BITMAPINFOHEADER infoHeader = {};

        const bool headerOk =
            fread(&fileHeader, sizeof(fileHeader), 1, file) == 1 &&
            fread(&infoHeader, sizeof(infoHeader), 1, file) == 1;

        if (!headerOk ||
            fileHeader.bfType != 0x4D42 ||
            infoHeader.biCompression != BI_RGB ||
            (infoHeader.biBitCount != 24 && infoHeader.biBitCount != 32) ||
            infoHeader.biWidth <= 0 ||
            infoHeader.biHeight == 0)
        {
            fclose(file);
            return false;
        }

        const int width = infoHeader.biWidth;
        const int height = infoHeader.biHeight < 0 ? -infoHeader.biHeight : infoHeader.biHeight;
        const bool bottomUp = infoHeader.biHeight > 0;
        const int bytesPerPixel = infoHeader.biBitCount / 8;
        const int fileStride = ((width * bytesPerPixel + 3) / 4) * 4;

        std::vector<unsigned char> row(fileStride);
        std::vector<unsigned char> rgba(static_cast<size_t>(width) * height * 4);

        fseek(file, fileHeader.bfOffBits, SEEK_SET);

        for (int srcY = 0; srcY < height; ++srcY)
        {
            if (fread(row.data(), 1, fileStride, file) != static_cast<size_t>(fileStride))
            {
                fclose(file);
                return false;
            }

            // OpenGL UVs use the lower row as v=0. Preserve BMP bottom-up layout
            // so ordinary equirectangular Sky.bmp files appear right-side-up.
            const int dstY = bottomUp ? srcY : (height - 1 - srcY);

            for (int x = 0; x < width; ++x)
            {
                const unsigned char* s = &row[x * bytesPerPixel];
                unsigned char* d = &rgba[(static_cast<size_t>(dstY) * width + x) * 4];

                d[0] = s[2];
                d[1] = s[1];
                d[2] = s[0];
                d[3] = bytesPerPixel == 4 ? s[3] : 255;
            }
        }

        fclose(file);

        GLuint tex = 0;
        glGenTextures(1, &tex);
        if (!tex)
            return false;

        glBindTexture(GL_TEXTURE_2D, tex);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
        glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, width, height, 0,
                     GL_RGBA, GL_UNSIGNED_BYTE, rgba.data());
        glBindTexture(GL_TEXTURE_2D, 0);

        *outTexture = tex;
        OGL330_Log("SkyDome texture loaded: %s (%dx%d)", path, width, height);
        return true;
    }

    void ReleaseTexture()
    {
        if (skyTexture)
        {
            glDeleteTextures(1, &skyTexture);
            skyTexture = 0;
        }
        textureLoadAttempted = false;
    }

    void EnsureTexture(int worldId)
    {
        if (!cfg.textureEnabled)
        {
            ReleaseTexture();
            loadedWorld = worldId;
            textureLoadAttempted = true;
            return;
        }

        if (loadedWorld == worldId && textureLoadAttempted)
            return;

        ReleaseTexture();
        loadedWorld = worldId;
        textureLoadAttempted = true;

        // Same convention as the RaGEZONE source:
        // World 0 -> Data\World1\Sky.bmp, World 2 -> Data\World3\Sky.bmp, etc.
        char path[260] = {};
        sprintf_s(path, ".\\Data\\World%d\\Sky.bmp", worldId + 1);

        if (LoadBMPTexture(path, &skyTexture))
            return;

        // Generic fallback shipped with this package.
        LoadBMPTexture(".\\Data\\Sky\\default.bmp", &skyTexture);
    }

    void ComputeVertexColor(const SkyVisualState& sky, float elevationDeg,
                            float& r, float& g, float& b)
    {
        // 0° = horizon, 90° = zenith. Below-horizon dome vertices keep the
        // horizon tone so camera pitch never reveals the old black clear color.
        float t = Clamp(elevationDeg / 90.0f, 0.0f, 1.0f);
        t = t * t * (3.0f - 2.0f * t);

        r = sky.horizonColor[0] + (sky.topColor[0] - sky.horizonColor[0]) * t;
        g = sky.horizonColor[1] + (sky.topColor[1] - sky.horizonColor[1]) * t;
        b = sky.horizonColor[2] + (sky.topColor[2] - sky.horizonColor[2]) * t;

        r *= sky.intensity;
        g *= sky.intensity;
        b *= sky.intensity;
    }

    void DrawDomeGeometry(const SkyVisualState& sky, bool textured, float alpha)
    {
        const int segments = cfg.segments;
        const int rings = cfg.rings;

        // Extend below the geometric horizon. Terrain/objects are drawn after
        // the dome and overwrite these pixels, while empty screen corners remain sky.
        const float minElevation = -28.0f;
        const float maxElevation = 90.0f;
        const float elevationSpan = maxElevation - minElevation;
        const float timeRotation =
            static_cast<float>(GetTickCount64()) * cfg.rotationSpeed * 0.001f;

        for (int ring = 0; ring < rings; ++ring)
        {
            const float e0 = minElevation + elevationSpan * (static_cast<float>(ring) / rings);
            const float e1 = minElevation + elevationSpan * (static_cast<float>(ring + 1) / rings);

            const float er0 = e0 * 3.14159265358979323846f / 180.0f;
            const float er1 = e1 * 3.14159265358979323846f / 180.0f;

            glBegin(GL_TRIANGLE_STRIP);

            for (int s = 0; s <= segments; ++s)
            {
                const float uBase = static_cast<float>(s) / segments;
                const float theta = (uBase * 360.0f + timeRotation) *
                                    3.14159265358979323846f / 180.0f;

                const float c = cosf(theta);
                const float sn = sinf(theta);

                float r, g, b;

                ComputeVertexColor(sky, e1, r, g, b);
                glColor4f(r, g, b, alpha);
                if (textured)
                {
                    const float v1 = Clamp((e1 - minElevation) / elevationSpan, 0.0f, 1.0f);
                    glTexCoord2f(uBase * 2.0f, v1);
                }
                glVertex3f(cfg.radius * cosf(er1) * c,
                           cfg.radius * cosf(er1) * sn,
                           cfg.radius * sinf(er1));

                ComputeVertexColor(sky, e0, r, g, b);
                glColor4f(r, g, b, alpha);
                if (textured)
                {
                    const float v0 = Clamp((e0 - minElevation) / elevationSpan, 0.0f, 1.0f);
                    glTexCoord2f(uBase * 2.0f, v0);
                }
                glVertex3f(cfg.radius * cosf(er0) * c,
                           cfg.radius * cosf(er0) * sn,
                           cfg.radius * sinf(er0));
            }

            glEnd();
        }
    }

    unsigned Hash(unsigned x)
    {
        x ^= x >> 16;
        x *= 0x7feb352dU;
        x ^= x >> 15;
        x *= 0x846ca68bU;
        x ^= x >> 16;
        return x;
    }

    float Hash01(unsigned x)
    {
        return (Hash(x) & 0x00FFFFFFU) / 16777215.0f;
    }

    void DrawStars(const SkyVisualState& sky)
    {
        if (!sky.starsEnabled || sky.starIntensity <= 0.001f || sky.starDensity <= 0.001f)
            return;

        const int maxStars = 420;
        const int starCount = static_cast<int>(maxStars * Clamp(sky.starDensity, 0.0f, 1.0f));
        if (starCount <= 0)
            return;

        glDisable(GL_TEXTURE_2D);
        glEnable(GL_BLEND);
        glBlendFunc(GL_SRC_ALPHA, GL_ONE);
        glPointSize(cfg.starSize);

        glBegin(GL_POINTS);

        for (int i = 0; i < starCount; ++i)
        {
            const float az = Hash01(static_cast<unsigned>(i) * 13U + 17U) *
                             6.28318530717958647692f;
            const float elev = (22.0f +
                Hash01(static_cast<unsigned>(i) * 29U + 71U) * 66.0f) *
                3.14159265358979323846f / 180.0f;

            const float radius = cfg.radius * 0.985f;
            const float twinkle =
                0.72f + 0.28f * sinf(static_cast<float>(GetTickCount64()) * 0.001f *
                (0.5f + Hash01(static_cast<unsigned>(i) * 7U + 91U) * 1.3f) +
                Hash01(static_cast<unsigned>(i) * 19U + 131U) * 20.0f);

            const float a = Clamp(sky.starIntensity * twinkle, 0.0f, 1.0f);
            glColor4f(0.86f, 0.92f, 1.0f, a);

            glVertex3f(radius * cosf(elev) * cosf(az),
                       radius * cosf(elev) * sinf(az),
                       radius * sinf(elev));
        }

        glEnd();
    }
}

void SkyDome_Render(int worldId)
{
    ReadConfig();

    if (!cfg.enabled || SceneFlag != MAIN_SCENE)
        return;

    SkyVisualState sky = {};
    if (!SkySystem_GetState(&sky) || !sky.enabled)
        return;

    EnsureTexture(worldId);

    glPushAttrib(GL_ALL_ATTRIB_BITS);

    // Draw first, as true background geometry.
    glDisable(GL_FOG);
    glDisable(GL_LIGHTING);
    glDisable(GL_ALPHA_TEST);
    glDisable(GL_CULL_FACE);
    glDisable(GL_DEPTH_TEST);
    glDepthMask(GL_FALSE);
    glDisable(GL_BLEND);
    glDisable(GL_TEXTURE_2D);

    glMatrixMode(GL_MODELVIEW);
    glPushMatrix();

    // BeginOpengl already applied -CameraPosition. Translating back by the
    // camera position makes the dome follow the camera forever.
    glTranslatef(CameraPosition[0], CameraPosition[1], CameraPosition[2] - 80.0f);

    // Opaque TOD/weather gradient.
    DrawDomeGeometry(sky, false, 1.0f);

    // Optional RaGEZONE-style Sky.bmp overlay.
    if (cfg.textureEnabled && skyTexture && cfg.textureStrength > 0.001f)
    {
        glEnable(GL_TEXTURE_2D);
        glBindTexture(GL_TEXTURE_2D, skyTexture);
        glTexEnvi(GL_TEXTURE_ENV, GL_TEXTURE_ENV_MODE, GL_MODULATE);

        glEnable(GL_BLEND);
        glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

        DrawDomeGeometry(sky, true, cfg.textureStrength);

        glBindTexture(GL_TEXTURE_2D, 0);
    }

    DrawStars(sky);

    glPopMatrix();
    glDepthMask(GL_TRUE);
    glPopAttrib();
}

void SkyDome_Shutdown()
{
    ReleaseTexture();
    loadedWorld = -9999;
    nextConfigRead = 0;
}
