#pragma once
void PostProcess_Begin(int width, int height);
void PostProcess_WorldLighting(int worldId); // Depth-aware map tint, directional light and atmospheric fog before UI.
void PostProcess_Bloom(); // World effects only, before drawing labels and HUD.
void PostProcess_End();
void PostProcess_Shutdown();
void PostProcess_UpdateWorldLighting(int worldId);
bool PostProcess_GetLegacyModelLighting(float direction[3], float lightColor[3], float* ambient, float* directional, float* strength);
bool PostProcess_GetLegacyTerrainLighting(float direction[3], float lightColor[3], float* ambient, float* directional, float* strength);

// Temporarily bypass world TOD lighting for native UI 3D character previews.
void PostProcess_SetUIModelPreview(bool enabled);
bool PostProcess_IsUIModelPreview();
