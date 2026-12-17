#pragma once

struct SkyVisualState
{
    bool enabled;
    bool starsEnabled;

    float topColor[3];
    float horizonColor[3];

    float intensity;
    float starIntensity;
    float starDensity;

    float horizonHeight;
    float horizonSoftness;
    float horizonFogBlend;
};

void SkySystem_Update(int worldId, float timeOfDayHour, const float fogColor[3]);
bool SkySystem_GetState(SkyVisualState* state);
void SkySystem_Shutdown();
