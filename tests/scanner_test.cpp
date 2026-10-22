// Scanner / decoder self-test: plants "mov rax, [rip+rel32]" style bytes in .data and checks
// that FindUniquePattern + ResolveAddress/ResolveStructOffset decode them like the original.
#include <cstdio>
#include <cstring>
#include "DataAccess/Memory.h"
#include "Common/Paths.h"
#include <windows.h>

using namespace TekkenOverlayCommon::DataAccess;

unsigned char g_code[] = { 0xDE, 0xAD, 0xBE, 0xEF, 0x48, 0x8B, 0x05, 0, 0, 0, 0, 0x0F, 0x10, 0x81, 0x34, 0x12, 0, 0, 0xCA, 0xFE };
volatile int g_target = 1234;

int main()
{
    TekkenOverlayCommon::Paths::Initialize(GetModuleHandleA(nullptr));
    int failures = 0;
    auto check = [&](bool ok, const char* what) { printf("%s %s\n", ok ? "PASS" : "FAIL", what); failures += !ok; };

    int32_t rel = int32_t(reinterpret_cast<intptr_t>(&g_target) - reinterpret_cast<intptr_t>(g_code + 4 + 3 + 4));
    memcpy(g_code + 7, &rel, 4);

    const char* pattern = "DE AD BE EF 48 8B 05 ?? ?? ?? ?? 0F 10 81 ?? ?? 00 00 CA FE";
    uintptr_t match = FindUniquePattern(GetMainModule(), pattern);
    check(match == reinterpret_cast<uintptr_t>(g_code), "unique match at planted bytes");
    check(ResolveAddress(pattern, { 4 + 3, 0 }) == reinterpret_cast<uintptr_t>(&g_target), "rip-relative decode (+off+4+rel32)");
    check(ResolveStructOffset(pattern, { 14, 0 }) == 0x1234, "struct offset decode (disp32)");
    check(ResolveStructOffset(pattern, { 14, -1 }) == 0x1233, "struct offset extra correction");

    bool threw = false;
    try { FindUniquePattern(GetMainModule(), "DE AD BE EF 11 22 33 44 55 66 77"); } catch (const ScanMemoryError&) { threw = true; }
    check(threw, "missing pattern throws ScanMemoryError");

    uintptr_t chain[2] = { 0, 0 };
    uintptr_t inner = 0x77;
    chain[0] = reinterpret_cast<uintptr_t>(&inner) - 8;
    auto followed = FollowPointerChain(reinterpret_cast<uintptr_t>(chain), { 0, 8 });
    check(followed && *followed == reinterpret_cast<uintptr_t>(&inner), "pointer chain deref-then-add");

    printf("%s\n", failures ? "SOME TESTS FAILED" : "ALL TESTS PASSED");
    return failures;
}
