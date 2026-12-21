#include "files.hpp"

#include <SDL3/SDL.h>

#if defined(_WIN32)
    #include <windows.h>
#elif defined(__APPLE__)
    #include <mach-o/dyld.h>

    #include <vector>
#endif

namespace lucerna {

Reader diskReader() {
    return [](const std::string &name, std::string &out) {
        size_t size = 0;
        void *data = SDL_LoadFile(name.c_str(), &size);
        if (data == nullptr) return false;
        out.assign(static_cast<const char *>(data), size);
        SDL_free(data);
        return true;
    };
}

void consoleInUtf8() {
#if defined(_WIN32)
    SetConsoleCP(CP_UTF8);
    SetConsoleOutputCP(CP_UTF8);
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
#else
    std::filesystem::path folder;
    if (char *pref = SDL_GetPrefPath("Lucerna", name.c_str())) {
        folder = std::filesystem::path(reinterpret_cast<const char8_t *>(pref));
        SDL_free(pref);
    }
    return folder;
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

SDL_IOStream *streamOf(const std::string &bytes) { return SDL_IOFromConstMem(bytes.data(), bytes.size()); }

}  // namespace lucerna
