#include "hooks.h"
#include <windows.h>

static DWORD WINAPI MainThread(LPVOID mod) {
    Hooks::Init();
    while (!(GetAsyncKeyState(VK_END) & 1)) {
        Sleep(100);
    }
    Hooks::Shutdown();
    FreeLibraryAndExitThread((HMODULE)mod, 0);
    return 0;
}

BOOL APIENTRY DllMain(HMODULE hModule, DWORD reason, LPVOID) {
    if (reason == DLL_PROCESS_ATTACH) {
        DisableThreadLibraryCalls(hModule);
        CreateThread(nullptr, 0, MainThread, hModule, 0, nullptr);
    }
    return TRUE;
}
