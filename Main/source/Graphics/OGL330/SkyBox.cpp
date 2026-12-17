#include "stdafx.h"
#include "SkyBox.h"
#include "SkySystem.h"
#include "OGL330Context.h"

#include <vector>
#include <cmath>
#include <cstdio>

namespace
{
    enum SkyFace
    {
        SKY_BACK = 0,
        SKY_BOTTOM,
        SKY_FRONT,
        SKY_LEFT,
        SKY_RIGHT,
        SKY_TOP,
        SKY_FACE_COUNT
    };

    struct SkyBoxConfig
    {
        bool enabled = true;
        float halfSize = 3000.0f;
        float topHeight = 1500.0f;
        float bottomHeight = -350.0f;
        float textureStrength = 1.0f;
        float tintStrength = 0.58f;
    } cfg;

    GLuint textures[SKY_FACE_COUNT] = {};
    int loadedWorld = -9999;
    bool loadAttempted = false;
    ULONGLONG nextConfigRead = 0;

    const char* FaceName(int face)
    {
        static const char* names[SKY_FACE_COUNT] =
        {
            "Back.bmp",
            "Bottom.bmp",
            "Front.bmp",
            "Left.bmp",
            "Right.bmp",
            "Top.bmp"
        };
        return names[face];
    }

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

        const float value = static_cast<float>(atof(text));
        if (!std::isfinite(value))
            return def;

        return Clamp(value, lo, hi);
    }

    void ReadConfig()
    {
        const ULONGLONG now = GetTickCount64();
        if (now < nextConfigRead)
            return;

        nextConfigRead = now + 500;

        cfg.enabled = GetPrivateProfileIntA("Sky", "SkyBoxEnabled", 1, ".\\config.ini") != 0;
        cfg.halfSize = ReadFloat("SkyBoxHalfSize", 3000.0f, 1500.0f, 10000.0f);
        cfg.topHeight = ReadFloat("SkyBoxTopHeight", 1500.0f, 500.0f, 7000.0f);
        cfg.bottomHeight = ReadFloat("SkyBoxBottomHeight", -350.0f, -5000.0f, 500.0f);
        cfg.textureStrength = ReadFloat("SkyBoxTextureStrength", 1.0f, 0.0f, 1.0f);
        cfg.tintStrength = ReadFloat("SkyBoxTintStrength", 0.58f, 0.0f, 1.0f);
    }

    void ReleaseTextures()
    {
        for (int i = 0; i < SKY_FACE_COUNT; ++i)
        {
            if (textures[i])
            {
                glDeleteTextures(1, &textures[i]);
                textures[i] = 0;
            }
        }

        loadAttempted = false;
    }

    bool LoadBMP(const char* path, GLuint* outTexture)
    {
        FILE* file = nullptr;
        if (fopen_s(&file, path, "rb") != 0 || file == nullptr)
            return false;

        BITMAPFILEHEADER fileHeader = {};
        BITMAPINFOHEADER infoHeader = {};

        if (fread(&fileHeader, sizeof(fileHeader), 1, file) != 1 ||
            fread(&infoHeader, sizeof(infoHeader), 1, file) != 1 ||
            fileHeader.bfType != 0x4D42 ||
            infoHeader.biCompression != BI_RGB ||
            (infoHeader.biBitCount != 8 &&
             infoHeader.biBitCount != 24 &&
             infoHeader.biBitCount != 32) ||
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
        const int rowStride = ((width * bytesPerPixel + 3) / 4) * 4;

        std::vector<RGBQUAD> palette;

        // Muchos de los SkyBox reales del paquete (World1/2/4/5) son BMP
        // indexados de 8 bits. La v3 aceptaba solamente 24/32 bits, por eso
        // Lorencia/Noria caían al color fallback mientras Devias sí mostraba
        // textura. Cargamos la paleta real del BMP como hacía glaux.
        if (infoHeader.biBitCount == 8)
        {
            DWORD colorCount = infoHeader.biClrUsed;
            if (colorCount == 0)
                colorCount = 256;

            palette.resize(colorCount);

            const long paletteOffset =
                static_cast<long>(sizeof(BITMAPFILEHEADER) + infoHeader.biSize);

            fseek(file, paletteOffset, SEEK_SET);

            if (fread(palette.data(), sizeof(RGBQUAD), colorCount, file) != colorCount)
            {
                fclose(file);
                return false;
            }
        }

        std::vector<unsigned char> fileRow(rowStride);
        std::vector<unsigned char> rgba(static_cast<size_t>(width) * height * 4);

        fseek(file, fileHeader.bfOffBits, SEEK_SET);

        for (int y = 0; y < height; ++y)
        {
            if (fread(fileRow.data(), 1, rowStride, file) != static_cast<size_t>(rowStride))
            {
                fclose(file);
                return false;
            }

            const int dstY = bottomUp ? y : (height - 1 - y);

            for (int x = 0; x < width; ++x)
            {
                unsigned char* dst =
                    &rgba[(static_cast<size_t>(dstY) * width + x) * 4];

                if (infoHeader.biBitCount == 8)
                {
                    const unsigned int index = fileRow[x];

                    if (index >= palette.size())
                    {
                        dst[0] = dst[1] = dst[2] = 0;
                    }
                    else
                    {
                        const RGBQUAD& c = palette[index];
                        dst[0] = c.rgbRed;
                        dst[1] = c.rgbGreen;
                        dst[2] = c.rgbBlue;
                    }

                    dst[3] = 255;
                }
                else
                {
                    const unsigned char* src = &fileRow[x * bytesPerPixel];

                    dst[0] = src[2];
                    dst[1] = src[1];
                    dst[2] = src[0];
                    dst[3] = bytesPerPixel == 4 ? src[3] : 255;
                }
            }
        }

        fclose(file);

        GLuint tex = 0;
        glGenTextures(1, &tex);

        if (!tex)
            return false;

        glBindTexture(GL_TEXTURE_2D, tex);
        glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
        glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, width, height, 0,
                     GL_RGBA, GL_UNSIGNED_BYTE, rgba.data());
        glBindTexture(GL_TEXTURE_2D, 0);

        *outTexture = tex;

        OGL330_Log("SkyBox BMP loaded: %s (%dx%d %dbpp)",
                   path, width, height, infoHeader.biBitCount);

        return true;
    }

    void LoadWorld(int worldId)
    {
        if (worldId == loadedWorld && loadAttempted)
            return;

        ReleaseTextures();
        loadedWorld = worldId;
        loadAttempted = true;

        int loadedCount = 0;

        for (int face = 0; face < SKY_FACE_COUNT; ++face)
        {
            char path[260] = {};
            sprintf_s(path, ".\\Data\\Custom\\Sky\\World%d\\%s", worldId + 1, FaceName(face));

            if (LoadBMP(path, &textures[face]))
            {
                ++loadedCount;
            }
            else
            {
                OGL330_Log("SkyBox BMP FAILED: %s", path);
            }
        }

        OGL330_Log("SkyBox v3 map=%d folder=World%d faces=%d/6",
                   worldId, worldId + 1, loadedCount);
    }

    bool HasCompleteSky()
    {
        for (int i = 0; i < SKY_FACE_COUNT; ++i)
        {
            if (!textures[i])
                return false;
        }

        return true;
    }

    // Recupera la posición real de cámara de la matriz MODELVIEW, igual que
    // el source original que subiste.
    void GetCameraCoordinates(double* x, double* y, double* z)
    {
        double m[16] = {};
        glGetDoublev(GL_MODELVIEW_MATRIX, m);

        *x = -m[12] * m[0] - m[13] * m[1] - m[14] * m[2];
        *y = -m[12] * m[4] - m[13] * m[5] - m[14] * m[6];
        *z = -m[12] * m[8] - m[13] * m[9] - m[14] * m[10];
    }

    void ResolveTextureTint(const SkyVisualState& sky, float& r, float& g, float& b)
    {
        // El source original solo modulaba RGB para día/noche.
        // Acá preservamos las texturas reales pero las hacemos responder a
        // nuestro TOD + Weather.
        const float br = (sky.topColor[0] + sky.horizonColor[0]) * 0.5f;
        const float bg = (sky.topColor[1] + sky.horizonColor[1]) * 0.5f;
        const float bb = (sky.topColor[2] + sky.horizonColor[2]) * 0.5f;

        const float maxC = (br > bg ? (br > bb ? br : bb) : (bg > bb ? bg : bb));
        const float invMax = maxC > 0.0001f ? 1.0f / maxC : 1.0f;

        const float hueR = br * invMax;
        const float hueG = bg * invMax;
        const float hueB = bb * invMax;

        const float lum = Clamp(br * 0.25f + bg * 0.50f + bb * 0.25f, 0.0f, 1.0f);
        const float brightness = Clamp(0.24f + lum * 1.35f, 0.22f, 1.0f);

        const float tint = cfg.tintStrength;

        r = (1.0f + (hueR - 1.0f) * tint) * brightness;
        g = (1.0f + (hueG - 1.0f) * tint) * brightness;
        b = (1.0f + (hueB - 1.0f) * tint) * brightness;

        r = Clamp(r * sky.intensity, 0.0f, 1.25f);
        g = Clamp(g * sky.intensity, 0.0f, 1.25f);
        b = Clamp(b * sky.intensity, 0.0f, 1.25f);
    }

    void DrawFace(int face,
                  double x, double y, double z,
                  float halfSize, float topHeight, float bottomHeight,
                  float r, float g, float b)
    {
        if (!textures[face])
            return;

        glBindTexture(GL_TEXTURE_2D, textures[face]);
        glColor4f(r, g, b, cfg.textureStrength);

        const double left = x - halfSize;
        const double right = x + halfSize;
        const double back = y - halfSize;
        const double front = y + halfSize;
        const double bottom = z + bottomHeight;
        const double top = z + topHeight;

        glBegin(GL_QUADS);

        switch (face)
        {
        case SKY_BACK:
            glTexCoord2f(0.0f, 1.0f); glVertex3d(left,  back, top);
            glTexCoord2f(1.0f, 1.0f); glVertex3d(right, back, top);
            glTexCoord2f(1.0f, 0.0f); glVertex3d(right, back, bottom);
            glTexCoord2f(0.0f, 0.0f); glVertex3d(left,  back, bottom);
            break;

        case SKY_BOTTOM:
            glTexCoord2f(1.0f, 1.0f); glVertex3d(left,  front, bottom);
            glTexCoord2f(0.0f, 1.0f); glVertex3d(right, front, bottom);
            glTexCoord2f(0.0f, 0.0f); glVertex3d(right, back,  bottom);
            glTexCoord2f(1.0f, 0.0f); glVertex3d(left,  back,  bottom);
            break;

        case SKY_FRONT:
            glTexCoord2f(1.0f, 1.0f); glVertex3d(left,  front, top);
            glTexCoord2f(0.0f, 1.0f); glVertex3d(right, front, top);
            glTexCoord2f(0.0f, 0.0f); glVertex3d(right, front, bottom);
            glTexCoord2f(1.0f, 0.0f); glVertex3d(left,  front, bottom);
            break;

        case SKY_LEFT:
            glTexCoord2f(1.0f, 1.0f); glVertex3d(left, back,  top);
            glTexCoord2f(0.0f, 1.0f); glVertex3d(left, front, top);
            glTexCoord2f(0.0f, 0.0f); glVertex3d(left, front, bottom);
            glTexCoord2f(1.0f, 0.0f); glVertex3d(left, back,  bottom);
            break;

        case SKY_RIGHT:
            glTexCoord2f(0.0f, 1.0f); glVertex3d(right, back,  top);
            glTexCoord2f(1.0f, 1.0f); glVertex3d(right, front, top);
            glTexCoord2f(1.0f, 0.0f); glVertex3d(right, front, bottom);
            glTexCoord2f(0.0f, 0.0f); glVertex3d(right, back,  bottom);
            break;

        case SKY_TOP:
            glTexCoord2f(1.0f, 0.0f); glVertex3d(left,  front, top);
            glTexCoord2f(0.0f, 0.0f); glVertex3d(right, front, top);
            glTexCoord2f(0.0f, 1.0f); glVertex3d(right, back,  top);
            glTexCoord2f(1.0f, 1.0f); glVertex3d(left,  back,  top);
            break;
        }

        glEnd();
    }

    void DrawFallback(const SkyVisualState& sky,
                      double x, double y, double z,
                      float halfSize, float topHeight, float bottomHeight)
    {
        // Si un mapa no trae sus seis BMP, no vuelve el negro:
        // dibujamos una caja de color TOD/weather hasta que agregues las texturas.
        const double left = x - halfSize;
        const double right = x + halfSize;
        const double back = y - halfSize;
        const double front = y + halfSize;
        const double bottom = z + bottomHeight;
        const double top = z + topHeight;

        glDisable(GL_TEXTURE_2D);

        glBegin(GL_QUADS);

        // Back
        glColor3fv(sky.topColor);
        glVertex3d(left, back, top); glVertex3d(right, back, top);
        glColor3fv(sky.horizonColor);
        glVertex3d(right, back, bottom); glVertex3d(left, back, bottom);

        // Front
        glColor3fv(sky.topColor);
        glVertex3d(left, front, top); glVertex3d(right, front, top);
        glColor3fv(sky.horizonColor);
        glVertex3d(right, front, bottom); glVertex3d(left, front, bottom);

        // Left
        glColor3fv(sky.topColor);
        glVertex3d(left, back, top); glVertex3d(left, front, top);
        glColor3fv(sky.horizonColor);
        glVertex3d(left, front, bottom); glVertex3d(left, back, bottom);

        // Right
        glColor3fv(sky.topColor);
        glVertex3d(right, back, top); glVertex3d(right, front, top);
        glColor3fv(sky.horizonColor);
        glVertex3d(right, front, bottom); glVertex3d(right, back, bottom);

        // Top
        glColor3fv(sky.topColor);
        glVertex3d(left, front, top); glVertex3d(right, front, top);
        glVertex3d(right, back, top); glVertex3d(left, back, top);

        // Bottom
        glColor3fv(sky.horizonColor);
        glVertex3d(left, front, bottom); glVertex3d(right, front, bottom);
        glVertex3d(right, back, bottom); glVertex3d(left, back, bottom);

        glEnd();
    }
}

void SkyBox_Render(int worldId)
{
    ReadConfig();

    if (!cfg.enabled || SceneFlag != MAIN_SCENE)
        return;

    SkyVisualState sky = {};
    if (!SkySystem_GetState(&sky) || !sky.enabled)
        return;

    LoadWorld(worldId);

    double x = 0.0, y = 0.0, z = 0.0;
    GetCameraCoordinates(&x, &y, &z);

    glPushAttrib(GL_ALL_ATTRIB_BITS);

    // Fondo puro: el mundo se dibuja después y lo tapa naturalmente.
    glDisable(GL_LIGHTING);
    glDisable(GL_FOG);
    glDisable(GL_CULL_FACE);
    glDisable(GL_ALPHA_TEST);
    glDisable(GL_DEPTH_TEST);
    glDepthMask(GL_FALSE);

    if (HasCompleteSky())
    {
        float r = 1.0f, g = 1.0f, b = 1.0f;
        ResolveTextureTint(sky, r, g, b);

        glEnable(GL_TEXTURE_2D);
        glTexEnvi(GL_TEXTURE_ENV, GL_TEXTURE_ENV_MODE, GL_MODULATE);

        if (cfg.textureStrength < 0.999f)
        {
            glEnable(GL_BLEND);
            glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
        }
        else
        {
            glDisable(GL_BLEND);
        }

        for (int face = 0; face < SKY_FACE_COUNT; ++face)
            DrawFace(face, x, y, z, cfg.halfSize, cfg.topHeight, cfg.bottomHeight, r, g, b);
    }
    else
    {
        DrawFallback(sky, x, y, z, cfg.halfSize, cfg.topHeight, cfg.bottomHeight);
    }

    glBindTexture(GL_TEXTURE_2D, 0);
    glDepthMask(GL_TRUE);
    glPopAttrib();
}

void SkyBox_Shutdown()
{
    ReleaseTextures();
    loadedWorld = -9999;
    nextConfigRead = 0;
}
