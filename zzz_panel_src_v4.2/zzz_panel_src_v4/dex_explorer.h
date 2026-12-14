#pragma once
#include <cstdint>

// ============================================================
// DEX Explorer v4 — Unity/IL2CPP object browser for ZZZ
//  * NO il2cpp_* export dependency (ZZZ strips them).
//    Class layout, field names, offsets and enums are read
//    directly from the game's custom Il2CppClass structures
//    (layout verified by the v11 runtime dump).
//  * Scene tree from the local avatar root (parents/children)
//    + UnityEngine.Resources.FindObjectsOfTypeAll(Type).
//  * Roblox-Dex-style UI: icon toolbar, filter box, hierarchy
//    tree, two-column properties grid, refresh button.
//  * PNG icons from icons/ folder (IconCache), vector fallback.
// ============================================================
namespace DexExplorer {
    void Init(uintptr_t gaBase);
    // Called every frame from the game's camera push (game thread):
    // executes commands + refreshes live values.
    void OnMainThreadTick(uintptr_t gaBase, void* playerTransform);
    // Player root GameObject — fed by hooks.cpp so the scene walk
    // always has a valid entry point.
    void SetPlayerRootGO(void* go);
    // UI (render thread)
    void Render();
    void RenderGizmoOverlay();
    // Resolve a managed method pointer by namespace/class/name —
    // used by hooks.cpp for TMPro (falls back to direct RVA).
    void* ResolveMethodPtr(const char* ns, const char* klassName, const char* methodName, int argCount);
}
