#pragma once

// Real geometry sky dome, inspired by the RaGEZONE Main 5.2 implementation.
// It is rendered before terrain/objects so the old black clear background
// becomes actual sky without extending expensive world culling.
void SkyDome_Render(int worldId);
void SkyDome_Shutdown();
