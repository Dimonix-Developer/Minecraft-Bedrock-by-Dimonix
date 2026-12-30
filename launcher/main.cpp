#define UNICODE
#define _UNICODE
#include <windows.h>
#include <filesystem>
#include <string>

static std::filesystem::path ExecutableDirectory() {
    wchar_t buffer[MAX_PATH]{};
    GetModuleFileNameW(nullptr, buffer, MAX_PATH);
    return std::filesystem::path(buffer).parent_path();
}

static bool StartAndWait(const std::filesystem::path& executable) {
    if (!std::filesystem::exists(executable)) return false;
    STARTUPINFOW startup{};
    startup.cb = sizeof(startup);
    PROCESS_INFORMATION process{};
    std::wstring command = L"\"" + executable.wstring() + L"\"";
    if (!CreateProcessW(executable.c_str(), command.data(), nullptr, nullptr, FALSE,
        CREATE_UNICODE_ENVIRONMENT, nullptr, executable.parent_path().c_str(), &startup, &process))
        return false;
    CloseHandle(process.hThread);
    WaitForSingleObject(process.hProcess, INFINITE);
    CloseHandle(process.hProcess);
    return true;
}

static bool StartGame(const std::filesystem::path& executable) {
    if (!std::filesystem::exists(executable)) return false;
    STARTUPINFOW startup{};
    startup.cb = sizeof(startup);
    PROCESS_INFORMATION process{};
    std::wstring command = L"\"" + executable.wstring() + L"\"";
    if (!CreateProcessW(executable.c_str(), command.data(), nullptr, nullptr, FALSE,
        CREATE_UNICODE_ENVIRONMENT, nullptr, executable.parent_path().c_str(), &startup, &process))
        return false;
    CloseHandle(process.hThread);
    CloseHandle(process.hProcess);
    return true;
}

int WINAPI wWinMain(HINSTANCE, HINSTANCE, PWSTR, int) {
    const auto folder = ExecutableDirectory();
    const auto splash = folder / L"DimonixBedrockSplash.exe";
    const auto game = folder / L"MinecraftBedrockByDimonix.exe";

    if (!StartAndWait(splash)) {
        MessageBoxW(nullptr,
            L"Не удалось запустить отдельный splash screen. Проверь, что DimonixBedrockSplash.exe находится рядом с лаунчером.",
            L"Minecraft Bedrock by Dimonix", MB_OK | MB_ICONERROR);
        return 1;
    }
    if (!StartGame(game)) {
        MessageBoxW(nullptr,
            L"Не удалось запустить игру. Проверь, что MinecraftBedrockByDimonix.exe находится рядом с лаунчером.",
            L"Minecraft Bedrock by Dimonix", MB_OK | MB_ICONERROR);
        return 2;
    }
    return 0;
}
