#include <windows.h>
#include "patches.h"
#include "hooks.h"

// 骨架：注入后只做校验式 patch（偏移未核实的全跳过）+ 两个 hook 桩。
// 时机注意：P01/P02 是 GameDataMan 构造期分配，必须在游戏构造
// PlayerGameData 数组之前注入（启动早期），晚注入改了也没用。
// ★注入时机/方式（代理 DLL / 启动器）待定，见 README。
static DWORD WINAPI InitThread(LPVOID) {
    uintptr_t base = reinterpret_cast<uintptr_t>(GetModuleHandleW(L"DarkSoulsIII.exe"));
    if (!base) return 1;
    ds3x::ApplyPatches(base);
    ds3x::InstallFindFreeSlotCheck(base);
    ds3x::InstallSixSlotShadow(base);
    return 0;
}

BOOL APIENTRY DllMain(HMODULE hModule, DWORD reason, LPVOID) {
    if (reason == DLL_PROCESS_ATTACH) {
        DisableThreadLibraryCalls(hModule);
        CreateThread(nullptr, 0, InitThread, nullptr, 0, nullptr);
    }
    return TRUE;
}
