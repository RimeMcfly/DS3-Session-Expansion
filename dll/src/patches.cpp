#include "patches.h"
#include <windows.h>
#include <cstdio>
#include <cstdarg>
#include <cstring>

namespace ds3x {
namespace {
void Log(const char* fmt, ...) {
    char buf[512];
    va_list ap; va_start(ap, fmt);
    vsnprintf(buf, sizeof(buf), fmt, ap);
    va_end(ap);
    OutputDebugStringA(buf);
}
} // namespace

// 逐条校验后才写：偏移未核实(-1)、原值对不上，一律跳过并记日志。
// 这样骨架即使被误注入也不会盲改内存。
bool ApplyPatches(uintptr_t base) {
    bool allOk = true;
    for (const Patch& p : kPatches) {
        if (p.immSize == 0) { Log("[ds3x] %s hook-only, skip\n", p.id); continue; }
        if (p.immOffset < 0) {
            Log("[ds3x] %s RVA %llX immOffset 待核实, skip\n", p.id, (unsigned long long)p.rva);
            allOk = false; continue;
        }
        auto* addr = reinterpret_cast<uint8_t*>(base + p.rva + p.immOffset);
        int32_t cur = 0;
        memcpy(&cur, addr, p.immSize);
        if (cur != p.expectedOld) {
            Log("[ds3x] %s 原值 %d != 期望 %d, skip\n", p.id, cur, p.expectedOld);
            allOk = false; continue;
        }
        DWORD oldProtect = 0;
        if (!VirtualProtect(addr, p.immSize, PAGE_EXECUTE_READWRITE, &oldProtect)) {
            allOk = false; continue;
        }
        memcpy(addr, &p.newValue, p.immSize);
        VirtualProtect(addr, p.immSize, oldProtect, &oldProtect);
        FlushInstructionCache(GetCurrentProcess(), addr, p.immSize);
        Log("[ds3x] %s patched %d -> %d\n", p.id, p.expectedOld, p.newValue);
    }
    return allOk;
}
} // namespace ds3x
