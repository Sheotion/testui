#pragma once
#include "imgui.h"
#include "imgui_internal.h"
#include "dex_icons.h"
#include "icon_cache.h"
#include <windows.h>
#include <cstdio>
#include <cmath>
#include <unordered_map>

// ============================================================
// DexUI — Modern Rectangular Section Rail, Big Pure-White
// Vector Icons (no dark inner box), Smooth Frame-Rate-
// Independent Animations, and Animated Toggle Switches.
// ============================================================
namespace DexUI {
// PNG icon (icons/ folder) with vector fallback — same signature as
// DexIcons::Draw so every call site upgrades automatically.
inline void DrawIcon(ImDrawList* dl, DexIcons::Type type, const ImVec2& topLeft, float size, float alpha = 1.0f) {
    const char* png = nullptr;
    switch (type) {
        case DexIcons::Type::Player:    png = "player";    break;
        case DexIcons::Type::World:     png = "world";     break;
        case DexIcons::Type::Visuals:   png = "visuals";   break;
        case DexIcons::Type::Fun:       png = "fun";       break;
        case DexIcons::Type::Scripts:   png = "scripts";   break;
        case DexIcons::Type::Settings:  png = "settings";  break;
        case DexIcons::Type::Refresh:   png = "dumper";    break;
        case DexIcons::Type::Move:      png = "transform"; break;
        case DexIcons::Type::Scale:     png = "transform"; break;
        case DexIcons::Type::Hierarchy: png = "entities";  break;
        case DexIcons::Type::Inspector: png = "inspector"; break;
    }
    if (png) { IconCache::DrawIcon(dl, png, type, topLeft, size, alpha); }
    else     { DexIcons::Draw(dl, type, topLeft, size, alpha); }
}


inline float SmoothStep(float cur, float target, float speed = 14.0f) {
    float dt = ImGui::GetIO().DeltaTime;
    if (dt <= 0.0f || dt > 0.25f) dt = 0.016f;
    float alpha = 1.0f - expf(-speed * dt);
    return cur + (target - cur) * alpha;
}

// ---- Wide Rectangular Section Rail -----------------------
// Each section is a crisp rectangle with a BIG pure-white
// icon filling the box height (no dark box) + section name.
inline int SectionRail(int current, int count,
                       const char* const names[],
                       const DexIcons::Type icons[],
                       const char* str_id,
                       float width = 196.0f,
                       float height = 0.0f) {
    ImGui::BeginChild(str_id, ImVec2(width, height), ImGuiChildFlags_Borders,
                      ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoScrollWithMouse);

    ImDrawList* dl = ImGui::GetWindowDrawList();
    const float btnH = 50.0f;
    const float gap  = 6.0f;
    const float padX = 10.0f;
    const float btnW = width - padX * 2.0f;

    static std::unordered_map<ImGuiID, float> s_slideY;
    ImGuiID railId = ImGui::GetID(str_id);
    float startY = ImGui::GetCursorScreenPos().y + 2.0f;
    float targetY = startY + current * (btnH + gap);
    if (s_slideY.find(railId) == s_slideY.end()) s_slideY[railId] = targetY;
    s_slideY[railId] = SmoothStep(s_slideY[railId], targetY, 18.0f);

    float startX = ImGui::GetWindowPos().x + padX;
    float animY  = s_slideY[railId];

    // Smooth sliding active highlight rectangle
    dl->AddRectFilled(
        ImVec2(startX, animY),
        ImVec2(startX + btnW, animY + btnH),
        IM_COL32(56, 189, 248, 36),
        8.0f
    );
    dl->AddRect(
        ImVec2(startX, animY),
        ImVec2(startX + btnW, animY + btnH),
        IM_COL32(56, 189, 248, 110),
        8.0f, 0, 1.25f
    );

    static std::unordered_map<ImGuiID, float> s_hoverAnim;

    ImGui::SetCursorPosY(ImGui::GetCursorPosY() + 2.0f);
    for (int i = 0; i < count; ++i) {
        if (i > 0) ImGui::SetCursorPosY(ImGui::GetCursorPosY() + gap);
        ImGui::SetCursorPosX(padX);

        ImGui::PushID(i);
        ImVec2 pMin = ImGui::GetCursorScreenPos();
        ImVec2 pMax(pMin.x + btnW, pMin.y + btnH);

        bool pressed = ImGui::InvisibleButton("##sec_rect", ImVec2(btnW, btnH));
        bool hovered = ImGui::IsItemHovered();
        bool active  = (i == current);

        ImGuiID bid = ImGui::GetItemID();
        float hCur = s_hoverAnim[bid];
        hCur = SmoothStep(hCur, hovered ? 1.0f : 0.0f, 16.0f);
        s_hoverAnim[bid] = hCur;

        if (!active) {
            int bgAlpha = (int)(12 + hCur * 18);
            dl->AddRectFilled(pMin, pMax, IM_COL32(255, 255, 255, bgAlpha), 8.0f);
            dl->AddRect(pMin, pMax, IM_COL32(255, 255, 255, (int)(14 + hCur * 20)), 8.0f, 0, 1.0f);
        }

        // Big pure-white icon directly inside the rectangle (no dark inner box)
        const float iconSize = btnH - 12.0f; // 38px inside 50px box
        ImVec2 iconPos(pMin.x + 12.0f, pMin.y + (btnH - iconSize) * 0.5f);
        DrawIcon(dl, icons[i], iconPos, iconSize, active ? 1.0f : (0.80f + 0.20f * hCur));

        ImVec2 txtSize = ImGui::CalcTextSize(names[i]);
        ImVec2 txtPos(iconPos.x + iconSize + 12.0f, pMin.y + (btnH - txtSize.y) * 0.5f);
        ImU32 txtCol = active
            ? IM_COL32(255, 255, 255, 255)
            : IM_COL32(214, 222, 235, (int)(210 + 45 * hCur));
        dl->AddText(txtPos, txtCol, names[i]);

        if (pressed) current = i;
        ImGui::PopID();
    }

    ImGui::EndChild();
    return current;
}

// ---- Section Header with Pure-White Icon -------------------
inline void SectionHeader(const char* title, const char* subtitle, DexIcons::Type icon = DexIcons::Type::Player) {
    ImDrawList* dl = ImGui::GetWindowDrawList();
    ImVec2 pos = ImGui::GetCursorScreenPos();
    const float iconSize = 26.0f;
    DrawIcon(dl, icon, ImVec2(pos.x, pos.y - 2.0f), iconSize, 1.0f);

    ImGui::SetCursorPosX(ImGui::GetCursorPosX() + iconSize + 10.0f);
    ImGui::TextColored(ImVec4(0.96f, 0.97f, 0.99f, 1.0f), "%s", title);
    if (subtitle && *subtitle) {
        ImGui::SameLine();
        ImGui::TextColored(ImVec4(0.56f, 0.62f, 0.70f, 1.0f), "- %s", subtitle);
    }
    ImGui::Spacing();
    ImGui::Separator();
    ImGui::Spacing();
}

// ---- Icon Button (pure-white icon + label, no dark box) ----
inline bool IconButton(const char* label, DexIcons::Type icon, ImVec2 size = ImVec2(0, 30)) {
    ImDrawList* dl = ImGui::GetWindowDrawList();
    ImVec2 txtSize = ImGui::CalcTextSize(label);
    float h = size.y > 0.0f ? size.y : 30.0f;
    float iconSize = h - 8.0f;
    float w = size.x > 0.0f ? size.x : (iconSize + txtSize.x + 28.0f);

    ImVec2 pMin = ImGui::GetCursorScreenPos();
    ImVec2 pMax(pMin.x + w, pMin.y + h);
    bool pressed = ImGui::InvisibleButton(label, ImVec2(w, h));
    bool hovered = ImGui::IsItemHovered();
    bool held    = ImGui::IsItemActive();

    ImU32 bgCol = held
        ? IM_COL32(56, 189, 248, 70)
        : (hovered ? IM_COL32(255, 255, 255, 28) : IM_COL32(255, 255, 255, 16));
    dl->AddRectFilled(pMin, pMax, bgCol, 6.0f);
    dl->AddRect(pMin, pMax, IM_COL32(255, 255, 255, hovered ? 45 : 22), 6.0f, 0, 1.0f);

    ImVec2 iconPos(pMin.x + 8.0f, pMin.y + (h - iconSize) * 0.5f);
    DrawIcon(dl, icon, iconPos, iconSize, 1.0f);
    dl->AddText(ImVec2(iconPos.x + iconSize + 7.0f, pMin.y + (h - txtSize.y) * 0.5f),
                IM_COL32(245, 248, 252, 255), label);

    return pressed;
}

// ---- Smooth Animated Toggle Switch -------------------------
inline bool ToggleSwitch(const char* label, bool* v) {
    ImGuiWindow* window = ImGui::GetCurrentWindow();
    if (window->SkipItems) return false;

    ImGuiContext& g = *GImGui;
    const ImGuiStyle& style = g.Style;
    const ImGuiID id = window->GetID(label);
    const ImVec2 label_size = ImGui::CalcTextSize(label, nullptr, true);

    const float h = ImGui::GetFrameHeight() * 0.78f;
    const float w = h * 1.85f;
    const float r = h * 0.5f;

    ImVec2 p = window->DC.CursorPos;
    float totalW = w + (label_size.x > 0.0f ? style.ItemInnerSpacing.x + label_size.x : 0.0f);
    const ImRect bb(p, ImVec2(p.x + totalW, p.y + ImMax(h, label_size.y)));
    ImGui::ItemSize(bb, style.FramePadding.y);
    if (!ImGui::ItemAdd(bb, id)) return false;

    bool hovered, held;
    bool pressed = ImGui::ButtonBehavior(bb, id, &hovered, &held);
    if (pressed) {
        *v = !(*v);
        ImGui::MarkItemEdited(id);
    }

    static std::unordered_map<ImGuiID, float> s_anim;
    float t = s_anim[id];
    t = SmoothStep(t, *v ? 1.0f : 0.0f, 18.0f);
    s_anim[id] = t;

    ImDrawList* dl = ImGui::GetWindowDrawList();
    float trackY = p.y + (bb.GetHeight() - h) * 0.5f;
    ImVec2 trackMin(p.x, trackY);
    ImVec2 trackMax(p.x + w, trackY + h);

    ImU32 bgOff = hovered ? IM_COL32(52, 62, 82, 255) : IM_COL32(36, 43, 58, 255);
    ImU32 bgOn  = hovered ? IM_COL32(72, 200, 252, 255) : IM_COL32(56, 189, 248, 255);
    ImVec4 c0 = ImGui::ColorConvertU32ToFloat4(bgOff);
    ImVec4 c1 = ImGui::ColorConvertU32ToFloat4(bgOn);
    ImVec4 curCol(
        c0.x + (c1.x - c0.x) * t,
        c0.y + (c1.y - c0.y) * t,
        c0.z + (c1.z - c0.z) * t,
        1.0f
    );
    dl->AddRectFilled(trackMin, trackMax, ImGui::ColorConvertFloat4ToU32(curCol), r);

    float thumbX = p.x + r + t * (w - r * 2.0f);
    float thumbY = trackY + r;
    dl->AddCircleFilled(ImVec2(thumbX, thumbY), r - 2.5f, IM_COL32(255, 255, 255, 255), 16);

    if (label_size.x > 0.0f) {
        ImVec2 textPos(p.x + w + style.ItemInnerSpacing.x, p.y + (bb.GetHeight() - label_size.y) * 0.5f);
        ImGui::RenderText(textPos, label);
    }

    return pressed;
}

// Backward-compatible alias for PillToggle
inline bool PillToggle(const char* label, bool* v) {
    return ToggleSwitch(label, v);
}

// ---- Key-name helper shared by HotkeyWidget/labels ---------
inline void KeyName(int vk, char* out, size_t cap) {
    if (vk == 0) { snprintf(out, cap, "[Unbound]"); return; }
    if (vk == VK_SHIFT || vk == VK_LSHIFT)          snprintf(out, cap, "LShift");
    else if (vk == VK_RSHIFT)                        snprintf(out, cap, "RShift");
    else if (vk == VK_CONTROL || vk == VK_LCONTROL)  snprintf(out, cap, "LCtrl");
    else if (vk == VK_RCONTROL)                      snprintf(out, cap, "RCtrl");
    else if (vk == VK_MENU || vk == VK_LMENU)        snprintf(out, cap, "LAlt");
    else if (vk == VK_RMENU)                         snprintf(out, cap, "RAlt");
    else if (vk >= 'A' && vk <= 'Z')                 snprintf(out, cap, "%c", vk);
    else if (vk >= '0' && vk <= '9')                 snprintf(out, cap, "%c", vk);
    else if (vk >= VK_F1 && vk <= VK_F12)            snprintf(out, cap, "F%d", vk - VK_F1 + 1);
    else if (vk == VK_SPACE)                         snprintf(out, cap, "Space");
    else if (vk == VK_INSERT)                        snprintf(out, cap, "Insert");
    else if (vk == VK_HOME)                          snprintf(out, cap, "Home");
    else if (vk == VK_DELETE)                        snprintf(out, cap, "Delete");
    else if (vk == VK_END)                           snprintf(out, cap, "End");
    else if (vk == VK_PRIOR)                         snprintf(out, cap, "PgUp");
    else if (vk == VK_NEXT)                          snprintf(out, cap, "PgDn");
    else if (vk == VK_UP)                            snprintf(out, cap, "Up");
    else if (vk == VK_DOWN)                          snprintf(out, cap, "Down");
    else                                             snprintf(out, cap, "VK_%02X", vk);
}

} // namespace DexUI
