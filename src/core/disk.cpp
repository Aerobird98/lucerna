#include "disk.hpp"

#include <fstream>
#include <iterator>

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

std::string textOf(const std::u8string &name) { return {name.begin(), name.end()}; }

std::filesystem::path pathOf(std::string_view text) { return std::u8string(text.begin(), text.end()); }

}  // namespace lucerna
