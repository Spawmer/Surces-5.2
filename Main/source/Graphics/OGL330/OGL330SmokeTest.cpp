#include "stdafx.h"
#include "Graphics/OGL330/OGL330Config.h"
#include "Graphics/OGL330/OGL330SmokeTest.h"
#include "Graphics/OGL330/OGL330Context.h"
#include "Graphics/OGL330/ShaderProgram.h"
#include <vector>
#include <cstdio>
#include <cmath>

#if ENABLE_OGL330 && ENABLE_OGL330_SMOKE_TEST
namespace
{
ShaderProgram g_program;
GLuint g_vao = 0, g_vbo = 0;
HGLRC g_owner = nullptr;
GLint g_time = -1;
bool g_ready = false, g_attempted = false;
unsigned g_frames = 0;
const float kTriangleVerts[] = {
    0.55f, -0.95f, 1.0f, 0.2f, 0.1f,
    0.95f, -0.95f, 0.1f, 1.0f, 0.2f,
    0.75f, -0.55f, 0.2f, 0.4f, 1.0f,
};
bool CheckErrors(const char* stage)
{
    bool ok = true;
    for (int i = 0; i < 32; ++i)
    {
        GLenum error = glGetError();
        if (error == GL_NO_ERROR) break;
        OGL330_Log("GL error at %s: 0x%x", stage, error);
        ok = false;
    }
    return ok;
}
// Read back the actual draw target without modifying pixel packing or read-FBO state.
bool ReadPixels(int x, int y, int width, int height, void* pixels)
{
    GLint readFbo = 0, drawFbo = 0, readBuffer = 0, drawBuffer = 0, packBuffer = 0;
    glGetIntegerv(GL_READ_FRAMEBUFFER_BINDING, &readFbo);
    glGetIntegerv(GL_DRAW_FRAMEBUFFER_BINDING, &drawFbo);
    glGetIntegerv(GL_DRAW_BUFFER, &drawBuffer);
    glGetIntegerv(GL_PIXEL_PACK_BUFFER_BINDING, &packBuffer);
    glBindFramebuffer(GL_READ_FRAMEBUFFER, drawFbo);
    glGetIntegerv(GL_READ_BUFFER, &readBuffer);
    glReadBuffer(drawBuffer);
    glPushClientAttrib(GL_CLIENT_PIXEL_STORE_BIT);
    glBindBuffer(GL_PIXEL_PACK_BUFFER, 0);
    glPixelStorei(GL_PACK_ALIGNMENT, 1);
    glPixelStorei(GL_PACK_ROW_LENGTH, 0);
    glPixelStorei(GL_PACK_SKIP_ROWS, 0);
    glPixelStorei(GL_PACK_SKIP_PIXELS, 0);
    glReadPixels(x, y, width, height, GL_BGR, GL_UNSIGNED_BYTE, pixels);
    bool ok = CheckErrors("readback");
    glPopClientAttrib();
    glBindBuffer(GL_PIXEL_PACK_BUFFER, packBuffer);
    glReadBuffer(readBuffer);
    glBindFramebuffer(GL_READ_FRAMEBUFFER, readFbo);
    return ok;
}
void CaptureFrame(const GLint* viewport)
{
    const int width = viewport[2], height = viewport[3];
    if (width <= 0 || height <= 0 || width > 8192 || height > 8192) return;
    std::vector<unsigned char> pixels(static_cast<size_t>(width) * height * 3);
    if (!ReadPixels(viewport[0], viewport[1], width, height, pixels.data())) return;
    const DWORD stride = (width * 3 + 3) & ~3;
    BITMAPFILEHEADER header = {};
    BITMAPINFOHEADER info = {};
    header.bfType = 0x4d42;
    header.bfOffBits = sizeof(header) + sizeof(info);
    header.bfSize = header.bfOffBits + stride * height;
    info.biSize = sizeof(info); info.biWidth = width; info.biHeight = height;
    info.biPlanes = 1; info.biBitCount = 24; info.biSizeImage = stride * height;
    FILE* file = nullptr;
    if (fopen_s(&file, "OGL330_Frame.bmp", "wb") != 0) return;
    bool ok = fwrite(&header, sizeof(header), 1, file) == 1 && fwrite(&info, sizeof(info), 1, file) == 1;
    const unsigned char padding[3] = {};
    for (int row = 0; row < height && ok; ++row)
    {
        ok = fwrite(pixels.data() + static_cast<size_t>(row) * width * 3, width * 3, 1, file) == 1;
        const size_t count = stride - width * 3;
        if (count) ok = ok && fwrite(padding, 1, count, file) == count;
    }
    fclose(file);
    OGL330_Log("Framebuffer capture %s: OGL330_Frame.bmp (%dx%d)", ok ? "OK" : "FAILED", width, height);
}
}
bool OGL330_SmokeTest_Initialize()
{
    if (g_ready) return true;
    if (g_attempted) return false;
    g_attempted = true;
    if (!OGL330_IsCompatibilityActive() || !OGL330_GetInfo().glewInitialized || !GLEW_VERSION_3_3)
    {
        OGL330_Log("smoke test skipped: validated GL 3.3 compatibility/GLEW unavailable");
        return false;
    }
    g_owner = wglGetCurrentContext();
    CheckErrors("before smoke initialization (inherited)");
    if (!g_program.LoadFromFiles("Data\\Shaders\\PegasusTest\\basic.vs", "Data\\Shaders\\PegasusTest\\basic.fs")) return false;
    const GLint pos = glGetAttribLocation(g_program.GetHandle(), "aPos");
    const GLint col = glGetAttribLocation(g_program.GetHandle(), "aColor");
    g_time = g_program.GetUniformLocation("uTime");
    if (pos < 0 || col < 0 || g_time < 0)
    {
        OGL330_Log("smoke initialization FAILED: shader interface missing");
        g_program.Destroy();
        return false;
    }
    GLint vao = 0, buffer = 0;
    glGetIntegerv(GL_VERTEX_ARRAY_BINDING, &vao);
    glGetIntegerv(GL_ARRAY_BUFFER_BINDING, &buffer);
    glGenVertexArrays(1, &g_vao);
    glGenBuffers(1, &g_vbo);
    bool ok = g_vao != 0 && g_vbo != 0;
    if (ok)
    {
        glBindVertexArray(g_vao);
        glBindBuffer(GL_ARRAY_BUFFER, g_vbo);
        glBufferData(GL_ARRAY_BUFFER, sizeof(kTriangleVerts), kTriangleVerts, GL_STATIC_DRAW);
        glEnableVertexAttribArray(pos);
        glVertexAttribPointer(pos, 2, GL_FLOAT, GL_FALSE, 5 * sizeof(float), nullptr);
        glEnableVertexAttribArray(col);
        glVertexAttribPointer(col, 3, GL_FLOAT, GL_FALSE, 5 * sizeof(float), reinterpret_cast<void*>(2 * sizeof(float)));
    }
    glBindVertexArray(vao);
    glBindBuffer(GL_ARRAY_BUFFER, buffer);
    ok = CheckErrors("smoke initialization") && ok;
    if (!ok)
    {
        OGL330_SmokeTest_Shutdown();
        g_attempted = true;
        OGL330_Log("smoke initialization FAILED; legacy rendering retained");
        return false;
    }
    g_ready = true;
    OGL330_Log("smoke resources ready (draw/readback still pending)");
    return true;
}
void OGL330_SmokeTest_Shutdown()
{
    if (g_owner && wglGetCurrentContext() == g_owner)
    {
        if (g_vao) glDeleteVertexArrays(1, &g_vao);
        if (g_vbo) glDeleteBuffers(1, &g_vbo);
        g_program.Destroy();
        OGL330_Log("smoke resources released on owning context");
    }
    else g_program.Destroy(); // Context destruction reclaims resources if it could not be made current.
    g_vao = g_vbo = 0; g_owner = nullptr;
    g_ready = g_attempted = false; g_frames = 0;
}
void OGL330_SmokeTest_Render()
{
    if (!g_ready || wglGetCurrentContext() != g_owner) return;
    ++g_frames;
    const bool verify = g_frames == 120;
    CheckErrors("before smoke draw (legacy/wrapper)");
    GLint program = 0, vao = 0, viewport[4] = {};
    glGetIntegerv(GL_CURRENT_PROGRAM, &program);
    glGetIntegerv(GL_VERTEX_ARRAY_BINDING, &vao);
    glGetIntegerv(GL_VIEWPORT, viewport);
    // Compatibility attributes include masks, viewport, scissor, alpha/stencil tests,
    // polygon mode, texture enables and fixed-function state. Matrices are not touched.
    glPushAttrib(GL_ALL_ATTRIB_BITS);
    glDisable(GL_DEPTH_TEST); glDepthMask(GL_FALSE);
    glDisable(GL_CULL_FACE); glDisable(GL_BLEND); glDisable(GL_ALPHA_TEST);
    glDisable(GL_STENCIL_TEST); glDisable(GL_SCISSOR_TEST); glDisable(GL_COLOR_LOGIC_OP);
    glDisable(GL_TEXTURE_2D); glDisable(GL_LIGHTING); glDisable(GL_FOG);
    glDisable(GL_RASTERIZER_DISCARD);
    for (int i = 0; i < 6; ++i) glDisable(GL_CLIP_PLANE0 + i);
    glColorMask(GL_TRUE, GL_TRUE, GL_TRUE, GL_TRUE);
    glPolygonMode(GL_FRONT_AND_BACK, GL_FILL);
    g_program.Use();
    const float time = static_cast<float>(GetTickCount64() % 60000) * 0.001f;
    glUniform1f(g_time, time);
    glBindVertexArray(g_vao);
    glDrawArrays(GL_TRIANGLES, 0, 3);
    const bool drawOk = CheckErrors("smoke draw");
    if (verify && viewport[2] > 0 && viewport[3] > 0)
    {
        // Triangle centroid: all vertex colors contribute 1/3. Account for pixel-center position.
        const int x = viewport[0] + static_cast<int>(0.875f * viewport[2]);
        const int y = viewport[1] + static_cast<int>((1.0f - 2.45f / 3.0f) * 0.5f * viewport[3]);
        unsigned char bgr[3] = {};
        const bool readOk = ReadPixels(x, y, 1, 1, bgr);
        const float ndcX = 2.f * (x - viewport[0] + .5f) / viewport[2] - 1.f;
        const float ndcY = 2.f * (y - viewport[1] + .5f) / viewport[3] - 1.f;
        const float c = (ndcY + .95f) / .4f;
        const float b = (ndcX - .55f - .2f * c) / .4f;
        const float a = 1.f - b - c;
        const float pulse = .75f + .25f * sinf(time * 3.f);
        const float expected[3] = {(a * .1f + b * .2f + c) * pulse * 255.f,
            (a * .2f + b + c * .4f) * pulse * 255.f, (a + b * .1f + c * .2f) * pulse * 255.f};
        bool pixelOk = readOk;
        for (int i = 0; i < 3; ++i) pixelOk = pixelOk && fabsf(bgr[i] - expected[i]) < 12.f;
        OGL330_Log("smoke draw/readback %s: RGB=%u,%u,%u expected=%.0f,%.0f,%.0f frame=%u",
            drawOk && pixelOk ? "PASS" : "FAIL", bgr[2], bgr[1], bgr[0], expected[2], expected[1], expected[0], g_frames);
        CaptureFrame(viewport);
    }
    glBindVertexArray(vao);
    glUseProgram(program);
    glPopAttrib();
    const bool restoreOk = CheckErrors("smoke state restoration");
    if (verify) OGL330_Log("smoke state restoration %s", restoreOk ? "OK" : "FAILED");
    if (!drawOk || !restoreOk)
    {
        OGL330_Log("smoke disabled after GL error; legacy renderer retained");
        g_ready = false;
    }
}
bool OGL330_SmokeTest_IsReady() { return g_ready; }
#else
bool OGL330_SmokeTest_Initialize() { return false; }
void OGL330_SmokeTest_Shutdown() {}
void OGL330_SmokeTest_Render() {}
bool OGL330_SmokeTest_IsReady() { return false; }
#endif
