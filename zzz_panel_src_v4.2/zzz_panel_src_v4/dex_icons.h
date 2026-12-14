#pragma once
#include "imgui.h"
#include <cmath>

// ============================================================
// DexIcons — Pure white (#FFFFFF) vector icons rendered via ImDrawList.
// No external textures, no font-glyph dependencies, no inner dark boxes.
// Scales cleanly to fill the height of any rectangular section button.
// ============================================================
namespace DexIcons {

enum class Type {
    Player = 0,
    World,
    Visuals,
    Fun,
    Scripts,
    Settings,
    Refresh,
    Move,
    Scale,
    Hierarchy,
    Inspector
};

inline void Draw(ImDrawList* dl, Type type, ImVec2 topLeft, float size, float alpha = 1.0f) {
    if (!dl || size <= 1.0f) return;

    const ImU32 white = IM_COL32(255, 255, 255, (int)(alpha * 255.0f));
    const float s = size / 24.0f;
    const float tm = 1.9f * s;
    const float t = (tm > 1.6f) ? tm : 1.6f; // stroke thickness
    auto P = [&](float x, float y) -> ImVec2 {
        return ImVec2(topLeft.x + x * s, topLeft.y + y * s);
    };

    switch (type) {
    case Type::Player: {
        dl->AddCircle(P(12.0f, 7.25f), 3.5f * s, white, 24, t);
        dl->AddBezierCubic(
            P(4.75f, 20.0f),
            P(5.5f, 14.2f),
            P(18.5f, 14.2f),
            P(19.25f, 20.0f),
            white, t, 20
        );
        dl->AddLine(P(19.0f, 4.5f), P(19.0f, 8.5f), white, t);
        dl->AddLine(P(17.0f, 6.5f), P(21.0f, 6.5f), white, t);
        break;
    }

    case Type::World: {
        dl->AddCircle(P(12.0f, 12.0f), 8.75f * s, white, 32, t);
        dl->AddBezierCubic(P(12.0f, 3.25f), P(7.0f, 7.5f), P(7.0f, 16.5f), P(12.0f, 20.75f), white, t * 0.9f, 18);
        dl->AddBezierCubic(P(12.0f, 3.25f), P(17.0f, 7.5f), P(17.0f, 16.5f), P(12.0f, 20.75f), white, t * 0.9f, 18);
        dl->AddLine(P(3.8f, 9.25f), P(20.2f, 9.25f), white, t * 0.9f);
        dl->AddLine(P(3.8f, 14.75f), P(20.2f, 14.75f), white, t * 0.9f);
        break;
    }

    case Type::Visuals: {
        dl->AddBezierCubic(P(2.75f, 12.0f), P(6.5f, 6.0f), P(17.5f, 6.0f), P(21.25f, 12.0f), white, t, 20);
        dl->AddBezierCubic(P(2.75f, 12.0f), P(6.5f, 18.0f), P(17.5f, 18.0f), P(21.25f, 12.0f), white, t, 20);
        dl->AddCircle(P(12.0f, 12.0f), 2.85f * s, white, 24, t);
        break;
    }

    case Type::Fun: {
        ImVec2 top   = P(12.0f, 3.0f);
        ImVec2 rTop  = P(20.0f, 7.5f);
        ImVec2 rBot  = P(20.0f, 16.5f);
        ImVec2 bot   = P(12.0f, 21.0f);
        ImVec2 lBot  = P(4.0f, 16.5f);
        ImVec2 lTop  = P(4.0f, 7.5f);
        ImVec2 mid   = P(12.0f, 12.0f);
        ImVec2 poly[6] = { top, rTop, rBot, bot, lBot, lTop };
        dl->AddPolyline(poly, 6, white, ImDrawFlags_Closed, t);
        dl->AddLine(mid, rTop, white, t * 0.9f);
        dl->AddLine(mid, lTop, white, t * 0.9f);
        dl->AddLine(mid, bot,  white, t * 0.9f);
        break;
    }

    case Type::Scripts: {
        dl->AddLine(P(8.5f, 7.5f), P(4.0f, 12.0f), white, t);
        dl->AddLine(P(4.0f, 12.0f), P(8.5f, 16.5f), white, t);
        dl->AddLine(P(15.5f, 7.5f), P(20.0f, 12.0f), white, t);
        dl->AddLine(P(20.0f, 12.0f), P(15.5f, 16.5f), white, t);
        dl->AddLine(P(13.5f, 5.5f), P(10.5f, 18.5f), white, t);
        break;
    }

    case Type::Settings: {
        dl->AddLine(P(4.0f, 7.0f),  P(20.0f, 7.0f),  white, t);
        dl->AddLine(P(4.0f, 12.0f), P(20.0f, 12.0f), white, t);
        dl->AddLine(P(4.0f, 17.0f), P(20.0f, 17.0f), white, t);
        dl->AddCircleFilled(P(8.75f, 7.0f),   2.3f * s, white, 16);
        dl->AddCircleFilled(P(15.25f, 12.0f), 2.3f * s, white, 16);
        dl->AddCircleFilled(P(10.25f, 17.0f), 2.3f * s, white, 16);
        break;
    }

    case Type::Refresh: {
        dl->PathArcTo(P(12.0f, 12.0f), 7.5f * s, -2.5f, 2.2f, 24);
        dl->PathStroke(white, 0, t);
        dl->AddTriangleFilled(P(18.5f, 6.0f), P(14.0f, 6.0f), P(18.5f, 10.5f), white);
        break;
    }

    case Type::Move: {
        dl->AddLine(P(12.0f, 3.5f), P(12.0f, 20.5f), white, t);
        dl->AddLine(P(3.5f, 12.0f), P(20.5f, 12.0f), white, t);
        dl->AddTriangleFilled(P(12.0f, 2.5f), P(9.5f, 6.0f), P(14.5f, 6.0f), white);
        dl->AddTriangleFilled(P(12.0f, 21.5f), P(9.5f, 18.0f), P(14.5f, 18.0f), white);
        dl->AddTriangleFilled(P(2.5f, 12.0f), P(6.0f, 9.5f), P(6.0f, 14.5f), white);
        dl->AddTriangleFilled(P(21.5f, 12.0f), P(18.0f, 9.5f), P(18.0f, 14.5f), white);
        break;
    }

    case Type::Scale: {
        dl->AddRect(P(4.5f, 4.5f), P(19.5f, 19.5f), white, 2.0f * s, 0, t * 0.9f);
        dl->AddRectFilled(P(3.2f, 3.2f), P(6.8f, 6.8f), white);
        dl->AddRectFilled(P(17.2f, 3.2f), P(20.8f, 6.8f), white);
        dl->AddRectFilled(P(3.2f, 17.2f), P(6.8f, 20.8f), white);
        dl->AddRectFilled(P(17.2f, 17.2f), P(20.8f, 20.8f), white);
        break;
    }

    case Type::Hierarchy: {
        dl->AddRect(P(4.0f, 4.0f), P(10.5f, 10.5f), white, 1.5f * s, 0, t);
        dl->AddRect(P(13.5f, 4.0f), P(20.0f, 10.5f), white, 1.5f * s, 0, t);
        dl->AddRect(P(8.75f, 13.5f), P(15.25f, 20.0f), white, 1.5f * s, 0, t);
        dl->AddLine(P(7.25f, 10.5f), P(7.25f, 12.0f), white, t * 0.85f);
        dl->AddLine(P(16.75f, 10.5f), P(16.75f, 12.0f), white, t * 0.85f);
        dl->AddLine(P(7.25f, 12.0f), P(16.75f, 12.0f), white, t * 0.85f);
        dl->AddLine(P(12.0f, 12.0f), P(12.0f, 13.5f), white, t * 0.85f);
        break;
    }

    case Type::Inspector: {
        dl->AddRect(P(3.75f, 4.0f), P(20.25f, 20.0f), white, 2.25f * s, 0, t);
        dl->AddLine(P(7.5f, 9.25f), P(12.5f, 9.25f), white, t);
        dl->AddLine(P(7.5f, 13.0f), P(16.5f, 13.0f), white, t);
        dl->AddLine(P(7.5f, 16.75f), P(14.0f, 16.75f), white, t);
        dl->AddCircleFilled(P(16.25f, 9.25f), 1.5f * s, white, 12);
        break;
    }
    }
}

} // namespace DexIcons
