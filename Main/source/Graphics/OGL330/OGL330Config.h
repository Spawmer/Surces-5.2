#pragma once

// CURSOR EXPERIMENT / OGL330 TEST — compile-time feature flags.
// Set ENABLE_OGL330 to 0 to force the legacy wglCreateContext path only.

#ifndef ENABLE_OGL330
#define ENABLE_OGL330 1
#endif

#ifndef ENABLE_OGL330_SMOKE_TEST
#define ENABLE_OGL330_SMOKE_TEST 0
#endif
