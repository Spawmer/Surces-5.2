#pragma once

// SkyBox real de 6 caras adaptado al source completo de Pegasus.
// Convención del source original:
// Data\Custom\Sky\World%d\Back.bmp / Bottom.bmp / Front.bmp / Left.bmp / Right.bmp / Top.bmp
// donde %d = World + 1.
void SkyBox_Render(int worldId);
void SkyBox_Shutdown();
