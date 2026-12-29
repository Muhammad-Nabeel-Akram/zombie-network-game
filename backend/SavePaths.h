#ifndef SAVE_PATHS_H
#define SAVE_PATHS_H
#include <cstdlib>
#include <filesystem>
#include <string>
#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#ifdef far
#undef far
#endif
#ifdef near
#undef near
#endif
#endif

class SavePaths {
    inline static std::filesystem::path root;
#ifdef _WIN32
    static std::filesystem::path environmentPath(const wchar_t* name) {
        wchar_t buffer[32768];
        DWORD length = GetEnvironmentVariableW(name, buffer, 32768);
        if (length == 0 || length >= 32768) return {};
        return std::filesystem::path(std::wstring(buffer, length));
    }
#endif
public:
    static void setRoot(const std::filesystem::path& path) { root = path; }
    static std::filesystem::path file(const std::string& name) { return root / name; }
    static std::filesystem::path userRoot() {
#ifdef _WIN32
        auto local = environmentPath(L"LOCALAPPDATA");
        if (!local.empty()) return local / L"ZombieNetwork" / L"save";
        auto profile = environmentPath(L"USERPROFILE");
        if (!profile.empty()) return profile / L"AppData" / L"Local" / L"ZombieNetwork" / L"save";
#else
        if (const char* p = std::getenv("HOME")) return std::filesystem::path(p) / ".local/share/ZombieNetwork/save";
#endif
        return {};
    }
    static std::filesystem::path executableDirectory() {
#ifdef _WIN32
        wchar_t buffer[32768];
        DWORD length = GetModuleFileNameW(nullptr, buffer, 32768);
        if (length && length < 32768) return std::filesystem::path(std::wstring(buffer, length)).parent_path();
#endif
        return std::filesystem::current_path();
    }
};
#endif
