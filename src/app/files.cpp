#include "files.hpp"

#if !defined(LUCERNA_TEXT_ONLY)
    #include <SDL3/SDL.h>
#endif

#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <iterator>

#if defined(_WIN32)
    #include <io.h>
    #include <windows.h>
#else
    #include <unistd.h>
#endif
#if defined(__APPLE__)
    #include <mach-o/dyld.h>

    #include <vector>
#endif

namespace lucerna {

Reader diskReader() {
    return [](const std::string &name, std::string &out) {
#if !defined(LUCERNA_TEXT_ONLY)
        // SDL reads them, the same on every system: on Android the files
        // of the app are in its package, which only SDL opens.
        size_t size = 0;
        void *data = SDL_LoadFile(name.c_str(), &size);
        if (data == nullptr) return false;
        out.assign(static_cast<const char *>(data), size);
        SDL_free(data);
        return true;
#else
        // With no SDL in the program, the standard library does.
        std::ifstream file(std::filesystem::path(reinterpret_cast<const char8_t *>(name.c_str())), std::ios::binary);
        if (!file) return false;
        out.assign(std::istreambuf_iterator<char>(file), std::istreambuf_iterator<char>());
        return !file.bad();
#endif
    };
}

void consoleInUtf8() {
#if defined(_WIN32)
    SetConsoleCP(CP_UTF8);
    SetConsoleOutputCP(CP_UTF8);
#endif
}

bool consoleTyped() {
#if defined(_WIN32)
    return _isatty(_fileno(stdin)) && _isatty(_fileno(stdout));
#else
    return isatty(STDIN_FILENO) && isatty(STDOUT_FILENO);
#endif
}

bool consoleStyled() {
    const char *plain = std::getenv("NO_COLOR");
    if (plain != nullptr && plain[0] != '\0') return false;
#if defined(_WIN32)
    // A console takes the codes once it is asked to.
    HANDLE out = GetStdHandle(STD_OUTPUT_HANDLE);
    DWORD mode = 0;
    return GetConsoleMode(out, &mode) && SetConsoleMode(out, mode | ENABLE_VIRTUAL_TERMINAL_PROCESSING);
#else
    return true;
#endif
}

std::filesystem::path ownProgram() {
#if defined(_WIN32)
    wchar_t name[32768];
    DWORD length = GetModuleFileNameW(nullptr, name, 32768);
    return length == 0 || length >= 32768 ? std::filesystem::path() : std::filesystem::path(name, name + length);
#elif defined(__APPLE__)
    uint32_t size = 0;
    _NSGetExecutablePath(nullptr, &size);
    std::vector<char> name(size + 1, '\0');
    return _NSGetExecutablePath(name.data(), &size) == 0 ? std::filesystem::path(name.data())
                                                         : std::filesystem::path();
#elif defined(__linux__) && !defined(LUCERNA_APK)
    std::error_code failed;
    std::filesystem::path program = std::filesystem::read_symlink("/proc/self/exe", failed);
    return failed ? std::filesystem::path() : program;
#else
    return {};
#endif
}

std::filesystem::path userFolder(const std::string &name) {
#if defined(LUCERNA_APK)
    // SDL's own folder for the app is one for all of it: a folder in it.
    const char *storage = SDL_GetAndroidInternalStoragePath();
    if (storage == nullptr) return {};
    std::filesystem::path folder = std::filesystem::path(storage) / name;
    std::error_code failed;
    std::filesystem::create_directories(folder, failed);
    return failed ? std::filesystem::path() : folder;
#elif !defined(LUCERNA_TEXT_ONLY)
    std::filesystem::path folder;
    if (char *pref = SDL_GetPrefPath("Lucerna", name.c_str())) {
        folder = std::filesystem::path(reinterpret_cast<const char8_t *>(pref));
        SDL_free(pref);
    }
    return folder;
#else
    // With no SDL in the program: where a system keeps what a program
    // writes for its user, the same folder SDL gives.
    std::filesystem::path base;
    #if defined(_WIN32)
    if (const wchar_t *roaming = _wgetenv(L"APPDATA")) base = roaming;
    #else
    const char *home = std::getenv("HOME");
        #if defined(__APPLE__)
    if (home != nullptr && home[0] != '\0') base = std::filesystem::path(home) / "Library" / "Application Support";
        #else
    const char *data = std::getenv("XDG_DATA_HOME");
    if (data != nullptr && data[0] != '\0') {
        base = data;
    } else if (home != nullptr && home[0] != '\0') {
        base = std::filesystem::path(home) / ".local" / "share";
    }
        #endif
    #endif
    if (base.empty()) return {};
    std::filesystem::path folder = base / "Lucerna" / std::filesystem::path(reinterpret_cast<const char8_t *>(name.c_str()));
    std::error_code failed;
    std::filesystem::create_directories(folder, failed);
    return failed ? std::filesystem::path() : folder;
#endif
}

std::filesystem::path sharedFolder() {
#if defined(LUCERNA_APK)
    const char *storage = SDL_GetAndroidExternalStoragePath();
    return storage == nullptr ? std::filesystem::path() : std::filesystem::path(storage);
#else
    return {};
#endif
}

#if !defined(LUCERNA_TEXT_ONLY)
SDL_IOStream *streamOf(const std::string &bytes) { return SDL_IOFromConstMem(bytes.data(), bytes.size()); }
#endif

}  // namespace lucerna
