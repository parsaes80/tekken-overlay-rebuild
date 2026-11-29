// TekkenOverlay.exe - reconstructed from the original binary (PE32+, console, 40,960 bytes).
//
// Behaviour recovered from the Ghidra decompile:
//   * Static init: two std::string process names + two DLL names
//       "TekkenGame-Win64-Shipping.exe" -> Tekken7Overlay.dll
//       "Polaris-Win64-Shipping.exe"    -> Tekken8Overlay.dll
//   * main(): VerifyVersionInfoW(>= XP), SetConsoleCtrlHandler(eject), then an
//     endless 1000 ms polling loop (ProcessWatcher) that:
//       - enumerates processes, suffix-matches the image file name,
//       - OpenProcess(GENERIC_ALL) and calls OnProcessFound -> inject,
//       - while attached, polls GetExitCodeProcess != STILL_ACTIVE -> OnProcessLost.
//   * Injection: classic VirtualAllocEx + WriteProcessMemory + CreateRemoteThread(LoadLibraryA).
//   * Ctrl+C / Ctrl+Close: find the injected module by base name with
//     EnumProcessModules and CreateRemoteThread(FreeLibrary, hModule).
//
// Build: `zig build` (see ../build.zig). Build (MSVC): cl /std:c++17 /EHsc /O2 main.cpp psapi.lib

#include <windows.h>
#include <psapi.h>

#include <cstdio>
#include <cstring>
#include <string>
#include <vector>

const DWORD kPollIntervalMs = 1000; // .data:0x14000b000

const std::string kTekken7Process = "TekkenGame-Win64-Shipping.exe";
const std::string kTekken8Process = "Polaris-Win64-Shipping.exe";
const std::string kTekken7Dll = "Tekken7Overlay.dll";
const std::string kTekken8Dll = "Tekken8Overlay.dll";
const std::vector<std::string> kWatchedProcesses = { kTekken7Process, kTekken8Process };

static HANDLE g_process = nullptr;  // .data:0x14000b340
static std::string g_injectedDll;   // .data:0x14000b008 - remembered for ejection

// FUN_140001000
static bool InjectDll(const char* dllPath, HANDLE process)
{
    char fullPath[1024];
    GetFullPathNameA(dllPath, sizeof(fullPath), fullPath, nullptr);

    SIZE_T size = strlen(fullPath) + 1;
    LPVOID remote = VirtualAllocEx(process, nullptr, size, MEM_COMMIT | MEM_RESERVE, PAGE_READWRITE);
    WriteProcessMemory(process, remote, fullPath, size, nullptr);

    auto loadLibrary = reinterpret_cast<LPTHREAD_START_ROUTINE>(
        GetProcAddress(GetModuleHandleA("Kernel32"), "LoadLibraryA"));
    HANDLE thread = CreateRemoteThread(process, nullptr, 0, loadLibrary, remote, 0, nullptr);
    WaitForSingleObject(thread, INFINITE);

    DWORD exitCode = 0; // low 32 bits of the remote HMODULE
    GetExitCodeThread(thread, &exitCode);
    CloseHandle(thread);
    VirtualFreeEx(process, remote, 0, MEM_RELEASE);
    return exitCode != 0;
}

// FUN_140001140
static bool EjectDll(const char* moduleName, HANDLE process)
{
    HMODULE modules[0x2000 / sizeof(HMODULE)];
    DWORD needed = 0;
    HMODULE target = nullptr;

    if (K32EnumProcessModules(process, modules, sizeof(modules), &needed)) {
        for (DWORD i = 0; i < needed / sizeof(HMODULE); ++i) {
            char name[1024];
            if (modules[i] && K32GetModuleBaseNameA(process, modules[i], name, sizeof(name))
                && strcmp(name, moduleName) == 0) {
                target = modules[i];
                break;
            }
        }
    }

    auto freeLibrary = reinterpret_cast<LPTHREAD_START_ROUTINE>(
        GetProcAddress(GetModuleHandleA("Kernel32"), "FreeLibrary"));
    HANDLE thread = CreateRemoteThread(process, nullptr, 0, freeLibrary, target, 0, nullptr);
    WaitForSingleObject(thread, INFINITE);

    DWORD exitCode = 0;
    GetExitCodeThread(thread, &exitCode);
    CloseHandle(thread);
    return exitCode != 0;
}

// FUN_140001630
static void InjectAndRemember(HANDLE process, const std::string& dll)
{
    printf("Injecting DLL... ");
    if (!InjectDll(dll.c_str(), process)) {
        puts("FAIL!");
        return;
    }
    puts("Successful.");
    g_injectedDll = dll;
}

// FUN_140001810 - OnProcessFound. The original converts the image path to UTF-16,
// takes the filename (everything after the last '\\' or '/'), converts back to
// the ACP and picks the DLL by substring match.
static void OnProcessFound(HANDLE process)
{
    g_process = process;

    std::vector<char> imagePath(0x1000, '\0');
    K32GetProcessImageFileNameA(process, imagePath.data(), static_cast<DWORD>(imagePath.size()));
    std::string path(imagePath.data());

    size_t slash = path.find_last_of("\\/");
    std::string fileName = slash == std::string::npos ? path : path.substr(slash + 1);

    if (fileName.find(kTekken7Process) != std::string::npos)
        InjectAndRemember(process, kTekken7Dll);
    else if (fileName.find(kTekken8Process) != std::string::npos)
        InjectAndRemember(process, kTekken8Dll);
}

// LAB_1400020d0 - OnProcessLost
static void OnProcessLost(HANDLE)
{
    g_process = nullptr;
}

// FUN_1400020e0 - CTRL_C_EVENT (0) or CTRL_CLOSE_EVENT (2)
static BOOL WINAPI ConsoleCtrlHandler(DWORD ctrlType)
{
    if ((ctrlType & ~2u) == 0 && g_process) {
        printf("Ejecting DLL... ");
        puts(EjectDll(g_injectedDll.c_str(), g_process) ? "Successful." : "FAIL!");
    }
    return FALSE;
}

static bool EndsWith(const char* str, const char* suffix)
{
    size_t strLen = strlen(str), sufLen = strlen(suffix);
    return sufLen <= strLen && memcmp(str + strLen - sufLen, suffix, sufLen) == 0;
}

// FUN_140003d10 - never returns
[[noreturn]] static void WatchProcesses(const std::vector<std::string>& names, DWORD intervalMs,
                                 void (*onFound)(HANDLE), void (*onLost)(HANDLE))
{
    HANDLE process = nullptr;
    for (;;) {
        Sleep(intervalMs);

        if (process) {
            DWORD exitCode = 0;
            if (GetExitCodeProcess(process, &exitCode) && exitCode == STILL_ACTIVE)
                continue;
            puts("Lost process handle!");
            onLost(process);
            CloseHandle(process);
            process = nullptr;
        }

        for (const std::string& name : names) {
            printf("Searching for process ID... ");
            HANDLE found = nullptr;
            bool openFailed = false;

            DWORD pids[4096], bytes = 0;
            if (K32EnumProcesses(pids, sizeof(pids), &bytes)) {
                for (DWORD i = 0; i < bytes / sizeof(DWORD) && !found; ++i) {
                    DWORD pid = pids[i];
                    if (!pid)
                        continue;
                    HANDLE query = OpenProcess(PROCESS_QUERY_INFORMATION, FALSE, pid);
                    if (!query)
                        continue;
                    char image[MAX_PATH];
                    DWORD len = K32GetProcessImageFileNameA(query, image, MAX_PATH);
                    CloseHandle(query);
                    if (!len || !EndsWith(image, name.c_str()))
                        continue;

                    printf("PID = %lu\n", pid);
                    printf("Opening process... ");
                    found = OpenProcess(GENERIC_ALL, FALSE, pid);
                    if (!found) {
                        puts("FAIL!");
                        openFailed = true;
                        break;
                    }
                    puts("Successful.");
                    onFound(found);
                }
            }
            // The original prints this whenever nothing was opened, including when
            // EnumProcesses fails or returns no PIDs, but not after "FAIL!".
            if (!found && !openFailed)
                puts("NOT FOUND!");
            if (found)
                process = found;
        }
    }
}

// FUN_140002150
int main()
{
    OSVERSIONINFOEXW version = { sizeof(version) };
    version.dwMajorVersion = 5;
    version.dwMinorVersion = 1;
    DWORDLONG mask = VerSetConditionMask(0, VER_MAJORVERSION, VER_GREATER_EQUAL);
    mask = VerSetConditionMask(mask, VER_MINORVERSION, VER_GREATER_EQUAL);
    mask = VerSetConditionMask(mask, VER_SERVICEPACKMAJOR, VER_GREATER_EQUAL);
    if (!VerifyVersionInfoW(&version, VER_MAJORVERSION | VER_MINORVERSION | VER_SERVICEPACKMAJOR, mask)) {
        puts("Windows version XP or later is required to run this application.");
        return 0;
    }

    if (!SetConsoleCtrlHandler(ConsoleCtrlHandler, TRUE))
        printf("ERROR: SetConsoleCtrlHandler");

    WatchProcesses(kWatchedProcesses, kPollIntervalMs, OnProcessFound, OnProcessLost);
}
