// Wine smoke test: LoadLibrary the overlay outside the game. With no Tekken process it must log
// pattern warnings and take the "Game changed" path (MessageBox + self-unload).
#include <windows.h>
#include <cstdio>
int main()
{
    HMODULE module = LoadLibraryA("Tekken8Overlay.dll");
    printf("LoadLibrary -> %p (err %lu)\n", (void*)module, GetLastError());
    fflush(stdout);
    Sleep(4000);
    return module ? 0 : 1;
}
