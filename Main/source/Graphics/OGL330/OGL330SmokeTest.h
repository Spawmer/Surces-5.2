#pragma once

// Safe GLSL overlay smoke test. Does not replace RenderMesh / terrain / UI.

bool OGL330_SmokeTest_Initialize();
void OGL330_SmokeTest_Shutdown();
void OGL330_SmokeTest_Render();
bool OGL330_SmokeTest_IsReady();
