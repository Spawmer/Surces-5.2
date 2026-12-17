#include "stdafx.h"
#include "ViewDistance.h"
#include "ZzzOpenglUtil.h"
#include "OGL330Context.h"
#include <cmath>

namespace
{
    struct ViewDistanceConfig
    {
        bool enabled = true;
        float projectionFar = 18000.0f;
        float terrainCullFar = 4400.0f;

        float fogReferenceFar = 4200.0f;
        bool distanceBlur = true;
        float blurStart = 2600.0f;
        float blurEnd = 4600.0f;
        float blurStrength = 0.82f;
        float blurRadius = 1.60f;
        float horizonStrength = 0.94f;
    } cfg;

    ULONGLONG nextRead = 0;
    int lastWorld = -9999;
    bool announced = false;

    float Clamp(float v, float lo, float hi)
    {
        return v < lo ? lo : (v > hi ? hi : v);
    }

    float ReadFloat(const char* key, float def, float lo, float hi)
    {
        char fallback[32] = {};
        char text[64] = {};
        sprintf_s(fallback, "%.3f", def);
        GetPrivateProfileStringA("ViewDistance", key, fallback, text, sizeof(text), ".\\config.ini");
        const float v = static_cast<float>(atof(text));
        if (!std::isfinite(v))
            return def;
        return Clamp(v, lo, hi);
    }

    bool HasKey(const char* key)
    {
        char text[64] = {};
        GetPrivateProfileStringA("ViewDistance", key, "", text, sizeof(text), ".\\config.ini");
        return text[0] != '\0';
    }

    void ReadConfig()
    {
        const ULONGLONG now = GetTickCount64();
        if (now < nextRead)
            return;
        nextRead = now + 500;

        cfg.enabled = GetPrivateProfileIntA("ViewDistance", "Enabled", 1, ".\\config.ini") != 0;

        cfg.projectionFar = HasKey("ProjectionFar")
            ? ReadFloat("ProjectionFar", 18000.0f, 6000.0f, 30000.0f)
            : ReadFloat("Far", 18000.0f, 6000.0f, 30000.0f);

        cfg.terrainCullFar = HasKey("TerrainCullFar")
            ? ReadFloat("TerrainCullFar", 4400.0f, 4000.0f, 10000.0f)
            : ReadFloat("TerrainFar", 4400.0f, 4000.0f, 10000.0f);

        cfg.fogReferenceFar = ReadFloat("FogReferenceFar", 4200.0f, 1500.0f, 12000.0f);
        cfg.distanceBlur = GetPrivateProfileIntA("ViewDistance", "DistanceBlur", 1, ".\\config.ini") != 0;
        cfg.blurStart = ReadFloat("BlurStart", 2600.0f, 800.0f, 12000.0f);
        cfg.blurEnd = ReadFloat("BlurEnd", 4600.0f, cfg.blurStart + 100.0f, 16000.0f);
        cfg.blurStrength = ReadFloat("BlurStrength", 0.82f, 0.0f, 1.0f);
        cfg.blurRadius = ReadFloat("BlurRadius", 1.60f, 0.0f, 4.0f);
        cfg.horizonStrength = ReadFloat("HorizonStrength", 0.94f, 0.0f, 1.0f);

        if (cfg.projectionFar < cfg.terrainCullFar + 1000.0f)
            cfg.projectionFar = cfg.terrainCullFar + 1000.0f;
        if (cfg.blurEnd <= cfg.blurStart)
            cfg.blurEnd = cfg.blurStart + 100.0f;
    }
}

void ViewDistance_Update(int worldId)
{
    ReadConfig();

    if (worldId != lastWorld)
    {
        lastWorld = worldId;
        announced = false;
    }

    if (cfg.enabled && !announced)
    {
        announced = true;
        OGL330_Log(
            "ViewDistance v2 map=%d projection=%.0f terrainCull=%.0f blur=%d start=%.0f end=%.0f strength=%.2f",
            worldId, cfg.projectionFar, cfg.terrainCullFar,
            cfg.distanceBlur ? 1 : 0, cfg.blurStart, cfg.blurEnd, cfg.blurStrength);
    }
}

bool ViewDistance_IsEnabled()
{
    return cfg.enabled;
}

float ViewDistance_GetProjectionFar()
{
    const float legacy = CameraViewFar * 1.4f;
    if (!cfg.enabled)
        return legacy;
    return cfg.projectionFar > legacy ? cfg.projectionFar : legacy;
}

float ViewDistance_GetTerrainCullFar()
{
    return cfg.enabled ? cfg.terrainCullFar : CameraViewFar;
}

bool ViewDistance_GetPostSettings(
    float* fogReferenceFar,
    bool* blurEnabled,
    float* blurStart,
    float* blurEnd,
    float* blurStrength,
    float* blurRadius,
    float* horizonStrength)
{
    if (!cfg.enabled)
        return false;

    if (fogReferenceFar) *fogReferenceFar = cfg.fogReferenceFar;
    if (blurEnabled) *blurEnabled = cfg.distanceBlur;
    if (blurStart) *blurStart = cfg.blurStart;
    if (blurEnd) *blurEnd = cfg.blurEnd;
    if (blurStrength) *blurStrength = cfg.blurStrength;
    if (blurRadius) *blurRadius = cfg.blurRadius;
    if (horizonStrength) *horizonStrength = cfg.horizonStrength;
    return true;
}

void ViewDistance_Shutdown()
{
    nextRead = 0;
    lastWorld = -9999;
    announced = false;
}
