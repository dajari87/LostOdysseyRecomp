#include "select_player.h"
#include <Windows.h>
#include <string>

static int Fail(const std::wstring& message) {
    MessageBoxW(nullptr, message.c_str(), L"Lost Odyssey Recomp", MB_OK | MB_ICONERROR);
    return 1;
}

int WINAPI wWinMain(HINSTANCE, HINSTANCE, PWSTR args, int) {
    const auto player = os::cpu::SelectPlayer(os::cpu::Detect());
    if (!player)
        return Fail(L"This CPU requires x86-64-v2 support, including SSE4.2 and POPCNT.");

    std::wstring path(32768, 0);
    const DWORD n = GetModuleFileNameW(nullptr, path.data(), DWORD(path.size()));
    if (!n || n >= path.size()) return Fail(L"Cannot locate the game folder.");
    path.resize(n);
    path.resize(path.find_last_of(L"\\/") + 1);
    path += player;

    // Preserve quoting and the caller's working directory for relative import paths.
    std::wstring command = L"\"" + path + L"\" " + args;
    STARTUPINFOW startup{sizeof(STARTUPINFOW)};
    PROCESS_INFORMATION process{};
    if (!CreateProcessW(path.c_str(), command.data(), nullptr, nullptr, FALSE, 0,
                        nullptr, nullptr, &startup, &process)) {
        const DWORD error = GetLastError();
        return Fail(std::wstring(L"Cannot start ") + player + L" (Windows error " +
                    std::to_wstring(error) + L"). Extract the entire package into one folder.");
    }
    CloseHandle(process.hThread);
    DWORD result = 1;
    if (WaitForSingleObject(process.hProcess, INFINITE) == WAIT_OBJECT_0)
        GetExitCodeProcess(process.hProcess, &result);
    CloseHandle(process.hProcess);
    return static_cast<int>(result);
}
