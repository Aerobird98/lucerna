// The files of the disk, read and written whole, and their paths as text: in
// UTF-8, as the scripts, the packages and SDL have them.
#pragma once

#include <filesystem>
#include <string>
#include <string_view>

namespace lucerna {

// The whole of a file; false if it cannot be read, or written.
bool readWhole(const std::filesystem::path &path, std::string &out);
bool writeWhole(const std::filesystem::path &path, std::string_view bytes);

// What a path says of itself in UTF-8 (u8string, or generic_u8string for '/'
// on every system), as text like any other; and the path that a text names.
// (A path's own string() is not in UTF-8 on Windows.)
std::string textOf(const std::u8string &name);
std::filesystem::path pathOf(std::string_view text);

}  // namespace lucerna
