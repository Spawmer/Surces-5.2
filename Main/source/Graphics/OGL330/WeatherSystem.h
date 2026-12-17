#pragma once

struct WeatherVisualState
{
    bool enabled;
    float rain;
    float storm;
    float snow;
    float blizzard;
    float fog;
    float wind;
    float lightning;
    float snowCover;
    float wetness;
    bool playerExposed;
};

void WeatherSystem_Update(int worldId);
void WeatherSystem_Render();
void WeatherSystem_RenderSurface();
bool WeatherSystem_GetVisualState(WeatherVisualState* state);
void WeatherSystem_Shutdown();
