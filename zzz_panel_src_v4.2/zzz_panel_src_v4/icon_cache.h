#pragma once
#include "imgui.h"
#include "dex_icons.h"
#include <d3d11.h>
#include <windows.h>
#include <wincodec.h>   // WIC PNG loader: IWICImagingFactory, CLSID_WICImagingFactory,
                        // WICDecodeMetadataCacheOnLoad, IWICBitmapDecoder/FrameDecode/Source,
                        // GUID_WICPixelFormat32bppRGBA, WICConvertBitmapSource
#include <string>
#include <unordered_map>
#include <cstdio>
#include <new>

#ifdef _MSC_VER
#pragma comment(lib, "windowscodecs.lib") // WIC GUIDs + factory live here (CMake links it too)
#endif

// ============================================================
// IconCache — user-supplied PNG icons loaded from an "icons/"
// folder next to the DLL (they said they'll make the icons).
// Loader: Windows Imaging Component (no external deps).
// Fallback: crisp vector icons via DexIcons::Draw.
//
// Icon names (drop matching .png files, e.g. icons/player.png):
//   player, world, visuals, fun, explorer, settings,
//   camera, audio, light, animator, renderer, physics,
//   collider, text, network, inspector, dumper, entities,
//   combat, scripts, il2cpp, transform, generic
// ============================================================
namespace IconCache {

inline ID3D11Device*& Device() { static ID3D11Device* dev = nullptr; return dev; }
inline std::unordered_map<std::string, ID3D11ShaderResourceView*>& Cache() {
    static std::unordered_map<std::string, ID3D11ShaderResourceView*> cache;
    return cache;
}
inline std::string& BaseDir() { static std::string dir; return dir; }

inline bool InitDevice(ID3D11Device* dev) {
    Device() = dev;
    CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED | COINIT_DISABLE_OLE1DDE); // best-effort; thread may already have COM
    // resolve "<dlldir>/icons/"
    char dllPath[MAX_PATH] = {};
    HMODULE hSelf = nullptr;
    GetModuleHandleExA(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
                       (LPCSTR)&InitDevice, &hSelf);
    if (hSelf && GetModuleFileNameA(hSelf, dllPath, MAX_PATH)) {
        std::string p(dllPath);
        size_t slash = p.find_last_of("/\\");
        if (slash != std::string::npos) {
            BaseDir() = p.substr(0, slash + 1) + "icons\\";
            CreateDirectoryA(BaseDir().c_str(), nullptr); // ensure it exists
        }
    }
    return Device() != nullptr;
}

inline bool LoadPngRgba(const std::string& path, unsigned char** outPx, int& outW, int& outH) {
    *outPx = nullptr; outW = 0; outH = 0;
    IWICImagingFactory* factory = nullptr;
    HRESULT hr = CoCreateInstance(CLSID_WICImagingFactory, nullptr, CLSCTX_INPROC_SERVER,
                                  IID_PPV_ARGS(&factory));
    if (FAILED(hr) || !factory) return false;

    IWICBitmapDecoder* decoder = nullptr;
    wchar_t wpath[MAX_PATH * 2] = {};
    MultiByteToWideChar(CP_UTF8, 0, path.c_str(), -1, wpath, MAX_PATH * 2);
    hr = factory->CreateDecoderFromFilename(wpath, nullptr, GENERIC_READ, WICDecodeMetadataCacheOnLoad, &decoder);
    if (FAILED(hr) || !decoder) { factory->Release(); return false; }

    IWICBitmapFrameDecode* frame = nullptr;
    hr = decoder->GetFrame(0, &frame);
    if (FAILED(hr) || !frame) { decoder->Release(); factory->Release(); return false; }

    IWICBitmapSource* src = nullptr;
    WICConvertBitmapSource(GUID_WICPixelFormat32bppRGBA, frame, &src);
    if (!src) { frame->Release(); decoder->Release(); factory->Release(); return false; }

    UINT w = 0, h = 0;
    src->GetSize(&w, &h);
    if (w == 0 || h == 0 || w > 2048 || h > 2048) {
        src->Release(); frame->Release(); decoder->Release(); factory->Release();
        return false;
    }

    UINT stride = w * 4;
    UINT bufSize = stride * h;
    unsigned char* buf = new (std::nothrow) unsigned char[bufSize];
    if (!buf) { src->Release(); frame->Release(); decoder->Release(); factory->Release(); return false; }

    hr = src->CopyPixels(nullptr, stride, bufSize, buf);
    src->Release(); frame->Release(); decoder->Release(); factory->Release();

    if (FAILED(hr)) { delete[] buf; return false; }
    *outPx = buf; outW = (int)w; outH = (int)h;
    return true;
}

inline ID3D11ShaderResourceView* LoadTexture(const char* name) {
    if (!Device() || !name || !*name) return nullptr;
    auto& cache = Cache();
    auto it = cache.find(name);
    if (it != cache.end()) return it->second;

    ID3D11ShaderResourceView* srv = nullptr;
    if (!BaseDir().empty()) {
        for (const char* ext : { ".png", ".PNG" }) {
            std::string path = BaseDir() + name + ext;
            if (GetFileAttributesA(path.c_str()) == INVALID_FILE_ATTRIBUTES) continue;
            unsigned char* px = nullptr; int w = 0, h = 0;
            if (LoadPngRgba(path, &px, w, h)) {
                D3D11_TEXTURE2D_DESC td{};
                td.Width = (UINT)w; td.Height = (UINT)h;
                td.MipLevels = 1; td.ArraySize = 1;
                td.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
                td.SampleDesc.Count = 1;
                td.Usage = D3D11_USAGE_DEFAULT;
                td.BindFlags = D3D11_BIND_SHADER_RESOURCE;
                D3D11_SUBRESOURCE_DATA sd{};
                sd.pSysMem = px; sd.SysMemPitch = (UINT)(w * 4);
                ID3D11Texture2D* tex = nullptr;
                if (SUCCEEDED(Device()->CreateTexture2D(&td, &sd, &tex)) && tex) {
                    D3D11_SHADER_RESOURCE_VIEW_DESC rv{};
                    rv.Format = td.Format;
                    rv.ViewDimension = D3D11_SRV_DIMENSION_TEXTURE2D;
                    rv.Texture2D.MipLevels = 1;
                    Device()->CreateShaderResourceView(tex, &rv, &srv);
                    tex->Release();
                }
                delete[] px;
                if (srv) break;
            }
        }
    }
    cache[name] = srv; // remember negative results too (nullptr = use vector fallback)
    return srv;
}

// -------- Component class name -> icon name mapping --------
inline const char* IconForComponent(const std::string& className) {
    auto has = [&className](const char* k) { return className.find(k) != std::string::npos; };
    if (has("Camera"))                                  return "camera";
    if (has("Audio") || has("AudioSource") || has("AkAmbient") || has("AkEvent") || has("Cri")) return "audio";
    if (has("Animator") || has("Animation"))            return "animator";
    if (has("Light") || has("AkLight"))                 return "light";
    if (has("Renderer") || has("Mesh") || has("SkinnedMesh")) return "renderer";
    if (has("Collider") || has("RigidBody") || has("Rigidbody")) return "physics";
    if (has("Text") || has("TMP") || has("Label"))      return "text";
    if (has("Network"))                                 return "network";
    if (has("Transform"))                               return "transform";
    if (has("Mono") || has("Behaviour") || has("Controller")) return "entities";
    if (has("Particle") || has("VFX") || has("Effect")) return "visuals";
    return "generic";
}

// -------- Draw an icon: PNG if available, vector fallback --------
inline void DrawIcon(ImDrawList* dl, const char* iconName, DexIcons::Type fallback,
                     const ImVec2& topLeft, float size, float alpha = 1.0f) {
    if (!dl || size <= 1.0f) return;
    ID3D11ShaderResourceView* srv = LoadTexture(iconName);
    if (srv) {
        ImVec2 uv1 = ImVec2(0.0f, 1.0f), uv2 = ImVec2(1.0f, 0.0f); // flip Y (PNG top-left)
        ImVec4 tint(1.0f, 1.0f, 1.0f, alpha);
        ImGui::PushClipRect(topLeft, ImVec2(topLeft.x + size, topLeft.y + size), true);
        dl->AddImage((ImTextureID)srv, topLeft, ImVec2(topLeft.x + size, topLeft.y + size), uv1, uv2, ImGui::ColorConvertFloat4ToU32(tint));
        ImGui::PopClipRect();
    } else {
        DexIcons::Draw(dl, fallback, topLeft, size, alpha);
    }
}

// Same but inside the normal item flow (uses ImGui::Image clipping)
inline void Icon(const char* iconName, DexIcons::Type fallback, float size) {
    ID3D11ShaderResourceView* srv = LoadTexture(iconName);
    if (srv) {
        ImGui::Image((ImTextureID)srv, ImVec2(size, size), ImVec2(0, 1), ImVec2(1, 0),
                     ImVec4(1, 1, 1, 1), ImVec4(0, 0, 0, 0));
    } else {
        ImDrawList* dl = ImGui::GetWindowDrawList();
        ImVec2 pos = ImGui::GetCursorScreenPos();
        DexIcons::Draw(dl, fallback, pos, size, 1.0f);
        ImGui::Dummy(ImVec2(size, size));
    }
}

} // namespace IconCache
