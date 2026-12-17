#pragma once

struct SurfaceWeatherState
{
    float snowCover;
    float wetness;
    float snowfall;
    bool playerExposed;
};

void SurfaceWeather_Update(int worldId, float rain, float storm, float snow, float blizzard, float dt);
void SurfaceWeather_Render();
bool SurfaceWeather_GetState(SurfaceWeatherState* state);
bool SurfaceWeather_IsSnowNativeMap(int worldId);
bool SurfaceWeather_IsPlayerExposed();
bool SurfaceWeather_IsPositionExposed(float worldX, float worldY);
void SurfaceWeather_Shutdown();
