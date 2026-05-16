#include <jni.h>
#include <GLES3/gl3.h>
#include <string>
#include <cstdio>
#include <cstdlib>

#include "imgui.h"
#include "imgui_internal.h"
#include "imgui_impl_opengl3.h"
#include "my_imgui.h"

#include "My_font/zh_Font.h"
#include "My_font/fontawesome-brands.h"
#include "My_font/fontawesome-regular.h"
#include "My_font/fontawesome-solid.h"
#include "My_font/gui_icon.h"
#include "My_icon/pic_ZhenAiKun_png.h"

#define STB_IMAGE_IMPLEMENTATION
#include "stb_image.h"

static bool g_initialized = false;
static int g_screenWidth = 0;
static int g_screenHeight = 0;
static ImGuiWindow* g_window = nullptr;
static GLuint g_texture_id = 0;
static bool g_antiRecord = false;

extern "C" {

static void LoadMyFonts(float sizePixels) {
    ImGuiIO& io = ImGui::GetIO();
    static const ImWchar icons_ranges[] = { ICON_MIN_FA, ICON_MAX_FA, 0 };
    ImFontConfig icons_config;
    icons_config.MergeMode = true;
    icons_config.PixelSnapH = true;
    icons_config.OversampleH = 3.0;
    icons_config.OversampleV = 3.0;
    icons_config.SizePixels = sizePixels;
    io.Fonts->AddFontFromMemoryCompressedTTF((const void*)&font_awesome_brands_compressed_data, sizeof(font_awesome_brands_compressed_data), 0.0f, &icons_config, icons_ranges);
    io.Fonts->AddFontFromMemoryCompressedTTF((const void*)&font_awesome_regular_compressed_data, sizeof(font_awesome_regular_compressed_data), 0.0f, &icons_config, icons_ranges);
    io.Fonts->AddFontFromMemoryCompressedTTF((const void*)&font_awesome_solid_compressed_data, sizeof(font_awesome_solid_compressed_data), 0.0f, &icons_config, icons_ranges);
    io.Fonts->AddFontDefault();
}

static GLuint LoadTextureFromMemory(const unsigned char* data, int dataSize) {
    int width, height, channels;
    unsigned char* imgData = stbi_load_from_memory(data, dataSize, &width, &height, &channels, 4);
    if (!imgData) return 0;
    GLuint texture = 0;
    glGenTextures(1, &texture);
    glBindTexture(GL_TEXTURE_2D, texture);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, width, height, 0, GL_RGBA, GL_UNSIGNED_BYTE, imgData);
    stbi_image_free(imgData);
    return texture;
}

// ---- JNI: Init ----
JNIEXPORT void JNICALL
Java_com_imgui_overlay_GLES3JNIView_nativeInit(JNIEnv* env, jclass cls) {
    if (g_initialized) return;
    IMGUI_CHECKVERSION();
    ImGui::CreateContext();
    ImGuiIO& io = ImGui::GetIO();
    io.IniFilename = nullptr;
    io.ConfigWindowsMoveFromTitleBarOnly = true;
    ImGui::StyleColorsDark();
    ImGui::GetStyle().ScaleAllSizes(3.25f);
    ImGui_ImplOpenGL3_Init("#version 300 es");
    ImGui::My_Android_LoadSystemFont(25.0f);
    LoadMyFonts(25.0f);
    g_initialized = true;
}

// ---- JNI: Resize ----
JNIEXPORT void JNICALL
Java_com_imgui_overlay_GLES3JNIView_nativeResize(JNIEnv* env, jobject obj, jint width, jint height) {
    g_screenWidth = width;
    g_screenHeight = height;
    glViewport(0, 0, width, height);
    ImGui::GetIO().DisplaySize = ImVec2((float)width, (float)height);
}

// ---- JNI: Touch (called from main thread, guard with g_initialized) ----
JNIEXPORT void JNICALL
Java_com_imgui_overlay_GLES3JNIView_MotionEventClick(JNIEnv* env, jobject obj, jboolean down, jfloat posX, jfloat posY) {
    if (!g_initialized) return;
    ImGuiIO& io = ImGui::GetIO();
    io.MouseDown[0] = down;
    io.MousePos = ImVec2(posX, posY);
}

// ---- JNI: Window rect (called from main thread, guard with g_window) ----
JNIEXPORT jstring JNICALL
Java_com_imgui_overlay_GLES3JNIView_getWindowRect(JNIEnv* env, jobject thiz) {
    if (!g_initialized || !g_window) return env->NewStringUTF("0|0|0|0");
    char result[256];
    snprintf(result, sizeof(result), "%d|%d|%d|%d",
        (int)g_window->Pos.x, (int)g_window->Pos.y,
        (int)g_window->Size.x, (int)g_window->Size.y);
    return env->NewStringUTF(result);
}

// ---- JNI: Real resolution ----
JNIEXPORT void JNICALL
Java_com_imgui_overlay_GLES3JNIView_setRealResolution(JNIEnv* env, jobject obj, jint width, jint height) {
    g_screenWidth = width;
    g_screenHeight = height;
}

// ---- JNI: Shutdown ----
JNIEXPORT void JNICALL
Java_com_imgui_overlay_GLES3JNIView_imguiShutdown(JNIEnv* env, jobject obj) {
    if (!g_initialized) return;
    ImGui_ImplOpenGL3_Shutdown();
    ImGui::DestroyContext();
    g_initialized = false;
    g_window = nullptr;
}

// ---- JNI: Render frame (GL thread) ----
JNIEXPORT void JNICALL
Java_com_imgui_overlay_GLES3JNIView_nativeStep(JNIEnv* env, jobject obj) {
    if (!g_initialized) return;

    ImGui_ImplOpenGL3_NewFrame();
    ImGui::NewFrame();

    ImGui::SetNextWindowPos(ImVec2(50, 50), ImGuiCond_FirstUseEver);
    ImGui::SetNextWindowSize(ImVec2(500, 700), ImGuiCond_FirstUseEver);
    if (ImGui::Begin("AImGui", nullptr, ImGuiWindowFlags_NoSavedSettings)) {
        g_window = ImGui::GetCurrentWindow();
        if (ImGui::BeginTabBar("MainTabs")) {
            if (ImGui::BeginTabItem("Home")) {
                ImGui::TextWrapped("Welcome to ImGui Overlay!\n\nScreen: %dx%d", g_screenWidth, g_screenHeight);
                ImGui::EndTabItem();
            }
            if (ImGui::BeginTabItem("Settings")) {
                static float v = 0.5f; ImGui::SliderFloat("Slider", &v, 0, 1);
                static int c = 0; if (ImGui::Button("Click")) c++;
                ImGui::SameLine(); ImGui::Text("Clicks: %d", c);
                ImGui::EndTabItem();
            }
            ImGui::EndTabBar();
        }
    }
    ImGui::End();

    ImGui::Render();
    glClearColor(0.0f, 0.0f, 0.0f, 0.0f);
    glClear(GL_COLOR_BUFFER_BIT);
    ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());
}

} // extern "C"
