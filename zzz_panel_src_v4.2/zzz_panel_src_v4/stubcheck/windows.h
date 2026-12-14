// Syntax-check stubs for Linux (NOT part of the shipped DLL).
#pragma once
#include <cstdint>
#include <cstddef>
#include <cstring>
#include <cstdio>
#include <cstdlib>
#include <cmath>
#include <string>
#include <vector>
#include <algorithm>
#include <mutex>
#include <unordered_map>
#include <new>

using BOOL = int; using BYTE = unsigned char; using WORD = unsigned short;
using DWORD = unsigned long; using ULONG = unsigned long; using UINT = unsigned int;
using ULONGLONG = unsigned long long; using LONGLONG = long long; using LONG = long;
using WCHAR = wchar_t; using HANDLE = void*; using HWND = void*; using HMODULE = void*;
using HINSTANCE = void*; using FARPROC = void*; using HRESULT = long;
using WPARAM = unsigned long long; using LPARAM = long long; using LRESULT = long long;
using WNDPROC = LRESULT (*)(HWND, unsigned, WPARAM, LPARAM);
using DWORD_PTR = unsigned long long; using UINT_PTR = unsigned long long; using LONG_PTR = long long; using ULONG_PTR = unsigned long long;
struct GUID_ { unsigned long a; unsigned short b, c; unsigned char d[8]; };
using GUID = GUID_;
struct LARGE_INTEGER { LONGLONG QuadPart; };
struct POINT { long x, y; };

using LPCWSTR = const wchar_t*; using LPCSTR = const char*; using LPWSTR = wchar_t*; using LPVOID = void*; using VOID = void;

#define MAX_PATH 260
#define __fastcall
#define __stdcall
#define WINAPI
#define CALLBACK
#define APIENTRY
#define TRUE 1
#define FALSE 0
#define S_OK ((HRESULT)0)
#define SUCCEEDED(hr) (((HRESULT)(hr)) >= 0)
#define FAILED(hr) (((HRESULT)(hr)) < 0)
#define INVALID_FILE_ATTRIBUTES ((DWORD)-1)
#define EXCEPTION_EXECUTE_HANDLER 1
#define GENERIC_READ 0
#define CP_UTF8 0
#define COINIT_APARTMENTTHREADED 0x2
#define COINIT_DISABLE_OLE1DDE 0x4
#define CLSCTX_INPROC_SERVER 1
inline GUID MkGuid() { return GUID{}; }
static const GUID CLSID_WICImagingFactory_ = {};
static const GUID GUID_WICPixelFormat32bppRGBA_ = {};
#define CLSID_WICImagingFactory CLSID_WICImagingFactory_
#define GUID_WICPixelFormat32bppRGBA GUID_WICPixelFormat32bppRGBA_
#define WICDecodeMetadataCacheOnLoad ((DWORD)3)
struct IWICBitmapSource;
inline HRESULT WICConvertBitmapSource(const GUID&, IWICBitmapSource* src, IWICBitmapSource** out) { return 0; }

#define VK_LBUTTON 1
#define VK_RBUTTON 2
#define VK_MBUTTON 4
#define VK_BACK 8
#define VK_TAB 9
#define VK_RETURN 13
#define VK_SHIFT 16
#define VK_CONTROL 17
#define VK_MENU 18
#define VK_ESCAPE 27
#define VK_SPACE 32
#define VK_PRIOR 33
#define VK_NEXT 34
#define VK_END 35
#define VK_HOME 36
#define VK_LEFT 37
#define VK_UP 38
#define VK_RIGHT 39
#define VK_DOWN 40
#define VK_INSERT 45
#define VK_DELETE 46
#define VK_LSHIFT 0xA0
#define VK_RSHIFT 0xA1
#define VK_LCONTROL 0xA2
#define VK_RCONTROL 0xA3
#define VK_LMENU 0xA4
#define VK_RMENU 0xA5
#define VK_F1 0x70
#define VK_F12 0x7B

#define GWLP_WNDPROC (-4)
#define CS_CLASSDC 0x40
#define WS_OVERLAPPEDWINDOW 0x00CF0000
#define WM_KEYUP 0x101
#define WM_KEYDOWN 0x100
#define WM_SYSKEYDOWN 0x104

struct WNDCLASSEXW { unsigned cbSize, style; WNDPROC lpfnWndProc; int cbClsExtra, cbWndExtra;
    HINSTANCE hInstance; void *hIcon, *hCursor, *hBackground; LPCWSTR lpszMenuName, lpszClassName; void* hIconSm; };
struct DXGI_SWAP_CHAIN_DESC {
    struct { UINT Width, Height; struct { UINT Numerator, Denominator; } RefreshRate; UINT Format; UINT ScanlineOrdering; UINT Scaling; } BufferDesc;
    struct { UINT Count; UINT Quality; } SampleDesc; UINT BufferUsage; UINT BufferCount;
    HWND OutputWindow; BOOL Windowed; UINT SwapEffect; UINT Flags;
};
struct D3D11_TEXTURE2D_DESC { UINT Width, Height, MipLevels, ArraySize, Format;
    struct { UINT Count, Quality; } SampleDesc; UINT Usage, BindFlags, CPUAccessFlags, MiscFlags; };
struct D3D11_SUBRESOURCE_DATA { const void* pSysMem; UINT SysMemPitch, SysMemSlicePitch; };
enum D3D11_SRV_DIMENSION { D3D11_SRV_DIMENSION_TEXTURE2D = 4 };
struct D3D11_SHADER_RESOURCE_VIEW_DESC { UINT Format; D3D11_SRV_DIMENSION ViewDimension; struct { UINT MostDetailedMip, MipLevels; } Texture2D; };
#define DXGI_FORMAT_R8G8B8A8_UNORM 28
#define DXGI_USAGE_RENDER_TARGET_OUTPUT 0x20
#define D3D11_SDK_VERSION 7
#define D3D11_BIND_SHADER_RESOURCE 8
#define D3D11_USAGE_DEFAULT 0
#define D3D11_DRIVER_TYPE_HARDWARE 1
#define D3D11_DRIVER_TYPE_WARP 5
#define D3D_DRIVER_TYPE_HARDWARE 1
#define D3D_DRIVER_TYPE_WARP 5

extern "C" {
short GetAsyncKeyState(int);
void keybd_event(BYTE, BYTE, DWORD, ULONG_PTR);
void mouse_event(DWORD, long, long, DWORD, ULONG_PTR);
int WideCharToMultiByte(unsigned, DWORD, const wchar_t*, int, char*, int, void*, BOOL*);
int MultiByteToWideChar(unsigned, DWORD, const char*, int, wchar_t*, int);
ULONGLONG GetTickCount64();
void Sleep(DWORD);
void CoUninitialize();
}
inline HRESULT CoInitializeEx(void*, DWORD) { return 0; }
inline HRESULT CoCreateInstance(const GUID&, void*, DWORD, const GUID&, void**) { return 0; }
inline HMODULE GetModuleHandleW(const wchar_t*) { return nullptr; }
inline DWORD GetModuleFileNameA(HMODULE, char*, DWORD) { return 0; }
inline BOOL GetModuleHandleExA(unsigned, LPCSTR, HMODULE*) { return 0; }
#define GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS 4
#define GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT 2
#define IID_PPV_ARGS(p) GUID_(), (void**)(p)
inline FARPROC GetProcAddress(HMODULE, LPCSTR) { return nullptr; }
inline HWND CreateWindowExW(unsigned, LPCWSTR, LPCWSTR, DWORD, int, int, int, int, HWND, void*, HINSTANCE, void*) { return nullptr; }
inline BOOL DestroyWindow(HWND) { return 0; }
inline unsigned short RegisterClassExW(const WNDCLASSEXW*) { return 0; }
inline BOOL UnregisterClassW(LPCWSTR, HINSTANCE) { return 0; }
inline LRESULT DefWindowProcW(HWND, unsigned, WPARAM, LPARAM) { return 0; }
inline LRESULT CallWindowProcW(WNDPROC, HWND, unsigned, WPARAM, LPARAM) { return 0; }
inline LONG_PTR SetWindowLongPtrW(HWND, int, LONG_PTR) { return 0; }
inline DWORD GetTempPathA(DWORD, char*) { return 0; }
inline UINT GetTempFileNameA(LPCSTR, LPCSTR, UINT, char*) { return 0; }
inline BOOL DeleteFileA(LPCSTR) { return 0; }
inline DWORD GetFileAttributesA(LPCSTR) { return 0; }
inline BOOL CreateDirectoryA(LPCSTR, void*) { return 0; }
inline HRESULT D3D11CreateDeviceAndSwapChain(void*, int, void*, unsigned, const void*, unsigned, UINT, DXGI_SWAP_CHAIN_DESC*, struct IDXGISwapChain**, struct ID3D11Device**, void*, void*) { return 0; }

struct ID3D11Resource { virtual void Release(); };
struct ID3D11DeviceChild { virtual void Release(); };
struct ID3D11Texture2D : ID3D11Resource { virtual HRESULT QueryInterface(const GUID&, void**); };
struct ID3D11ShaderResourceView { virtual void Release(); };
struct ID3D11RenderTargetView { virtual void Release(); };
struct ID3D11DeviceContext { virtual void Release(); virtual void OMSetRenderTargets(UINT, ID3D11RenderTargetView* const*, void*); };
struct ID3D11Device {
    virtual void Release();
    virtual HRESULT GetImmediateContext(ID3D11DeviceContext**);
    virtual HRESULT CreateTexture2D(const D3D11_TEXTURE2D_DESC*, const D3D11_SUBRESOURCE_DATA*, ID3D11Texture2D**);
    virtual HRESULT CreateShaderResourceView(ID3D11Texture2D*, const D3D11_SHADER_RESOURCE_VIEW_DESC*, ID3D11ShaderResourceView**);
    virtual HRESULT CreateRenderTargetView(ID3D11Texture2D*, const void*, ID3D11RenderTargetView**);
};
struct IDXGISwapChain {
    virtual HRESULT GetDevice(const GUID&, void**);
    virtual HRESULT GetDesc(DXGI_SWAP_CHAIN_DESC*);
    virtual HRESULT GetBuffer(UINT, const GUID&, void**);
    virtual void Release();
};
struct IWICBitmapSource { virtual HRESULT GetSize(UINT*, UINT*); virtual HRESULT CopyPixels(const void*, UINT, UINT, BYTE*); virtual void Release(); };
struct IWICBitmapFrameDecode : IWICBitmapSource {};
struct IWICBitmapDecoder { virtual HRESULT GetFrame(UINT, IWICBitmapFrameDecode**); virtual void Release(); };
struct IWICImagingFactory {
    virtual HRESULT CreateDecoderFromFilename(const wchar_t*, const GUID*, DWORD, DWORD, IWICBitmapDecoder**);
    virtual void Release();
};

#define MOUSEEVENTF_LEFTDOWN 2
#define MOUSEEVENTF_LEFTUP 4
#define MOUSEEVENTF_RIGHTDOWN 8
#define MOUSEEVENTF_RIGHTUP 0x10
#define KEYEVENTF_KEYUP 2
#define MOUSEEVENTF_LEFTDOWN 2
#define MOUSEEVENTF_LEFTUP 4
#define MOUSEEVENTF_RIGHTDOWN 8
#define MOUSEEVENTF_RIGHTUP 0x10
#define KEYEVENTF_KEYUP 2

#define __uuidof(x) GUID_()

// --- v4.2 stub additions (real SDK defines all of these) ---
#define WM_MOUSEFIRST 0x0200
#define WM_MOUSELAST 0x0209
#define WM_MOUSEMOVE 0x0200
#define WM_MOUSEWHEEL 0x020A
#define WM_MOUSEHWHEEL 0x020E
#define WM_NCMOUSEMOVE 0x00A0
#define WM_NCMBUTTONDBLCLK 0x00A9
#define WM_CHAR 0x0102
#define WM_SYSKEYDOWN 0x0104
#define WM_SYSKEYUP 0x0105
#define WM_SYSCHAR 0x0106
#define WM_IME_CHAR 0x0286
#define WM_IME_COMPOSITION 0x010F
typedef struct _RECT { LONG left, top, right, bottom; } RECT;
typedef struct _CURSORINFO { DWORD cbSize; DWORD flags; void* hCursor; POINT ptScreenPos; } CURSORINFO;
#define CURSOR_SHOWING 0x00000001
inline BOOL GetCursorInfo(CURSORINFO*) { return TRUE; }
inline BOOL ShowCursor(BOOL) { return 0; }
inline BOOL ClipCursor(const RECT*) { return TRUE; }
