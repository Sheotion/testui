#include "dex_explorer.h"
#include "offsets.h"
#include "menu.h"
#include "imgui.h"
#include "dexui.h"
#include "dex_icons.h"
#include "icon_cache.h"
#include <windows.h>
#include <vector>
#include <string>
#include <mutex>
#include <cstring>
#include <cstdio>
#include <cmath>
#include <algorithm>
#include <unordered_set>

// ============================================================
// DEX Explorer v4 — Unity/IL2CPP object browser for ZZZ.
// NO il2cpp_* exports (ZZZ strips them). Everything resolves
// through dump-verified RVAs + the custom Il2CppClass layout:
//   object  +0x00 -> Il2CppClass*
//   klass   +0x10 -> TypeDefinition*  (field_count u16 @ +0x34)
//   klass   +0x50 -> name char*       (plaintext)
//   klass   +0x70 -> typeHierarchy Il2CppClass** (self-terminated)
//   klass   +0x78 -> FieldInfo* array (stride 0x20)
//   FieldInfo +0x00 name char* (+0x55D4B2DD13E74BB3 decrypt)
//   FieldInfo +0x08 Il2CppType* (^0x509DE2D74ED5EF79 decrypt)
//   FieldInfo +0x1C offset (^0x76BD8C98, mask 0xFFFFFF)
// Il2CppType: attrs u16 @ +0x08, type-enum u8 @ +0x0A.
// ============================================================

namespace {

constexpr uint64_t K_FIELD_NAME = 0x55D4B2DD13E74BB3ull;
constexpr uint64_t K_FIELD_TYPE = 0x509DE2D74ED5EF79ull;
constexpr uint32_t K_FIELD_OFF  = 0x76BD8C98u;

struct Vec3 { float x, y, z; };
using tGetPtrFn      = void*(__fastcall*)(void*, void*);
using tGetIntFn      = int(__fastcall*)(void*, void*);
using tGetBoolFn     = bool(__fastcall*)(void*, void*);
using tGetVec3Fn     = Vec3(__fastcall*)(void*, void*);
using tSetVec3Fn     = void(__fastcall*)(void*, const Vec3*, void*);
using tSetBoolFn     = void(__fastcall*)(void*, bool, void*);
using tSetIntFn      = void(__fastcall*)(void*, int, void*);
using tSetStrFn      = void(__fastcall*)(void*, void*, void*);
using tGetPtrIdxFn   = void*(__fastcall*)(void*, int, void*);
using tGetTypeFn     = void*(__fastcall*)(void*, void*);
using tFindAllFn     = void*(__fastcall*)(void*, void*);
using tGetCompsFn    = void*(__fastcall*)(void*, void*, void*);

static uintptr_t g_gaBase = 0;
static void*     s_playerRootGO = nullptr;   // provided by hooks.cpp each tick

// ---------------- SEH-safe helpers ----------------
static bool SafeRead(void* addr, void* out, size_t size) {
    if (!addr) return false;
    __try { memcpy(out, addr, size); return true; }
    __except (EXCEPTION_EXECUTE_HANDLER) { return false; }
}
template <typename T>
static bool SafeGet(void* addr, T& out) { return SafeRead(addr, &out, sizeof(T)); }
static void* SafePtr(void* addr) { void* p = nullptr; SafeGet(addr, p); return p; }
static uint16_t SafeWord(void* addr) { uint16_t v = 0; SafeGet(addr, v); return v; }
static uint8_t  SafeByte(void* addr) { uint8_t v = 0; SafeGet(addr, v); return v; }
static bool SafeWrite(void* addr, const void* val, size_t size) {
    if (!addr) return false;
    __try { memcpy(addr, val, size); return true; }
    __except (EXCEPTION_EXECUTE_HANDLER) { return false; }
}
static bool IsUnityAlive(void* obj) {
    if (!obj) return false;
    void* cached = nullptr;
    if (!SafeGet((void*)((uintptr_t)obj + 0x10), cached)) return false;
    return cached != nullptr;
}
// C2712 note: MSVC forbids __try in functions that own objects needing
// unwinding (std::string etc.). The SEH part lives in a raw helper that
// only touches PODs; the std::string is built outside the guarded region.
static int ReadCStrRaw(const char* p, char* out, int maxLen) {
    __try {
        int i = 0;
        for (; i < maxLen && p[i]; ++i) out[i] = p[i];
        return i;
    } __except (EXCEPTION_EXECUTE_HANDLER) { return -1; }
}
static std::string ReadCStr(void* charPtr, int maxLen = 128) {
    if (!charPtr || maxLen <= 0) return "";
    if (maxLen > 256) maxLen = 256;
    char buf[256] = {};
    int n = ReadCStrRaw((const char*)charPtr, buf, maxLen);
    if (n <= 0) return "";
    return std::string(buf, (size_t)n);
}
static std::string ReadIl2CppStr(void* strObj) {
    if (!strObj) return "";
    int len = 0;
    if (!SafeGet((void*)((uintptr_t)strObj + 0x10), len)) return "";
    if (len <= 0 || len > 512) return "";
    wchar_t wbuf[513] = {};
    if (!SafeRead((void*)((uintptr_t)strObj + 0x14), wbuf, (size_t)len * sizeof(wchar_t))) return "";
    char cbuf[1025] = {};
    WideCharToMultiByte(CP_UTF8, 0, wbuf, len, cbuf, sizeof(cbuf) - 1, nullptr, nullptr);
    return std::string(cbuf);
}

// ---------------- class-layout reflection ----------------
static void* ObjKlass(void* obj) { return SafePtr(obj); }
static std::string KlassName(void* klass) {
    if (!klass) return "";
    return ReadCStr(SafePtr((void*)((uintptr_t)klass + 0x50)));
}
static uint16_t KlassFieldCount(void* klass) {
    void* td = SafePtr((void*)((uintptr_t)klass + 0x10));
    if (!td) return 0;
    return SafeWord((void*)((uintptr_t)td + 0x34));
}
static void* KlassFields(void* klass) {
    return SafePtr((void*)((uintptr_t)klass + 0x78));
}
static void* FindAncestorClass(void* klass, const char* ancestorName) {
    if (!klass || !ancestorName) return nullptr;
    void** hier = (void**)SafePtr((void*)((uintptr_t)klass + 0x70));
    if (!hier) return nullptr;
    for (int i = 0; i < 32; ++i) {
        void* k = nullptr;
        if (!SafeGet(&hier[i], k) || !k) break;
        if (k == klass) break;
        if (KlassName(k) == ancestorName) return k;
    }
    return nullptr;
}

struct DexFieldInfo {
    std::string name;
    uint8_t  typeEnum = 0;
    bool     isStatic = false;
    bool     isConst  = false;
    uint32_t offset   = 0;
    bool     bVal = false;
    int32_t  iVal = 0;
    float    fVal = 0.f;
    double   dVal = 0.0;
    Vec3     vVal = {};
    std::string sVal;
    void*    rawField = nullptr;
};

static bool ParseField(void* fi, DexFieldInfo& out) {
    uintptr_t enc = 0;
    if (!SafeGet(fi, enc)) return false;
    if (enc) out.name = ReadCStr((void*)(enc - K_FIELD_NAME), 96);
    if (out.name.empty()) out.name = "field";
    uintptr_t tpEnc = 0;
    SafeGet((void*)((uintptr_t)fi + 0x08), tpEnc);
    if (tpEnc) {
        void* tp = (void*)(tpEnc ^ K_FIELD_TYPE);
        uint16_t attrs = 0;
        SafeGet((void*)((uintptr_t)tp + 0x08), attrs);
        out.typeEnum = SafeByte((void*)((uintptr_t)tp + 0x0A));
        out.isStatic = (attrs & 0x0010) != 0;
        out.isConst  = (attrs & 0x0040) != 0;
    }
    uint32_t encOff = 0;
    SafeGet((void*)((uintptr_t)fi + 0x1C), encOff);
    out.offset = (encOff ^ K_FIELD_OFF) & 0x00FFFFFF;
    out.rawField = fi;
    return true;
}

static void ReadFieldValue(void* instance, DexFieldInfo& f) {
    if (!instance || f.isStatic || f.isConst || f.offset == 0) return;
    void* addr = (void*)((uintptr_t)instance + f.offset);
    switch (f.typeEnum) {
        case 2:   SafeGet(addr, f.bVal); break;
        case 6:   { int8_t v = 0;  SafeGet(addr, v); f.iVal = v; } break;
        case 7:   { uint8_t v = 0; SafeGet(addr, v); f.iVal = v; } break;
        case 3:   { int16_t v = 0; SafeGet(addr, v); f.iVal = v; } break;
        case 8:
        case 9:   SafeGet(addr, f.iVal); break;
        case 0x0C: SafeGet(addr, f.fVal); break;
        case 0x0B: SafeGet(addr, f.dVal); break;
        case 0x0E: f.sVal = ReadIl2CppStr(SafePtr(addr)); break;
        case 0x11: SafeGet(addr, f.vVal); break;
        default: break;
    }
}

static bool WriteFieldValue(void* instance, DexFieldInfo& f) {
    if (!instance || f.isStatic || f.isConst || f.offset == 0) return false;
    void* addr = (void*)((uintptr_t)instance + f.offset);
    switch (f.typeEnum) {
        case 2:   return SafeWrite(addr, &f.bVal, 1);
        case 6:   { int8_t v = (int8_t)f.iVal;   return SafeWrite(addr, &v, 1); }
        case 7:   { uint8_t v = (uint8_t)f.iVal; return SafeWrite(addr, &v, 1); }
        case 3:   { int16_t v = (int16_t)f.iVal; return SafeWrite(addr, &v, 2); }
        case 8:
        case 9:   return SafeWrite(addr, &f.iVal, 4);
        case 0x0C: return SafeWrite(addr, &f.fVal, 4);
        case 0x0B: return SafeWrite(addr, &f.dVal, 8);
        case 0x11: return SafeWrite(addr, &f.vVal, 12);
        default:  return false;
    }
}

// ---------------- snapshot data ----------------
struct DexComponentInfo {
    void*       ptr        = nullptr;
    void*       klass      = nullptr;
    std::string className;
    bool        isBehaviour= false;
    bool        enabled    = true;
    std::string icon;
    std::vector<DexFieldInfo> fields;
};

struct DexNode {
    void*       go          = nullptr;
    void*       tf          = nullptr;
    void*       parentTf    = nullptr;
    std::string name;
    std::string iconName;
    bool        activeSelf  = true;
    int         childCount  = 0;
    std::vector<int> children;
    UINT        lastDrawn   = 0;   // v4.2: duplicate-submission guard
};

enum class GizmoMode { None = 0, Move = 1, Scale = 2 };

struct DexCmd {
    enum Type {
        RefreshTree, SelectGO, SetActive, SetName, SetTag, SetLayer,
        SetPos, SetEuler, SetScale, CloneGO, DestroyGO, TeleportPlayer,
        SetCompEnabled, SetFieldVal
    } type;
    void*       targetGo   = nullptr;
    void*       targetComp = nullptr;
    void*       rawField   = nullptr;
    void*       rawFieldInstance = nullptr;
    bool        bVal       = false;
    int         iVal       = 0;
    int         fieldType  = 0;
    float       fVal       = 0.f;
    Vec3        vVal       = {};
    std::string sVal;
    DexFieldInfo fieldInfo;
};

struct DexState {
    std::mutex           mtx;
    bool                 refreshQueued   = true;
    ULONGLONG            lastAutoRefresh = 0;
    int                  objSourceMode    = 0; // 0 walk, 2 merged
    std::vector<DexNode> nodes;
    std::vector<int>     rootIndices;
    void*                selectedGo      = nullptr;
    void*                selectedTf      = nullptr;
    std::string          selName;
    std::string          selTag;
    int                  selLayer        = 0;
    bool                 selActive       = true;
    bool                 selAlive        = false;
    Vec3                 selPos          = {};
    Vec3                 selEuler        = {};
    Vec3                 selScale        = { 1.f, 1.f, 1.f };
    std::vector<DexComponentInfo> selComponents;
    std::vector<DexCmd>  cmdQueue;
    GizmoMode            gizmoMode       = GizmoMode::None;
    bool                 gizmoVisible    = false;
    ImVec2               gizmoOrigin     = {};
    ImVec2               gizmoEndX       = {};
    ImVec2               gizmoEndY       = {};
    ImVec2               gizmoEndZ       = {};
    int                  activeAxis      = -1;
    // v4.2 (17a): set by the render thread while the user is dragging the
    // Position/Rotation/Scale widgets — the game-thread live refresh
    // pauses so it doesn't fight the drag and snap values back.
    bool                 uiEditingTransform = false;
    // v4.2 (17f): multi-select support (Ctrl toggle / Shift range)
    std::vector<void*>   selectedGos;
    void*                selectAnchor    = nullptr;
    // v4.2 (17e/17g): per-frame duplicate-submission guard — if a node
    // were somehow drawn twice in one frame (bad parent links), we skip
    // the duplicate instead of submitting the same ImGui ID twice.
    UINT                 frameStamp      = 0;
} g_dex;

static UINT s_drawFrame = 0;             // incremented once per Render() call
static std::vector<int>* s_visibleOrderScratch = nullptr;  // draw order for Shift-range select

static bool g_capFindAll    = true;
static bool g_capComponents = true;
static void* g_fakeTypeBuf  = nullptr;
static char g_searchBuf[128] = "";
static char g_renameBuf[128] = "";
static char g_tagBuf[64]     = "";
static char g_propSearch[64] = "";
static void* g_lastEditGo    = nullptr;
static std::string g_statusMsg;
static int  s_selPropTab     = 0;

// ---------------- tree building (game thread) ----------------
static std::vector<std::pair<void*, int>>* s_tfToIdxScratch = nullptr;
// v4.2: GO dedupe set — guarantees one node per GameObject per rebuild
static std::unordered_set<void*> s_builtGOs;

static void BuildNode(void* go) {
    if (!go || !g_gaBase || !Offsets::RVA_GO_GetTransform) return;
    if (s_builtGOs.count(go)) return;          // v4.2: never build the same GO twice
    void* tf = ((tGetPtrFn)(g_gaBase + Offsets::RVA_GO_GetTransform))(go, nullptr);
    if (!tf) return;
    s_builtGOs.insert(go);
    DexNode n;
    n.go = go;
    n.tf = tf;
    if (Offsets::RVA_Transform_GetParent)
        n.parentTf = ((tGetPtrFn)(g_gaBase + Offsets::RVA_Transform_GetParent))(tf, nullptr);
    if (Offsets::RVA_Object_GetName)
        n.name = ReadIl2CppStr(((tGetPtrFn)(g_gaBase + Offsets::RVA_Object_GetName))(go, nullptr));
    if (n.name.empty()) n.name = "(Unnamed)";
    n.activeSelf = Offsets::RVA_GO_GetActiveSelf
        ? ((tGetBoolFn)(g_gaBase + Offsets::RVA_GO_GetActiveSelf))(go, nullptr) : true;
    n.childCount = Offsets::RVA_Transform_GetChildCount
        ? ((tGetIntFn)(g_gaBase + Offsets::RVA_Transform_GetChildCount))(tf, nullptr) : 0;
    n.iconName = go == s_playerRootGO ? "player" : "entities";
    int idx = (int)g_dex.nodes.size();
    if (s_tfToIdxScratch) s_tfToIdxScratch->push_back({ tf, idx });
    g_dex.nodes.push_back(std::move(n));
}

static void WalkChildren(int nodeIdx, int depth) {
    if (nodeIdx < 0 || nodeIdx >= (int)g_dex.nodes.size() || depth > 20) return;
    DexNode& parent = g_dex.nodes[nodeIdx];
    if (!parent.tf || !Offsets::RVA_Transform_GetChild || !Offsets::RVA_Transform_GetChildCount) return;
    int cnt = ((tGetIntFn)(g_gaBase + Offsets::RVA_Transform_GetChildCount))(parent.tf, nullptr);
    if (cnt <= 0 || cnt > 256) return;
    for (int c = 0; c < cnt; ++c) {
        void* ctf = ((tGetPtrIdxFn)(g_gaBase + Offsets::RVA_Transform_GetChild))(parent.tf, c, nullptr);
        if (!ctf) continue;
        void* cgo = nullptr;
        if (Offsets::RVA_Component_GetGameObject)
            cgo = ((tGetPtrFn)(g_gaBase + Offsets::RVA_Component_GetGameObject))(ctf, nullptr);
        if (!cgo || !IsUnityAlive(cgo) || s_builtGOs.count(cgo)) continue;
        BuildNode(cgo);
        // v4.2 (17e/17g fix): BuildNode silently skips children whose
        // transform can't be resolved — the old code linked whatever node
        // happened to be LAST in the list, attaching the same index to
        // multiple parents → duplicate IDs → ImGui "error 2" + context
        // menus rendered 2-4x. Only link when the node we just built IS
        // this child.
        int idx = (int)g_dex.nodes.size() - 1;
        if (idx < 0 || idx == nodeIdx || g_dex.nodes[idx].go != cgo) continue;
        g_dex.nodes[nodeIdx].children.push_back(idx);
        WalkChildren(idx, depth + 1);
    }
}

// Fabricated reflection-Type for UnityEngine.Component:
// clone a real RuntimeType object, swap its class pointer.
// v4.2 C2712 FIX: no heap allocation inside __try (new[] requires
// unwinding, which MSVC forbids in SEH functions) — use a static POD
// buffer; it's a one-time cached fake type anyway.
static unsigned char s_fakeTypeStorage[0x40];
static void BuildFakeComponentType(void* anyComponent) {
    if (g_fakeTypeBuf || !anyComponent || !g_gaBase || !Offsets::RVA_Object_GetType) return;
    void* rt = nullptr;
    __try {
        rt = ((tGetTypeFn)(g_gaBase + Offsets::RVA_Object_GetType))(anyComponent, nullptr);
    } __except (EXCEPTION_EXECUTE_HANDLER) { rt = nullptr; }
    if (!rt) return;
    void* compKlass = FindAncestorClass(ObjKlass(anyComponent), "Component");
    if (!compKlass) return;
    if (!SafeRead(rt, s_fakeTypeStorage, sizeof(s_fakeTypeStorage))) return;
    *(void**)(s_fakeTypeStorage + 0x10) = compKlass;
    g_fakeTypeBuf = s_fakeTypeStorage;
}

// ---------------- SEH-wrapped game calls (C2712-safe) ----------------
// Same rule as ReadCStrRaw: these helpers contain ONLY PODs, so __try is
// legal. Callers with std::vector/std::string locals stay outside SEH.
struct FindAllRes { void* arr; bool faulted; };
static FindAllRes TryFindAllGOs(void* typeOwner) {
    FindAllRes r{ nullptr, false };
    __try {
        void* goType = ((tGetTypeFn)(g_gaBase + Offsets::RVA_Object_GetType))(typeOwner, nullptr);
        if (goType) r.arr = ((tFindAllFn)(g_gaBase + Offsets::RVA_Resources_FindAll))(goType, nullptr);
    } __except (EXCEPTION_EXECUTE_HANDLER) { r.faulted = true; }
    return r;
}
struct GetCompsRes { void* arr; bool faulted; };
static GetCompsRes TryGetComponents(void* go, void* fakeType) {
    GetCompsRes r{ nullptr, false };
    __try {
        r.arr = ((tGetCompsFn)(g_gaBase + Offsets::RVA_GO_GetComponentsWrap))(go, fakeType, nullptr);
    } __except (EXCEPTION_EXECUTE_HANDLER) { r.faulted = true; }
    return r;
}
static bool TryGetBehaviourEnabled(void* comp, bool* faulted) {
    *faulted = false;
    __try {
        return ((tGetBoolFn)(g_gaBase + Offsets::RVA_Behaviour_GetEnabled))(comp, nullptr);
    } __except (EXCEPTION_EXECUTE_HANDLER) { *faulted = true; return true; }
}
static void* TryInstantiateGO(void* go) {
    __try {
        return ((void*(__fastcall*)(void*, void*))(g_gaBase + Offsets::RVA_Object_Instantiate))(go, nullptr);
    } __except (EXCEPTION_EXECUTE_HANDLER) { return nullptr; }
}
static void* TryMakeIl2CppStr(const char* s, int len) {
    void* out = nullptr;
    __try {
        out = ((void*(__fastcall*)(int, void*))(g_gaBase + Offsets::RVA_String_FastAlloc))(len, nullptr);
        if (out) {
            wchar_t* dst = (wchar_t*)((uintptr_t)out + 0x14);
            for (int i = 0; i < len; ++i) dst[i] = (wchar_t)(unsigned char)s[i];
        }
    } __except (EXCEPTION_EXECUTE_HANDLER) { out = nullptr; }
    return out;
}

static void RebuildSceneTree(void* playerTransform) {
    g_dex.nodes.clear();
    g_dex.rootIndices.clear();
    s_builtGOs.clear();
    if (!g_gaBase) return;

    std::vector<std::pair<void*, int>> tfToIdx;
    s_tfToIdxScratch = &tfToIdx;

    // ---- source B first: scene walk from player root (always available) ----
    void* startGO = s_playerRootGO;
    if (!startGO && playerTransform && Offsets::RVA_Component_GetGameObject)
        startGO = ((tGetPtrFn)(g_gaBase + Offsets::RVA_Component_GetGameObject))(playerTransform, nullptr);
    if (startGO && IsUnityAlive(startGO)) {
        void* go = startGO;
        void* topGO = go;
        for (int guard = 0; go && guard < 64; ++guard) {
            void* tf = Offsets::RVA_GO_GetTransform
                ? ((tGetPtrFn)(g_gaBase + Offsets::RVA_GO_GetTransform))(go, nullptr) : nullptr;
            void* pTf = (tf && Offsets::RVA_Transform_GetParent)
                ? ((tGetPtrFn)(g_gaBase + Offsets::RVA_Transform_GetParent))(tf, nullptr) : nullptr;
            if (!pTf) break;
            void* pGO = (pTf && Offsets::RVA_Component_GetGameObject)
                ? ((tGetPtrFn)(g_gaBase + Offsets::RVA_Component_GetGameObject))(pTf, nullptr) : nullptr;
            if (!pGO || !IsUnityAlive(pGO)) break;
            topGO = pGO; go = pGO;
        }
        BuildNode(topGO);
        WalkChildren(0, 0);
    }

    // ---- source A: Resources.FindObjectsOfTypeAll(GameObject type) ----
    std::vector<void*> foundGOs;
    if (g_capFindAll && Offsets::RVA_Object_GetType && Offsets::RVA_Resources_FindAll) {
        void* typeOwner = s_playerRootGO ? s_playerRootGO : (startGO ? startGO : nullptr);
        if (typeOwner) {
            FindAllRes fr = TryFindAllGOs(typeOwner);
            if (fr.faulted) {
                g_capFindAll = false;
            } else if (fr.arr) {
                int len = 0;
                if (SafeGet((void*)((uintptr_t)fr.arr + 0x18), len) && len > 0 && len < 16000) {
                    foundGOs.reserve(len);
                    for (int i = 0; i < len; ++i) {
                        void* o = SafePtr((void*)((uintptr_t)fr.arr + 0x20 + (size_t)i * sizeof(void*)));
                        if (o && IsUnityAlive(o)) foundGOs.push_back(o);
                    }
                }
            }
        }
    }

    if (!foundGOs.empty()) {
        std::vector<void*> known;
        known.reserve(g_dex.nodes.size());
        for (auto& n : g_dex.nodes) known.push_back(n.go);
        std::sort(known.begin(), known.end());
        int added = 0;
        for (void* go : foundGOs) {
            if (std::binary_search(known.begin(), known.end(), go)) continue;
            BuildNode(go);
            if (++added > 3000) break;
        }
        g_dex.objSourceMode = 2;
    }

    s_tfToIdxScratch = nullptr;

    // ---- link parents ----
    std::sort(tfToIdx.begin(), tfToIdx.end(), [](const auto& a, const auto& b) { return a.first < b.first; });
    for (int i = 0; i < (int)g_dex.nodes.size(); ++i) {
        void* pTf = g_dex.nodes[i].parentTf;
        if (!pTf) { g_dex.rootIndices.push_back(i); continue; }
        auto it = std::lower_bound(tfToIdx.begin(), tfToIdx.end(), pTf,
            [](const auto& pair, void* key) { return pair.first < key; });
        if (it != tfToIdx.end() && it->first == pTf && it->second != i)
            g_dex.nodes[it->second].children.push_back(i);
        else
            g_dex.rootIndices.push_back(i);
    }
    for (auto& n : g_dex.nodes) std::sort(n.children.begin(), n.children.end());
}

// ---------------- selected object inspection (game thread) ----------------
static void InspectSelectedObject(void* go) {
    g_dex.selComponents.clear();
    g_dex.selAlive = false;
    if (!go || !g_gaBase || !IsUnityAlive(go)) return;
    void* tf = Offsets::RVA_GO_GetTransform
        ? ((tGetPtrFn)(g_gaBase + Offsets::RVA_GO_GetTransform))(go, nullptr) : nullptr;
    if (!tf) return;
    g_dex.selectedTf = tf;
    g_dex.selAlive   = true;
    if (Offsets::RVA_Object_GetName)
        g_dex.selName = ReadIl2CppStr(((tGetPtrFn)(g_gaBase + Offsets::RVA_Object_GetName))(go, nullptr));
    if (Offsets::RVA_GO_GetTag)
        g_dex.selTag  = ReadIl2CppStr(((tGetPtrFn)(g_gaBase + Offsets::RVA_GO_GetTag))(go, nullptr));
    if (Offsets::RVA_GO_GetLayer)
        g_dex.selLayer  = ((tGetIntFn)(g_gaBase + Offsets::RVA_GO_GetLayer))(go, nullptr);
    if (Offsets::RVA_GO_GetActiveSelf)
        g_dex.selActive = ((tGetBoolFn)(g_gaBase + Offsets::RVA_GO_GetActiveSelf))(go, nullptr);
    if (Offsets::RVA_Transform_GetPosition)
        g_dex.selPos   = ((tGetVec3Fn)(g_gaBase + Offsets::RVA_Transform_GetPosition))(tf, nullptr);
    if (Offsets::RVA_Transform_GetEuler)
        g_dex.selEuler = ((tGetVec3Fn)(g_gaBase + Offsets::RVA_Transform_GetEuler))(tf, nullptr);
    if (Offsets::RVA_Transform_GetLocalScale)
        g_dex.selScale = ((tGetVec3Fn)(g_gaBase + Offsets::RVA_Transform_GetLocalScale))(tf, nullptr);

    if (!g_capComponents) return;
    if (!g_fakeTypeBuf) BuildFakeComponentType(tf);
    if (!g_fakeTypeBuf) { g_capComponents = false; return; }

    void* arr = nullptr;
    GetCompsRes gc = TryGetComponents(go, g_fakeTypeBuf);
    if (gc.faulted) { g_capComponents = false; return; }
    arr = gc.arr;
    if (!arr) return;
    int len = 0;
    if (!SafeGet((void*)((uintptr_t)arr + 0x18), len) || len <= 0 || len > 128) return;

    for (int i = 0; i < len; ++i) {
        void* comp = SafePtr((void*)((uintptr_t)arr + 0x20 + (size_t)i * sizeof(void*)));
        if (!comp || !IsUnityAlive(comp)) continue;
        DexComponentInfo ci;
        ci.ptr   = comp;
        ci.klass = ObjKlass(comp);
        ci.className = KlassName(ci.klass);
        if (ci.className.empty()) ci.className = "Component";
        ci.icon = IconCache::IconForComponent(ci.className);
        ci.isBehaviour = ci.className.find("Behaviour") != std::string::npos ||
                         ci.className.find("Animator")  != std::string::npos ||
                         ci.className.find("Controller") != std::string::npos ||
                         ci.className.find("Source")    != std::string::npos ||
                         ci.className.find("Light")     != std::string::npos ||
                         ci.className.find("Renderer")  != std::string::npos ||
                         ci.className.find("Collider")  != std::string::npos ||
                         ci.className.find("Camera")    != std::string::npos ||
                         ci.className.find("Motor")     != std::string::npos ||
                         FindAncestorClass(ci.klass, "Behaviour") != nullptr;
        if (ci.isBehaviour && Offsets::RVA_Behaviour_GetEnabled) {
            bool faulted = false;
            ci.enabled = TryGetBehaviourEnabled(comp, &faulted);
            if (faulted) ci.enabled = true;
        }
        uint16_t fcnt = KlassFieldCount(ci.klass);
        void* farr = KlassFields(ci.klass);
        if (fcnt > 48) fcnt = 48;
        for (uint16_t fi = 0; fi < fcnt && farr; ++fi) {
            void* f = (void*)((uintptr_t)farr + (size_t)fi * 0x20);
            DexFieldInfo df;
            if (!ParseField(f, df)) break;
            if (df.isStatic || df.isConst || df.name == "value__") continue;
            if (df.offset == 0 || df.offset >= 0x4000) continue;
            ReadFieldValue(comp, df);
            ci.fields.push_back(std::move(df));
        }
        g_dex.selComponents.push_back(std::move(ci));
    }
}

} // namespace

// ============================================================
// Public API
// ============================================================
void DexExplorer::Init(uintptr_t gaBase) {
    g_gaBase = gaBase;
}

void* DexExplorer::ResolveMethodPtr(const char*, const char*, const char*, int) {
    // Export-free build: method resolution happens through dump-verified
    // RVAs in offsets.h (ZZZ does not export il2cpp_*).
    return nullptr;
}

void DexExplorer::OnMainThreadTick(uintptr_t gaBase, void* playerTransform) {
    if (!gaBase) return;
    g_gaBase = gaBase;
    std::lock_guard<std::mutex> lock(g_dex.mtx);

    // auto refresh (config value = seconds; 0 = off)
    if (g_cfg.dex_auto_refresh > 0.0f) {
        ULONGLONG now = GetTickCount64();
        if (now - g_dex.lastAutoRefresh >= (ULONGLONG)(g_cfg.dex_auto_refresh * 1000.0f)) {
            g_dex.lastAutoRefresh = now;
            g_dex.refreshQueued = true;
        }
    }

    if (g_dex.refreshQueued) {
        g_dex.refreshQueued = false;
        RebuildSceneTree(playerTransform);
        if (g_dex.selectedGo && IsUnityAlive(g_dex.selectedGo))
            InspectSelectedObject(g_dex.selectedGo);
    }

    for (const auto& c : g_dex.cmdQueue) {
        switch (c.type) {
            case DexCmd::RefreshTree:
                RebuildSceneTree(playerTransform);
                if (g_dex.selectedGo && IsUnityAlive(g_dex.selectedGo))
                    InspectSelectedObject(g_dex.selectedGo);
                break;
            case DexCmd::SelectGO:
                g_dex.selectedGo = c.targetGo;
                InspectSelectedObject(c.targetGo);
                break;
            case DexCmd::SetActive:
                if (IsUnityAlive(c.targetGo) && Offsets::RVA_GO_SetActive)
                    ((tSetBoolFn)(gaBase + Offsets::RVA_GO_SetActive))(c.targetGo, c.bVal, nullptr);
                break;
            case DexCmd::SetName:
                if (IsUnityAlive(c.targetGo) && Offsets::RVA_Object_SetName && Offsets::RVA_String_FastAlloc) {
                    void* s = TryMakeIl2CppStr(c.sVal.c_str(), (int)c.sVal.size());
                    if (s) ((tSetStrFn)(gaBase + Offsets::RVA_Object_SetName))(c.targetGo, s, nullptr);
                }
                break;
            case DexCmd::SetTag:
                if (IsUnityAlive(c.targetGo) && Offsets::RVA_GO_SetTag && Offsets::RVA_String_FastAlloc) {
                    void* s = TryMakeIl2CppStr(c.sVal.c_str(), (int)c.sVal.size());
                    if (s) ((tSetStrFn)(gaBase + Offsets::RVA_GO_SetTag))(c.targetGo, s, nullptr);
                }
                break;
            case DexCmd::SetLayer:
                if (IsUnityAlive(c.targetGo) && Offsets::RVA_GO_SetLayer)
                    ((tSetIntFn)(gaBase + Offsets::RVA_GO_SetLayer))(c.targetGo, c.iVal, nullptr);
                break;
            case DexCmd::SetPos:
            case DexCmd::SetEuler:
            case DexCmd::SetScale: {
                if (!IsUnityAlive(c.targetGo) || !Offsets::RVA_GO_GetTransform) break;
                void* tf = ((tGetPtrFn)(gaBase + Offsets::RVA_GO_GetTransform))(c.targetGo, nullptr);
                if (!IsUnityAlive(tf)) break;
                uintptr_t rva = (c.type == DexCmd::SetPos)   ? Offsets::RVA_Transform_SetPosition
                              : (c.type == DexCmd::SetEuler) ? Offsets::RVA_Transform_SetEuler
                                                             : Offsets::RVA_Transform_SetLocalScale;
                if (rva) ((tSetVec3Fn)(gaBase + rva))(tf, &c.vVal, nullptr);
                // v4.2 (17a): re-read the transform AFTER writing so the
                // inspector reflects the game's actual (normalized) state —
                // Unity stores quaternions; euler readback is authoritative.
                if (g_dex.selectedTf == tf) {
                    if (rva == Offsets::RVA_Transform_SetPosition && Offsets::RVA_Transform_GetPosition)
                        g_dex.selPos = ((tGetVec3Fn)(gaBase + Offsets::RVA_Transform_GetPosition))(tf, nullptr);
                    if (c.type == DexCmd::SetEuler && Offsets::RVA_Transform_GetEuler)
                        g_dex.selEuler = ((tGetVec3Fn)(gaBase + Offsets::RVA_Transform_GetEuler))(tf, nullptr);
                    if (c.type == DexCmd::SetScale && Offsets::RVA_Transform_GetLocalScale)
                        g_dex.selScale = ((tGetVec3Fn)(gaBase + Offsets::RVA_Transform_GetLocalScale))(tf, nullptr);
                }
                break;
            }
            case DexCmd::CloneGO:
                if (IsUnityAlive(c.targetGo) && Offsets::RVA_Object_Instantiate) {
                    void* cloned = TryInstantiateGO(c.targetGo);
                    if (cloned) { g_dex.selectedGo = cloned; InspectSelectedObject(cloned); RebuildSceneTree(playerTransform); }
                }
                break;
            case DexCmd::DestroyGO:
                if (IsUnityAlive(c.targetGo) && Offsets::RVA_Object_Destroy) {
                    ((void(__fastcall*)(void*, void*))(gaBase + Offsets::RVA_Object_Destroy))(c.targetGo, nullptr);
                    if (g_dex.selectedGo == c.targetGo) { g_dex.selectedGo = nullptr; g_dex.selAlive = false; }
                    RebuildSceneTree(playerTransform);
                }
                break;
            case DexCmd::TeleportPlayer:
                if (IsUnityAlive(c.targetGo) && IsUnityAlive(playerTransform) && Offsets::RVA_GO_GetTransform) {
                    void* tf = ((tGetPtrFn)(gaBase + Offsets::RVA_GO_GetTransform))(c.targetGo, nullptr);
                    if (IsUnityAlive(tf) && Offsets::RVA_Transform_GetPosition && Offsets::RVA_Transform_SetPosition) {
                        Vec3 p = ((tGetVec3Fn)(gaBase + Offsets::RVA_Transform_GetPosition))(tf, nullptr);
                        ((tSetVec3Fn)(gaBase + Offsets::RVA_Transform_SetPosition))(playerTransform, &p, nullptr);
                    }
                }
                break;
            case DexCmd::SetCompEnabled:
                if (IsUnityAlive(c.targetComp) && Offsets::RVA_Behaviour_SetEnabled)
                    ((void(__fastcall*)(void*, bool, void*))(gaBase + Offsets::RVA_Behaviour_SetEnabled))(c.targetComp, c.bVal, nullptr);
                break;
            case DexCmd::SetFieldVal:
                if (IsUnityAlive(c.targetComp))
                    WriteFieldValue(c.targetComp, const_cast<DexFieldInfo&>(c.fieldInfo));
                break;
        }
    }
    g_dex.cmdQueue.clear();

    // live-refresh selected values + gizmo projection
    g_dex.gizmoVisible = false;
    if (g_dex.selectedGo && g_dex.selAlive) {
        if (!IsUnityAlive(g_dex.selectedGo)) {
            g_dex.selAlive = false;
        } else {
            void* tf = g_dex.selectedTf;
            // v4.2 (17a): refresh ALL transform channels (the old code only
            // re-read position — rotation/scale went stale immediately after
            // selection, which is why Rotation "displayed wrong values"),
            // but PAUSE while the user is actively dragging in the inspector
            // so the refresh doesn't fight the edit and snap values back.
            if (tf && !g_dex.uiEditingTransform) {
                if (Offsets::RVA_Transform_GetPosition)
                    g_dex.selPos = ((tGetVec3Fn)(gaBase + Offsets::RVA_Transform_GetPosition))(tf, nullptr);
                if (Offsets::RVA_Transform_GetEuler)
                    g_dex.selEuler = ((tGetVec3Fn)(gaBase + Offsets::RVA_Transform_GetEuler))(tf, nullptr);
                if (Offsets::RVA_Transform_GetLocalScale)
                    g_dex.selScale = ((tGetVec3Fn)(gaBase + Offsets::RVA_Transform_GetLocalScale))(tf, nullptr);
            }
            if (g_dex.gizmoMode != GizmoMode::None && tf && Offsets::RVA_Camera_GetMain && Offsets::RVA_Camera_WorldToScreen) {
                void* cam = ((void*(__fastcall*)(void*))(gaBase + Offsets::RVA_Camera_GetMain))(nullptr);
                if (IsUnityAlive(cam)) {
                    Vec3 pos = g_dex.selPos;
                    auto fnW2S = (Vec3(__fastcall*)(void*, const Vec3*, void*))(gaBase + Offsets::RVA_Camera_WorldToScreen);
                    Vec3 s0 = fnW2S(cam, &pos, nullptr);
                    if (s0.z > 0.1f) {
                        float sh = ImGui::GetIO().DisplaySize.y;
                        Vec3 px = { pos.x + 1.2f, pos.y, pos.z };
                        Vec3 py = { pos.x, pos.y + 1.2f, pos.z };
                        Vec3 pz = { pos.x, pos.y, pos.z + 1.2f };
                        Vec3 sx = fnW2S(cam, &px, nullptr);
                        Vec3 sy = fnW2S(cam, &py, nullptr);
                        Vec3 sz = fnW2S(cam, &pz, nullptr);
                        g_dex.gizmoOrigin  = ImVec2(s0.x, sh - s0.y);
                        g_dex.gizmoEndX    = ImVec2(sx.x, sh - sx.y);
                        g_dex.gizmoEndY    = ImVec2(sy.x, sh - sy.y);
                        g_dex.gizmoEndZ    = ImVec2(sz.x, sh - sz.y);
                        g_dex.gizmoVisible = true;
                    }
                }
            }
        }
    }
}

void DexExplorer::SetPlayerRootGO(void* go) { s_playerRootGO = go; }

// ============================================================
// UI — Roblox-Dex-style layout (render thread)
// ============================================================
namespace {

// v4.2 (17f): Ctrl-click toggles one object in/out of the selection set,
// Shift-click selects the range from the anchor to the clicked item
// (over this frame's visible draw order), plain click = single select.
static void HandleTreeClick(void* go) {
    ImGuiIO& io = ImGui::GetIO();
    if (io.KeyCtrl) {
        auto& sel = g_dex.selectedGos;
        auto it = std::find(sel.begin(), sel.end(), go);
        if (it != sel.end()) sel.erase(it);
        else                 sel.push_back(go);
        g_dex.selectAnchor = go;
    } else if (io.KeyShift && g_dex.selectAnchor && s_visibleOrderScratch) {
        int a = -1, b = -1;
        for (int i = 0; i < (int)s_visibleOrderScratch->size(); ++i) {
            void* g = g_dex.nodes[(*s_visibleOrderScratch)[i]].go;
            if (g == g_dex.selectAnchor) a = i;
            if (g == go)                 b = i;
        }
        if (a >= 0 && b >= 0) {
            if (a > b) std::swap(a, b);
            g_dex.selectedGos.clear();
            for (int i = a; i <= b; ++i)
                g_dex.selectedGos.push_back(g_dex.nodes[(*s_visibleOrderScratch)[i]].go);
        }
    } else {
        g_dex.selectedGos.assign(1, go);
        g_dex.selectAnchor = go;
    }
}

static void DrawTreeNode(int idx, const std::string& filterLower) {
    if (idx < 0 || idx >= (int)g_dex.nodes.size()) return;
    auto& n = g_dex.nodes[idx];

    // v4.2 (17e/17g): skip if this node was already submitted this frame —
    // duplicate IDs are exactly what triggers ImGui's "conflicting ID"
    // error tooltip ("error 2") and duplicated context-menu contents.
    if (n.lastDrawn == s_drawFrame) return;
    n.lastDrawn = s_drawFrame;

    if (!filterLower.empty()) {
        std::string nl;
        for (char c : n.name) nl += (char)tolower((unsigned char)c);
        bool selfMatch = (nl.find(filterLower) != std::string::npos);
        if (!selfMatch) {
            for (int ch : n.children) DrawTreeNode(ch, filterLower);
            return;
        }
    }

    if (s_visibleOrderScratch) s_visibleOrderScratch->push_back(idx);

    ImGuiTreeNodeFlags flags = ImGuiTreeNodeFlags_OpenOnArrow | ImGuiTreeNodeFlags_SpanAvailWidth;
    if (n.children.empty()) flags |= ImGuiTreeNodeFlags_Leaf | ImGuiTreeNodeFlags_NoTreePushOnOpen;
    bool inMultiSel = std::find(g_dex.selectedGos.begin(), g_dex.selectedGos.end(), n.go) != g_dex.selectedGos.end();
    if (g_dex.selectedGo == n.go || inMultiSel) flags |= ImGuiTreeNodeFlags_Selected;

    ImGui::PushID(idx);
    ImVec2 rowPos = ImGui::GetCursorScreenPos();

    // active checkbox (like Dex)
    bool active = n.activeSelf;
    ImGui::PushStyleColor(ImGuiCol_CheckMark, ImVec4(0.29f, 0.62f, 0.98f, 1.0f));
    if (ImGui::Checkbox("##act", &active)) {
        DexCmd c; c.type = DexCmd::SetActive; c.targetGo = n.go; c.bVal = active;
        g_dex.cmdQueue.push_back(c);
    }
    ImGui::PopStyleColor();
    ImGui::SameLine();

    // node icon
    float iconS = ImGui::GetTextLineHeight();
    IconCache::DrawIcon(ImGui::GetWindowDrawList(), n.iconName.c_str(), DexIcons::Type::Hierarchy,
                        ImGui::GetCursorScreenPos(), iconS, n.activeSelf ? 1.0f : 0.45f);
    ImGui::Dummy(ImVec2(iconS + 4.0f, iconS));
    ImGui::SameLine(0, 2);

    if (!n.activeSelf) ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(0.55f, 0.58f, 0.62f, 1.0f));
    bool opened = ImGui::TreeNodeEx("##node", flags, "%s", n.name.c_str());
    if (!n.activeSelf) ImGui::PopStyleColor();

    if (ImGui::IsItemClicked() && !ImGui::IsItemToggledOpen()) {
        HandleTreeClick(n.go);   // 17f: Ctrl / Shift / plain select
        DexCmd c; c.type = DexCmd::SelectGO; c.targetGo = n.go;
        g_dex.cmdQueue.push_back(c);
    }

    // ONE context menu per node (17g): unique popup ID comes from the
    // enclosing PushID(idx); the frame-stamp guard above guarantees the
    // contents are submitted exactly once per frame.
    if (ImGui::BeginPopupContextItem("ctx")) {
        if (ImGui::MenuItem("Move (3D Gizmo)")) {
            DexCmd c; c.type = DexCmd::SelectGO; c.targetGo = n.go;
            g_dex.cmdQueue.push_back(c);
            g_dex.gizmoMode = GizmoMode::Move;
        }
        if (ImGui::MenuItem("Resize / Scale (3D Gizmo)")) {
            DexCmd c; c.type = DexCmd::SelectGO; c.targetGo = n.go;
            g_dex.cmdQueue.push_back(c);
            g_dex.gizmoMode = GizmoMode::Scale;
        }
        if (ImGui::MenuItem("Clone / Duplicate")) {
            DexCmd c; c.type = DexCmd::CloneGO; c.targetGo = n.go;
            g_dex.cmdQueue.push_back(c);
        }
        if (ImGui::MenuItem("Teleport Player To")) {
            DexCmd c; c.type = DexCmd::TeleportPlayer; c.targetGo = n.go;
            g_dex.cmdQueue.push_back(c);
        }
        if (ImGui::MenuItem("Copy Name")) {
            ImGui::SetClipboardText(n.name.c_str());
            g_statusMsg = "Copied: " + n.name;
        }
        ImGui::Separator();
        if (ImGui::MenuItem("Delete / Destroy", nullptr, false, IsUnityAlive(n.go))) {
            DexCmd c; c.type = DexCmd::DestroyGO; c.targetGo = n.go;
            g_dex.cmdQueue.push_back(c);
        }
        ImGui::EndPopup();
    }

    if (opened && !n.children.empty()) {
        for (int ch : n.children) DrawTreeNode(ch, filterLower);
        ImGui::TreePop();
    }
    ImGui::PopID();
}

} // namespace

void DexExplorer::Render() {
    std::lock_guard<std::mutex> lock(g_dex.mtx);

    ImGuiIO& io = ImGui::GetIO();
    float w = g_cfg.explorer_width < 320.0f ? 480.0f : g_cfg.explorer_width;
    ImVec2 basePos(30.0f, 60.0f);
    if (g_cfg.explorer_dock_right) basePos = ImVec2(io.DisplaySize.x - w, 30.0f);
    ImGui::SetNextWindowPos(basePos, ImGuiCond_FirstUseEver);
    ImGui::SetNextWindowSize(ImVec2(w, io.DisplaySize.y * 0.86f), ImGuiCond_FirstUseEver);
    ImGui::SetNextWindowSizeConstraints(ImVec2(360, 300), ImVec2(1000, 2000));
    if (!ImGui::Begin("DEX EXPLORER##zzz", nullptr,
                      ImGuiWindowFlags_NoCollapse)) {
        ImGui::End();
        return;
    }

    // v4.2: per-frame stamp (duplicate-ID guard) + visible-order capture
    // for Shift-range selection (17f) + editing-gate reset (17a).
    ++s_drawFrame;
    std::vector<int> visibleOrder;
    s_visibleOrderScratch = &visibleOrder;
    g_dex.uiEditingTransform = false;

    // ---------- toolbar (icon buttons) ----------
    {
        float btn = ImGui::GetFrameHeight();
        // REFRESH button (explicitly requested)
        if (DexUI::IconButton("Refresh", DexIcons::Type::Refresh, ImVec2(0, btn + 8))) {
            g_dex.refreshQueued = true;
            g_statusMsg = "Refreshing hierarchy...";
        }
        ImGui::SameLine();
        if (DexUI::IconButton("Move", DexIcons::Type::Move, ImVec2(0, btn + 8)))
            g_dex.gizmoMode = (g_dex.gizmoMode == GizmoMode::Move ? GizmoMode::None : GizmoMode::Move);
        ImGui::SameLine();
        if (DexUI::IconButton("Scale", DexIcons::Type::Scale, ImVec2(0, btn + 8)))
            g_dex.gizmoMode = (g_dex.gizmoMode == GizmoMode::Scale ? GizmoMode::None : GizmoMode::Scale);
        ImGui::SameLine();
        ImGui::TextDisabled("%d objs | %d roots | %s",
                            (int)g_dex.nodes.size(), (int)g_dex.rootIndices.size(),
                            g_dex.objSourceMode == 2 ? "full scan" : "scene walk");
    }

    // ---------- filter box ----------
    ImGui::SetNextItemWidth(-1);
    ImGui::InputTextWithHint("##dexfilter", "Filter objects...", g_searchBuf, sizeof(g_searchBuf));
    if (ImGui::IsItemHovered())
        ImGui::SetTooltip("%s", "Type to filter the hierarchy. Press Refresh to rescan the scene.");

    if (!g_statusMsg.empty()) ImGui::TextColored(ImVec4(0.22f, 0.74f, 0.97f, 1.0f), "%s", g_statusMsg.c_str());
    if (g_dex.selectedGos.size() > 1)
        ImGui::TextDisabled("%d objects selected (Ctrl/Shift multi-select)", (int)g_dex.selectedGos.size());

    ImGui::Separator();

    // ---------- Hierarchy pane ----------
    float availH = ImGui::GetContentRegionAvail().y;
    ImGui::BeginChild("DexHierarchy", ImVec2(0, availH * 0.46f), ImGuiChildFlags_Borders);
    DexUI::SectionHeader("Hierarchy", "Scene GameObjects", DexIcons::Type::Hierarchy);
    std::string fl;
    for (char c : std::string(g_searchBuf)) fl += (char)tolower((unsigned char)c);
    if (g_dex.nodes.empty()) {
        ImGui::TextDisabled("%s", g_capFindAll
            ? "No objects captured yet.\nEnter the game world, then press Refresh.\n(The player entity feeds the scene root.)"
            : "Scene-walk mode: enter the game world with your\ncharacter spawned, then press Refresh.");
    }
    for (int rIdx : g_dex.rootIndices) DrawTreeNode(rIdx, fl);
    ImGui::EndChild();

    // ---------- Properties pane ----------
    ImGui::BeginChild("DexInspector", ImVec2(0, 0), ImGuiChildFlags_Borders);

    // tabs like Dex: Properties / Search
    if (ImGui::BeginTabBar("##dexprops")) {
        if (ImGui::BeginTabItem("Properties")) { s_selPropTab = 0; ImGui::EndTabItem(); }
        if (ImGui::BeginTabItem("Search"))     { s_selPropTab = 1; ImGui::EndTabItem(); }
        ImGui::EndTabBar();
    }

    if (!g_dex.selectedGo || !g_dex.selAlive) {
        ImGui::TextDisabled("%s", "Select an object in the hierarchy to inspect it.");
        ImGui::EndChild();
        ImGui::End();
        s_visibleOrderScratch = nullptr;   // stack local — never leak the pointer
        return;
    }

    if (g_lastEditGo != g_dex.selectedGo) {
        g_lastEditGo = g_dex.selectedGo;
        snprintf(g_renameBuf, sizeof(g_renameBuf), "%s", g_dex.selName.c_str());
        snprintf(g_tagBuf, sizeof(g_tagBuf), "%s", g_dex.selTag.c_str());
    }

    // action row
    {
        if (DexUI::IconButton("Refresh##insp", DexIcons::Type::Refresh, ImVec2(0, 26))) {
            DexCmd c; c.type = DexCmd::SelectGO; c.targetGo = g_dex.selectedGo;
            g_dex.cmdQueue.push_back(c);
        }
        ImGui::SameLine();
        if (DexUI::IconButton("Teleport", DexIcons::Type::Move, ImVec2(0, 26))) {
            DexCmd c; c.type = DexCmd::TeleportPlayer; c.targetGo = g_dex.selectedGo;
            g_dex.cmdQueue.push_back(c);
        }
        ImGui::SameLine();
        if (DexUI::IconButton("Clone", DexIcons::Type::Hierarchy, ImVec2(0, 26))) {
            DexCmd c; c.type = DexCmd::CloneGO; c.targetGo = g_dex.selectedGo;
            g_dex.cmdQueue.push_back(c);
        }
        ImGui::SameLine();
        ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(1.0f, 0.42f, 0.44f, 1.0f));
        if (ImGui::Button("Destroy", ImVec2(0, 26))) {
            DexCmd c; c.type = DexCmd::DestroyGO; c.targetGo = g_dex.selectedGo;
            g_dex.cmdQueue.push_back(c);
        }
        ImGui::PopStyleColor();
    }

    // GameObject properties grid
    if (ImGui::BeginTable("##goprops", 2, ImGuiTableFlags_BordersInnerV | ImGuiTableFlags_RowBg)) {
        ImGui::TableSetupColumn("Property", ImGuiTableColumnFlags_WidthFixed, 140.0f);
        ImGui::TableSetupColumn("Value", ImGuiTableColumnFlags_WidthStretch);
        ImGui::TableHeadersRow();

        // Active toggle row
        ImGui::TableNextColumn(); ImGui::TextUnformatted("Active");
        ImGui::TableNextColumn();
        {
            bool act = g_dex.selActive;
            if (ImGui::Checkbox("##active", &act)) {
                DexCmd c; c.type = DexCmd::SetActive; c.targetGo = g_dex.selectedGo; c.bVal = act;
                g_dex.cmdQueue.push_back(c);
            }
        }
        // Name
        ImGui::TableNextColumn(); ImGui::TextUnformatted("Name");
        ImGui::TableNextColumn();
        if (ImGui::InputText("##name", g_renameBuf, sizeof(g_renameBuf), ImGuiInputTextFlags_EnterReturnsTrue)) {
            DexCmd c; c.type = DexCmd::SetName; c.targetGo = g_dex.selectedGo; c.sVal = g_renameBuf;
            g_dex.cmdQueue.push_back(c);
        }
        // Tag
        ImGui::TableNextColumn(); ImGui::TextUnformatted("Tag");
        ImGui::TableNextColumn();
        if (ImGui::InputText("##tag", g_tagBuf, sizeof(g_tagBuf), ImGuiInputTextFlags_EnterReturnsTrue)) {
            DexCmd c; c.type = DexCmd::SetTag; c.targetGo = g_dex.selectedGo; c.sVal = g_tagBuf;
            g_dex.cmdQueue.push_back(c);
        }
        // Layer
        ImGui::TableNextColumn(); ImGui::TextUnformatted("Layer");
        ImGui::TableNextColumn();
        {
            int layer = g_dex.selLayer;
            if (ImGui::InputInt("##layer", &layer, 0, 0)) {
                g_dex.selLayer = layer;
                DexCmd c; c.type = DexCmd::SetLayer; c.targetGo = g_dex.selectedGo; c.iVal = layer;
                g_dex.cmdQueue.push_back(c);
            }
        }
        // Transform
        ImGui::TableNextColumn(); ImGui::TextUnformatted("Position");
        ImGui::TableNextColumn();
        if (ImGui::DragFloat3("##pos", &g_dex.selPos.x, 0.1f, 0.0f, 0.0f, "%.2f")) {
            DexCmd c; c.type = DexCmd::SetPos; c.targetGo = g_dex.selectedGo; c.vVal = g_dex.selPos;
            g_dex.cmdQueue.push_back(c);
        }
        if (ImGui::IsItemActive()) g_dex.uiEditingTransform = true;   // 17a: pause live readback while dragging
        ImGui::TableNextColumn(); ImGui::TextUnformatted("Rotation");
        ImGui::TableNextColumn();
        if (ImGui::DragFloat3("##rot", &g_dex.selEuler.x, 0.5f, 0.0f, 0.0f, "%.1f")) {
            DexCmd c; c.type = DexCmd::SetEuler; c.targetGo = g_dex.selectedGo; c.vVal = g_dex.selEuler;
            g_dex.cmdQueue.push_back(c);
        }
        if (ImGui::IsItemActive()) g_dex.uiEditingTransform = true;
        ImGui::TableNextColumn(); ImGui::TextUnformatted("Scale");
        ImGui::TableNextColumn();
        if (ImGui::DragFloat3("##scale", &g_dex.selScale.x, 0.05f, 0.0f, 0.0f, "%.2f")) {
            DexCmd c; c.type = DexCmd::SetScale; c.targetGo = g_dex.selectedGo; c.vVal = g_dex.selScale;
            g_dex.cmdQueue.push_back(c);
        }
        if (ImGui::IsItemActive()) g_dex.uiEditingTransform = true;
        ImGui::EndTable();
    }

    // Components
    ImGui::Separator();
    ImGui::Text("Components (%d)%s", (int)g_dex.selComponents.size(),
                g_capComponents ? "" : "  [enumeration unavailable on this build]");
    if (s_selPropTab == 1) {
        ImGui::SetNextItemWidth(-1);
        ImGui::InputTextWithHint("##propsearch", "Search properties...", g_propSearch, sizeof(g_propSearch));
    }
    std::string pfl;
    for (char c : std::string(g_propSearch)) pfl += (char)tolower((unsigned char)c);

    for (int ci = 0; ci < (int)g_dex.selComponents.size(); ++ci) {
        auto& comp = g_dex.selComponents[ci];
        if (s_selPropTab == 1 && !pfl.empty() &&
            comp.className.find(pfl) == std::string::npos) continue;

        ImGui::PushID(ci);
        bool open = ImGui::CollapsingHeader(comp.className.c_str(), ImGuiTreeNodeFlags_DefaultOpen);
        if (open) {
            float iconS = ImGui::GetTextLineHeight();
            IconCache::Icon(comp.icon.c_str(), DexIcons::Type::Inspector, iconS);
            ImGui::SameLine(0, 6);
            if (comp.isBehaviour) {
                bool en = comp.enabled;
                ImGui::PushID("en");
                if (ImGui::Checkbox("Enabled", &en)) {
                    comp.enabled = en;
                    DexCmd c; c.type = DexCmd::SetCompEnabled; c.targetComp = comp.ptr; c.bVal = en;
                    g_dex.cmdQueue.push_back(c);
                }
                ImGui::PopID();
            } else {
                ImGui::TextDisabled("(non-beaviour component)");
            }
            if (ImGui::BeginTable("##compprops", 2, ImGuiTableFlags_BordersInnerV)) {
                ImGui::TableSetupColumn("Field", ImGuiTableColumnFlags_WidthFixed, 150.0f);
                ImGui::TableSetupColumn("Value", ImGuiTableColumnFlags_WidthStretch);
                for (int fi = 0; fi < (int)comp.fields.size(); ++fi) {
                    auto& f = comp.fields[fi];
                    if (s_selPropTab == 1 && !pfl.empty() &&
                        f.name.find(pfl) == std::string::npos) continue;
                    ImGui::TableNextColumn();
                    ImGui::TextUnformatted(f.name.c_str());
                    ImGui::TableNextColumn();
                    ImGui::PushID(fi);
                    bool changed = false;
                    char buf[64];
                    switch (f.typeEnum) {
                        case 2:
                            changed = ImGui::Checkbox("##b", &f.bVal);
                            if (changed) { DexCmd c; c.type = DexCmd::SetFieldVal; c.targetComp = comp.ptr; c.fieldInfo = f; g_dex.cmdQueue.push_back(c); }
                            break;
                        case 6: case 7: case 3: case 8: case 9:
                            changed = ImGui::InputInt("##i", &f.iVal, 0, 0);
                            if (changed) { DexCmd c; c.type = DexCmd::SetFieldVal; c.targetComp = comp.ptr; c.fieldInfo = f; g_dex.cmdQueue.push_back(c); }
                            break;
                        case 0x0C:
                            changed = ImGui::DragFloat("##f", &f.fVal, 0.05f, 0.0f, 0.0f, "%.3f");
                            if (changed) { DexCmd c; c.type = DexCmd::SetFieldVal; c.targetComp = comp.ptr; c.fieldInfo = f; g_dex.cmdQueue.push_back(c); }
                            break;
                        case 0x0B:
                            snprintf(buf, sizeof(buf), "%.4f", f.dVal);
                            ImGui::InputText("##d", buf, sizeof(buf), ImGuiInputTextFlags_ReadOnly);
                            break;
                        case 0x0E:
                            ImGui::Text("\"%s\"", f.sVal.c_str());
                            break;
                        case 0x11:
                            changed = ImGui::DragFloat3("##v", &f.vVal.x, 0.05f, 0.0f, 0.0f, "%.2f");
                            if (changed) { DexCmd c; c.type = DexCmd::SetFieldVal; c.targetComp = comp.ptr; c.fieldInfo = f; g_dex.cmdQueue.push_back(c); }
                            break;
                        default: {
                            snprintf(buf, sizeof(buf), "0x%016llX", (unsigned long long)(uintptr_t)f.rawField);
                            ImGui::TextDisabled("%s", buf);
                            break;
                        }
                    }
                    ImGui::PopID();
                }
                ImGui::EndTable();
            }
        }
        ImGui::PopID();
    }

    // status bar
    ImGui::Separator();
    ImGui::TextDisabled("Selected: 0x%016llX | %s",
                        (unsigned long long)(uintptr_t)g_dex.selectedGo,
                        g_dex.selName.c_str());

    ImGui::EndChild();
    ImGui::End();
    s_visibleOrderScratch = nullptr;
}

void DexExplorer::RenderGizmoOverlay() {
    std::lock_guard<std::mutex> lock(g_dex.mtx);
    if (!g_dex.gizmoVisible || g_dex.gizmoMode == GizmoMode::None || !g_dex.selectedGo || !g_dex.selAlive)
        return;

    ImDrawList* dl = ImGui::GetBackgroundDrawList();
    ImVec2 o = g_dex.gizmoOrigin;
    ImVec2 ends[3]  = { g_dex.gizmoEndX, g_dex.gizmoEndY, g_dex.gizmoEndZ };
    ImU32  cols[3]  = { IM_COL32(255, 65, 65, 255), IM_COL32(65, 255, 85, 255), IM_COL32(65, 145, 255, 255) };
    const char* lbl[3] = { "X", "Y", "Z" };

    ImVec2 mouse = ImGui::GetIO().MousePos;
    bool mouseDown = ImGui::IsMouseDown(ImGuiMouseButton_Left);
    bool mouseClicked = ImGui::IsMouseClicked(ImGuiMouseButton_Left);

    if (!mouseDown) g_dex.activeAxis = -1;

    for (int a = 0; a < 3; ++a) {
        dl->AddLine(o, ends[a], cols[a], 3.0f);
        dl->AddCircleFilled(ends[a], 7.0f, cols[a]);
        dl->AddText(ImVec2(ends[a].x + 8.0f, ends[a].y - 6.0f), cols[a], lbl[a]);
        float dx = mouse.x - ends[a].x;
        float dy = mouse.y - ends[a].y;
        if (mouseClicked && (dx * dx + dy * dy <= 16.0f * 16.0f)) g_dex.activeAxis = a;
    }

    if (mouseDown && g_dex.activeAxis >= 0 && g_dex.activeAxis < 3) {
        int a = g_dex.activeAxis;
        ImVec2 dir(ends[a].x - o.x, ends[a].y - o.y);
        float len = sqrtf(dir.x * dir.x + dir.y * dir.y);
        if (len > 1.0f) {
            ImVec2 delta = ImGui::GetIO().MouseDelta;
            float proj = (delta.x * (dir.x / len) + delta.y * (dir.y / len)) * 0.03f;
            if (fabsf(proj) > 0.0001f) {
                if (g_dex.gizmoMode == GizmoMode::Move) {
                    if (a == 0) g_dex.selPos.x += proj;
                    if (a == 1) g_dex.selPos.y += proj;
                    if (a == 2) g_dex.selPos.z += proj;
                    DexCmd c; c.type = DexCmd::SetPos; c.targetGo = g_dex.selectedGo; c.vVal = g_dex.selPos;
                    g_dex.cmdQueue.push_back(c);
                } else if (g_dex.gizmoMode == GizmoMode::Scale) {
                    if (a == 0) g_dex.selScale.x = fmaxf(0.05f, g_dex.selScale.x + proj);
                    if (a == 1) g_dex.selScale.y = fmaxf(0.05f, g_dex.selScale.y + proj);
                    if (a == 2) g_dex.selScale.z = fmaxf(0.05f, g_dex.selScale.z + proj);
                    DexCmd c; c.type = DexCmd::SetScale; c.targetGo = g_dex.selectedGo; c.vVal = g_dex.selScale;
                    g_dex.cmdQueue.push_back(c);
                }
            }
        }
    }
}
