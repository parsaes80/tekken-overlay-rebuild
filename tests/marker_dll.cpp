// Stand-in overlay for dwmapi_proxy_test: writes "loaded.txt" next to itself when loaded.

#include <windows.h>

extern "C" __declspec(dllexport) BOOL WINAPI DllMain(HINSTANCE module, DWORD reason, LPVOID)
{
    if (reason == DLL_PROCESS_ATTACH) {
        wchar_t path[MAX_PATH];
        DWORD length = GetModuleFileNameW(module, path, MAX_PATH);
        while (length > 0 && path[length - 1] != L'\\')
            --length;
        lstrcpyW(path + length, L"loaded.txt");
        CloseHandle(CreateFileW(path, GENERIC_WRITE, 0, nullptr, CREATE_ALWAYS, 0, nullptr));
    }
    return TRUE;
}
