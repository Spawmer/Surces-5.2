#pragma once

void ViewDistance_Update(int worldId);

bool ViewDistance_IsEnabled();
float ViewDistance_GetProjectionFar();
float ViewDistance_GetTerrainCullFar();

bool ViewDistance_GetPostSettings(
    float* fogReferenceFar,
    bool* blurEnabled,
    float* blurStart,
    float* blurEnd,
    float* blurStrength,
    float* blurRadius,
    float* horizonStrength);

void ViewDistance_Shutdown();
