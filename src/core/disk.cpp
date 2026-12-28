#include "disk.hpp"

#include <algorithm>
#include <fstream>
#include <iterator>
#include <random>
#include <system_error>

namespace lucerna {

bool readWhole(const std::filesystem::path &path, std::string &out) {
    std::ifstream file(path, std::ios::binary);
    if (!file) return false;
    out.assign(std::istreambuf_iterator<char>(file), std::istreambuf_iterator<char>());
    return !file.bad();
}

bool writeWhole(const std::filesystem::path &path, std::string_view bytes) {
    std::ofstream file(path, std::ios::binary | std::ios::trunc);
    if (!file) return false;
    file.write(bytes.data(), static_cast<std::streamsize>(bytes.size()));
    return static_cast<bool>(file.flush());
}

std::vector<std::filesystem::path> filesIn(const std::filesystem::path &folder) {
    std::vector<std::filesystem::path> files;
    std::error_code failed;
    for (std::filesystem::directory_iterator it(folder, failed), end; !failed && it != end; it.increment(failed)) {
        std::error_code unknown;
        if (it->is_regular_file(unknown)) files.push_back(it->path());
    }
    std::sort(files.begin(), files.end());
    return files;
}

TempFolder::TempFolder(const std::string &name) {
    std::error_code failed;
    const std::filesystem::path base = std::filesystem::temp_directory_path(failed);
    std::random_device random;
    for (int i = 0; !failed && path_.empty() && i < 16; i++) {
        std::filesystem::path made = base / (name + "-" + std::to_string(random()));
        if (std::filesystem::create_directory(made, failed)) path_ = made;
    }
}

TempFolder::~TempFolder() {
    std::error_code failed;
    if (!path_.empty()) std::filesystem::remove_all(path_, failed);
}

std::string textOf(const std::u8string &name) { return {name.begin(), name.end()}; }

std::filesystem::path pathOf(std::string_view text) { return std::u8string(text.begin(), text.end()); }

}  // namespace lucerna
