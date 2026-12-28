// The files of the disk, read and written whole, and their paths as text: in
// UTF-8, as the scripts, the packages and SDL have them.
#pragma once

#include <filesystem>
#include <string>
#include <string_view>
#include <vector>

namespace lucerna {

// The whole of a file; false if it cannot be read, or written.
bool readWhole(const std::filesystem::path &path, std::string &out);
bool writeWhole(const std::filesystem::path &path, std::string_view bytes);

// The files right in a folder, by their names; none of one that is not there.
std::vector<std::filesystem::path> filesIn(const std::filesystem::path &folder);

// A folder of the system's temporary ones that no other program has, made
// empty, and gone with all in it when this is. Empty itself if there is none.
class TempFolder {
   public:
    TempFolder() = default;
    explicit TempFolder(const std::string &name);
    ~TempFolder();
    TempFolder(const TempFolder &) = delete;
    TempFolder &operator=(const TempFolder &) = delete;
    TempFolder(TempFolder &&other) noexcept { path_.swap(other.path_); }
    TempFolder &operator=(TempFolder &&other) noexcept {
        path_.swap(other.path_);
        return *this;
    }

    const std::filesystem::path &path() const { return path_; }

   private:
    std::filesystem::path path_;
};

// What a path says of itself in UTF-8 (u8string, or generic_u8string for '/'
// on every system), as text like any other; and the path that a text names.
// (A path's own string() is not in UTF-8 on Windows.)
std::string textOf(const std::u8string &name);
std::filesystem::path pathOf(std::string_view text);

}  // namespace lucerna
