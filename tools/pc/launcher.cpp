#include "select_player.h"
#include <Windows.h>
#include <shellapi.h>
#include <string>
#include <string_view>

namespace {
bool IsTool() {
    int count = 0;
    auto argv = CommandLineToArgvW(GetCommandLineW(), &count);
    if (!argv) return false;
    bool tool = false;
    for (int i = 1; i < count; ++i) {
        const std::wstring_view arg(argv[i]);
        if (arg == L"--prepare-content" || arg == L"--compact-game-data" ||
            arg == L"--export-assets" || arg == L"--add-to-steam" ||
            arg == L"--prepare-shaders-only") {
            tool = true;
            break;
        }
    }
    LocalFree(argv);
    return tool;
}

struct Handle {
    HANDLE value = nullptr;
    Handle() = default;
    Handle(const Handle&) = delete;
    ~Handle() { Close(); }
    void Close() {
        if (value && value != INVALID_HANDLE_VALUE) CloseHandle(value);
        value = nullptr;
    }
};

void WriteAll(HANDLE output, const char* data, DWORD size) {
    DWORD written;
    while (size && WriteFile(output, data, size, &written, nullptr) && written) {
        data += written;
        size -= written;
    }
}

// The player uses the Windows GUI subsystem too. Files and pipes can be
// inherited directly. Console output is relayed by the attached launcher.
struct ToolStreams {
    Handle input, output, error, reader, writer;
    HANDLE console = nullptr;
    LPPROC_THREAD_ATTRIBUTE_LIST attributes = nullptr;
    ~ToolStreams() {
        if (attributes) {
            DeleteProcThreadAttributeList(attributes);
            HeapFree(GetProcessHeap(), 0, attributes);
        }
    }

    bool Stream(Handle& dest, DWORD id) {
        HANDLE source = GetStdHandle(id);
        DWORD mode;
        if (source && source != INVALID_HANDLE_VALUE && GetConsoleMode(source, &mode)) {
            if (id == STD_INPUT_HANDLE) source = nullptr; // Tools take arguments, not console input.
            else {
                if (!reader.value && !CreatePipe(&reader.value, &writer.value, nullptr, 0)) return false;
                console = source;
                source = writer.value;
            }
        }
        if (!source || source == INVALID_HANDLE_VALUE) {
            SECURITY_ATTRIBUTES sa{sizeof(sa), nullptr, TRUE};
            dest.value = CreateFileW(L"NUL", id == STD_INPUT_HANDLE ? GENERIC_READ : GENERIC_WRITE,
                                     FILE_SHARE_READ | FILE_SHARE_WRITE, &sa, OPEN_EXISTING, 0, nullptr);
            return dest.value != INVALID_HANDLE_VALUE;
        }
        return DuplicateHandle(GetCurrentProcess(), source, GetCurrentProcess(), &dest.value,
                               0, TRUE, DUPLICATE_SAME_ACCESS) != FALSE;
    }

    HANDLE inherited[3]{};
    bool Prepare(STARTUPINFOEXW& info) {
        if (!Stream(input, STD_INPUT_HANDLE) || !Stream(output, STD_OUTPUT_HANDLE) ||
            !Stream(error, STD_ERROR_HANDLE)) return false;
        writer.Close();
        SIZE_T size = 0;
        InitializeProcThreadAttributeList(nullptr, 1, 0, &size);
        auto list = static_cast<LPPROC_THREAD_ATTRIBUTE_LIST>(HeapAlloc(GetProcessHeap(), 0, size));
        if (!list) return false;
        if (!InitializeProcThreadAttributeList(list, 1, 0, &size)) {
            HeapFree(GetProcessHeap(), 0, list);
            return false;
        }
        attributes = info.lpAttributeList = list;
        info.StartupInfo.cb = sizeof(info);
        info.StartupInfo.dwFlags = STARTF_USESTDHANDLES;
        inherited[0] = info.StartupInfo.hStdInput = input.value;
        inherited[1] = info.StartupInfo.hStdOutput = output.value;
        inherited[2] = info.StartupInfo.hStdError = error.value;
        return UpdateProcThreadAttribute(list, 0, PROC_THREAD_ATTRIBUTE_HANDLE_LIST,
                                         inherited, sizeof(inherited), nullptr, nullptr) != FALSE;
    }

    void Drain() {
        input.Close();
        output.Close();
        error.Close();
        if (!reader.value) return;
        char data[8192];
        DWORD bytes;
        while (ReadFile(reader.value, data, sizeof(data), &bytes, nullptr) && bytes)
            WriteAll(console, data, bytes);
    }
};
}

int WINAPI wWinMain(HINSTANCE, HINSTANCE, PWSTR args, int) {
    const bool tool = IsTool();
    if (tool) AttachConsole(ATTACH_PARENT_PROCESS);
    const auto Fail = [tool](const std::wstring& message) {
        if (tool) {
            const auto line = message + L"\r\n";
            std::string text(WideCharToMultiByte(CP_UTF8, 0, line.c_str(), -1, nullptr, 0, nullptr, nullptr), 0);
            WideCharToMultiByte(CP_UTF8, 0, line.c_str(), -1, text.data(), int(text.size()), nullptr, nullptr);
            if (!text.empty()) WriteAll(GetStdHandle(STD_ERROR_HANDLE), text.data(), DWORD(text.size()-1));
        } else {
            MessageBoxW(nullptr, message.c_str(), L"Lost Odyssey Recomp", MB_OK | MB_ICONERROR);
        }
        return 1;
    };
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
    STARTUPINFOEXW startup{};
    startup.StartupInfo.cb = sizeof(STARTUPINFOW);
    ToolStreams streams;
    if (tool && !streams.Prepare(startup)) return Fail(L"Cannot initialise command-line streams.");
    PROCESS_INFORMATION process{};
    if (!CreateProcessW(path.c_str(), command.data(), nullptr, nullptr, tool, tool ? EXTENDED_STARTUPINFO_PRESENT : 0,
                        nullptr, nullptr, &startup.StartupInfo, &process)) {
        const DWORD error = GetLastError();
        return Fail(std::wstring(L"Cannot start ") + player + L" (Windows error " +
                    std::to_wstring(error) + L"). Extract the entire package into one folder.");
    }
    CloseHandle(process.hThread);
    if (tool) streams.Drain();
    DWORD result = 1;
    if (WaitForSingleObject(process.hProcess, INFINITE) == WAIT_OBJECT_0)
        GetExitCodeProcess(process.hProcess, &result);
    CloseHandle(process.hProcess);
    return static_cast<int>(result);
}
