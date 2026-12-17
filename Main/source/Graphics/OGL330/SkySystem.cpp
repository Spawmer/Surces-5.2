#include "stdafx.h"
#include "SkySystem.h"
#include "WeatherSystem.h"
#include "OGL330Context.h"
#include <cmath>

namespace
{
    struct SkyConfig
    {
        bool enabled = true;
        bool stars = true;

        float intensity = 1.00f;
        float starIntensity = 0.92f;
        float starDensity = 0.62f;

        float horizonHeight = 0.40f;
        float horizonSoftness = 0.22f;
        float horizonFogBlend = 0.55f;
        float weatherResponse = 1.00f;

        float phaseTop[4][3] =
        {
            { 0.018f, 0.030f, 0.100f }, // Night
            { 0.235f, 0.375f, 0.660f }, // Dawn
            { 0.195f, 0.475f, 0.850f }, // Noon
            { 0.110f, 0.160f, 0.390f }  // Dusk
        };

        float phaseHorizon[4][3] =
        {
            { 0.050f, 0.095f, 0.205f }, // Night
            { 0.930f, 0.500f, 0.285f }, // Dawn
            { 0.720f, 0.850f, 0.970f }, // Noon
            { 0.930f, 0.350f, 0.190f }  // Dusk
        };

        float phaseStars[4] = { 1.00f, 0.08f, 0.00f, 0.12f };
    } cfg;

    SkyVisualState state = {};
    ULONGLONG nextRead = 0;
    int lastWorld = -9999;
    bool announced = false;

    float Clamp(float v, float lo, float hi)
    {
        return v < lo ? lo : (v > hi ? hi : v);
    }

    float Smooth(float t)
    {
        t = Clamp(t, 0.0f, 1.0f);
        return t * t * (3.0f - 2.0f * t);
    }

    float Lerp(float a, float b, float t)
    {
        return a + (b - a) * t;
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

    void ReadVec3(const char* key, float value[3])
    {
        char fallback[96] = {};
        char text[128] = {};

        sprintf_s(fallback, "%.3f,%.3f,%.3f", value[0], value[1], value[2]);
        GetPrivateProfileStringA("Sky", key, fallback, text, sizeof(text), ".\\config.ini");

        float r = value[0], g = value[1], b = value[2];
        if (sscanf_s(text, "%f,%f,%f", &r, &g, &b) == 3 &&
            std::isfinite(r) && std::isfinite(g) && std::isfinite(b))
        {
            value[0] = Clamp(r, 0.0f, 2.0f);
            value[1] = Clamp(g, 0.0f, 2.0f);
            value[2] = Clamp(b, 0.0f, 2.0f);
        }
    }

    void ReadConfig()
    {
        const ULONGLONG now = GetTickCount64();
        if (now < nextRead)
            return;
        nextRead = now + 500;

        cfg.enabled = GetPrivateProfileIntA("Sky", "Enabled", 1, ".\\config.ini") != 0;
        cfg.stars = GetPrivateProfileIntA("Sky", "Stars", 1, ".\\config.ini") != 0;

        cfg.intensity = ReadFloat("Intensity", 1.00f, 0.25f, 2.00f);
        cfg.starIntensity = ReadFloat("StarIntensity", 0.92f, 0.0f, 2.0f);
        cfg.starDensity = ReadFloat("StarDensity", 0.62f, 0.0f, 1.0f);

        cfg.horizonHeight = ReadFloat("HorizonHeight", 0.40f, 0.05f, 0.90f);
        cfg.horizonSoftness = ReadFloat("HorizonSoftness", 0.22f, 0.02f, 0.60f);
        cfg.horizonFogBlend = ReadFloat("HorizonFogBlend", 0.55f, 0.0f, 1.0f);
        cfg.weatherResponse = ReadFloat("WeatherResponse", 1.00f, 0.0f, 1.50f);

        ReadVec3("NightTopColor", cfg.phaseTop[0]);
        ReadVec3("DawnTopColor", cfg.phaseTop[1]);
        ReadVec3("NoonTopColor", cfg.phaseTop[2]);
        ReadVec3("DuskTopColor", cfg.phaseTop[3]);

        ReadVec3("NightHorizonColor", cfg.phaseHorizon[0]);
        ReadVec3("DawnHorizonColor", cfg.phaseHorizon[1]);
        ReadVec3("NoonHorizonColor", cfg.phaseHorizon[2]);
        ReadVec3("DuskHorizonColor", cfg.phaseHorizon[3]);
    }

    void ResolvePhase(float hour, int& a, int& b, float& t)
    {
        hour = fmodf(hour, 24.0f);
        if (hour < 0.0f)
            hour += 24.0f;

        if (hour < 6.0f)
        {
            a = 0; b = 1; t = hour / 6.0f;
        }
        else if (hour < 12.0f)
        {
            a = 1; b = 2; t = (hour - 6.0f) / 6.0f;
        }
        else if (hour < 18.0f)
        {
            a = 2; b = 3; t = (hour - 12.0f) / 6.0f;
        }
        else
        {
            a = 3; b = 0; t = (hour - 18.0f) / 6.0f;
        }

        t = Smooth(t);
    }

    void ApplyWorldFlavor(int worldId)
    {
        // Devias: colder/brighter sky. Keep this subtle so TOD still dominates.
        if (worldId == 2)
        {
            state.topColor[0] *= 0.88f;
            state.topColor[1] *= 0.98f;
            state.topColor[2] *= 1.14f;

            state.horizonColor[0] *= 0.92f;
            state.horizonColor[1] *= 1.02f;
            state.horizonColor[2] *= 1.10f;
        }
    }

    void ApplyWeather(const float fogColor[3])
    {
        WeatherVisualState weather = {};
        if (!WeatherSystem_GetVisualState(&weather) || !weather.enabled)
            return;

        const float rain = Clamp(weather.rain, 0.0f, 1.0f);
        const float storm = Clamp(weather.storm, 0.0f, 1.0f);
        const float snow = Clamp(weather.snow, 0.0f, 1.0f);
        const float blizzard = Clamp(weather.blizzard, 0.0f, 1.0f);
        const float fog = Clamp(weather.fog, 0.0f, 1.0f);
        const float response = cfg.weatherResponse;

        const float dark =
            Clamp((rain * 0.14f + storm * 0.38f + blizzard * 0.20f) * response, 0.0f, 0.62f);

        for (int c = 0; c < 3; ++c)
        {
            state.topColor[c] *= (1.0f - dark);
            state.horizonColor[c] *= (1.0f - dark * 0.70f);
        }

        const float cold = Clamp((snow * 0.35f + blizzard * 0.65f) * response, 0.0f, 0.85f);
        if (cold > 0.0f)
        {
            const float snowTop[3] = { 0.42f, 0.54f, 0.72f };
            const float snowHorizon[3] = { 0.70f, 0.78f, 0.88f };

            for (int c = 0; c < 3; ++c)
            {
                state.topColor[c] = Lerp(state.topColor[c], snowTop[c], cold * 0.45f);
                state.horizonColor[c] = Lerp(state.horizonColor[c], snowHorizon[c], cold * 0.55f);
            }
        }

        const float haze = Clamp((rain * 0.20f + storm * 0.45f + snow * 0.20f +
                                  blizzard * 0.55f + fog * 0.70f) * response, 0.0f, 0.88f);

        if (haze > 0.0f)
        {
            for (int c = 0; c < 3; ++c)
                state.horizonColor[c] = Lerp(state.horizonColor[c], fogColor[c], haze);
        }

        // No stars through heavy weather.
        const float starOcclusion =
            Clamp(rain * 0.55f + storm + snow * 0.45f + blizzard + fog * 0.85f, 0.0f, 1.0f);
        state.starIntensity *= (1.0f - starOcclusion);

        // Lightning briefly illuminates the whole sky.
        const float flash = Clamp(weather.lightning, 0.0f, 1.0f);
        if (flash > 0.0f)
        {
            for (int c = 0; c < 3; ++c)
            {
                state.topColor[c] = Lerp(state.topColor[c], 0.92f, flash * 0.62f);
                state.horizonColor[c] = Lerp(state.horizonColor[c], 1.00f, flash * 0.72f);
            }
        }
    }
}

void SkySystem_Update(int worldId, float timeOfDayHour, const float fogColor[3])
{
    ReadConfig();

    state.enabled = cfg.enabled;
    state.starsEnabled = cfg.stars;
    state.intensity = cfg.intensity;
    state.starDensity = cfg.starDensity;
    state.horizonHeight = cfg.horizonHeight;
    state.horizonSoftness = cfg.horizonSoftness;
    state.horizonFogBlend = cfg.horizonFogBlend;

    if (!cfg.enabled)
        return;

    int a = 0, b = 0;
    float t = 0.0f;
    ResolvePhase(timeOfDayHour, a, b, t);

    for (int c = 0; c < 3; ++c)
    {
        state.topColor[c] = Lerp(cfg.phaseTop[a][c], cfg.phaseTop[b][c], t);
        state.horizonColor[c] = Lerp(cfg.phaseHorizon[a][c], cfg.phaseHorizon[b][c], t);
    }

    state.starIntensity =
        Lerp(cfg.phaseStars[a], cfg.phaseStars[b], t) * cfg.starIntensity;

    // Keep the lower sky connected to the current map/TOD/weather fog.
    const float fogMix = cfg.horizonFogBlend;
    for (int c = 0; c < 3; ++c)
        state.horizonColor[c] = Lerp(state.horizonColor[c], fogColor[c], fogMix);

    ApplyWorldFlavor(worldId);
    ApplyWeather(fogColor);

    // Keep raw TOD/weather colors here. SkyDome and the shader fallback
    // apply state.intensity exactly once.
    for (int c = 0; c < 3; ++c)
    {
        state.topColor[c] = Clamp(state.topColor[c], 0.0f, 2.0f);
        state.horizonColor[c] = Clamp(state.horizonColor[c], 0.0f, 2.0f);
    }

    if (worldId != lastWorld || !announced)
    {
        lastWorld = worldId;
        announced = true;
        OGL330_Log(
            "SkySystem v1 map=%d time=%.2f stars=%.2f density=%.2f horizon=%.2f",
            worldId, timeOfDayHour, state.starIntensity, state.starDensity, state.horizonHeight);
    }
}

bool SkySystem_GetState(SkyVisualState* outState)
{
    if (outState == nullptr)
        return false;

    *outState = state;
    return state.enabled;
}

void SkySystem_Shutdown()
{
    state = {};
    nextRead = 0;
    lastWorld = -9999;
    announced = false;
}
