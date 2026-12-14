#pragma once
#include "imgui.h"
#include <windows.h>

// ============================================================
// Modern Obsidian Dark Theme — Clean hairline borders, smooth
// corner radii, high-contrast typography, and sky-blue accent.
// ============================================================
namespace Theme {

inline void Apply() {
    ImGuiIO& io = ImGui::GetIO();
    if (io.Fonts->Fonts.Size == 0) {
        if (GetFileAttributesA("C:\\Windows\\Fonts\\segoeui.ttf") != INVALID_FILE_ATTRIBUTES) {
            io.Fonts->AddFontFromFileTTF("C:\\Windows\\Fonts\\segoeui.ttf", 16.0f);
        }
    }

    ImGuiStyle& s = ImGui::GetStyle();
    s.WindowPadding            = ImVec2(14, 12);
    s.FramePadding             = ImVec2(10, 6);
    s.ItemSpacing              = ImVec2(8, 7);
    s.ItemInnerSpacing         = ImVec2(6, 4);
    s.ScrollbarSize            = 8.0f;
    s.GrabMinSize              = 10.0f;
    s.WindowRounding           = 10.0f;
    s.ChildRounding            = 8.0f;
    s.FrameRounding            = 6.0f;
    s.PopupRounding            = 8.0f;
    s.ScrollbarRounding        = 6.0f;
    s.GrabRounding             = 5.0f;
    s.TabRounding              = 6.0f;
    s.WindowBorderSize         = 1.0f;
    s.ChildBorderSize          = 1.0f;
    s.FrameBorderSize          = 0.0f;
    s.WindowTitleAlign         = ImVec2(0.02f, 0.5f);
    s.SeparatorTextBorderSize  = 1.0f;

    ImVec4* c = s.Colors;
    c[ImGuiCol_Text]                 = ImVec4(0.945f, 0.961f, 0.976f, 1.00f);
    c[ImGuiCol_TextDisabled]         = ImVec4(0.518f, 0.569f, 0.639f, 1.00f);
    c[ImGuiCol_WindowBg]             = ImVec4(0.043f, 0.055f, 0.078f, 0.97f); // #0B0E14
    c[ImGuiCol_ChildBg]              = ImVec4(0.067f, 0.082f, 0.118f, 1.00f); // #11151E
    c[ImGuiCol_PopupBg]              = ImVec4(0.075f, 0.094f, 0.133f, 0.99f);
    c[ImGuiCol_Border]               = ImVec4(1.000f, 1.000f, 1.000f, 0.08f);
    c[ImGuiCol_BorderShadow]         = ImVec4(0.000f, 0.000f, 0.000f, 0.00f);
    c[ImGuiCol_FrameBg]              = ImVec4(0.094f, 0.118f, 0.165f, 1.00f);
    c[ImGuiCol_FrameBgHovered]       = ImVec4(0.125f, 0.157f, 0.220f, 1.00f);
    c[ImGuiCol_FrameBgActive]        = ImVec4(0.153f, 0.192f, 0.271f, 1.00f);
    c[ImGuiCol_TitleBg]              = ImVec4(0.043f, 0.055f, 0.078f, 1.00f);
    c[ImGuiCol_TitleBgActive]        = ImVec4(0.055f, 0.071f, 0.102f, 1.00f);
    c[ImGuiCol_TitleBgCollapsed]     = ImVec4(0.043f, 0.055f, 0.078f, 0.70f);

    c[ImGuiCol_CheckMark]            = ImVec4(0.220f, 0.741f, 0.973f, 1.00f);
    c[ImGuiCol_SliderGrab]           = ImVec4(0.220f, 0.741f, 0.973f, 0.90f);
    c[ImGuiCol_SliderGrabActive]     = ImVec4(0.376f, 0.820f, 0.992f, 1.00f);
    c[ImGuiCol_Button]               = ImVec4(0.102f, 0.129f, 0.184f, 1.00f);
    c[ImGuiCol_ButtonHovered]        = ImVec4(0.145f, 0.184f, 0.263f, 1.00f);
    c[ImGuiCol_ButtonActive]         = ImVec4(0.220f, 0.741f, 0.973f, 0.35f);
    c[ImGuiCol_Header]               = ImVec4(0.102f, 0.129f, 0.184f, 1.00f);
    c[ImGuiCol_HeaderHovered]        = ImVec4(0.220f, 0.741f, 0.973f, 0.20f);
    c[ImGuiCol_HeaderActive]         = ImVec4(0.220f, 0.741f, 0.973f, 0.32f);
    c[ImGuiCol_Separator]            = ImVec4(1.000f, 1.000f, 1.000f, 0.07f);
    c[ImGuiCol_SeparatorHovered]     = ImVec4(0.220f, 0.741f, 0.973f, 0.55f);
    c[ImGuiCol_SeparatorActive]      = ImVec4(0.220f, 0.741f, 0.973f, 1.00f);
    c[ImGuiCol_ResizeGrip]           = ImVec4(0.220f, 0.741f, 0.973f, 0.22f);
    c[ImGuiCol_ResizeGripHovered]    = ImVec4(0.220f, 0.741f, 0.973f, 0.65f);
    c[ImGuiCol_ResizeGripActive]     = ImVec4(0.220f, 0.741f, 0.973f, 0.95f);
    c[ImGuiCol_Tab]                  = ImVec4(0.067f, 0.082f, 0.118f, 1.00f);
    c[ImGuiCol_TabHovered]           = ImVec4(0.220f, 0.741f, 0.973f, 0.24f);
    c[ImGuiCol_TabSelected]          = ImVec4(0.220f, 0.741f, 0.973f, 0.32f);
    c[ImGuiCol_ScrollbarBg]          = ImVec4(0.043f, 0.055f, 0.078f, 0.00f);
    c[ImGuiCol_ScrollbarGrab]        = ImVec4(1.000f, 1.000f, 1.000f, 0.14f);
    c[ImGuiCol_ScrollbarGrabHovered] = ImVec4(1.000f, 1.000f, 1.000f, 0.25f);
    c[ImGuiCol_ScrollbarGrabActive]  = ImVec4(0.220f, 0.741f, 0.973f, 0.75f);
    c[ImGuiCol_ModalWindowDimBg]     = ImVec4(0.000f, 0.000f, 0.000f, 0.60f);
}

inline ImVec4 Accent()  { return ImVec4(0.220f, 0.741f, 0.973f, 1.00f); }
inline ImVec4 Accent2() { return ImVec4(0.506f, 0.549f, 0.973f, 1.00f); }
inline ImVec4 Warn()    { return ImVec4(0.980f, 0.749f, 0.141f, 1.00f); }
inline ImVec4 Danger()  { return ImVec4(0.973f, 0.443f, 0.443f, 1.00f); }
inline ImVec4 Muted()   { return ImVec4(0.580f, 0.639f, 0.722f, 1.00f); }
inline ImVec4 Ok()      { return ImVec4(0.204f, 0.827f, 0.600f, 1.00f); }

} // namespace Theme
